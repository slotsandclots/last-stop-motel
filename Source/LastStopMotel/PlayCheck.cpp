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
        Expect(Clear({100,-80,94},{360,-80,94}) && Clear({360,-80,94},{360,-420,94}),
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
    default:
        UE_LOG(LogTemp,Display,TEXT("MOTEL CHECK %s"),CheckOK?TEXT("PASSED"):TEXT("FAILED"));
        FPlatformMisc::RequestExit(false);
    }
}







