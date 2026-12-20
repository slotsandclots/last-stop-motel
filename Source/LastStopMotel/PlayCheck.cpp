#include "MotelPlayer.h"
#include "MotelSite.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Containers/Ticker.h"
#include "Misc/Paths.h"

// Opt-in unattended walkthrough. Aim on one tick, then exercise the same trace and action as the player.
void ACaretaker::RunCheck()
{
    auto Expect=[&](bool OK,const TCHAR* Description)
    {
        CheckOK &= OK;
        UE_LOG(LogTemp,Display,TEXT("MOTEL %s  %s"),OK?TEXT("PASS"):TEXT("FAIL"),Description);
    };
    auto Move=[&](double X,double Y,FVector Target)
    {
        SetActorLocation({X,Y,94},false,nullptr,ETeleportType::TeleportPhysics);
        Controller->SetControlRotation((Target-FVector(X,Y,163)).Rotation());
    };
    auto Photo=[](FString Name)
    {
        if(!FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
                FPaths::ProjectSavedDir()/Name+TEXT(".png")),false,false);
    };
    auto* PC=CastChecked<APlayerController>(Controller);
    auto KeyEvent=[PC](FKey Key, EInputEvent Action)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Action,FPlatformTime::Cycles64()));
    };
    auto MouseDelta=[PC](FKey Axis,float Delta)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Axis,Delta,0.016f,1,FPlatformTime::Cycles64()));
    };
    auto ViewPitch=[PC]()
    {
        FVector Eye;
        FRotator View;
        PC->GetPlayerViewPoint(Eye,View);
        return FRotator::NormalizeAxis(View.Pitch);
    };
    auto& R=Site->Status(0);
    const auto& Bag=Site->Supplies();
    auto Try=[&](FName Expected)
    {
        const FName Hit=Focus();
        if(Hit!=Expected)
            UE_LOG(LogTemp,Warning,TEXT("MOTEL aimed at %s but found %s"),*Expected.ToString(),*Hit.ToString());
        Expect(Hit==Expected,*FString::Printf(TEXT("Aim at %s"),*Expected.ToString()));
        Use();
    };
    auto Pointer=[&](FVector2D P)
    {
        if(Site->Working()) Feedback(Site->MoveTool(P-Site->Work().Cursor));
    };
    auto Drag=[&](float Amount=1.f)
    {
        if(Site->Work().Guides.IsEmpty()) return;
        const auto G=Site->Work().Guides[0];
        Pointer(G.From);
        Grab();
        Pointer(FMath::Lerp(G.From,G.To,Amount));
        ReleaseTool();
    };
    auto Sweep=[&]()
    {
        if(Site->Work().Task!=Chore::Sink) return;
        Pointer({-230,-205});
        Grab();
        for(int j=0;j<11 && Site->Working();++j)
        {
            Pointer({j%2?230.:-230.,-205.+j*48});
            Pointer({j%2?-230.:230.,-205.+j*48});
        }
        ReleaseTool();
    };
    auto Transfer=[&](FVector2D From,FVector2D To)
    {
        Pointer(From);
        Grab();
        Pointer(To);
        ReleaseTool();
    };
    const auto& D=Site->Desk();
    auto ClickDesk=[&](int32 Id)
    {
        const FVector2D At(FReception::PanelX,Id==4?FReception::AcceptY:Id==5?FReception::MorningY:FReception::RowTop+Id*FReception::RowStep);
        Transfer(At,At);
    };
    auto ClickShop=[&](int32 Id)
    {
        const double Row=FSupplier::RowTop+(Id%3)*FSupplier::RowStep;
        const FVector2D At=Id==8?FVector2D(FSupplier::BuyX,FSupplier::CartY):Id==7?FVector2D(FSupplier::BuyX,FSupplier::UpgradeY):Id==6?FVector2D(FSupplier::OrderX,FSupplier::OrderY):
            FVector2D(Id<3?FSupplier::MinusX:FSupplier::PlusX,Row);
        Transfer(At,At);
    };
    auto Pack=[&]()
    {
        for(int I=0;I<3;++I)
        {
            const auto Shelf=FSupplyStock::ShelfPoint(I);
            if(Site->Stock().Rack[I]<Bag.Capacity && Bag.Item(I)<Bag.Capacity)
                Transfer(FSupplyStock::CasePoint(I),Shelf);
            for(int J=0;J<Bag.Capacity;++J) Transfer(Shelf,FSupplyStock::BagPoint(I));
        }
        LeaveWork();
        Expect(Bag.Full(),TEXT("Correct stock packed for two rooms"));
    };
    auto FinishRoom=[&](int32 Index)
    {
        auto UseHere=[&](const TCHAR* Station)
        {
            Site->Use(FName(*FString::Printf(TEXT("%s%d"),Station,Index)),FVector(145,100.+460*Index,95));
            if(Site->Work().Task==Chore::Sink) Sweep();
            else for(int Action=0;Action<3 && Site->Working();++Action) Drag();
        };
        UseHere(TEXT("Door"));
        UseHere(TEXT("Towels"));
        UseHere(TEXT("Bed"));
        UseHere(TEXT("Trash"));
        UseHere(TEXT("Sink"));
        if(Site->Status(Index).Needs(Chore::Repair))
        {
            const int32 Spent=D.Books.Total(ELedger::Repairs);
            Expect(!Site->LampLit(Index),TEXT("A blown bulb leaves the lamp dark"));
            UseHere(TEXT("Lamp"));
            Expect(!Site->Status(Index).Needs(Chore::Repair) && Site->LampLit(Index) && D.Books.Total(ELedger::Repairs)==Spent-FSupplyBag::BulbCost,
                TEXT("Fitting a new bulb fixes the lamp and costs one bulb"));
        }
        Expect(Site->Status(Index).CanInspect()&&!Site->Status(Index).Available(),TEXT("Clean room awaits inspection"));
        UseHere(TEXT("Inspect"));
        Expect(Site->Status(Index).Available(),TEXT("Room ready after inspection"));
    };
    switch(CheckStep++)
    {
    case 0:
    {
        Expect(Focus().IsNone() && GetActorLocation().Z>80,TEXT("Start on pavement, beyond reach"));
        Expect(Site->SignText()==TEXT("VACANCY  /  NEW IN TOWN"),TEXT("The roadside sign starts with a vacancy and no reviews"));
        {
            // Playtest: an untextured box labelled "Text" hid the view until the first check-in.
            TArray<USceneComponent*> Held;
            CarryRig->GetChildrenComponents(true,Held);
            bool Hidden=!CarryRig->IsVisible() && Held.Num()>0;
            for(USceneComponent* Piece:Held) Hidden&=!Piece->IsVisible();
            Expect(Hidden,TEXT("Nothing is held in front of the camera at the start"));
        }
        Expect(R.Needs(Chore::Trash)&&!Site->Status(1).Needs(Chore::Trash)&&Site->Status(2).Available()
            &&Site->Status(3).State()==ERoomState::Occupied,TEXT("Different starting conditions"));
        FRoomTurnover Test;
        Expect(!Test.Checkout(Chore::Full)&&Test.Occupy()&&!Test.Occupy()&&Test.Checkout(Chore::Bed)
            &&!Test.Occupy()&&!Test.Inspect()&&Test.Complete(Chore::Bed)&&!Test.Occupy()&&Test.Inspect()
            &&Test.Occupy(),TEXT("Only ready rooms can take a guest"));
        FReception Book;
        FRoomTurnover TestRooms[4];
        for(int32 I=3;I>=0;--I) Book.CheckIn(I,TestRooms[I]);
        Expect(Book.Staying()==4 && Book.Customer()==INDEX_NONE && !Book.Collect(0,TestRooms[0]),
            TEXT("No vacancy at capacity and no bills before morning"));
        ++Book.Day;
        for(int32 I=0;I<4;++I) Book.Collect(I,TestRooms[I]);
        Expect(Book.Staying()==0 && Book.Customer()>=0 && Book.Revenue()==290 &&
            Book.Receipts.Num()==4 && !Book.Collect(0,TestRooms[0]),TEXT("Full house checks out exactly once"));
        // Walk-ins Ben, Maya, Ria and Cal take rooms 104, 103, 102 and 101. Bills are collected in room
        // order, so the receipts read Cal/101, Ria/102, Maya/103, Ben/104.
        Expect(Book.Receipts.Num()==4 && Book.Receipts[0].Visitor==4 && Book.Receipts[1].Visitor==3 &&
            Book.Receipts[2].Visitor==2 && Book.Receipts[3].Visitor==1,TEXT("Walk-ins arrive in the planned order"));
        Expect(Book.Receipts[0].Stars==4 && Book.Receipts[1].Stars==5 && Book.Receipts[2].Stars==4 &&
            Book.Receipts[3].Stars==5,TEXT("Guest reviews reflect quiet and budget preferences"));
        Expect(!Book.Receipts[0].Tip && Book.Receipts[1].Tip==FReception::TipAmount && !Book.Receipts[2].Tip &&
            Book.Tips()==2*FReception::TipAmount && Book.FiveStarStays()==2,TEXT("Only 5-star stays leave a tip"));
        Expect(Book.Review(4,1,Book.Rate(1)).Noisy && Book.Receipts[0].Noisy && Book.Receipts[2].Pricey &&
            FCString::Strstr(Book.Receipts[0].Quote,TEXT("office")),TEXT("A review names its main complaint"));
        // Playtest: a quiet guest arrived on Day 1 when both quiet rooms were taken. Only the first walk-in
        // (Ben, who gets the ready quiet room) asks for quiet before the motel fills on Day 1.
        Expect(FReception::Profile(1).Quiet && !FReception::Profile(2).Quiet && !FReception::Profile(3).Quiet,
            TEXT("No quiet guest is squeezed into a noisy room on Day 1"));
        auto Clear=[&](FVector From,FVector To)
        {
            FHitResult Hit;
            return !GetWorld()->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(30,90),FCollisionQueryParams(SCENE_QUERY_STAT(MotelWalk),false,this));
        };
        Expect(Clear({-150,-380,94},{100,-380,94}),TEXT("Lobby entrance is open"));
        Expect(Clear({100,-80,94},{360,-80,94}) && Clear({360,-80,94},{360,-420,94}),
            TEXT("Walkway behind the counter by Room 101"));
        Expect(Clear({100,-560,94},{360,-560,94}) && Clear({360,-560,94},{360,-420,94}),
            TEXT("Walkway behind the counter from the lobby"));
        Expect(!Clear({100,-300,94},{360,-300,94}),TEXT("Counter itself is solid"));
        Expect(Book.Books.Cash==FLedger::StartingCash+290+Book.Tips() && Book.Books.Entries.Num()==6,
            TEXT("Every room payment and tip is one ledger entry"));
        {
            // Soundproofing: paid once, only for an empty room by the office, and it changes the review.
            FReception Shop;
            Shop.Stays[0]={2,Shop.Rate(0),1};
            Expect(Shop.UpgradeTarget()==1 && !Shop.Soundproof(0) && Shop.Books.Cash==FLedger::StartingCash,
                TEXT("An occupied room cannot be soundproofed"));
            Expect(!Shop.Soundproof(1) && Shop.Books.Entries.IsEmpty(),TEXT("Soundproofing needs enough cash"));
            Shop.Books.Record(1,ELedger::RoomPayment,100);
            Expect(Shop.Review(1,1,Shop.Rate(1)).Stars==4 && Shop.Soundproof(1) && Shop.Quiet(1) &&
                Shop.Books.Cash==FLedger::StartingCash+100-FReception::SoundproofCost &&
                Shop.Books.Total(ELedger::Upgrade)==-FReception::SoundproofCost && !Shop.Soundproof(1),
                TEXT("Soundproofing is paid exactly once"));
            Expect(Shop.Review(1,1,Shop.Rate(1)).Stars==5 && Shop.Review(1,1,Shop.Rate(1)).Tip,
                TEXT("A quiet guest rates a soundproofed room 5 stars"));
            Expect(Shop.Rate(1)==FReception::BaseRate(1)+FReception::SoundproofPremium && Shop.Rate(0)==FReception::BaseRate(0) &&
                Shop.Review(2,1,Shop.Rate(1)).Pricey,TEXT("A soundproofed room sells at the quiet-room price"));
        }
        {
            // Housekeeping cart: paid once from the books, then the bag holds four of each.
            FSupplyBag Cart;
            FLedger Purse;
            Expect(Cart.Capacity==FSupplyBag::BaseCapacity && !Cart.HasCart() && !Cart.BuyCart(Purse,1) &&
                Purse.Entries.IsEmpty(),TEXT("The cart has to be earned"));
            Purse.Record(1,ELedger::RoomPayment,100);
            Expect(Cart.BuyCart(Purse,1) && Cart.HasCart() && Cart.Capacity==FSupplyBag::CartCapacity &&
                Purse.Cash==FLedger::StartingCash+100-FSupplyBag::CartCost && Purse.Total(ELedger::Upgrade)==-FSupplyBag::CartCost &&
                !Cart.BuyCart(Purse,1) && Purse.Entries.Num()==2,TEXT("The cart is paid once"));
            Cart.Sheets=Cart.Cleaner=Cart.Towels=FSupplyBag::BaseCapacity;
            Expect(!Cart.Full(),TEXT("A cart with two of each still has room"));
        }
        {
            // Closing a night: needs a guest, charges once, and waits for the summary to be read.
            FReception Night;
            FRoomTurnover Spare;
            Expect(!Night.EndNight() && Night.Books.Entries.IsEmpty(),TEXT("An empty motel cannot skip ahead"));
            Night.CheckIn(2,Spare);
            Expect(Night.EndNight() && Night.Day==2 && Night.Report==1 &&
                Night.Books.DayTotal(1,ELedger::Running)==-(FReception::NightlyBase+FReception::NightlyPerRoom) &&
                !Night.EndNight() && Night.Books.Entries.Num()==1,TEXT("Each night's running costs are charged once"));
        }
        {
            // A housekeeper's wage is a nightly line of its own, charged with the running costs.
            FReception Night;
            FRoomTurnover Spare;
            Night.Payroll=FHousekeeper::Wage;
            Night.CheckIn(2,Spare);
            Expect(Night.EndNight() && Night.Books.DayTotal(1,ELedger::Wages)==-FHousekeeper::Wage &&
                Night.Books.DayNet(1)==-(FReception::NightlyBase+FReception::NightlyPerRoom+FHousekeeper::Wage),
                TEXT("Staff wages are charged once a night and show in the day's net"));
            // Letting her go before the close still pays for the day she worked, then wages stop.
            FReception Dodge;
            FRoomTurnover Other;
            Dodge.WagesOwed=FHousekeeper::Wage;
            Dodge.CheckIn(2,Other);
            Dodge.EndNight();
            Expect(Dodge.Books.DayTotal(1,ELedger::Wages)==-FHousekeeper::Wage && Dodge.WagesOwed==0,
                TEXT("Firing before the night's close cannot skip the day's wage"));
            // She only takes a room the shelf can finish, and names the product she lacks.
            FRoomTurnover Room;
            Room.Occupy();
            Room.Checkout(Chore::Light);
            FSupplyStock Empty;
            Empty.Rack[2]=Empty.Cases[2]=0;
            FSupplyStock Full;
            Expect(FHousekeeper::MissingFor(Room,Empty)==2 && FHousekeeper::MissingFor(Room,Full)==INDEX_NONE &&
                FHousekeeper::CleanTime(Room)>FHousekeeper::CleanTime(FRoomTurnover{}),
                TEXT("Housekeeper checks the shelf before taking a room"));
        }
        {
            FRoomTurnover Tidy;
            Tidy.Occupy();
            Tidy.Checkout(Chore::Light);
            Expect(!Tidy.Expected(Chore::Trash) && Tidy.Expected(Chore::Bed),TEXT("Tidy guests leave no trash chore"));
        }
        {
            FString Detail;
            float Fraction=0;
            Expect(Site->Goal(Detail,Fraction).Contains(TEXT("Soundproof")) && Fraction>.5f && Fraction<1,
                TEXT("The first goal is soundproofing, partly saved for"));
        }
        FLedger Till;
        Expect(!Till.Spend(1,ELedger::Supplies,Till.Cash+1) && Till.Entries.IsEmpty() &&
            Till.Spend(1,ELedger::Supplies,40) && Till.Cash==FLedger::StartingCash-40 && Till.Entries.Num()==1,
            TEXT("Purchases need enough cash and are recorded once"));
        // Keep the unattended check short; players wait about a minute.
        Site->DeliverySeconds=2.f;
        Photo("Arrival"); break;
    }
    case 1: Move(-145,100,{0,100,155}); break;
    case 2:
        Try("Door0"); Expect(!Site->IsOpen(0),TEXT("Key required"));
        Move(64,-233,{220,-230,100}); break;
    case 3:
        KeyEvent(UseKey,IE_Pressed); break;
    case 4:
        KeyEvent(UseKey,IE_Released);
        Expect(Site->Started() && Site->Work().Task==Chore::Reception,TEXT("Desk opens and collects the master key"));
        ClickDesk(0);ClickDesk(4);
        Expect(D.Selected==INDEX_NONE && Site->Working() && R.Needs(Chore::Bed),TEXT("Dirty rooms cannot be assigned"));
        ClickDesk(3);
        Expect(D.Selected==INDEX_NONE && D.Staying()==1,TEXT("Occupied room cannot be assigned twice"));
        ClickDesk(1);
        Expect(D.Selected==INDEX_NONE,TEXT("Room 102 starts dirty"));
        ClickDesk(2);
        Expect(D.Selected==2 && Site->Status(2).Available(),TEXT("Rate preview does not occupy a room"));
        Expect(D.Customer()==1 && D.Note.Contains(TEXT("5 stars")),
            TEXT("The first guest wants quiet and the ready quiet room is forecast as a good fit"));
        break;
    case 5:
        Photo("CheckIn"); break;
    case 6:
        ClickDesk(4);
        Expect(D.Stays[2].Visitor==1 && D.Stays[2].Rate==75 && Site->Walking() && !D.Revenue(),TEXT("Confirm guest in 103 without taking early payment"));
        Expect(Site->Working() && D.Customer()==2,TEXT("Desk stays open and shows the next guest during the walk"));
        ClickDesk(5);
        Expect(!D.ConfirmMorning && D.Day==1,TEXT("Next morning waits until the walk is over"));
        LeaveWork();
        Expect(Site->Prompt("Desk").Contains(TEXT("walking to 103")),TEXT("Desk prompt says who is walking where"));
        Site->Use("Desk",GetActorLocation());
        Expect(Site->Working() && Site->Work().Task==Chore::Reception,TEXT("Desk opens while a guest walks"));
        LeaveWork();
        Site->Use("Door3",GetActorLocation());
        Expect(!Site->IsOpen(3),TEXT("Occupied room locked"));
        Move(-534,114,{-92,32,123}); break;
    case 7:
    {
        // Wait for the guest to open their door, then make sure the owner cannot follow them in.
        if(!Site->IsOpen(2) && Site->Walking() && ++WaitChecks<20) { --CheckStep; break; }
        WaitChecks=0;
        FHitResult Hit;
        GetWorld()->SweepSingleByChannel(Hit,FVector(-124,1020,94),FVector(150,1020,94),FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(30,90),FCollisionQueryParams(SCENE_QUERY_STAT(MotelFollow),false,this));
        Expect(Site->IsOpen(2) && Hit.bBlockingHit,TEXT("Cannot follow a guest into their room"));
        break;
    }
    case 8: Photo("WalkToRoom");break;
    case 9: ToggleInventory(); Photo("RoomList"); Move(-152,100,{0,100,146});break;
    case 10:
        Expect(InventoryOpen,TEXT("Room list and supply counts available while walking"));
        ToggleInventory();
        Try("Door0"); Expect(Site->IsOpen(0),TEXT("Door opens with key")); break;
    case 11: Move(-142,100,{350,100,160}); break;
    case 12:
        { FHitResult Hit;
        SetActorLocation({150,100,94},true,&Hit);
        Expect(!Hit.bBlockingHit && GetActorLocation().X>140,TEXT("Capsule passes through open doorway")); }
        Move(154,199,{348,304,62}); break;
    case 13:
        Try("Bed0"); Expect(R.Needs(Chore::Bed)&&Notice.Contains(TEXT("No sheets")),TEXT("Missing linens block bed"));
        Site->Use("Sink0",GetActorLocation());
        Site->Use("Towels0",GetActorLocation());
        Expect(R.Needs(Chore::Sink)&&R.Needs(Chore::Towels),TEXT("Missing supplies block sink and shelf"));
        Move(112,-269+FSupplyStock::ShelfShift,{120,-462+FSupplyStock::ShelfShift,130});break;
    case 14: Try("Shelf"); break;
    case 15:
    {
        Photo("Stockroom");
        Expect(Site->Work().Task==Chore::Stockroom&&!Bag.Full(),TEXT("Opening inventory does not give free supplies"));
        break;
    }
    case 16:
    {
        const auto Cleaner=FSupplyStock::ShelfPoint(1);
        const auto Carton=FSupplyStock::CasePoint(1);
        Transfer(Carton,FSupplyStock::ShelfPoint(0));
        Expect(Site->Stock().Cases[1]==4 && Site->Stock().Rack[1]==1,TEXT("Wrong shelf rejected"));
        Transfer(Carton,Cleaner);
        Expect(Site->Stock().Cases[1]==1 && Site->Stock().Rack[1]==4,TEXT("Only unpack what fits"));
        Transfer(Cleaner,FSupplyStock::BagPoint(1));
        Transfer(FSupplyStock::BagPoint(1),Cleaner);
        Expect(Bag.Cleaner==0 && Site->Stock().Rack[1]==4,TEXT("Return unused item to shelf"));
        Transfer(Cleaner,FSupplyStock::BagPoint(1));
        Transfer(Carton,Cleaner);
        Expect(Site->Stock().Cases[1]==0 && Site->Stock().Rack[1]==4,TEXT("Open case used up"));
        Pointer(FSupplyStock::ShelfPoint(0)); Grab(); Pointer({273,17});
        break;
    }
    case 17: Photo("Packing");break;
    case 18:
    {
        Pointer(FSupplyStock::BagPoint(0));ReleaseTool();
        const auto Sheets=FSupplyStock::ShelfPoint(0);
        Transfer(Sheets,Sheets);
        Expect(Bag.Sheets==2 && Site->Stock().Rack[0]==1,TEXT("Click shelf item to pack one"));
        const FVector2D Fill(448,200);
        Transfer(Fill,Fill);
        Transfer(Fill,Fill);
        Expect(Bag.Full() && Site->Stock().Rack[1]==3 && Site->Stock().Rack[2]==0,TEXT("Fill bag respects stock and capacity"));
        LeaveWork();
        Move(154,199,{348,304,62});break;
    }
    case 19: Photo("Before"); break;
    case 20:
        Try("Bed0");
        Expect(Site->Work().Task==Chore::Bed&&Bag.Sheets==2&&R.Needs(Chore::Bed),TEXT("Starting a task does not complete it"));
        break;
    case 21:
        Photo("Strip"); Pointer({420,-30}); Grab(); Pointer({420,270});ReleaseTool();
        Expect(Site->Work().Fraction==0,TEXT("A missed grab does not pull the bedding"));
        Drag(.5f); break;
    case 22:
        Photo("Pulled");
        Expect(Site->Work().Fraction>.1 && Site->Work().Fraction<.5,TEXT("Drag moves the cover partway"));
        Drag();break;
    case 23:
        Photo("Fit");Drag();break;
    case 24:
        Use();
        Expect(!R.Needs(Chore::Bed)&&Bag.Sheets==1&&Site->Status(1).Needs(Chore::Bed),TEXT("Sheets used once in correct room"));
        Move(162,205,{20,215,144}); break;
    case 25:
        Try("Inspect0"); Expect(!R.Available(),TEXT("Early inspection blocked"));
        Move(143,221,{148,408,63}); break;
    case 26: Try("Trash0");break;
    case 27: Photo("Litter");break;
    case 28:
    {
        Drag(.2f);Expect(Site->Work().Fraction==0,TEXT("Dropped litter stays on floor"));
        const auto Item=Site->Work().Guides[0].From;
        Transfer(Item,Item);
        Expect(Site->Work().Guides.Num()==1,TEXT("Click toss collects one item"));
        Transfer(Site->Work().Guides[0].From,{32,34});
        Expect(Site->Work().Guides[0].Item==2,TEXT("Bin front accepts a drop"));
        break;
    }
    case 29: Photo("Liner");break;
    case 30:
        Transfer({0,0},{0,0}); Expect(!R.Needs(Chore::Trash),TEXT("Click bin to lift bag"));
        Move(240,122,{457,68,130}); break;
    case 31: Try("Sink0");break;
    case 32: Photo("VanityDirty");KeyEvent(EKeys::LeftMouseButton,IE_Pressed);break;
    case 33:
        Expect(Site->Work().Holding&&Site->Work().Fraction==0,TEXT("Holding without wiping does not clean"));
        MouseDelta(EKeys::MouseX,-132.f);
        break;
    case 34:
        Expect(Site->Work().Cursor.X<-80,TEXT("Mouse moves the cloth"));
        Pointer({-120,-48});Pointer({-96,-31});
        break;
    case 35:
        Photo("Wiping"); KeyEvent(EKeys::LeftMouseButton,IE_Released);
        Expect(Site->Work().Fraction>0 && Site->Work().Fraction<.65 && Bag.Cleaner==2,TEXT("Only contacted marks removed"));
        break;
    case 36: KeyEvent(EKeys::RightMouseButton,IE_Pressed);break;
    case 37:
        KeyEvent(EKeys::RightMouseButton,IE_Released);
        Expect(!Site->Working()&&R.Needs(Chore::Sink),TEXT("Right mouse puts tool away"));
        Try("Sink0");
        Expect(Site->Work().Fraction>0 && Bag.Cleaner==2,TEXT("Wipe progress survives leaving and returning"));
        break;
    case 38: Sweep();break;
    case 39:
        Use();
        Expect(!R.Needs(Chore::Sink)&&Bag.Cleaner==1,TEXT("Clean vanity once"));
        Expect(Notice.Contains(TEXT("mirror cleaned")),TEXT("Repeated use keeps completion feedback"));
        Photo("VanityClean");break;
    case 40: Move(312,178,{340,24,124});break;
    case 41: Try("Towels0");break;
    case 42: Photo("Tray");break;
    case 43:
        if(Site->Work().Guides.Num()==2)
        {
            Pointer(Site->Work().Guides[0].From); Grab(); Pointer(Site->Work().Guides[1].To); ReleaseTool();
        }
        Expect(Site->Work().Fraction==0 && Bag.Towels==2,TEXT("Wrong shelf position rejected"));
        Drag();break;
    case 44:
        Photo("Restocking");
        Expect(Site->Work().Fraction==.5f&&Bag.Towels==2,TEXT("Only towels placed so far"));
        break;
    case 45: Drag(); break;
    case 46:
        Use();
        Expect(R.CanInspect()&&!R.Available()&&Bag.Towels==1,TEXT("Supplies consumed once, inspection still needed"));
        Photo("Restocked");break;
    case 47: Move(275,145,{457,173,135});break;
    case 48: Try("Lamp0");Move(154,199,{348,304,62});break;
    case 49: Photo("After");break;
    case 50: Move(160,211,{20,215,144}); break;
    case 51:
    {
        Photo("Inspection");
        Try("Inspect0");Expect(R.Available()&&!Site->Done(),TEXT("First room ready"));break;
    }
    case 52:
    {
        Site->Use("Door0",FVector(0,100,94));
        Expect(Site->IsOpen(0),TEXT("Doorway safety"));
        Site->Use("Door0",FVector(-127,100,94));
        Expect(!Site->IsOpen(0),TEXT("Door closes when clear"));
        FinishRoom(1);
        Expect(Site->Done() && Bag.Sheets==0 && Bag.Cleaner==0 && Bag.Towels==0,TEXT("Two rooms use one bag"));
        // Serve the next guests from the staff side of the counter.
        Move(380,-320,{220,-320,100});
        break;
    }
    case 53:
        Expect(!Site->Walking()&&!Site->IsOpen(2),TEXT("Guest reached room and closed door"));
        Try("Desk");ClickDesk(5);ClickDesk(5);
        Expect(D.Day==1 && !D.ConfirmMorning,TEXT("Cancel morning without changing stays"));
        ClickDesk(5);
        Expect(D.ConfirmMorning && D.RunningCost()==FReception::NightlyBase+2*FReception::NightlyPerRoom,
            TEXT("Running costs for the night are shown before confirming"));
        ClickDesk(4);
        Expect(D.Day==2 && D.Due()==2 && D.Staying()==2,TEXT("Overnight brings two guests to checkout"));
        Expect(D.Report==1 && D.Books.DayTotal(1,ELedger::Running)==-D.RunningCost() && D.Books.DayNet(1)==-D.RunningCost() &&
            D.Books.OpeningCash(1)==FLedger::StartingCash && D.Books.OpeningCash(2)==D.Books.Cash,
            TEXT("Day 1 summary charges running costs once and reconciles with the cash"));
        Expect(D.Advice(1).Contains(TEXT("check out")),TEXT("A day without checkouts explains when money comes in"));
        break;
    case 54: Photo("DaySummary");break;
    case 55:
        ClickDesk(4);
        Expect(!D.Report && D.Due()==2 && !D.Revenue(),TEXT("Starting the day closes the summary without charging anyone"));
        ClickDesk(4);
        Expect(D.Revenue()==75 && D.Receipts.Num()==1 && Site->Status(2).Needs(Chore::Bed) &&
            !Site->Status(2).Needs(Chore::Trash) && !Site->Status(2).Expected(Chore::Trash),
            TEXT("First bill collected and a tidy guest's room needs a light turnover"));
        Expect(D.Receipts[0].Stars==5 && D.Tips()==FReception::TipAmount && D.Note.Contains(TEXT("tip")),
            TEXT("A quiet guest in a quiet room leaves 5 stars and a tip"));
        ClickDesk(4);
        Expect(Site->Working() && D.Revenue()==75 && D.Receipts.Num()==1,TEXT("Cannot charge a departing guest twice"));
        Photo("DeskWalk");
        WaitChecks=0;
        break;
    case 56:
        if(Site->Walking() && ++WaitChecks<20) { --CheckStep; break; }
        Expect(!Site->Walking(),TEXT("Exit route completes"));
        Expect(Site->Working() && D.Due()==3,TEXT("Next checkout steps up while the desk stays open"));
        Expect(Site->SignText().Contains(FString::Printf(TEXT("RATED %.1f"),D.Rating())) && !D.Receipts.IsEmpty(),
            TEXT("The roadside sign shows the average review after a checkout"));
        break;
    case 57:
        ClickDesk(4);
        Expect(D.Revenue()==155 && D.Receipts.Num()==2 && D.Due()==INDEX_NONE &&
            Site->Status(3).Needs(Chore::Bed) && !Site->Status(3).Needs(Chore::Trash) && Site->Status(3).Needs(Chore::Repair) &&
            !Site->Status(2).Expected(Chore::Repair),TEXT("Second checkout paid once: light turnover, and the late-night guest blew the lamp bulb"));
        ClickDesk(0);
        Expect(Site->Walking() && D.Selected==0 && D.Customer()==2 && D.Note.Contains(TEXT("5 stars")),
            TEXT("A room can be picked for the next walk-in while a guest walks out"));
        ClickDesk(4);
        Expect(D.Staying()==0,TEXT("Check-in waits until the walk-in is at the counter"));
        LeaveWork();
        Site->Use("Shelf",FVector(112,-269,94));
        Expect(Bag.Cleaner==0 && Site->Stock().Rack[1]==3,TEXT("Stock persists across shifts"));
        Pack();
        // Room 104's late-night guest blew the lamp bulb: start the repair close-up for a photo.
        Site->Use("Lamp3",FVector(145,1480,95));
        Expect(Site->Working() && Site->Work().Task==Chore::Repair && Site->Work().Guides.Num()==1,
            TEXT("A blown bulb opens the lamp repair"));
        if(Site->Work().Guides.Num())
        {
            const auto G=Site->Work().Guides[0];
            Pointer(G.From);
            Grab();
            Pointer(FMath::Lerp(G.From,G.To,.55f));
        }
        break;
    case 58: Photo("Repair"); break;
    case 59:
        ReleaseTool();
        Expect(Site->Status(3).Needs(Chore::Repair),TEXT("Letting go short of the socket fits nothing"));
        LeaveWork();
        FinishRoom(3);
        FinishRoom(2);
        Expect(Site->Done() && !Bag.Sheets && !Bag.Cleaner && !Bag.Towels,TEXT("All four rooms cleaned across two days"));
        WaitChecks=0;
        break;
    case 60:
        if(Site->Walking() && ++WaitChecks<20) { --CheckStep; break; }
        Try("Desk");ClickDesk(2);
        break;
    case 61: Photo("Rebook");break;
    case 62:
        Expect(D.Selected==2 && D.Note.Contains(TEXT("budget")),TEXT("Desk warns that 103 is over Maya's budget"));
        ClickDesk(4);
        Expect(D.Stays[2].Visitor==2 && D.Revenue()==155 && D.Staying()==1,TEXT("Second guest checks into the serviced room"));
        LeaveWork();
        Move(-1100,-200,{0,-200,163});
        break;
    case 63:
        Photo("Complete");
        { FHitResult Hit;
        GetWorld()->SweepSingleByChannel(Hit,FVector(-124,100,94),FVector(150,100,94),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(30,90));
        Expect(Hit.bBlockingHit,TEXT("Closed door blocks movement")); }
        KeyEvent(EKeys::W,IE_Pressed); break;
    case 64:
        KeyEvent(EKeys::W,IE_Released);
        Expect(GetActorLocation().X>-1000,TEXT("W walks forward"));
        MouseDelta(EKeys::MouseX,100.f);
        break;
    case 65:
        UE_LOG(LogTemp,Display,TEXT("MOTEL mouse yaw = %.3f"),PC->GetControlRotation().Yaw);
        Expect(PC->GetControlRotation().Yaw>8 && PC->GetControlRotation().Yaw<15,TEXT("Mouse input turns view"));
        MouseDelta(EKeys::MouseY,100.f);
        break;
    case 66:
        Expect(ViewPitch()>8 && ViewPitch()<15,TEXT("Mouse up raises the camera"));
        MouseDelta(EKeys::MouseY,-200.f);
        break;
    case 67:
        Expect(ViewPitch()<-8 && ViewPitch()>-15,TEXT("Mouse down lowers the camera"));
        KeyEvent(EKeys::Escape,IE_Pressed);
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this,KeyEvent](float)
        {
            UE_LOG(LogTemp,Display,TEXT("MOTEL %s  Escape pauses"),Paused?TEXT("PASS"):TEXT("FAIL"));
            CheckOK &= Paused;
            KeyEvent(EKeys::Escape,IE_Released);
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this,KeyEvent](float)
            {
                if(Paused) KeyEvent(EKeys::Escape,IE_Pressed);
                FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this,KeyEvent](float)
                {
                    KeyEvent(EKeys::Escape,IE_Released);
                    if(Paused) { CheckOK=false; PauseDemo(); }
                    return false;
                }),.25f);
                return false;
            }),.2f);
            return false;
        }),.25f);
        break;
    case 68:
        Expect(!Paused,TEXT("Resume after Escape"));
        Move(-60,-380,{420,-470,110}); break;
    case 69: Photo("Lobby"); break;
    case 70: Move(470,-60,{120,-560,120}); break;
    case 71: Photo("StaffSide"); break;
    // Order supplies online, wait for the delivery and restock from the boxes.
    case 72: Move(380,-237,{236,-237,140}); break;
    case 73:
        Try("Computer");
        Expect(Site->Work().Task==Chore::Computer,TEXT("Computer opens from behind the desk"));
        ClickShop(4); ClickShop(4); ClickShop(5); ClickShop(3); ClickShop(0);
        Expect(Site->Shop().Total()==40 && Site->Shop().Boxes()==3 && D.Books.Cash==FLedger::StartingCash+D.Revenue()+D.Tips()+D.Books.Total(ELedger::Running)+D.Books.Total(ELedger::Repairs),
            TEXT("Cart shows the total before paying"));
        break;
    case 74: Photo("Computer"); break;
    case 75:
        ClickShop(6);
        Expect(D.Books.Cash==FLedger::StartingCash+155+D.Tips()+D.Books.Total(ELedger::Running)-FSupplyBag::BulbCost-40 && D.Books.Entries.Num()==7 &&
            D.Books.Total(ELedger::Supplies)==-40 && Site->PendingBoxes()==3 && !Site->Shop().Boxes(),
            TEXT("Order is paid once and shipped"));
        ClickShop(3); ClickShop(4); ClickShop(4); ClickShop(4);
        Expect(Site->Shop().Cart[1]==2 && Site->Shop().Cart[0]==1 && Site->Shop().Note.Contains(TEXT("already waiting")),
            TEXT("Each product has its own box limit"));
        ClickShop(1); ClickShop(1); ClickShop(0);
        ClickShop(6);
        Expect(D.Books.Entries.Num()==7,TEXT("An empty cart cannot be charged"));
        Photo("Ordered"); break;
    case 76:
        LeaveWork();
        Expect(!Site->Working(),TEXT("Right mouse leaves the computer"));
        Move(-230,-610,{-70,-575,20});
        WaitChecks=0; break;
    case 77:
        if(Site->PendingBoxes() && ++WaitChecks<20) { --CheckStep; break; }
        Expect(Site->WaitingBoxes()==3 && Site->Parcel(0).Item==1 && Site->Parcel(1).Item==1 && Site->Parcel(2).Item==2,
            TEXT("Three boxes arrive at the lobby entrance"));
        break;
    case 78:
        Photo("Delivery");
        Expect(SeenDeliveries==Site->Deliveries() && Notice.Contains(TEXT("Delivery arrived")),TEXT("Delivery is announced"));
        break;
    case 79:
        Try("Parcel0");
        Expect(Site->Carrying()==1 && Site->WaitingBoxes()==2 && CarryRig->IsVisible(),TEXT("Pick up a delivery box"));
        Feedback(Site->Use("Desk",FVector(64,-233,94)));
        Expect(!Site->Working() && Notice.Contains(TEXT("Hands full")),TEXT("Hands are full while carrying"));
        Move(112,-269+FSupplyStock::ShelfShift,{120,-462+FSupplyStock::ShelfShift,130});
        break;
    case 80: Photo("Carrying"); break;
    case 81:
        Try("Shelf");
        Expect(Site->Carrying()==INDEX_NONE && Site->Stock().Cases[1]==FSupplyStock::Limit && !CarryRig->IsVisible(),
            TEXT("Delivered box restocks its carton"));
        Move(-230,-640,{-135,-575,20});
        break;
    case 82:
        Try("Parcel1");
        Feedback(Site->Use("Shelf",GetActorLocation()));
        Expect(Site->Carrying()==1 && Notice.Contains(TEXT("still has")),TEXT("A full carton refuses a second box"));
        LeaveWork();
        Expect(Site->Carrying()==INDEX_NONE && Site->WaitingBoxes()==2 && Site->Parcel(1).Spot.X<-150,
            TEXT("A box can be put down anywhere"));
        break;
    case 83: Photo("Dropped"); break;
    case 84: Move(-230,-640,Site->Parcel(1).Spot+FVector(0,0,20)); break;
    case 85:
        Try("Parcel1");
        Expect(Site->Carrying()==1,TEXT("Pick the dropped box up again"));
        // Facing the towels box from the side, close enough that the two would overlap.
        Move(-70,-751,{-70,-560,40});
        LeaveWork();
        Expect(Site->Carrying()==1 && Notice.Contains(TEXT("No room")),TEXT("Boxes cannot be dropped into each other"));
        Move(-70,-751,{-300,-751,40});
        LeaveWork();
        Expect(Site->Carrying()==INDEX_NONE && Site->WaitingBoxes()==2,TEXT("Box put down in a clear spot"));
        Move(380,-237,{236,-237,140});
        break;
    // Earnings pay for the first upgrade, which shows up in the room and changes guest reviews.
    case 86:
    {
        Try("Computer");
        const int32 Cash=D.Books.Cash, Entries=D.Books.Entries.Num();
        Expect(Cash>=FReception::SoundproofCost && D.UpgradeTarget()==0 && !Site->ShowsSoundproofing(0),
            TEXT("Two days of earnings cover the first upgrade"));
        ClickShop(7);
        Expect(D.Books.Cash==Cash-FReception::SoundproofCost && D.Books.Entries.Num()==Entries+1 &&
            D.Quiet(0) && D.Rate(0)==FReception::BaseRate(0)+FReception::SoundproofPremium &&
            Site->ShowsSoundproofing(0) && !Site->ShowsSoundproofing(1),
            TEXT("Soundproofing Room 101 is paid once and appears in the room"));
        ClickShop(7);
        Expect(D.Books.Entries.Num()==Entries+1 && !D.Quiet(1) && Site->Shop().Note.Contains(TEXT("Not enough cash")),
            TEXT("The second room has to be earned"));
        ClickShop(8);
        Expect(!Bag.HasCart() && !Site->ShowsCart() && D.Books.Entries.Num()==Entries+1 &&
            Site->Shop().Note.Contains(TEXT("cart costs")),TEXT("The cart is refused when cash is short"));
        FString Detail;
        float Fraction=0;
        Expect(Site->Goal(Detail,Fraction).Contains(TEXT("102")) && Fraction<1 && Detail.Contains(TEXT("to go")),
            TEXT("The next goal moves on to Room 102"));
        // The day summary lists one row per kind of money; those rows must make up the day's net,
        // and the days together must make up the cash on hand.
        int32 AllDays=0;
        bool RowsAddUp=true;
        for(int32 Day=1;Day<=D.Day;++Day)
        {
            int32 Rows=0;
            for(int32 Kind=0;Kind<FLedger::Kinds;++Kind) Rows+=D.Books.DayTotal(Day,ELedger(Kind));
            RowsAddUp&=Rows==D.Books.DayNet(Day);
            AllDays+=D.Books.DayNet(Day);
        }
        Expect(RowsAddUp && D.Books.DayTotal(D.Day,ELedger::Upgrade)==-FReception::SoundproofCost,
            TEXT("Every day summary's rows add up to its net"));
        Expect(D.Books.Cash==FLedger::StartingCash+AllDays && D.Books.OpeningCash(D.Day+1)==D.Books.Cash,
            TEXT("Daily totals add up to the cash on hand"));
        break;
    }
    case 87: Photo("Upgrade"); break;
    case 88: LeaveWork(); Move(330,330,{0,330,140}); break;
    case 89: Photo("Soundproofed"); break;
    case 90: Move(-230,250,{-30,310,200}); break;
    case 91: Photo("QuietPlate"); break;
    // A later day's takings buy the housekeeping cart, which appears by the shelf and doubles a trip.
    case 92: Move(380,-237,{236,-237,140}); break;
    case 93:
    {
        Site->GrantTestCash(FSupplyBag::CartCost);
        Try("Computer");
        const int32 Cash=D.Books.Cash;
        ClickShop(8);
        Expect(Bag.HasCart() && Site->ShowsCart() && D.Books.Cash==Cash-FSupplyBag::CartCost &&
            Site->Shop().Note.Contains(TEXT("carry 4")),TEXT("Buying the cart parks it by the shelf"));
        ClickShop(8);
        Expect(D.Books.Cash==Cash-FSupplyBag::CartCost && Site->Shop().Note.Contains(TEXT("already")),
            TEXT("The cart is only bought once"));
        LeaveWork();
        Move(300,-520,{285,-782,50});
        break;
    }
    case 94: break;
    case 95: Move(112,-269+FSupplyStock::ShelfShift,{120,-462+FSupplyStock::ShelfShift,130}); break;
    case 96:
    {
        int32 Before[3];
        for(int32 I=0;I<3;++I) Before[I]=Bag.Item(I)+Site->Stock().Rack[I]+Site->Stock().Cases[I];
        Try("Shelf");
        const FVector2D Fill(448,200);
        Transfer(Fill,Fill);
        bool Packed=true, Extra=false;
        for(int32 I=0;I<3;++I)
        {
            Packed&=Bag.Item(I)==FMath::Min(FSupplyBag::CartCapacity,Before[I]);
            Extra|=Bag.Item(I)>FSupplyBag::BaseCapacity;
        }
        Expect(Packed && Extra,TEXT("Fill packs up to four of each into the cart"));
        break;
    }
    case 97: Photo("CartPacking"); break;
    // The packed cart, then the roadside sign with its first rating.
    case 98: LeaveWork(); Move(300,-520,{285,-782,50}); break;
    case 99: Photo("Cart"); break;
    case 100: Move(-760,-330,{-264,-493,230}); break;
    case 101: Photo("Sign"); break;
    // Milestone 6: hire the housekeeper, see her stop for a missing product, then clean a room unaided.
    case 102: Move(400,-560,{486,-660,158}); break;
    case 103:
    {
        Expect(Site->Prompt(Focus()).Contains(FString::Printf(TEXT("$%d a night"),FHousekeeper::Wage)),
            TEXT("The wage is shown before hiring"));
        CheckCash=D.Books.Cash;
        Try("Hire");
        const FHousekeeper& Dot=Site->Housekeeper();
        Expect(Dot.Hired && D.Payroll==FHousekeeper::Wage && D.Books.Cash==CheckCash,
            TEXT("Hiring commits a nightly wage without charging up front"));
        break;
    }
    case 104: Photo("HireBoard"); break;
    case 105:
    {
        CheckRoom=INDEX_NONE;
        for(int32 I=0;I<4 && CheckRoom==INDEX_NONE;++I) if(Site->Status(I).Available()) CheckRoom=I;
        Expect(CheckRoom!=INDEX_NONE,TEXT("A ready room is free for the housekeeper test"));
        bool Tidy=true;
        for(int32 I=0;I<4;++I) Tidy&=Site->Status(I).State()!=ERoomState::Dirty;
        Expect(Tidy && Site->Housekeeper().State==EStaffState::Idle && Site->StaffStatus().Contains(TEXT("no rooms")),
            TEXT("With every room clean she waits in the lobby"));
        if(CheckRoom==INDEX_NONE) CheckRoom=3;
        Site->SetTestStock(0,2,2);
        Site->SetTestStock(1,2,2);
        Site->SetTestStock(2,0,0);
        Expect(Site->MessTestRoom(CheckRoom,Chore::Full),TEXT("Test room turned over"));
        break;
    }
    case 106:
        Expect(Site->Housekeeper().State==EStaffState::Blocked && Site->StaffStatus().Contains(TEXT("towels")) &&
            Site->Status(CheckRoom).Needs(Chore::Full),TEXT("With no towels she waits and says why, leaving the room as it was"));
        Move(100,-660,{420,-500,130});
        break;
    case 107: Photo("StaffBlocked"); break;
    case 108:
        Site->SetTestStock(2,2,2);
        CheckStock=0;
        for(int32 I=0;I<3;++I) CheckStock+=Site->Stock().Rack[I]+Site->Stock().Cases[I];
        break;
    case 109:
        Expect(Site->Housekeeper().State==EStaffState::ToRoom && Site->StaffStatus().Contains(FString::FromInt(101+CheckRoom)),
            TEXT("Restocked, she sets off for the room"));
        break;
    case 110:
        if(Site->Housekeeper().State!=EStaffState::Cleaning && ++WaitChecks<40) { --CheckStep; break; }
        WaitChecks=0;
        Expect(Site->Housekeeper().State==EStaffState::Cleaning && Site->IsOpen(CheckRoom),
            TEXT("She reaches the room and props the door open while cleaning"));
        Move(-170,460.*CheckRoom+30,{230,460.*CheckRoom+190,110});
        break;
    case 111: Photo("StaffCleaning"); break;
    case 112:
    {
        if(!Site->Status(CheckRoom).Available() && ++WaitChecks<60) { --CheckStep; break; }
        WaitChecks=0;
        int32 Left=0;
        for(int32 I=0;I<3;++I) Left+=Site->Stock().Rack[I]+Site->Stock().Cases[I];
        Expect(Site->Status(CheckRoom).Available() && Site->Housekeeper().RoomsDone==1,
            TEXT("The housekeeper finishes a full turnover and marks the room ready"));
        Expect(Left==CheckStock-3 && D.Books.Cash==CheckCash,TEXT("She uses one of each product from the shelf and costs nothing extra"));
        break;
    }
    case 113:
        if(Site->Housekeeper().State!=EStaffState::Idle && ++WaitChecks<30) { --CheckStep; break; }
        WaitChecks=0;
        Expect(!Site->IsOpen(CheckRoom) && Site->Housekeeper().State==EStaffState::Idle,TEXT("She shuts the door and heads back to the lobby"));
        Move(400,-560,{486,-660,158});
        break;
    case 114:
        Try("Hire");
        Expect(Site->Housekeeper().Hired && Notice.Contains(TEXT("again")),TEXT("Letting her go asks for a second press"));
        Try("Hire");
        Expect(!Site->Housekeeper().Hired && D.Payroll==0 && D.WagesTonight()==FHousekeeper::Wage,
            TEXT("Letting her go stops future wages but today's is still owed"));
        break;
    default:
        UE_LOG(LogTemp,Display,TEXT("MOTEL CHECK %s"),CheckOK?TEXT("PASSED"):TEXT("FAILED"));
        FPlatformMisc::RequestExit(false);
    }
}







