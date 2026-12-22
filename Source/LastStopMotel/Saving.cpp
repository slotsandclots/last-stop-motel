#include "MotelSite.h"
#include "MotelSave.h"
#include "MotelSound.h"
#include "SaveState.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
    // The scripted playtest saves to its own slot so it never replaces the player's game.
    FString Slot() { return FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))?TEXT("MotelCheck"):TEXT("Motel"); }
}

FMotelSnapshot AMotelSite::Capture() const
{
    FMotelSnapshot S;
    S.Desk=Register;
    for(int32 I=0;I<MotelPlan::MaxRooms;++I) S.Rooms[I]=Rooms[I];
    S.Bag=Bag;
    S.Stock=Store;
    S.Tools=Tools;
    S.Vending=Vending;
    S.Themes=Themes;
    S.HasKey=HasKey;
    S.Hired=Staff.Hired();
    S.Turned=Staff.Turned;
    S.OwnerInspections=OwnerInspections;
    S.ClerkSleepy=Clerk.Sleepy;
    S.ClerkNapped=Clerk.Napped;
    S.ClerkSeed=Clerk.Seed;
    S.Repairs=Repairs;
    S.Critics=Critics;
    S.Bulbs=Bulbs;
    S.ClerkDays=Clerk.Days;
    S.ClerkSlot=Clerk.Slot;
    S.Runner=Runner;
    S.Handyman=Handyman;
    S.Finds=Finds;
    S.Regulars=Regulars;
    S.Vips=Vips;
    S.Hall=Hall;
    S.Gold=GoldRooms;
    S.Pool=SwimPool;
    S.Fame=Fame;
    S.Fame.Unread=FameCardDue;
    S.Events=Events;
    S.Breakfast=Kitchen;
    S.Night=LateDesk;
    S.DebugUsed=DebugUsed;
    S.DebugLevels=DebugLevels;
    // A box in the owner's or the runner's hands is kept where it was picked up from.
    for(int32 I=0;I<MaxParcels;++I)
        if(Parcels[I].Item!=INDEX_NONE)
            S.Boxes.Add({Parcels[I].Item,int32(FMath::RoundToInt(Parcels[I].Spot.X)),int32(FMath::RoundToInt(Parcels[I].Spot.Y)),
                int32(FMath::RoundToInt(Parcels[I].Yaw)),int32(FMath::RoundToInt(Parcels[I].Spot.Z))});
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
    for(const FShipment& Order:Shipments)
        for(int32 Item:Order.Items)
        {
            S.ShipItems.Add(Item);
            S.ShipSeconds.Add(FMath::Max(0,int32(FMath::CeilToInt(Order.Arrives-Now))));
        }
    return S;
}

void AMotelSite::Apply(const FMotelSnapshot& S)
{
    EndOpening();
    PutAway();
    // Nobody finishes a sentence from the motel that was just left.
    AMotelSound::ForgetLine(this,true);
    Hands=FHandWork{};
    Register=S.Desk;
    Register.Report=0;
    Register.Selected=INDEX_NONE;
    Register.ConfirmMorning=false;
    Register.Note.Empty();
    Bulbs=S.Bulbs;
    DebugUsed=S.DebugUsed;
    DebugLevels=S.DebugLevels || FMotelGrowth::StarsMoved();
    for(int32 I=0;I<MotelPlan::MaxRooms;++I)
    {
        Rooms[I]=S.Rooms[I];
        Partial[I]=FWorkProgress{};
        Doors[I].Open=false;
        Fixtures[I].Lamp->SetVisibility(false);
        SetShade(Fixtures[I],TEXT("BBBBA4"));
        ShowBulb(I);
    }
    Store=S.Stock;
    Tools=S.Tools;
    Bag=S.Bag;
    ApplyTools();
    Vending=S.Vending;
    ShowMachines();
    Themes=S.Themes;
    ShowThemes();
    HasKey=S.HasKey;
    ShowGroup(Key,!HasKey);
    OwnerInspections=S.OwnerInspections;
    // Keep the HUD's count of finds shown, so loading doesn't show an old find again.
    const int32 Shown=Finds.Revealed;
    Finds=S.Finds;
    Finds.Revealed=Shown;
    Finds.LastFound=INDEX_NONE;
    FindsNote.Empty();
    FindNews.Empty();
    // The loaded motel's level is already known, so loading never announces it again.
    KnownLevel=Register.Level();
    LevelNews.Empty();
    ShowFindCase();
    // Regulars pick up where the save left them. Reading the save drops old notices and says again who is waiting.
    Regulars=S.Regulars;
    Vips=S.Vips;
    Hall=S.Hall;
    ShowFame();
    GoldRooms=S.Gold;
    ShowGoldStars();
    // A famous motel has its banner back, without celebrating again (unless the card was never read: see below).
    Fame=S.Fame;
    EndFameShow();
    Staff=FHousekeeper{};
    if(S.Hired)
    {
        Staff.Hire();
        Staff.Turned=S.Turned;
    }
    ShowKeeper(Staff.Hired());
    // The clerk is back behind the counter, awake, with the rest of their day as it was saved.
    Clerk=FDeskClerk{};
    Clerk.Seed=S.ClerkSeed;
    Clerk.Days=S.ClerkDays;
    Clerk.Slot=S.ClerkSlot;
    Clerk.Sleepy=S.ClerkSleepy;
    Clerk.Napped=S.ClerkNapped;
    if(Register.Employs(Crew::Clerk)) Clerk.Hire();
    ClerkNaps=Clerk.Naps;
    DeskNews.Empty();
    Repairs=S.Repairs;
    Critics=S.Critics;
    // Say what is still broken, since the notice from the night it broke is gone.
    RepairNews.Empty();
    if(const int32 Thing=Repairs.First(); Thing!=INDEX_NONE)
        RepairNews=FString::Printf(TEXT("Still broken: %s  /  %s"),*FRepairs::Name(Thing),*FRepairs::Cost(Thing));
    SignClock=0;
    ShowRepairs();
    ShowClerk(Clerk.Hired());
    // The handyman waits in the drinks corner again, and walks back to anything half mended.
    Handyman=S.Handyman;
    HandyNews.Empty();
    ShowHandyman(Handyman.Hired());
    ShowHandyExtras();
    HeldParcel=INDEX_NONE;
    // The runner starts again by the lobby door with empty hands and the rest of their day as it was saved.
    Runner=S.Runner;
    Runner.LetGo();
    if(Register.Employs(Crew::Runner)) Runner.Hire();
    RunnerNews.Empty();
    RunnerCases=RunnerSpent=0;
    ShowRunner(Runner.Hired());
    for(FParcel& P:Parcels) P=FParcel{};
    for(int32 I=0;I<S.Boxes.Num() && I<MaxParcels;++I)
    {
        Parcels[I].Item=S.Boxes[I].Item;
        Parcels[I].Spot=FVector(S.Boxes[I].X,S.Boxes[I].Y,S.Boxes[I].Z);
        Parcels[I].Yaw=S.Boxes[I].Yaw;
    }
    Shipments.Reset();
    const double Now=GetWorld()->GetTimeSeconds();
    for(int32 I=0;I<S.ShipItems.Num();++I)
    {
        FShipment Order;
        Order.Items.Add(S.ShipItems[I]);
        Order.Arrives=Now+S.ShipSeconds[I];
        Shipments.Add(MoveTemp(Order));
    }
    Supplier=FSupplier{};
    // Guests who have not called yet may still call tonight.
    ClearAsks();
    for(int32 I=0;I<MotelPlan::MaxRooms;++I) QueueAsk(I);
    // Guests are in their rooms; nobody is out on the path.
    Route.Reset();
    Destination=INDEX_NONE;
    ShowCustomer();
    ShowParcels();
    DisplayStock();
    WingConfirmUntil=WingConfirmFrom=0;
    for(int32 I=0;I<SiteWork::Count;++I) WorkConfirmUntil[I]=WorkConfirmFrom[I]=0;
    ShowWing();
    ShowWorks();
    // The pool as it was saved. Anyone standing where it wasn't a moment ago is moved off it.
    SwimPool=S.Pool;
    PoolConfirmUntil=PoolConfirmFrom=0;
    PoolShape=INDEX_NONE;
    ShowPool();
    // The board and the lot show whatever event the save had.
    Events=S.Events;
    Kitchen=S.Breakfast;
    EventAnswer=0;
    EventConfirmUntil=EventConfirmFrom=0;
    ShowEvents();
    ClearBreakfast();
    BreakfastNews.Empty();
    LateDesk=S.Night;
    ShowNightDesk();
    for(int32 I=0;I<MotelPlan::MaxRooms;++I) Refresh(I);
    ScheduleDelivery();
    SetActorTickEnabled(true);
    // What is already done on the road to five stars is known, so loading never announces it again.
    KnownRoad=RoadAhead().Mask();
    // Saved before the five-star card was closed: show it now that everything its story counts is loaded.
    if(Fame.Unread) StartFameShow();
}

void AMotelSite::ReadSlot()
{
    SavedDay=0;
    if(!UGameplayStatics::DoesSaveGameExist(Slot(),0)) return;
    if(const auto* Saved=Cast<UMotelSave>(UGameplayStatics::LoadGameFromSlot(Slot(),0))) SavedDay=Saved->Day;
}

void AMotelSite::ContinueSaved()
{
    // The scripted playtest always starts from the opening shift.
    if(FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")) || !SavedDay) return;
    const FString Result=LoadMotel();
    Welcome=Result.StartsWith(TEXT("Loaded"))?FString::Printf(TEXT("Welcome back  /  Day %02d  /  Esc, then N starts over"),Register.Day):Result;
}

FString AMotelSite::TakeWelcome()
{
    FString Note=Welcome;
    Welcome.Empty();
    return Note;
}

void AMotelSite::DeleteSave()
{
    UGameplayStatics::DeleteGameInSlot(Slot(),0);
    SavedDay=0;
}

FString AMotelSite::SaveMotel()
{
    auto* Saved=Cast<UMotelSave>(UGameplayStatics::CreateSaveGameObject(UMotelSave::StaticClass()));
    if(!Saved) return TEXT("The game couldn't be saved");
    Saved->Version=FMotelSnapshot::Version;
    Saved->Day=Register.Day;
    Saved->Data=Capture().Write();
    if(!UGameplayStatics::SaveGameToSlot(Saved,Slot(),0)) return TEXT("The game couldn't be saved");
    SavedDay=Register.Day;
    return FString::Printf(TEXT("Saved  /  Day %02d"),Register.Day);
}

FString AMotelSite::LoadMotel()
{
    if(!UGameplayStatics::DoesSaveGameExist(Slot(),0)) return TEXT("No saved game yet");
    const auto* Saved=Cast<UMotelSave>(UGameplayStatics::LoadGameFromSlot(Slot(),0));
    FMotelSnapshot S;
    if(!Saved || !S.Read(Saved->Data)) return TEXT("The saved game couldn't be read, so nothing changed");
    Apply(S);
    return FString::Printf(TEXT("Loaded  /  Day %02d"),Register.Day);
}
