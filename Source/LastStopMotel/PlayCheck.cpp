#include "MotelPlayer.h"
#include "MotelSite.h"
#include "LobbyWay.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "MotelSound.h"
#include "VoiceBook.h"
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
    // The - or + beside a room's nightly rate at the desk.
    auto ClickRate=[&](int32 Room,bool Up)
    {
        const FVector2D At(Up?FReception::PlusX:FReception::MinusX,FReception::RowTop+Room*FReception::RowStep);
        Transfer(At,At);
    };
    auto ClickShop=[&](int32 Id)
    {
        const double Row=FSupplier::RowTop+(Id%3)*FSupplier::RowStep;
        const FVector2D At=Id==6?FVector2D(FSupplier::OrderX,FSupplier::OrderY):
            FVector2D(Id<3?FSupplier::MinusX:FSupplier::PlusX,Row);
        Transfer(At,At);
    };
    auto Pack=[&]()
    {
        for(int I=0;I<3;++I)
        {
            const auto Shelf=FSupplyStock::ShelfPoint(I);
            if(Site->Stock().Rack[I]<2 && Bag.Item(I)<2)
                Transfer(FSupplyStock::CasePoint(I),Shelf);
            for(int J=0;J<2;++J) Transfer(Shelf,FSupplyStock::BagPoint(I));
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
        Expect(Site->Status(Index).CanInspect()&&!Site->Status(Index).Available(),TEXT("Clean room awaits inspection"));
        UseHere(TEXT("Inspect"));
        Expect(Site->Status(Index).Available(),TEXT("Room ready after inspection"));
    };
    switch(CheckStep++)
    {
    case 0:
    {
        // Start the check's own save slot empty, so the save steps can't pass on an old run.
        Site->DeleteSave();
        Expect(Focus().IsNone() && GetActorLocation().Z>80,TEXT("Start on pavement, beyond reach"));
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
        Expect(Book.EndDay() && Book.Day==2 && Book.Report==1 && Book.Sold(1)==4 && Book.Owed()==290 &&
            Book.Books.Cash==FLedger::StartingCash-FReception::NightlyCost && !Book.EndDay(),
            TEXT("Ending a day charges running costs once and waits for checkouts"));
        for(int32 I=0;I<4;++I) Book.Collect(I,TestRooms[I]);
        Expect(Book.Staying()==0 && Book.Customer()>=0 && Book.Revenue()==290 &&
            Book.Receipts.Num()==4 && !Book.Collect(0,TestRooms[0]),TEXT("Full house checks out exactly once"));
        Expect(Book.Receipts.Num()==4 && Book.Receipts[0].Stars==4 && Book.Receipts[1].Stars==5 &&
            Book.Receipts[3].Stars==4,TEXT("Guest reviews reflect quiet and budget preferences"));
        auto Clear=[&](FVector From,FVector To)
        {
            FHitResult Hit;
            return !GetWorld()->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(30,90),FCollisionQueryParams(SCENE_QUERY_STAT(MotelWalk),false,this));
        };
        Expect(Clear({-150,-380,94},{100,-380,94}),TEXT("Lobby entrance is open"));
        Expect(Clear({100,-93,94},{360,-93,94}) && Clear({360,-93,94},{360,-420,94}),
            TEXT("Walkway behind the counter by Room 101"));
        Expect(Clear({100,-560,94},{360,-560,94}) && Clear({360,-560,94},{360,-420,94}),
            TEXT("Walkway behind the counter from the lobby"));
        Expect(!Clear({100,-300,94},{360,-300,94}),TEXT("Counter itself is solid"));
        Expect(Book.Books.Cash==FLedger::StartingCash+290-FReception::NightlyCost && Book.Books.Entries.Num()==5,
            TEXT("Every room payment is one ledger entry"));
        Expect(Book.Books.Opening(1)==FLedger::StartingCash && Book.Books.Closing(1)==Book.Books.Opening(2) &&
            Book.Books.Closing(1)==FLedger::StartingCash-FReception::NightlyCost &&
            Book.Books.DayTotal(1,ELedger::RoomPayment)==0 && Book.Books.DayTotal(2,ELedger::RoomPayment)==290 &&
            Book.Books.Closing(2)==Book.Books.Cash,TEXT("Day summary reconciles with the ledger"));
        FLedger Till;
        Expect(!Till.Spend(1,ELedger::Supplies,Till.Cash+1) && Till.Entries.IsEmpty() &&
            Till.Spend(1,ELedger::Supplies,40) && Till.Cash==FLedger::StartingCash-40 && Till.Entries.Num()==1,
            TEXT("Purchases need enough cash and are recorded once"));
        {
            // Spend down as far as the store allows, then end a night with one guest.
            FReception Low;
            FRoomTurnover LowRooms[4];
            Low.CheckIn(0,LowRooms[0]);
            const int32 Most=Low.Books.Cash-FReception::NightlyCost;
            Expect(Low.Spendable()==Most && !Low.Buy(ELedger::Supplies,Most+1) && Low.Books.Entries.IsEmpty() &&
                Low.Buy(ELedger::Supplies,Most) && Low.Spendable()==0 && !Low.Buy(ELedger::Supplies,1),
                TEXT("Purchases leave tonight's power and water in the till"));
            Expect(Low.EndDay() && Low.Books.Cash==0 && Low.Books.Closing(1)==0,
                TEXT("Ending a night never takes cash below zero"));
            Expect(Low.Collect(0,LowRooms[0]) && Low.Books.Cash==FReception::Rate(0) && Low.Spendable()>0,
                TEXT("The morning bill brings back money to spend"));
        }
        {
            // An empty motel with every room dirty, no supplies and $65: one case of each costs $48.
            FReception Empty;
            FRoomTurnover EmptyRooms[4];
            Empty.Books.Cash=65;
            const int32 Kit=FSupplier::Price(0)+FSupplier::Price(1)+FSupplier::Price(2);
            Expect(Empty.Spendable()<Kit && Empty.Budget(ELedger::Supplies)>=Kit && Empty.Budget(ELedger::Upgrades)<Kit &&
                Empty.Buy(ELedger::Supplies,Kit) && Empty.Books.Cash==65-Kit,
                TEXT("An empty motel can always buy one case of each product"));
            Expect(Empty.CheckIn(0,EmptyRooms[0]) && Empty.Spendable()==0 && !Empty.Buy(ELedger::Supplies,1) &&
                Empty.EndDay() && Empty.Books.Cash==0 && Empty.OwedPower==FReception::NightlyCost-(65-Kit),
                TEXT("A short till pays what it can at night and never goes below zero"));
            Expect(Empty.Collect(0,EmptyRooms[0]) && !Empty.OwedPower && Empty.Books.Cash==FReception::Rate(0)-(Kit+FReception::NightlyCost-65) &&
                Empty.Books.Total(ELedger::Operating)==-FReception::NightlyCost,
                TEXT("The rest of the night's cost comes out of the morning bill"));
        }
        // Keep the unattended check short; players wait about a minute.
        Site->DeliverySeconds=2.f;
        Site->StaffChoreSeconds=.5f;
        Site->AskSeconds=.5f;
        Expect(!CarryRig->IsVisible() && !CarryLabel->IsVisible() && !CarryStripe->IsVisible(),TEXT("Hands start empty"));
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
        ClickDesk(2);
        Expect(D.Selected==2 && Site->Status(2).Available(),TEXT("Rate preview does not occupy a room"));
        break;
    case 5:
        Photo("CheckIn"); break;
    case 6:
        ClickDesk(4);
        Expect(D.Stays[2].Visitor==0 && D.Stays[2].Rate==75 && Site->Walking() && !D.Revenue(),TEXT("Confirm guest in 103 without taking early payment"));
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
        Expect(Site->LostFound().Revealed==1 && Site->LostFound().Finds[0].State==EFindState::Waiting,
            TEXT("Changing Room 101's bed turns up what the last guest left under the pillow"));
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
        ClickDesk(5);ClickDesk(4);
        Expect(D.Day==2 && D.Due()==2 && D.Staying()==2,TEXT("Overnight brings two guests to checkout"));
        Expect(D.Report==1 && D.Sold(1)==2 && D.Owed()==155 && D.Books.DayTotal(1,ELedger::Operating)==-FReception::NightlyCost &&
            D.Books.Closing(1)==FLedger::StartingCash-FReception::NightlyCost,TEXT("Day summary shows the night's cost and bills due"));
        ClickDesk(2);ClickDesk(5);
        Expect(D.Report==1 && !D.Revenue() && !D.ConfirmMorning,TEXT("Summary stays until the new day is started"));
        WaitChecks=0;
        break;
    case 54:
        // Photograph the summary, dismiss it on the next pass, then photograph the checkout page.
        // Each pass runs once, so a summary that will not close fails the check instead of looping.
        if(WaitChecks==0) { Photo("DaySummary"); ++WaitChecks; --CheckStep; break; }
        if(WaitChecks==1)
        {
            ClickDesk(4);
            Expect(!D.Report && !D.Revenue(),TEXT("Starting the day does not collect a bill"));
            ++WaitChecks; --CheckStep; break;
        }
        // Later waits count from zero again.
        WaitChecks=0;
        Photo("CheckOut");break;
    case 55:
        ClickDesk(4);
        Expect(D.Revenue()==75 && D.Receipts.Num()==1 && Site->Status(2).Needs(Chore::Trash),TEXT("First bill collected and full cleaning required"));
        Site->Use("Desk",GetActorLocation());
        Expect(!Site->Working() && D.Revenue()==75,TEXT("Cannot charge a departing guest twice"));
        break;
    case 56:
        if(Site->Walking() && ++WaitChecks<20) { --CheckStep; break; }
        Expect(!Site->Walking(),TEXT("Exit route completes"));
        Try("Desk");
        Expect(D.Due()==3,TEXT("Next guest in line is the existing occupant of 104"));
        break;
    case 57:
        ClickDesk(4);
        Expect(D.Revenue()==155 && D.Receipts.Num()==2 && D.Due()==INDEX_NONE &&
            Site->Status(3).Needs(Chore::Bed) && !Site->Status(3).Needs(Chore::Trash),TEXT("Second checkout paid once and assigned light turnover"));
        Site->Use("Shelf",FVector(112,-269,94));
        Expect(Bag.Cleaner==0 && Site->Stock().Rack[1]==3,TEXT("Stock persists across shifts"));
        Pack();
        FinishRoom(3);
        FinishRoom(2);
        Expect(Site->Done() && !Bag.Sheets && !Bag.Cleaner && !Bag.Towels,TEXT("All four rooms cleaned across two days"));
        WaitChecks=0;
        break;
    case 58:
        if(Site->Walking() && ++WaitChecks<20) { --CheckStep; break; }
        Try("Desk");ClickDesk(2);
        break;
    case 59: Photo("Rebook");break;
    case 60:
        ClickDesk(4);
        Expect(D.Stays[2].Visitor==1 && D.Revenue()==155 && D.Staying()==1,TEXT("Second guest checks into the serviced room"));
        Move(-1100,-200,{0,-200,163});
        break;
    case 61:
        Photo("Complete");
        { FHitResult Hit;
        GetWorld()->SweepSingleByChannel(Hit,FVector(-124,100,94),FVector(150,100,94),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(30,90));
        Expect(Hit.bBlockingHit,TEXT("Closed door blocks movement")); }
        KeyEvent(EKeys::W,IE_Pressed); break;
    case 62:
        KeyEvent(EKeys::W,IE_Released);
        Expect(GetActorLocation().X>-1000,TEXT("W walks forward"));
        MouseDelta(EKeys::MouseX,100.f);
        break;
    case 63:
        UE_LOG(LogTemp,Display,TEXT("MOTEL mouse yaw = %.3f"),PC->GetControlRotation().Yaw);
        Expect(PC->GetControlRotation().Yaw>8 && PC->GetControlRotation().Yaw<15,TEXT("Mouse input turns view"));
        MouseDelta(EKeys::MouseY,100.f);
        break;
    case 64:
        Expect(ViewPitch()>8 && ViewPitch()<15,TEXT("Mouse up raises the camera"));
        MouseDelta(EKeys::MouseY,-200.f);
        break;
    case 65:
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
    case 66:
        Expect(!Paused,TEXT("Resume after Escape"));
        Move(-60,-380,{420,-470,110}); break;
    case 67: Photo("Lobby"); break;
    case 68: Move(470,-60,{120,-560,120}); break;
    case 69: Photo("StaffSide"); break;
    // Order supplies online, wait for the delivery and restock from the boxes.
    case 70: Move(380,-237,{236,-237,140}); break;
    case 71:
        Try("Computer");
        Expect(Site->Work().Task==Chore::Computer,TEXT("Computer opens from behind the desk"));
        ClickShop(4); ClickShop(4); ClickShop(5); ClickShop(3); ClickShop(0);
        Expect(Site->Shop().Total()==40 && Site->Shop().Boxes()==3 && D.Books.Cash==FLedger::StartingCash+D.Revenue()-FReception::NightlyCost,
            TEXT("Cart shows the total before paying"));
        break;
    case 72: Photo("Computer"); break;
    case 73:
        ClickShop(6);
        Expect(D.Books.Cash==FLedger::StartingCash+155-40-FReception::NightlyCost && D.Books.Entries.Num()==4 &&
            D.Books.Total(ELedger::Supplies)==-40 && Site->PendingBoxes()==3 && !Site->Shop().Boxes(),
            TEXT("Order is paid once and shipped"));
        ClickShop(3); ClickShop(4); ClickShop(4); ClickShop(4);
        Expect(Site->Shop().Cart[1]==2 && Site->Shop().Cart[0]==1 && Site->Shop().Note.Contains(TEXT("already waiting")),
            TEXT("Each product has its own box limit"));
        ClickShop(1); ClickShop(1); ClickShop(0);
        ClickShop(6);
        Expect(D.Books.Entries.Num()==4,TEXT("An empty cart cannot be charged"));
        Photo("Ordered"); break;
    case 74:
        LeaveWork();
        Expect(!Site->Working(),TEXT("Right mouse leaves the computer"));
        Move(-230,-610,{-70,-575,20});
        WaitChecks=0; break;
    case 75:
        if(Site->PendingBoxes() && ++WaitChecks<20) { --CheckStep; break; }
        Expect(Site->WaitingBoxes()==3 && Site->Parcel(0).Item==1 && Site->Parcel(1).Item==1 && Site->Parcel(2).Item==2,
            TEXT("Three boxes arrive at the lobby entrance"));
        break;
    case 76:
        Photo("Delivery");
        Expect(SeenDeliveries==Site->Deliveries() && Notice.Contains(TEXT("Delivery arrived")),TEXT("Delivery is announced"));
        break;
    case 77:
        Try("Parcel0");
        Expect(Site->Carrying()==1 && Site->WaitingBoxes()==2 && CarryRig->IsVisible(),TEXT("Pick up a delivery box"));
        Feedback(Site->Use("Desk",FVector(64,-233,94)));
        Expect(!Site->Working() && Notice.Contains(TEXT("Hands full")),TEXT("Hands are full while carrying"));
        Move(112,-269+FSupplyStock::ShelfShift,{120,-462+FSupplyStock::ShelfShift,130});
        break;
    case 78: Photo("Carrying"); break;
    case 79:
        Try("Shelf");
        Expect(Site->Carrying()==INDEX_NONE && Site->Stock().Cases[1]==FSupplyStock::Limit && !CarryRig->IsVisible(),
            TEXT("Delivered box restocks its carton"));
        Move(-230,-640,{-135,-575,20});
        break;
    case 80:
        Try("Parcel1");
        Feedback(Site->Use("Shelf",GetActorLocation()));
        Expect(Site->Carrying()==1 && Notice.Contains(TEXT("still has")),TEXT("A full carton refuses a second box"));
        LeaveWork();
        Expect(Site->Carrying()==INDEX_NONE && Site->WaitingBoxes()==2 && Site->Parcel(1).Spot.X<-150,
            TEXT("A box can be put down anywhere"));
        break;
    case 81: Photo("Dropped"); break;
    case 82: Move(-230,-640,Site->Parcel(1).Spot+FVector(0,0,20)); break;
    case 83:
        Try("Parcel1");
        Expect(Site->Carrying()==1,TEXT("Pick the dropped box up again"));
        // Facing the towels box from the side, close enough that the two would overlap.
        Move(-70,-751,{-70,-560,40});
        LeaveWork();
        Expect(Site->Carrying()==1 && Notice.Contains(TEXT("No room")),TEXT("Boxes cannot be dropped into each other"));
        Move(-70,-751,{-300,-751,40});
        LeaveWork();
        Expect(Site->Carrying()==INDEX_NONE && Site->WaitingBoxes()==2,TEXT("Box put down in a clear spot"));
        break;
    // Buy the three upgrades on the computer's second page and use each one.
    case 84:
    {
        // With nobody staying, the money for a case of each supply is kept back too; a guest frees it.
        FToolkit Kit;
        FReception Desk;
        FRoomTurnover KitRooms[2];
        Expect(!Kit.Buy(Upgrade::Cart,Desk) && Desk.Books.Entries.IsEmpty() && Desk.CheckIn(0,KitRooms[0]),
            TEXT("Tools never take an empty motel's supply money"));
        Expect(Kit.Buy(Upgrade::Cart,Desk) && Desk.Books.Cash==FLedger::StartingCash-FToolkit::Price(Upgrade::Cart) &&
            !Kit.Buy(Upgrade::Cart,Desk) && !Kit.Buy(Upgrade::Express,Desk) && !Kit.Buy(FToolkit::Count,Desk) &&
            Desk.Books.Entries.Num()==1 && Desk.Books.Total(ELedger::Upgrades)==-FToolkit::Price(Upgrade::Cart) &&
            Kit.Has(Upgrade::Cart) && !Kit.Has(Upgrade::Express),
            TEXT("Upgrades are paid once and need enough cash"));
        FToolkit Spare;
        FReception Tight;
        Tight.CheckIn(0,KitRooms[1]);
        Tight.Books.Cash=FToolkit::Price(Upgrade::Cloth)+FReception::NightlyCost-1;
        const bool Refused=!Spare.Buy(Upgrade::Cloth,Tight) && Tight.Books.Entries.IsEmpty();
        ++Tight.Books.Cash;
        Expect(Refused && Spare.Buy(Upgrade::Cloth,Tight) && Tight.Books.Cash==FReception::NightlyCost,
            TEXT("Upgrades leave tonight's power and water in the till"));
        Expect(Kit.BagCapacity()==FToolkit::CartCapacity && FToolkit().BagCapacity()==FSupplyBag::BaseCapacity &&
            Kit.WipeRadius(50.)==50. && FMath::IsNearlyEqual(Kit.DeliveryWait(60.f),60.f),
            TEXT("Only owned upgrades change the work"));
        Move(380,-237,{236,-237,140});
        break;
    }
    case 85:
    {
        auto Press=[&](double X,double Y) { Transfer(FVector2D(X,Y),FVector2D(X,Y)); };
        auto Buy=[&](int32 I) { Press(FSupplier::BuyX,FSupplier::UpgradeTop+I*FSupplier::UpgradeStep); };
        Try("Computer");
        Press(FSupplier::UpgradesTabX,FSupplier::TabY);
        Expect(Site->Work().Task==Chore::Computer && Site->Shop().UpgradesPage,TEXT("Upgrades tab opens its page"));
        ClickShop(4);
        Expect(!Site->Shop().Boxes(),TEXT("Supply buttons are inactive on the upgrades page"));
        const int32 Cash=D.Books.Cash, Entries=D.Books.Entries.Num();
        const int32 All=FToolkit::Price(Upgrade::Cloth)+FToolkit::Price(Upgrade::Cart)+FToolkit::Price(Upgrade::Express);
        Expect(D.ProjectBudget()>=All,TEXT("The shift earns enough to buy every upgrade"));
        Buy(Upgrade::Cloth);
        Expect(Site->Toolkit().Has(Upgrade::Cloth) && D.Books.Cash==Cash-FToolkit::Price(Upgrade::Cloth) &&
            D.Books.Entries.Num()==Entries+1 && Site->Shop().Note.StartsWith(TEXT("Paid")),TEXT("Microfiber cloth is paid for"));
        Buy(Upgrade::Cloth);
        Expect(D.Books.Cash==Cash-FToolkit::Price(Upgrade::Cloth) && D.Books.Entries.Num()==Entries+1 &&
            Site->Shop().Note.Contains(TEXT("already own")),TEXT("An owned upgrade is never charged twice"));
        Buy(Upgrade::Cart);
        Buy(Upgrade::Express);
        Expect(Site->Toolkit().Has(Upgrade::Cart) && Site->Toolkit().Has(Upgrade::Express) && D.Books.Cash==Cash-All &&
            D.Books.Entries.Num()==Entries+3 && D.Books.DayTotal(D.Day,ELedger::Upgrades)==-All,
            TEXT("Each upgrade is one ledger entry"));
        Expect(Bag.Capacity==FToolkit::CartCapacity,TEXT("The cart lets the bag hold four of each"));
        break;
    }
    case 86: Photo("Upgrades"); break;
    case 87:
    {
        Transfer(FVector2D(FSupplier::SuppliesTabX,FSupplier::TabY),FVector2D(FSupplier::SuppliesTabX,FSupplier::TabY));
        Expect(!Site->Shop().UpgradesPage,TEXT("Supplies tab returns to the order page"));
        LeaveWork();
        // Book the wake-up call Ben asked for, then end the day so the summary shows the purchases.
        Site->Use("Desk",GetActorLocation());
        Expect(D.Asking(2,GuestAsk::WakeUp),TEXT("The guest in 103 calls for a wake-up call"));
        ClickDesk(2);
        Expect(D.Stays[2].AskState==EAskState::Answered && D.Selected==INDEX_NONE,TEXT("Clicking the room's row books its wake-up call"));
        ClickDesk(5);ClickDesk(4);
        const int32 Day=D.Report;
        const FLedger& B=D.Books;
        Expect(Day>0 && B.DayTotal(Day,ELedger::Upgrades)==-(FToolkit::Price(Upgrade::Cloth)+FToolkit::Price(Upgrade::Cart)+FToolkit::Price(Upgrade::Express)) &&
            B.Closing(Day)-B.Opening(Day)==B.DayTotal(Day,ELedger::RoomPayment)+B.DayTotal(Day,ELedger::Supplies)+
            B.DayTotal(Day,ELedger::Upgrades)+B.DayTotal(Day,ELedger::Operating)+B.DayTotal(Day,ELedger::Wages),
            TEXT("Day summary counts upgrade purchases and still adds up"));
        break;
    }
    case 88: Photo("UpgradeSummary"); break;
    case 89:
        ClickDesk(4);
        Expect(!D.Report && D.Due()==2,TEXT("Next day starts with the guest in 103 due"));
        ClickDesk(4);
        Expect(Site->Status(2).Needs(Chore::Sink),TEXT("Checkout leaves a vanity to clean"));
        Expect(D.Receipts.Last().Tip==FReception::ThankYouTip,TEXT("The booked wake-up call earns a tip"));
        WaitChecks=0;
        break;
    case 90:
    {
        if(Site->Walking() && ++WaitChecks<20) { --CheckStep; break; }
        LeaveWork();
        Site->Use("Computer",GetActorLocation());
        ClickShop(3); ClickShop(6);
        Expect(Site->PendingBoxes()==1 && Site->NextDelivery()<=Site->DeliverySeconds*FToolkit::ExpressShare+.05f,
            TEXT("Express shipping cuts the delivery wait"));
        LeaveWork();
        Site->Use("Shelf",FVector(112,-269+FSupplyStock::ShelfShift,94));
        int32 Avail[3];
        for(int32 I=0;I<3;++I) Avail[I]=Bag.Item(I)+Site->Stock().Rack[I]+Site->Stock().Cases[I];
        const FVector2D Fill(448,200);
        Transfer(Fill,Fill);
        bool Packed=Bag.Cleaner==FToolkit::CartCapacity;
        for(int32 I=0;I<3;++I) Packed&=Bag.Item(I)==FMath::Min(FToolkit::CartCapacity,Avail[I]);
        Expect(Packed,TEXT("Fill bag packs four of each with the cart"));
        LeaveWork();
        Move(140,-560,{240,-790,70});
        break;
    }
    case 91: Photo("Cart"); break;
    case 92:
        Site->Use("Sink2",FVector(145,1020,95));
        Expect(Site->Work().Task==Chore::Sink,TEXT("Vanity opens with the new cloth"));
        Pointer({0,0}); Grab(); Pointer({60,20});
        break;
    case 93: Photo("Microfiber"); break;
    case 94:
        // The old rag needs eleven passes over the vanity; the microfiber cloth needs five.
        for(int j=0;j<5 && Site->Working();++j)
        {
            Pointer({j%2?230.:-230.,-205.+j*120});
            Pointer({j%2?-230.:230.,-205.+j*120});
        }
        ReleaseTool();
        if(Site->Working()) LeaveWork();
        Expect(!Site->Status(2).Needs(Chore::Sink) && Bag.Cleaner==FToolkit::CartCapacity-1,
            TEXT("Microfiber cloth cleans a vanity in five passes"));
        break;
    // Hire the housekeeper on the computer's Staff page and let them turn over the dirty rooms.
    case 95:
    {
        FReception Book;
        FRoomTurnover Test[4];
        Book.Books.Cash=FReception::NightlyCost+FHousekeeper::Wage-1;
        Expect(!Book.Employ(Crew::Housekeeper) && !Book.Payroll,TEXT("Hiring needs today's wage in spendable cash"));
        Book.Books.Cash=150;
        Expect(Book.Employ(Crew::Housekeeper) && Book.Spendable()==150-FReception::NightlyCost-FHousekeeper::Wage,
            TEXT("Today's wage is held back from spending"));
        Book.CheckIn(0,Test[0]);
        Expect(Book.EndDay() && Book.Books.DayTotal(1,ELedger::Wages)==-FHousekeeper::Wage &&
            Book.Books.Cash==150-FReception::NightlyCost-FHousekeeper::Wage,TEXT("Wages are paid once when the night ends"));
        Book.Dismiss(Crew::Housekeeper);
        Expect(!Book.Payroll && Book.WagesDue==FHousekeeper::Wage && Book.Employ(Crew::Housekeeper) &&
            Book.Spendable()==Book.Books.Cash-FReception::NightlyCost-FHousekeeper::Wage,TEXT("A day already started is paid only once"));
        FHousekeeper Keeper;
        FSupplyStock Stock;
        Stock.Rack[1]=0; Stock.Cases[1]=0;
        Test[1].Occupy(); Test[1].Checkout(Chore::Sink);
        Keeper.Hire();
        for(int32 J=0;J<40;++J) Keeper.Work(1.f,Test,4,Stock,INDEX_NONE,0,J>0);
        Expect(Keeper.State==EStaffState::Blocked && Keeper.Missing==1 && Test[1].Needs(Chore::Sink) && !Test[1].Available(),
            TEXT("Housekeeper never finishes a chore without its supply"));
        Stock.Cases[1]=1;
        for(int32 J=0;J<20;++J) Keeper.Work(1.f,Test,4,Stock,INDEX_NONE,0,true);
        Expect(Test[1].Available() && Keeper.Turned==1 && !Stock.Cases[1],TEXT("Housekeeper cleans, uses one unit and marks the room ready"));
        Test[2].Occupy(); Test[2].Checkout(Chore::Trash);
        for(int32 J=0;J<20;++J) Keeper.Work(1.f,Test,4,Stock,2,Chore::Trash,true);
        Expect(Test[2].Needs(Chore::Trash),TEXT("Housekeeper leaves the owner's room alone"));
        {
            // The front desk clerk's rules: left alone with four ready rooms, they fill the motel.
            FReception Front;
            FRoomTurnover FrontRooms[4];
            FDeskClerk Helper;
            Expect(Front.Employ(Crew::Clerk) && Front.WagesDue==FDeskClerk::Wage,TEXT("Hiring a clerk holds their wage back for tonight"));
            Helper.Hire();
            int32 Jobs=0;
            for(int32 J=0;J<40;++J)
            {
                const FClerkTask Job=Helper.Work(1.f,Front,FrontRooms,INDEX_NONE,true);
                if(Job.Job!=EClerkJob::None) Jobs+=FDeskClerk::Do(Job,Front,FrontRooms);
            }
            Expect(Jobs==4 && Front.Staying()==4 && Front.DeskServed==4,TEXT("A clerk left alone checks in every guest"));
        }
        {
            // The stock runner's rules: one case of towels ordered at the store's price, then the box shelved.
            FReception Till;
            FSupplyStock Shelf;
            FVending NoMachines;
            FParcel Boxes[1];
            TArray<FShipment> OnTheWay;
            const int32 Cart[FSupplier::Products]={0,0,0};
            FStockRunner Helper;
            Shelf.Rack[2]=1; Shelf.Cases[2]=0;
            Expect(Till.Employ(Crew::Runner) && Till.WagesDue==FStockRunner::Wage,TEXT("Hiring a runner holds their wage back for tonight"));
            Helper.Hire();
            int32 Ordered=0;
            for(int32 J=0;J<40;++J)
            {
                const FRunnerView View{Till,Shelf,NoMachines,Boxes,1,INDEX_NONE,OnTheWay,Cart,false,false};
                const FRunnerTask Job=Helper.Work(1.f,View,true);
                if(Job.Job!=ERunnerJob::None && Helper.Do(Job,Till,Shelf,NoMachines,Boxes,FVector::ZeroVector) && Job.Job==ERunnerJob::Order)
                {
                    ++Ordered;
                    Boxes[0].Item=Job.Item;
                }
            }
            Expect(Ordered==1 && Shelf.Rack[2]==4 && Helper.Bringing(Boxes)==INDEX_NONE && Till.BoxesRun==1 && Till.Books.Cash==FLedger::StartingCash-FSupplier::Price(2),
                TEXT("A runner orders what is low and shelves the box"));
            Expect(!Site->StockRunner().Hired(),TEXT("No runner is on staff during the scripted playtest"));
        }
        {
            // Breakdowns and repairs, by the rules: a dripping tap costs water until three goes with the toolbox mend it.
            FReception Till;
            FVending NoMachines;
            FRepairs Toolbox;
            Expect(Toolbox.Break(Fault::Tap+1,Till,NoMachines) && Toolbox.PayDrips(Till)==FRepairs::DripCost,TEXT("A dripping tap wastes water each night"));
            Expect(Toolbox.Fix(Fault::Tap+1,Till,NoMachines)==FRepairs::EFix::Working && Toolbox.Fix(Fault::Tap+1,Till,NoMachines)==FRepairs::EFix::Working &&
                Toolbox.Fix(Fault::Tap+1,Till,NoMachines)==FRepairs::EFix::Mended && !Toolbox.Count() &&
                Till.Books.Cash==FLedger::StartingCash-FRepairs::DripCost-FRepairs::Parts(Fault::Tap+1),TEXT("Three goes with the toolbox mend it for the price of the parts"));
            Expect(!Site->Faults().Count(),TEXT("Nothing breaks during the scripted playtest"));
            // The handyman's rules: hired after the clerk, they mend a dripping tap alone and buy the parts once.
            FHandyman Fixer;
            FRoomTurnover TapRooms[MotelPlan::MaxRooms];
            const int32 Cash=Till.Books.Cash;
            Toolbox.Break(Fault::Tap+1,Till,NoMachines);
            Expect(Till.Employ(Crew::Handyman) && Till.WagesDue==FHandyman::Wage,TEXT("Hiring a handyman holds their wage back for tonight"));
            Fixer.Hire();
            int32 Fixed=0;
            for(int32 J=0;J<60;++J)
                Fixed+=Fixer.Work(1.f,Till,NoMachines,Toolbox,TapRooms,INDEX_NONE,Fixer.Thing!=INDEX_NONE).Mended==Fault::Tap+1;
            Expect(Fixed==1 && !Toolbox.Count() && Till.Books.Cash==Cash-FRepairs::Parts(Fault::Tap+1),TEXT("A handyman left alone mends a tap for the price of the parts"));
            Expect(!Site->Fixer().Hired() && !Site->CanHireHandyman(),TEXT("The handyman's job stays closed until a clerk is on staff"));
        }
        LeaveWork();
        // Step 90 counted this up while a guest walked out; the hiring below starts from zero.
        WaitChecks=0;
        Move(380,-237,{236,-237,140});
        break;
    }
    case 96:
    {
        static int32 DirtyAtHire=0;
        if(WaitChecks==0)
        {
            Try("Computer");
            Transfer(FVector2D(FSupplier::StaffTabX,FSupplier::TabY),FVector2D(FSupplier::StaffTabX,FSupplier::TabY));
            Expect(Site->Shop().StaffPage && !Site->Shop().UpgradesPage,TEXT("Staff tab opens its page"));
            const int32 Cash=D.Books.Cash, Entries=D.Books.Entries.Num();
            Expect(D.Spendable()>=FHousekeeper::Wage,TEXT("The shift earns enough to hire help"));
            DirtyAtHire=0;
            for(int32 I=0;I<4;++I) DirtyAtHire+=Site->Status(I).State()==ERoomState::Dirty;
            const FVector2D Hire(FSupplier::BuyX,FSupplier::UpgradeTop);
            Transfer(Hire,Hire);
            Expect(Site->Keeper().Hired() && D.Payroll==FHousekeeper::Wage && D.Books.Cash==Cash && D.Books.Entries.Num()==Entries &&
                Site->Shop().Note.StartsWith(TEXT("Hired")),TEXT("Hiring puts the wage on the books without paying yet"));
            ++WaitChecks; --CheckStep;
            break;
        }
        // A photo is taken on the next frame, so the page stays up until the pass after.
        if(WaitChecks==1) { Photo("StaffPage"); ++WaitChecks; --CheckStep; break; }
        if(WaitChecks==2) { LeaveWork(); Move(140,-560,{300,-680,90}); ++WaitChecks; --CheckStep; break; }
        if(WaitChecks==3) { Photo("Housekeeper"); ++WaitChecks; --CheckStep; break; }
        const auto& K=Site->Keeper();
        if(!Site->Done() && K.State!=EStaffState::Blocked && ++WaitChecks<90) { --CheckStep; break; }
        Expect(!DirtyAtHire || K.Turned>0 || K.State==EStaffState::Blocked,TEXT("Housekeeper turns over a dirty room or says what is missing"));
        Expect(Site->Supplies().Cleaner==FToolkit::CartCapacity-1,TEXT("Housekeeper never takes from the owner's bag"));
        UE_LOG(LogTemp,Display,TEXT("MOTEL housekeeper: %s, %d rooms ready"),*Site->StaffStatus(),K.Turned);
        WaitChecks=0;
        Move(380,-237,{236,-237,140});
        break;
    }
    case 97:
    {
        Try("Computer");
        Transfer(FVector2D(FSupplier::StaffTabX,FSupplier::TabY),FVector2D(FSupplier::StaffTabX,FSupplier::TabY));
        const FVector2D Button(FSupplier::BuyX,FSupplier::UpgradeTop);
        Transfer(Button,Button);
        Expect(!Site->Keeper().Hired() && !D.Payroll && D.WagesDue==FHousekeeper::Wage,TEXT("Letting go still pays for today"));
        Transfer(Button,Button);
        Expect(Site->Keeper().Hired() && D.WagesDue==FHousekeeper::Wage,TEXT("Hiring again the same day costs nothing more"));
        LeaveWork();
        break;
    }
    // Save, change nothing, load, and expect the same motel back; then load over a changed motel.
    case 98:
    {
        Expect(Site->SaveDay()>0,TEXT("Closing a night saved the game"));
        const int32 Cash=D.Books.Cash, Day=D.Day, Entries=D.Books.Entries.Num();
        const uint8 Owned=Site->Toolkit().Owned;
        const bool Hired=Site->Keeper().Hired();
        ERoomState States[4];
        for(int32 I=0;I<4;++I) States[I]=Site->Status(I).State();
        int32 Shelf[3], Carton[3];
        for(int32 I=0;I<3;++I) { Shelf[I]=Site->Stock().Rack[I]; Carton[I]=Site->Stock().Cases[I]; }
        Expect(Site->SaveMotel().StartsWith(TEXT("Saved")) && Site->SaveDay()==Day,TEXT("Saving now writes today"));
        Expect(Site->LoadMotel().StartsWith(TEXT("Loaded")),TEXT("The save loads"));
        bool Same=D.Books.Cash==Cash && D.Day==Day && D.Books.Entries.Num()==Entries && Site->Toolkit().Owned==Owned &&
            Site->Keeper().Hired()==Hired && !Site->Working();
        for(int32 I=0;I<4;++I) Same&=Site->Status(I).State()==States[I];
        for(int32 I=0;I<3;++I) Same&=Site->Stock().Rack[I]==Shelf[I] && Site->Stock().Cases[I]==Carton[I];
        Expect(Same,TEXT("Loading brings back the same motel"));
        Expect(D.Books.Closing(D.Day)==D.Books.Cash,TEXT("Loaded books still reconcile"));
        // Change the motel, then load: the change is undone.
        Move(380,-237,{236,-237,140});
        break;
    }
    case 99:
    {
        Try("Computer");
        Transfer(FVector2D(FSupplier::StaffTabX,FSupplier::TabY),FVector2D(FSupplier::StaffTabX,FSupplier::TabY));
        const FVector2D Button(FSupplier::BuyX,FSupplier::UpgradeTop);
        const bool Before=Site->Keeper().Hired();
        Transfer(Button,Button);
        Expect(Site->Keeper().Hired()!=Before,TEXT("Staff button changes the housekeeper"));
        Expect(Site->LoadMotel().StartsWith(TEXT("Loaded")) && Site->Keeper().Hired()==Before && !Site->Working(),
            TEXT("Loading undoes changes made after the save"));
        Photo("Loaded");
        break;
    }
    // Guest calls: a tip for an answered request, a lost star for an ignored one.
    case 100:
    {
        FReception Book;
        FRoomTurnover Test[4];
        // June Ellis (towels) then Ben Ortiz (wake-up call).
        Expect(Book.CheckIn(2,Test[2]) && Book.Stays[2].Ask==GuestAsk::Towels && Book.CheckIn(3,Test[3]) &&
            Book.Stays[3].Ask==GuestAsk::WakeUp,TEXT("Guests arrive with a request in mind"));
        Expect(!Book.Answer(2,GuestAsk::Towels) && Book.Raise(2) && !Book.Raise(2) && Book.Raise(3) &&
            !Book.Answer(2,GuestAsk::WakeUp) && Book.Answer(2,GuestAsk::Towels) && !Book.Answer(2,GuestAsk::Towels),
            TEXT("A request is answered once, only after the call and with the right thing"));
        Expect(Book.EndDay() && !Book.Answer(3,GuestAsk::WakeUp),TEXT("A request can't be answered after the night ends"));
        Expect(Book.Collect(2,Test[2]) && Book.Receipts.Last().Tip==FReception::ThankYouTip &&
            Book.Receipts.Last().Amount==FReception::Rate(2)+FReception::ThankYouTip,TEXT("An answered request earns a tip with the bill"));
        const int32 Before=Book.Receipts.Last().Stars;
        Expect(Book.Collect(3,Test[3]) && !Book.Receipts.Last().Tip && Book.Receipts.Last().Stars==Before-1,
            TEXT("An ignored request costs a star"));
        Expect(Book.Books.Closing(Book.Day)==Book.Books.Cash,TEXT("Tips keep the books reconciled"));
        // In the motel: answer any call that is waiting now.
        bool Answered=false;
        for(int32 I=0;I<4 && !Answered;++I)
        {
            if(D.Asking(I,GuestAsk::WakeUp))
            {
                Site->Use("Desk",GetActorLocation());
                ClickDesk(I);
                Answered=D.Stays[I].AskState==EAskState::Answered;
                LeaveWork();
                Expect(Answered,TEXT("Clicking a room's row books its wake-up call"));
            }
            else if(D.Asking(I,GuestAsk::Towels) && Bag.Towels)
            {
                Site->Use(FName(*FString::Printf(TEXT("Door%d"),I)),FVector(-145,100.+460*I,95));
                Answered=D.Stays[I].AskState==EAskState::Answered;
                Expect(Answered,TEXT("Towels are handed over at the guest's door"));
            }
        }
        if(!Answered) UE_LOG(LogTemp,Display,TEXT("MOTEL no guest call was waiting to answer in the motel"));
        break;
    }
    // Refurbish a room on the computer's Rooms page.
    case 101:
    {
        FReception Book;
        FRoomTurnover Test[4];
        Book.Books.Cash=FReception::RefurbPrice+FReception::NightlyCost+FReception::SupplyReserve-1;
        Expect(!Book.Refurbish(0) && Book.Books.Entries.IsEmpty(),TEXT("Refurbishing needs the cash and keeps the money for the night and for supplies"));
        Book.Books.Cash=300;
        Expect(Book.Refurbish(0) && !Book.Refurbish(0) && Book.Books.Total(ELedger::Upgrades)==-FReception::RefurbPrice &&
            Book.Price(0)==FReception::Rate(0)+FReception::RefurbBonus && Book.Price(1)==FReception::Rate(1),
            TEXT("A refurbished room is paid once and charges more"));
        // Ben Ortiz wants quiet: Room 101 no longer costs a star once refurbished.
        Book.Next=1;
        Expect(Book.CheckIn(0,Test[0]) && Book.Stays[0].Rate==FReception::Rate(0)+FReception::RefurbBonus && Book.EndDay() &&
            Book.Collect(0,Test[0]) && Book.Receipts.Last().Stars==5,TEXT("Quiet guests are happy in a refurbished Room 101"));
        Move(380,-237,{236,-237,140});
        break;
    }
    case 102:
    {
        // The page stays up for its photo; the second pass leaves it.
        if(WaitChecks==1)
        {
            WaitChecks=0;
            LeaveWork();
            Move(160,230,{485,317,130});
            break;
        }
        Try("Computer");
        Transfer(FVector2D(FSupplier::RoomsTabX,FSupplier::TabY),FVector2D(FSupplier::RoomsTabX,FSupplier::TabY));
        Expect(Site->Shop().RoomsPage && !Site->Shop().StaffPage,TEXT("Rooms tab opens its page"));
        const int32 Cash=D.Books.Cash, Budget=D.ProjectBudget();
        const FVector2D Button(FSupplier::BuyX,FSupplier::RoomTop);
        Transfer(Button,Button);
        if(Budget<FReception::RefurbPrice)
        {
            // The scripted shift may end short of $90 to spare; then the page must refuse and say why.
            Expect(!D.IsRefurbished(0) && D.Books.Cash==Cash && Site->Shop().Note.StartsWith(TEXT("Not enough")),
                TEXT("The Rooms page refuses a refurbishment the till can't spare"));
        }
        else
        {
            Expect(D.IsRefurbished(0) && D.Books.Cash==Cash-FReception::RefurbPrice && Site->Shop().Note.StartsWith(TEXT("Paid")),
                TEXT("Room 101 is refurbished from the Rooms page"));
            Transfer(Button,Button);
            Expect(D.Books.Cash==Cash-FReception::RefurbPrice,TEXT("A refurbished room is never charged twice"));
        }
        Photo("RoomsPage");
        WaitChecks=1;
        --CheckStep;
        break;
    }
    case 103: Photo("Refurbished"); break;
    // Room rates and the motel rating: change a rate with - and + at the desk, then check the rules with real guests.
    case 104: Move(380,-237,{236,-237,140}); break;
    case 105:
    {
        if(Site->Working()) LeaveWork();
        Site->Use("Desk",GetActorLocation());
        Expect(Site->Work().Task==Chore::Reception && !D.Report && !D.ConfirmMorning,TEXT("Desk opens for setting rates"));
        // Rates below today's lowest (higher while the housekeeper is on the books) count as the lowest.
        const int32 Was=FMath::Max(D.Prices[2],D.Floor()), StayRate=D.Stays[2].Rate;
        ClickRate(2,true);
        Expect(D.Price(2)-(D.IsRefurbished(2)?FReception::RefurbBonus:0)==FMath::Min(Was+FReception::RateStep,FReception::MaxRate),TEXT("+ raises Room 103's rate by $5"));
        ClickRate(2,false);
        ClickRate(2,false);
        Expect(D.Price(2)-(D.IsRefurbished(2)?FReception::RefurbBonus:0)==FMath::Max(Was-FReception::RateStep,D.Floor()),TEXT("- lowers Room 103's rate by $5"));
        ClickRate(2,true);
        Expect(FMath::Max(D.Prices[2],D.Floor())==Was && D.Stays[2].Rate==StayRate,TEXT("Rate buttons leave a staying guest's rate alone"));
        for(int32 J=0;J<20;++J) ClickRate(1,false);
        const int32 Floor=D.Prices[1];
        for(int32 J=0;J<20;++J) ClickRate(1,true);
        Expect(Floor==D.Floor() && D.Prices[1]==FReception::MaxRate,TEXT("Rates stop at the lowest rate and $120"));
        for(int32 J=0;J<20 && D.Prices[1]>FMath::Max(FReception::Rate(1),D.Floor());++J) ClickRate(1,false);
        Expect(D.Prices[1]==FMath::Max(FReception::Rate(1),D.Floor()),TEXT("Room 102 back at its usual rate"));
        // The same rules with the real guests: June hopes to pay $79.
        FReception Book;
        FRoomTurnover Test[4];
        Book.Prices[0]=FReception::MaxRate;
        Expect(Book.TooDear(0) && !Book.CheckIn(0,Test[0]) && Test[0].Available(),TEXT("A walk-in refuses a room far over budget"));
        Book.Prices[0]=95;
        Expect(Book.CheckIn(0,Test[0]) && Book.EndDay() && Book.Collect(0,Test[0]) && Book.Receipts[0].Stars==3 &&
            FReception::Reasons(Book.Receipts[0]).Contains(TEXT("$16 over budget")),TEXT("Overcharging costs stars and the review says why"));
        for(int32 J=0;J<FReception::ReviewWindow;++J) Book.Receipts.Add({0,0,65,1,2});
        Expect(Book.Rating()==20 && Book.Arrivals()==1,TEXT("A poor rating brings fewer guests"));
        break;
    }
    case 106: Photo("RoomRates"); break;
    case 107:
    {
        // The upgrades and the wage leave the till short of a drinks machine, so earn it at the desk: fill the
        // ready rooms, end the night and collect the bills, one step a pass.
        const bool Earned=!Site->Walking() && !D.Report && D.Due()==INDEX_NONE &&
            D.ProjectBudget()>=FVending::Price(Machine::Vending)+FVending::CasePrice;
        if(!Earned && ++WaitChecks<120)
        {
            --CheckStep;
            if(Site->Walking()) break;
            if(!Site->Working()) Site->Use("Desk",GetActorLocation());
            if(D.Report || D.Due()!=INDEX_NONE) { ClickDesk(4); break; }
            int32 Free=INDEX_NONE;
            for(int32 I=0;I<4 && Free==INDEX_NONE;++I)
                if(D.Customer()!=INDEX_NONE && Site->Status(I).Available() && !D.TooDear(I)) Free=I;
            ClickDesk(Free==INDEX_NONE?5:Free);
            ClickDesk(4);
            break;
        }
        WaitChecks=0;
        Expect(Earned && D.Books.Closing(D.Day)==D.Books.Cash,TEXT("Selling the ready rooms earns enough for a drinks machine"));
        LeaveWork();
        break;
    }
    // Buy the drinks machine on the Machines page, order a case, carry it past Room 104 and load it.
    case 108: Move(380,-237,{236,-237,140}); break;
    case 109:
    {
        auto Press=[&](double X,double Y) { Transfer(FVector2D(X,Y),FVector2D(X,Y)); };
        auto MachineButton=[&](int32 I) { Press(FSupplier::BuyX,FSupplier::UpgradeTop+I*FSupplier::UpgradeStep); };
        const FVending& V=Site->Machines();
        Try("Computer");
        Press(FSupplier::MachinesTabX,FSupplier::TabY);
        Expect(Site->Shop().MachinesPage && !Site->Shop().UpgradesPage && !Site->Shop().StaffPage,TEXT("Machines tab opens its page"));
        Press(FSupplier::BuyX+FSupplier::PriceStep,FSupplier::UpgradeTop+2*FSupplier::UpgradeStep);
        Expect(V.ItemPrice==FVending::StartPrice && Site->Shop().Note.StartsWith(TEXT("Buy")),TEXT("The price waits until the drinks machine is bought"));
        const int32 Cash=D.Books.Cash, Entries=D.Books.Entries.Num(), Boxes=Site->PendingBoxes();
        Expect(D.ProjectBudget()>=FVending::Price(Machine::Vending)+FVending::CasePrice,TEXT("The motel can afford the drinks machine and a case"));
        MachineButton(Machine::Vending);
        Expect(V.Has(Machine::Vending) && D.Books.Cash==Cash-FVending::Price(Machine::Vending) && D.Books.Entries.Num()==Entries+1 &&
            Site->Shop().Note.StartsWith(TEXT("Paid")),TEXT("The drinks machine is paid for once"));
        MachineButton(Machine::Vending);
        Expect(Site->PendingBoxes()==Boxes+1 && D.Books.Cash==Cash-FVending::Price(Machine::Vending)-FVending::CasePrice &&
            D.Books.DayTotal(D.Day,ELedger::Supplies)<=-FVending::CasePrice,TEXT("Its button then orders a case of cans and snacks"));
        Press(FSupplier::BuyX+FSupplier::PriceStep,FSupplier::UpgradeTop+2*FSupplier::UpgradeStep);
        Expect(V.ItemPrice==FVending::StartPrice+1,TEXT("The + button raises the price"));
        // The ice machine is bought when the till allows; otherwise the page says why.
        const int32 Spare=D.ProjectBudget();
        MachineButton(Machine::Ice);
        Expect(V.Has(Machine::Ice)==(Spare>=FVending::Price(Machine::Ice)) &&
            (V.Has(Machine::Ice) || Site->Shop().Note.StartsWith(TEXT("Not enough"))),TEXT("The ice machine is bought only with enough cash"));
        break;
    }
    case 110: Photo("MachinesPage"); break;
    case 111:
        LeaveWork();
        Move(-230,-610,{-70,-575,20});
        WaitChecks=0;
        break;
    case 112:
    {
        if(Site->PendingBoxes() && ++WaitChecks<40) { --CheckStep; break; }
        int32 Found=INDEX_NONE;
        for(int32 I=0;I<FSupplier::MaxBoxes+FVending::MaxBoxes && Found==INDEX_NONE;++I)
            if(Site->Parcel(I).Item==FVending::BoxItem) Found=I;
        Expect(Found!=INDEX_NONE,TEXT("The case of cans and snacks arrives at the lobby door"));
        if(Found==INDEX_NONE) break;
        const FVector Spot=Site->Parcel(Found).Spot;
        // Face the case on one pass and pick it up on the next: the aim follows the view, which moves a frame later.
        constexpr int32 Facing=100;
        if(WaitChecks<Facing)
        {
            Move(Spot.X-120,Spot.Y,Spot+FVector(0,0,20));
            WaitChecks=Facing;
            --CheckStep;
            break;
        }
        WaitChecks=0;
        Try(FName(*FString::Printf(TEXT("Parcel%d"),Found)));
        Expect(Site->Carrying()==FVending::BoxItem && CarryRig->IsVisible(),TEXT("Pick up the case of cans and snacks"));
        Feedback(Site->Use("Shelf",GetActorLocation()));
        Expect(Site->Carrying()==FVending::BoxItem && Notice.Contains(TEXT("drinks machine")),TEXT("The supply shelf sends the case on to the machine"));
        Move(95,2015,{95,1925,105});
        break;
    }
    case 113:
    {
        const int32 Before=Site->Machines().Stock;
        Try("Machine1");
        Expect(Site->Carrying()==INDEX_NONE && Site->Machines().Stock==Before+FVending::CaseUnits && !CarryRig->IsVisible(),
            TEXT("The case loads into the drinks machine"));
        break;
    }
    case 114: Photo("DrinksCorner"); break;
    case 115:
    {
        // End a night with a guest in: the machines sell, and the day summary still adds up.
        const FVending& V=Site->Machines();
        if(D.Due()==INDEX_NONE && D.Staying())
        {
            const int32 Stock=V.Stock;
            Site->Use("Desk",FVector(64,-233,94));
            ClickDesk(5);ClickDesk(4);
            const int32 Day=D.Report;
            const FLedger& B=D.Books;
            Expect(Day>0 && V.Last.Night==Day && B.DayTotal(Day,ELedger::Machines)==V.Last.Takings &&
                V.Stock==Stock-V.Last.Items,TEXT("Guests buy from the machines overnight"));
            Expect(B.Closing(Day)-B.Opening(Day)==B.DayTotal(Day,ELedger::RoomPayment)+B.DayTotal(Day,ELedger::Supplies)+
                B.DayTotal(Day,ELedger::Upgrades)+B.DayTotal(Day,ELedger::Operating)+B.DayTotal(Day,ELedger::Wages)+
                B.DayTotal(Day,ELedger::Machines),TEXT("Day summary counts machine takings and still adds up"));
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("MOTEL nobody is staying, so the overnight sale is checked on a test desk"));
            FReception Book;
            FRoomTurnover Test[4];
            FVending Corner=V;
            Corner.Stock=FVending::Capacity;
            Book.CheckIn(0,Test[0]);
            Expect(Corner.CloseNight(Book) && Book.Books.DayTotal(1,ELedger::Machines)==Corner.Last.Takings && Corner.Last.Night==1,
                TEXT("Guests buy from the machines overnight"));
        }
        break;
    }
    case 116: Photo("MachineSummary"); break;
    case 117:
    {
        LeaveWork();
        const int32 Stock=Site->Machines().Stock, Price=Site->Machines().ItemPrice;
        const uint8 Owned=Site->Machines().Owned;
        Expect(Site->SaveMotel().StartsWith(TEXT("Saved")) && Site->LoadMotel().StartsWith(TEXT("Loaded")) &&
            Site->Machines().Stock==Stock && Site->Machines().ItemPrice==Price && Site->Machines().Owned==Owned &&
            D.Books.Closing(D.Day)==D.Books.Cash,TEXT("The machines, their stock and price come back from the save"));
        Expect(Site->CriticBook().Pick==INDEX_NONE && FCritics::LastVisit(D)==INDEX_NONE && !D.Buzz(),TEXT("No undercover critic comes during the playtest"));
        break;
    }
    // The lost and found case in the lobby: open it, press a box button, and leave.
    case 118:
        LeaveWork();
        Move(120,-190,{120,-35,72});
        break;
    case 119:
    {
        Try("Finds");
        Expect(Site->Work().Task==Chore::Finds,TEXT("Lost and found opens from the lobby case"));
        const FLostAndFound& Lost=Site->LostFound();
        Expect(Lost.Finds.Num()>=1 && Lost.Finds[0].State!=EFindState::Hidden,TEXT("The pillow find from Room 101 is out of the room"));
        const int32 Cash=D.Books.Cash;
        const FVector2D DisplayAt=FLostAndFound::RowButton(0,false);
        Transfer(DisplayAt,DisplayAt);
        Expect(Lost.Box().IsEmpty() || !Site->FindsPanelNote().IsEmpty(),TEXT("A lost and found button answers"));
        Expect(D.Books.Cash==Cash && D.Books.Closing(D.Day)==D.Books.Cash,TEXT("Displaying a find costs nothing and the books still reconcile"));
        break;
    }
    case 120: Photo("LostAndFound"); break;
    case 121:
        LeaveWork();
        Expect(!Site->Working(),TEXT("Right mouse leaves the lost and found"));
        // VIPs wait for a motel with a name (Vip.h), so none can turn up during this playtest.
        Expect(D.Vip==INDEX_NONE && Site->VipBook().Next==FVips::FirstDay,TEXT("No VIP finds a brand new motel"));
        break;
    // The hall of fame beside the case: seven empty frames in a new motel.
    case 122: Move(276,-85,{276,-10,150}); break;
    case 123:
        Try("Fame");
        Expect(Site->Working() && Site->Work().Fame && Site->FameWall().Photos()==0 && D.Photos==0,TEXT("The hall of fame opens from the lobby wall, still empty"));
        break;
    case 124: Photo("HallOfFame"); break;
    case 125:
        LeaveWork();
        Expect(!Site->Working(),TEXT("Right mouse leaves the hall of fame"));
        break;
    // The five-star ending, staged: a short playtest can't earn it.
    case 126:
        Expect(!Site->Famed().Famous() && !(FFame::Rated(D) && D.Level()>=FRoadToFive::GateLevel) && !Site->FameCardUp(),TEXT("The playtest's own shift doesn't make the motel famous"));
        Expect(Site->StageFame() && Site->Famed().Day==D.Day,TEXT("The five-star ending starts"));
        WaitChecks=0;
        break;
    case 127:
        if(!Site->FameCardUp() && ++WaitChecks<12) { --CheckStep; break; }
        Expect(Site->FameCardUp() && Site->FameTale().Guests==D.Receipts.Num() && Site->FameTale().Cash==D.Books.Cash,
            TEXT("The five-star card comes up with the desk's own numbers"));
        break;
    case 128: Photo("FiveStarCard"); break;
    case 129:
        Use();
        Expect(!Site->FameCardUp() && Site->Famed().Famous() && !Site->StageFame(),TEXT("E closes the card and it doesn't come back"));
        Move(-1000,-250,{-300,-300,420});
        break;
    case 130: Photo("FiveStarLot"); break;
    // The Suites sheet on the Themes page, then a staged suite: a short playtest can't earn one.
    case 134: Move(380,-237,{236,-237,140}); break;
    case 135:
    {
        auto Click=[&](double X,double Y) { Transfer(FVector2D(X,Y),FVector2D(X,Y)); };
        Try("Computer");
        Click(FSupplier::ThemesTabX,FSupplier::TabY);
        Expect(Site->Shop().ThemesPage && !Site->Shop().SuitesPage,TEXT("Themes tab opens on the decor kits"));
        Click(FSupplier::RunnerTabX,FSupplier::RunnerTabY);
        Expect(Site->Shop().SuitesPage,TEXT("The button beside the tabs opens the Suites sheet"));
        const int32 Cash=D.Books.Cash;
        for(int32 Go=0;Go<2;++Go) Click(FSupplier::BuyX,FSupplier::SuiteTop+Suite::Haunted*FSupplier::SuiteStep);
        Expect(!Site->RoomThemes().Built(Suite::Haunted) && D.Books.Cash==Cash && Site->Shop().Note.Contains(TEXT("needs motel level")),
            TEXT("A new motel is told which level a suite needs and pays nothing"));
        Photo("SuitesPage");
        break;
    }
    case 136:
    {
        LeaveWork();
        const int32 Cash=D.Books.Cash;
        const int32 Room=Site->StageSuite(Suite::Haunted);
        Expect(D.Books.Cash==Cash && Site->RoomThemes().RoomOf(Suite::Haunted)==Room,TEXT("A staged suite costs nothing"));
        if(Room==INDEX_NONE) UE_LOG(LogTemp,Display,TEXT("MOTEL every room has a guest, so no suite could be staged"));
        const double Side=MotelPlan::RoomY(FMath::Max(Room,0));
        Move(-1000,Side+60,{-150,Side+230,300});
        break;
    }
    case 137: Photo("SuiteLot"); break;
    case 138:
    {
        const double Side=MotelPlan::RoomY(FMath::Max(Site->RoomThemes().RoomOf(Suite::Haunted),0));
        Move(190,Side+250,{215,Side+430,95});
        break;
    }
    case 139:
        if(Site->RoomThemes().Built(Suite::Haunted))
        {
            Try("Suite1");
            Expect(!Site->RoomThemes().PlayingUp(Suite::Haunted) && Site->Prompt("Suite1").IsEmpty(),TEXT("One press puts the ghost right, and there is nothing left to press"));
        }
        Photo("HauntedSuite");
        break;
    // Weekend events, staged: no organiser calls during the playtest.
    case 140:
        Expect(!Site->EventBook().Offered() && !Site->EventBook().Booked() && Site->EventBook().Last.Day==0,TEXT("The playtest's own shift has no weekend event"));
        Expect(Site->StageEvent(MotelEvent::Wedding) && Site->EventBook().Today(D),TEXT("A wedding takes over the lot"));
        Move(-850,250,{-1000,250,40});
        break;
    case 141:
        Try("Event0");
        Expect(Site->EventBook().SpotsDone()==1 && Site->EventBook().SetUpDone(0),TEXT("One press sets up the flower arch"));
        Move(-440,-258,{-292,-258,90});
        break;
    case 142:
    {
        const int32 Cash=D.Books.Cash;
        Try("EventBoard");
        Expect(D.Books.Cash==Cash && Site->EventBook().Booked(),TEXT("The events board says what is on and charges nothing"));
        Move(-700,700,{-1400,700,120});
        break;
    }
    case 143: Photo("EventWedding"); break;
    case 144:
        Expect(Site->StageEvent(MotelEvent::CarShow),TEXT("The car show takes its place"));
        break;
    case 145: Photo("EventCarShow"); break;
    // A grown motel, staged (Staging.cpp): the runner brings a box in past a guest at the desk.
    case 146:
        Expect(Site->StageRunner(),TEXT("A guest waits at the desk and a box of towels waits at the door"));
        Move(80,-120,{120,-470,90});
        WaitChecks=0;
        break;
    case 147:
    {
        const double Gap=FVector::Dist2D(Site->RunnerSpot(),FLobbyWay::Guest());
        if(Gap<FLobbyWay::Clear-2) Expect(false,TEXT("The runner keeps clear of the guest at the desk"));
        if(WaitChecks<12) Photo(FString::Printf(TEXT("RunnerPass%02d"),WaitChecks));
        if(!Site->Stock().Rack[2] && ++WaitChecks<30) { --CheckStep; break; }
        Expect(Site->Stock().Rack[2]>0,TEXT("The runner gets the towels to the shelf without walking through the guest"));
        break;
    }
    // Everyone on staff: the status lines at the bottom left and the to-do line at the top right.
    case 148:
        Expect(Site->StageCrew(),TEXT("A full staff turns up"));
        Move(-440,-300,{0,-380,150});
        break;
    case 149:
        Expect(!Site->Objective(INDEX_NONE).IsEmpty(),TEXT("The to-do line has something to say with a full staff"));
        Photo("FullStaff");
        break;
    case 150: Expect(Site->StageSummary() && Site->Working(),TEXT("The fullest day summary opens")); break;
    case 151: Photo("FullSummary"); break;
    // From the far side of the lot: FIVE STARS over the roadside sign, the donut's billing beside it.
    case 152:
        LeaveWork();
        Expect(Site->StageDonut(),TEXT("The giant donut goes up for the picture"));
        Move(-1650,900,{0,-300,420});
        break;
    case 153: Photo("SignsFarSide"); break;
    case 154: Move(-700,-260,{-38,-300,190}); break;
    case 155: Photo("DoorStars"); break;
    // A blown lamp bulb, staged: no guest blows one during the playtest.
    case 156:
        Expect(!Site->LampBulbs().Count() && !Site->LampBulbs().Fitted,TEXT("No bulb blows during the playtest's own shift"));
        Expect(Site->StageBulb() && Site->LampBulbs().Dark(0) && !Site->LampLit(0),TEXT("A blown bulb leaves the lamp dark"));
        Expect(R.Available() && Site->Objective(0).Contains(TEXT("bulb")),TEXT("The room can still be sold, and the to-do line points at the lamp"));
        Move(275,145,{457,173,135});
        WaitChecks=0;
        break;
    case 157:
        if(WaitChecks++) { Photo("BulbFitting"); break; }
        Try("Lamp0");
        Expect(Site->Working() && Site->Work().Task==Chore::Bulb && Site->Work().Guides.Num()==1 && !Site->LampLit(0),
            TEXT("Using a dark lamp opens the bulb close-up"));
        // Held halfway up, for the picture.
        if(Site->Work().Guides.Num())
        {
            const auto G=Site->Work().Guides[0];
            Pointer(G.From);
            Grab();
            Pointer(FMath::Lerp(G.From,G.To,.55f));
        }
        --CheckStep;
        break;
    case 158:
    {
        const int32 Cash=D.Books.Cash, Bill=FLampBulbs::Charge(D);
        if(Site->Work().Guides.Num()) Pointer(Site->Work().Guides[0].To);
        ReleaseTool();
        Expect(!Site->Working() && Site->LampLit(0) && !Site->LampBulbs().Count() && Site->LampBulbs().Fitted==1 && D.Books.Cash==Cash-Bill,
            TEXT("Dragging the new bulb into the lamp lights it, for the price on the prompt"));
        Photo("BulbFitted");
        break;
    }
    // The Match button at the desk, with whoever is waiting. If nobody is, or no room is ready, the step says so.
    case 159:
        Move(380,-320,{220,-320,100});
        WaitChecks=0;
        break;
    case 160:
    {
        if(Site->Walking() && ++WaitChecks<60) { --CheckStep; break; }
        if(!Site->Working()) Site->Use("Desk",GetActorLocation());
        // The staged summary and any bills come first.
        if((D.Report || D.Due()!=INDEX_NONE) && ++WaitChecks<60) { ClickDesk(4); --CheckStep; break; }
        int32 Free=INDEX_NONE;
        for(int32 I=0;I<D.Rooms() && Free==INDEX_NONE;++I) if(Site->Status(I).Available()) Free=I;
        if(Free==INDEX_NONE || D.Customer()==INDEX_NONE)
        {
            UE_LOG(LogTemp,Display,TEXT("MOTEL no guest or no ready room, so the Match button was not tried"));
            break;
        }
        ClickDesk(Free);
        // A room already at the guest's own budget shows no button until its rate is moved.
        if(!FDeskOffer::Shown(D,&Site->Guestbook())) ClickRate(Free,D.Price(Free)==D.Lowest(Free));
        Expect(D.Selected==Free && FDeskOffer::Shown(D,&Site->Guestbook())>0,TEXT("The desk offers to match the guest's budget"));
        Photo("DeskMatch");
        break;
    }
    case 161:
    {
        const int32 Room=D.Selected, Ask=FDeskOffer::Shown(D,&Site->Guestbook()), Board=D.Price(Room);
        if(!Ask) break;
        const FVector2D At(FReception::MatchLeft+FReception::MatchWide/2,FReception::AcceptY);
        Transfer(At,At);
        Expect(D.Stays[Room].Visitor!=INDEX_NONE && D.Stays[Room].Rate==Ask && D.Price(Room)==Board,
            TEXT("One press checks the guest in at their own budget, and the room keeps its rate"));
        Expect(Site->SendRescue().IsEmpty(),TEXT("The store sends nothing free while a guest is staying"));
        break;
    }
    // The road to five stars: the Gold stars sheet, which a new motel can't buy from, then a staged star by a door and
    // the whole list on the Tab panel.
    case 165: LeaveWork(); Move(380,-237,{236,-237,140}); break;
    case 166:
    {
        auto Click=[&](double X,double Y) { Transfer(FVector2D(X,Y),FVector2D(X,Y)); };
        Try("Computer");
        Click(FSupplier::RoomsTabX,FSupplier::TabY);
        Expect(Site->Shop().RoomsPage && !Site->Shop().StarsPage,TEXT("Rooms tab still opens on refurbishing"));
        Click(FSupplier::RunnerTabX,FSupplier::RunnerTabY);
        Expect(Site->Shop().StarsPage,TEXT("The button beside the tabs opens the Gold stars sheet"));
        const int32 Cash=D.Books.Cash;
        for(int32 Go=0;Go<2;++Go) Click(FSupplier::BuyX,FSupplier::StarTop);
        Expect(!Site->GoldBook().Count() && D.Books.Cash==Cash && Site->Shop().Note.Contains(TEXT("need motel level")),
            TEXT("A new motel is told which level a gold star needs and pays nothing"));
        Photo("GoldStarsPage");
        break;
    }
    case 167:
        LeaveWork();
        Expect(Site->StageRoad() && Site->GoldBook().In(0) && !Site->Famed().Famous() && !Site->RoadAhead().All(),TEXT("A staged star goes up by Room 101's door"));
        Move(-230,60,{-12,60,170});
        InventoryOpen=true;
        break;
    case 168:
        Expect(InventoryOpen && !Site->Working() && !Site->RoadAhead().Line(RoadStep::Stars).IsEmpty(),TEXT("The Tab panel lists the road to five stars"));
        Photo("RoadToFive");
        break;
    // The sound setting on the pause screen. The playtest itself never plays a sound.
    case 131:
    {
        const int32 Cash=D.Books.Cash, Was=AMotelSound::VolumeLevel(this);
        StepSound();
        Expect(!Paused && AMotelSound::VolumeLevel(this)==Was,TEXT("M does nothing outside the pause screen"));
        PauseDemo();
        bool Steps=Paused;
        for(int32 I=1;I<=FSoundVolume::Count;++I)
        {
            StepSound();
            const int32 Now=AMotelSound::VolumeLevel(this);
            Steps&=Now==(Was+I)%FSoundVolume::Count && AMotelSound::StoredLevel()==Now && PauseNote.StartsWith(TEXT("Sound: "));
        }
        PauseDemo();
        Expect(Steps && !Paused,TEXT("M steps the sound through off, low, medium and high, and it is remembered"));
        int32 Mute=0;
        for(const FVoiceLine& Line:FVoiceBook::Script()) Mute+=AMotelSound::Recording(Line.Speaker,Line.Text).IsEmpty();
        Expect(Mute==0,TEXT("Every spoken line has a recording that loads"));
        Expect(AMotelSound::Playing(this)==0 && D.Books.Cash==Cash,TEXT("The playtest stays silent and the sound setting leaves the motel alone"));
        break;
    }
    // The opening cinematic plays, holds the owner still, and gives the game back exactly when skipped.
    case 171:
        InventoryOpen=false;
        Move(-1110,-195,{0,80,163});
        Expect(Site->StageEvent(MotelEvent::CarShow) && Site->SceneryPutAway()==0,TEXT("A car show has the lot before the opening is watched again"));
        Site->PlayOpening();
        Expect(Site->InOpening() && Site->SceneryPutAway()==6,TEXT("The opening cinematic starts, with everything added since put away"));
        break;
    case 172: Photo("OpeningRoad"); break;
    case 173:
    {
        Expect(Site->OpeningClock()>.5 && Focus().IsNone(),TEXT("The cinematic runs and nothing can be used during it"));
        FVector Eye; FRotator Aim;
        PC->GetPlayerViewPoint(Eye,Aim);
        Expect(FVector::Dist(Eye,GetActorLocation())>300,TEXT("The view belongs to the cinematic"));
        break;
    }
    case 174:
        Use();
        Expect(!Site->InOpening() && Site->SceneryPutAway()==0,TEXT("E skips the cinematic and what was put away is back"));
        break;
    case 175:
    {
        FVector Eye; FRotator Aim;
        PC->GetPlayerViewPoint(Eye,Aim);
        Expect(FVector::Dist(Eye,GetActorLocation())<120,TEXT("The owner has their own eyes back"));
        Photo("AfterOpening");
        break;
    }
    // And once more to its own end, with the car show still in the lot.
    case 176:
        Site->PlayOpening();
        Expect(Site->StageOpeningEnd(),TEXT("The cinematic plays again"));
        WaitChecks=0;
        break;
    case 177:
        if(Site->InOpening() && ++WaitChecks<12) { --CheckStep; break; }
        Expect(!Site->InOpening() && Site->SceneryPutAway()==0 && !Site->TruckParked(),TEXT("The cinematic ends by itself and leaves the lot to the car show"));
        Photo("OpeningEnd");
        break;
    // Pictures of what the steps above don't reach: the other two suites, when a room is free, and the convention.
    // CheckStep has already moved on to the next step here.
    case 178:
    case 182:
    {
        const bool Cowboy=CheckStep==179;
        const int32 Room=Site->StageSuite(Cowboy?Suite::Cowboy:Suite::Ufo);
        if(Room==INDEX_NONE)
        {
            UE_LOG(LogTemp,Display,TEXT("MOTEL no free room for a picture of the %s suite"),Cowboy?TEXT("cowboy"):TEXT("UFO"));
            CheckStep+=3;
            break;
        }
        const double Side=MotelPlan::RoomY(Room);
        Move(-1000,Side+60,{-150,Side+230,300});
        break;
    }
    case 179: Photo("CowboyLot"); break;
    case 183: Photo("UfoLot"); break;
    case 180:
    case 184:
    {
        const double Side=MotelPlan::RoomY(FMath::Max(Site->RoomThemes().RoomOf(CheckStep==181?Suite::Cowboy:Suite::Ufo),0));
        Move(190,Side+250,{215,Side+430,95});
        break;
    }
    case 181: Photo("CowboySuite"); break;
    case 185: Photo("UfoSuite"); break;
    case 186:
        Expect(Site->StageEvent(MotelEvent::Bigfoot),TEXT("The Bigfoot convention takes its place"));
        Move(-700,700,{-1400,700,120});
        break;
    case 187: Photo("EventBigfoot"); break;
    // The debug menu: a number moved with the mouse and put back, the light, then a few shortcuts and the way back.
    case 188:
        Move(-1110,-195,{0,80,163});
        KeyEvent(EKeys::F8,IE_Pressed);
        break;
    case 189:
    {
        KeyEvent(EKeys::F8,IE_Released);
        Expect(Debug.Open && Focus().IsNone() && !Paused,TEXT("F8 opens the debug menu and nothing behind it can be used"));
        const int32 Was=FReception::NightlyCost;
        Debug.Show(EDebugPage::Money);
        Debug.Cursor={FDebugMenu::MoreX+8,FDebugMenu::RowY(0)+12};
        Grab();
        ReleaseTool();
        Expect(FReception::NightlyCost==Was+5 && D.Spendable()<=FMath::Max(0,D.Books.Cash-Was-5),TEXT("One press of + raises the nightly cost for real"));
        Photo("DebugMenu");
        break;
    }
    case 190:
    {
        UsualDebug();
        Expect(FReception::NightlyCost==20,TEXT("Backspace puts the picked number back"));
        Debug.Show(EDebugPage::Look);
        FTuning& T=FTuning::Get();
        Expect(T.Set(T.Find(TEXT("look.sunheight")),8) && T.Set(T.Find(TEXT("look.indoors")),200),TEXT("The light can be changed"));
        DebugChanged(INDEX_NONE);
        break;
    }
    case 191: Photo("DebugLook"); break;
    case 192:
    {
        if(FTuning::Get().ResetPage(EDebugPage::Look)) DebugChanged(INDEX_NONE);
        LetGoDebug();
        const int32 Cash=D.Books.Cash, Day=D.Day, Reviews=D.Receipts.Num();
        Debug.Show(EDebugPage::Shortcuts);
        RunDebug();
        Expect(D.Books.Cash==Cash+100 && Site->Debugged(),TEXT("A shortcut adds $100"));
        Site->DebugDo(EDebugDo::ReadyRooms);
        Expect(Site->Done(),TEXT("A shortcut readies every empty room"));
        if(D.Staying() || D.Customer()!=INDEX_NONE)
        {
            const FString Said=Site->DebugDo(EDebugDo::NextMorning);
            UE_LOG(LogTemp,Display,TEXT("MOTEL skipping a night said: %s"),*Said);
            Expect(D.Day==Day+1,TEXT("A shortcut skips to the next morning"));
        }
        else UE_LOG(LogTemp,Display,TEXT("MOTEL nobody to sell a room to, so skipping a night was not tried"));
        const int32 Later=D.Books.Cash;
        Debug.Pick(Debug.Rows().Num()-1);
        RunDebug();
        Expect(D.Books.Cash==Later && Site->Debugged() && Debug.Note.StartsWith(TEXT("Press again")),TEXT("Going back asks first"));
        CheckNotes[0]=Cash;
        CheckNotes[1]=Day;
        CheckNotes[2]=Reviews;
        break;
    }
    case 193:
        RunDebug();
        Expect(D.Books.Cash==CheckNotes[0] && D.Day==CheckNotes[1] && D.Receipts.Num()==CheckNotes[2] && !Site->Debugged(),TEXT("A second press goes back to before every shortcut"));
        Photo("DebugShortcuts");
        break;
    case 194: KeyEvent(EKeys::Escape,IE_Pressed); break;
    case 195:
        KeyEvent(EKeys::Escape,IE_Released);
        Expect(!Debug.Open && !Paused,TEXT("Esc closes the debug menu without pausing"));
        break;
    // The night desk: the log, the auditor's things and their sheet on the Staff page. Nobody comes at 3 AM during a
    // playtest, so the log is staged and the rules are tried on copies.
    case 196:
        LeaveWork();
        Expect(Site->StageNight(false) && D.Employs(Crew::Auditor) && Site->NightLog().Entries()==8,TEXT("A night auditor and a part-filled log are on the books"));
        Move(350,-500,{262,-425,110});
        break;
    case 197:
        Try("NightLog");
        Expect(Site->Working() && Site->Work().NightLog,TEXT("The night log opens on the front desk"));
        Photo("NightLog");
        break;
    case 198:
        LeaveWork();
        Expect(Site->StageNight(true) && Site->NightLog().Complete(),TEXT("A full log earns the gold thermos"));
        Move(340,-545,{252,-430,114});
        break;
    case 199: Photo("NightDesk"); break;
    case 200: Move(380,-237,{236,-237,140}); break;
    case 201:
    {
        auto Click=[&](double X,double Y) { Transfer(FVector2D(X,Y),FVector2D(X,Y)); };
        Try("Computer");
        Click(FSupplier::StaffTabX,FSupplier::TabY);
        for(int32 Go=0;Go<2 && !Site->Shop().AuditorPage;++Go) Click(FSupplier::RunnerTabX,FSupplier::RunnerTabY);
        Expect(Site->Shop().AuditorPage && !Site->Shop().RunnerPage,TEXT("The Staff page's third sheet is the night auditor's"));
        const int32 Cash=D.Books.Cash;
        Click(FSupplier::BuyX,FSupplier::UpgradeTop);
        const bool Gone=!D.Employs(Crew::Auditor);
        Click(FSupplier::BuyX,FSupplier::UpgradeTop);
        Expect(Gone && D.Employs(Crew::Auditor) && D.Books.Cash==Cash,TEXT("The auditor can be let go and taken back the same day for nothing"));
        const bool Kept=Site->NightLog().Hold;
        Click(FSupplier::BuyX,FSupplier::UpgradeTop+FSupplier::UpgradeStep);
        Expect(Site->NightLog().Hold!=Kept,TEXT("Keeping a room for 3 AM can be switched"));
        Click(FSupplier::BuyX,FSupplier::UpgradeTop+FSupplier::UpgradeStep);
        // One evening after another on copies: each night is settled once, whatever is asked of it.
        FReception Copy=D;
        FNightDesk Log;
        int32 Came=0;
        bool Once=true;
        for(int32 Night=30;Night<42;++Night)
        {
            FRoomTurnover Rooms[MotelPlan::MaxRooms];
            for(int32 I=0;I<MotelPlan::MaxRooms;++I) Rooms[I]=Site->Status(I);
            const int32 Units[]={4,4,4};
            Copy.Day=Night+1;
            const FNightView View{Copy,Rooms,Site->Guestbook(),Site->RoomThemes(),Site->Machines(),Units};
            Came+=Log.Close(View);
            const int32 Held=Copy.Books.Cash, Entries=Log.Entries(), Drove=Log.DroveOn;
            Once&=!Log.Close(View) && Copy.Books.Cash==Held && Log.Entries()==Entries && Log.DroveOn==Drove;
        }
        Expect(Came==4 && Once,TEXT("Somebody odd comes one night in three, and closing a night twice changes nothing"));
        Photo("AuditorPage");
        break;
    }
    // The breakfast counter: the crate it comes in, then a breakfast made by hand for three guests and the first of them
    // checking out.
    case 202:
        // The night auditor's sheet is still open from the step before.
        LeaveWork();
        Move(190,-637,{45,-637,55});
        WaitChecks=0;
        break;
    case 203:
        Photo("BreakfastCrate");
        Expect(!Site->Breakfast().Owned && Focus()==FName(TEXT("Breakfast")),TEXT("The breakfast counter waits in its crate under the lobby window"));
        break;
    case 204:
        if(WaitChecks==0)
        {
            Expect(Site->StageBreakfast() && Site->Breakfast().Ready(D),TEXT("With guests to check out there is breakfast to make"));
            Expect(Site->Objective(INDEX_NONE).Contains(TEXT("Check guests out")) && Site->Objective(INDEX_NONE).Contains(TEXT("breakfast")),TEXT("The to-do line still asks for the checkouts, and offers breakfast beside them"));
            Move(170,-600,{34,-637,92});
            ++WaitChecks; --CheckStep; break;
        }
        if(WaitChecks==1) { Photo("BreakfastCounter"); ++WaitChecks; --CheckStep; break; }
        WaitChecks=0;
        CheckNotes[0]=D.Books.Cash;
        Try("Breakfast");
        Expect(Site->Working() && Site->Work().Task==Chore::Breakfast && Site->Work().Guides.Num()==1,TEXT("Using the counter opens the breakfast close-up, with the batter first"));
        Drag();
        Expect(Site->BreakfastWork().Batter,TEXT("Dragging the jug over the iron pours the batter"));
        for(const FHandGuide& G:TArray<FHandGuide>(Site->Work().Guides))
        {
            if(G.Item!=0) continue;
            Pointer(G.From);
            Grab();
            for(int32 I=0;I<3;++I) Pointer(Site->Work().Project(FBreakfastPlan::Mug(I)));
            ReleaseTool();
        }
        Expect(Site->BreakfastWork().Mugs==FBreakfastWork::AllMugs,TEXT("One sweep of the pot fills all three mugs"));
        for(int32 Go=0;Go<2;++Go)
            for(const FHandGuide& G:TArray<FHandGuide>(Site->Work().Guides))
                if(G.Item==3) { Transfer(G.From,G.To); break; }
        Expect(Site->BreakfastWork().Fruit==FBreakfastWork::AllFruit && !Site->Breakfast().MadeToday(D),TEXT("Two pieces of fruit go in the bowl, and the waffle is still to come"));
        break;
    case 205:
        // Wait for the iron, take its picture, then lift the lid.
        if(WaitChecks<100)
        {
            if(Site->BreakfastWork().Kind()!=Fed::Golden && ++WaitChecks<30) { --CheckStep; break; }
            Photo("BreakfastIron");
            WaitChecks=100; --CheckStep; break;
        }
        WaitChecks=0;
        Drag();
        Expect(Site->BreakfastWork().Out && Site->Breakfast().MadeToday(D) && Site->Breakfast().Kind==Fed::Golden,TEXT("Lifting the lid while it is golden makes a golden waffle"));
        Expect(D.Books.Cash==CheckNotes[0]-3*FBreakfast::ServingCost && Site->Breakfast().Owed(D)==3*FBreakfast::GoldenTip,TEXT("Breakfast for three is charged once, and three tips are on the way"));
        break;
    case 206:
        if(WaitChecks++==0) { --CheckStep; break; }
        if(WaitChecks==2) { Photo("BreakfastServed"); --CheckStep; break; }
        if(Site->Working() && WaitChecks<12) { --CheckStep; break; }
        WaitChecks=0;
        Expect(!Site->Working(),TEXT("The owner steps back once breakfast is out"));
        Move(190,-590,{34,-640,92});
        break;
    case 207:
    {
        if(WaitChecks==0) { Photo("BreakfastOut"); ++WaitChecks; --CheckStep; break; }
        if(WaitChecks==1)
        {
            const int32 Reviews=D.Receipts.Num();
            Feedback(Site->Use("Desk",GetActorLocation()));
            ClickDesk(4);
            const bool Paid=D.Receipts.Num()==Reviews+1;
            Expect(Paid && Fed::Kind(D.Receipts.Last().Breakfast)==Fed::Golden && D.Receipts.Last().Tip>=FBreakfast::GoldenTip,TEXT("The first guest checks out with a tip and a word about breakfast"));
            ++WaitChecks; --CheckStep; break;
        }
        WaitChecks=0;
        Photo("BreakfastThanks");
        break;
    }
    // The swimming pool: its board, the hole, then the finished pool with leaves in it, a splash and the opening again.
    case 208:
        Expect(Site->StagePool(0,0,false) && !Site->PoolBook().Fenced(),TEXT("The far end of the lot starts empty but for the pool's board"));
        Move(-790,2215,{-915,2215,74});
        break;
    case 209:
    {
        const int32 Cash=D.Books.Cash;
        for(int32 Go=0;Go<2;++Go) Try("PoolBoard");
        Expect(!Site->PoolBook().Working() && D.Books.Cash==Cash && Notice.Contains(TEXT("Needs level")),TEXT("A new motel is told which level a pool needs and pays nothing"));
        Move(-1330,2090,{-1330,2400,60});
        Site->StagePool(1,0,false);
        const FVector At=GetActorLocation();
        Expect(!FPoolPlace::InPlot(At.X-FPoolPlace::CentreX,At.Y-FPoolPlace::CentreY,FPoolPlace::Body) && At.Z<120,TEXT("An owner standing where the hole goes is put beside the board"));
        Move(-935,2330,{-1330,2080,10});
        break;
    }
    case 210: Photo("PoolPit"); break;
    case 211:
        Expect(Site->StagePool(PoolStage::Count,0,true,3) && Site->PoolBook().ToSkim()==FPoolPlace::Spots,TEXT("The finished pool has leaves in it"));
        // On the deck, two steps up, looking down at the nearest clump.
        SetActorLocation({-1134,1855,132},false,nullptr,ETeleportType::TeleportPhysics);
        Controller->SetControlRotation(FVector(-98,0,-166).Rotation());
        WaitChecks=0;
        break;
    case 212:
        Expect(GetActorLocation().Z>120,TEXT("The owner stands on the deck"));
        Try("PoolSkim1");
        Expect(Site->PoolBook().ToSkim()==FPoolPlace::Spots-1 && Notice.StartsWith(TEXT("Leaves netted")),TEXT("One press nets one clump"));
        Photo("PoolLeaves");
        break;
    case 213:
        // One step in seven parts, each a tick after the last. Netting the leaves sent the staged swimmers home, so they
        // come back for the pictures: the pool close by, then across the lot with a car show beside it.
        ++WaitChecks;
        if(WaitChecks==1)
        {
            Site->StagePool(PoolStage::Count,0,true,3);
            Move(-1230,1380,{-1310,2140,60});
        }
        if(WaitChecks==2) Photo("PoolSlide");
        if(WaitChecks==3)
        {
            Site->StageEvent(MotelEvent::CarShow);
            Move(-720,60,{-1150,1500,110});
        }
        if(WaitChecks==4) Photo("PoolLot");
        if(WaitChecks==5)
        {
            CheckNotes[0]=Site->SplashCount();
            SetActorLocation({-1330,1990,132},false,nullptr,ETeleportType::TeleportPhysics);
        }
        if(WaitChecks<7) { --CheckStep; break; }
        {
            const FVector At=GetActorLocation();
            Expect(Site->SplashCount()==CheckNotes[0]+1 && At.Z>120 && !FPoolPlace::Wet(At.X-FPoolPlace::CentreX,At.Y-FPoolPlace::CentreY),TEXT("Whoever walks into the water is put back on the deck, once"));
            Site->PlayOpening();
            const bool Away=Site->InOpening() && Site->PoolPutAway();
            Use();
            Expect(Away && !Site->InOpening() && !Site->PoolPutAway(),TEXT("The opening puts the pool away and brings it back"));
        }
        break;
    default:
        // The walkthrough leaves some step numbers unused. 213 is its last step: move this along when adding one, or the
        // steps past it never run and the check still passes.
        if(CheckStep<=213) break;
        UE_LOG(LogTemp,Display,TEXT("MOTEL CHECK %s"),CheckOK?TEXT("PASSED"):TEXT("FAILED"));
        FPlatformMisc::RequestExit(false);
    }
}







