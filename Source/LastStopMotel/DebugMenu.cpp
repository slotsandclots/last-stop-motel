#include "DebugMenu.h"
#include "MotelPlayer.h"
#include "MotelSite.h"
#include "MotelSave.h"
#include "MotelSound.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

// The debug menu (F8): numbers to tune while playing, and shortcuts that save waiting. What is on it is in Tuning.h,
// and how it is laid out in DebugMenu.h. Changed numbers are kept in Saved/DebugTuning.txt, apart from the motel's own
// save. The scripted playtest neither reads nor writes that file.

namespace
{
    bool Scripted() { return FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")); }
    FString TuningFile() { return FPaths::ProjectSavedDir()/TEXT("DebugTuning.txt"); }
    // The motel as it was before the first shortcut.
    FString BackupSlot() { return Scripted()?TEXT("MotelCheckBeforeDebug"):TEXT("MotelBeforeDebug"); }
}

// ----- The motel's side -----

// Ties the menu's numbers to this motel and follows the text file. Runs before a save is loaded, because the save is
// read by the rules the numbers set.
void AMotelSite::StartTuning()
{
    FTuning& T=FTuning::Get();
    T.Bind(TEXT("call.seconds"),&AskSeconds);
    T.Bind(TEXT("chore.seconds"),&StaffChoreSeconds);
    T.Bind(TEXT("clerk.seconds"),&ClerkServeSeconds);
    T.Bind(TEXT("handyman.seconds"),&HandymanStepSeconds);
    T.Bind(TEXT("door.seconds"),&DoorSeconds);
    T.Bind(TEXT("delivery.seconds"),&DeliverySeconds);
    T.Reset(T.Find(TEXT("game.speed")));
#if !UE_BUILD_SHIPPING
    FString Text;
    if(!Scripted() && FPaths::FileExists(TuningFile()) && FFileHelper::LoadFileToString(Text,*TuningFile())) T.Read(Text);
#endif
    Retune();
}

void AMotelSite::EndPlay(const EEndPlayReason::Type Reason)
{
    FTuning& T=FTuning::Get();
    for(const float* Mine:{&AskSeconds,&StaffChoreSeconds,&ClerkServeSeconds,&HandymanStepSeconds,&DoorSeconds,&DeliverySeconds}) T.Unbind(Mine);
    // Starting over from the pause screen can leave the level in the middle of the cinematic, and the setting outlives it.
    if(InOpening()) RestoreCulling();
    Super::EndPlay(Reason);
}

bool AMotelSite::KeepTuning()
{
    if(Scripted()) return true;
    const FString Text=FTuning::Get().Write();
    if(Text.IsEmpty()) return !FPaths::FileExists(TuningFile()) || IFileManager::Get().Delete(*TuningFile());
    return FFileHelper::SaveStringToFile(TEXT("# Numbers changed on the debug menu (F8). Delete this file to go back to the usual ones.\n")+Text,*TuningFile());
}

// Brings the world in line with the numbers after any of them changed.
void AMotelSite::Retune()
{
    DebugLevels|=FMotelGrowth::StarsMoved();
    ApplySpeed();
    ApplyLook();
    // The prices lettered on the boards out on the property.
    auto Letter=[](USceneComponent* Board,const FString& Price)
    {
        if(!Board) return;
        for(USceneComponent* C:Board->GetAttachChildren())
            if(auto* Line=Cast<UTextRenderComponent>(C); Line && Line->Text.ToString().StartsWith(TEXT("$"))) Line->SetText(FText::FromString(Price));
    };
    ShowBreakfast();
    for(int32 I=0;I<SiteWork::Count;++I) Letter(WorkBoards[I],FString::Printf(TEXT("$%d"),FSiteWorks::Plan(I).Price));
    if(WorkBoards[SiteWork::Lot])
        for(USceneComponent* C:WorkBoards[SiteWork::Lot]->GetAttachChildren())
            if(auto* Line=Cast<UTextRenderComponent>(C); Line && Line->Text.ToString().StartsWith(TEXT("Guests will pay")))
                Line->SetText(FText::FromString(FString::Printf(TEXT("Guests will pay $%d more"),FSiteWorks::LotBudget)));
    for(int32 I=MotelPlan::FirstRooms;I<MotelPlan::MaxRooms;++I) Letter(Fixtures[I].Boards,FString::Printf(TEXT("$%d TO OPEN"),MotelPlan::WingPrice));
    // The pool's board says its price, and its rules may have changed.
    ShowPool();
    // More or fewer guests a day can put someone at the counter or send them on. A guest on the path keeps their figure.
    if(HasActorBegunPlay() && !Walking() && VisibleGuest!=Register.Customer()) ShowCustomer();
}

// The cinematic always runs at its own pace, in step with its sound.
void AMotelSite::ApplySpeed()
{
    UGameplayStatics::SetGlobalTimeDilation(this,InOpening()?1.f:FFeel::GameSpeed);
}

// The Look page. Does nothing until one of its numbers has been moved, so the level keeps the light it was built with.
void AMotelSite::ApplyLook()
{
    const FTuning& T=FTuning::Get();
    bool Moved=false;
    for(const FKnob& K:T.Knobs) Moved|=K.Page==EDebugPage::Look && K.Moved();
    if(InOpening() || !(Moved || bLookTouched)) return;
    bLookTouched=true;
    if(SunLight)
    {
        SunLight->SetIntensity(FFeel::Sun);
        SunLight->SetRelativeRotation(FRotator(-FFeel::SunHeight,FFeel::SunTurn,0));
    }
    if(SkyFill) SkyFill->SetIntensity(FFeel::Sky);
    if(auto* Haze=FindComponentByClass<UExponentialHeightFogComponent>()) Haze->SetFogDensity(FFeel::Fog);
    // The lights fixed to the building between the rooms' front and back walls, as bright as they were built.
    if(BuiltGlow.IsEmpty())
    {
        TArray<UPointLightComponent*> All;
        GetComponents(All);
        for(UPointLightComponent* Light:All)
        {
            const FVector At=Light->GetRelativeLocation();
            bool Lamp=false;
            for(const FRoomFixtures& Room:Fixtures) Lamp|=Room.Lamp==Light;
            if(Lamp || (Light->GetAttachParent()==GetRootComponent() && At.X>0 && At.X<510 && At.Z>100 && At.Z<270)) BuiltGlow.Add(Light,Light->Intensity);
        }
    }
    for(const auto& Each:BuiltGlow)
    {
        UPointLightComponent* Light=Each.Key.Get();
        if(!Light) continue;
        bool Lamp=false;
        for(const FRoomFixtures& Room:Fixtures) Lamp|=Room.Lamp==Light;
        Light->SetIntensity(Each.Value*(Lamp?FFeel::Lamps:FFeel::Indoors)/100.f);
    }
}

// Keeps a copy of the motel before the first shortcut changes it, so the owner can have it back.
bool AMotelSite::MarkDebug()
{
    if(DebugUsed) return true;
    auto* Copy=Cast<UMotelSave>(UGameplayStatics::CreateSaveGameObject(UMotelSave::StaticClass()));
    if(!Copy) return false;
    Copy->Version=FMotelSnapshot::Version;
    Copy->Day=Register.Day;
    Copy->Data=Capture().Write();
    if(!UGameplayStatics::SaveGameToSlot(Copy,BackupSlot(),0)) return false;
    DebugUsed=true;
    return true;
}

FString AMotelSite::UndoDebug()
{
    if(!DebugUsed) return TEXT("No shortcut has been used on this motel");
    if(!UGameplayStatics::DoesSaveGameExist(BackupSlot(),0)) return TEXT("There is no copy from before the shortcuts");
    const auto* Copy=Cast<UMotelSave>(UGameplayStatics::LoadGameFromSlot(BackupSlot(),0));
    FMotelSnapshot S;
    if(!Copy || !S.Read(Copy->Data)) return TEXT("The copy couldn't be read, so nothing changed");
    // It throws away play and saves over the motel, so one stray press never does it.
    const double Now=FPlatformTime::Seconds();
    if(Now>=GoBackUntil || Now<GoBackFrom)
    {
        if(Now>=GoBackUntil) GoBackFrom=Now+.5;
        GoBackUntil=Now+8;
        return FString::Printf(TEXT("Press again to go back to day %d  /  Play since then is lost"),Copy->Day);
    }
    GoBackUntil=0;
    Apply(S);
    // The next shortcut makes a new copy.
    const FString Saved=SaveMotel();
    if(!Saved.StartsWith(TEXT("Saved"))) return Saved;
    UGameplayStatics::DeleteGameInSlot(BackupSlot(),0);
    return FString::Printf(TEXT("Back to day %d, as it was before the first shortcut"),Register.Day);
}

// Closes the night the way the owner would: collects the bills, sells the ready rooms, then ends the day.
FString AMotelSite::SkipNight()
{
    // One long stride to each corner of a guest's path.
    auto Settle=[this]() { for(int32 I=0;I<20 && Walking();++I) WalkGuest(30.f); };
    Settle();
    Register.Report=0;
    Register.ConfirmMorning=false;
    for(int32 Go=0;Go<=MotelPlan::MaxRooms && Register.Due()!=INDEX_NONE;++Go)
    {
        CollectBill(Register.Due(),false);
        Settle();
    }
    int32 Sold=0;
    for(int32 I=0;I<Register.Rooms() && Register.Customer()!=INDEX_NONE;++I)
    {
        if(!Rooms[I].Available()) continue;
        // A guest who won't pay the room's rate gets it at the lowest one, for this stay only.
        CheckInGuest(I,false,Register.TooDear(I)?Register.Lowest(I):0);
        Sold+=Register.Stays[I].Visitor!=INDEX_NONE;
        Settle();
    }
    if(!Register.Staying()) return TEXT("A night needs a guest  /  Ready a room first");
    if(Register.Due()!=INDEX_NONE || Walking()) return TEXT("The night couldn't be closed");
    const int32 Was=Register.Day;
    Register.ConfirmMorning=true;
    const FString Result=DeskClick(4);
    if(Register.Day==Was) return TEXT("The night couldn't be closed");
    // The summary is still on the desk for anyone who wants it.
    return Result.StartsWith(TEXT("Night closed"))?FString::Printf(TEXT("Day %d  /  %d more sold last night, $%d in the till"),Register.Day,Sold,Register.Books.Cash):Result;
}

void AMotelSite::ShowOwned()
{
    ApplyTools();
    ShowRepairs();
    ShowWing();
    for(int32 I=0;I<MotelPlan::MaxRooms;++I) Refresh(I);
    ShowBreakfast();
    if(!Walking()) ShowCustomer();
    SetActorTickEnabled(true);
}

FString AMotelSite::DebugDo(EDebugDo What)
{
    if(InOpening() || Working()) return {};
    if(What==EDebugDo::GoBack) return UndoDebug();
    if(What==EDebugDo::ShowEnding)
    {
        // Only the show. The motel isn't famous for it, so the real one can still come.
        StartFameShow();
        if(FameBanner) FameBanner->SetVisibility(true,true);
        return {};
    }
    if(!MarkDebug()) return TEXT("The motel couldn't be copied first, so nothing changed");
    switch(What)
    {
    case EDebugDo::Cash:
    case EDebugDo::MoreCash:
    {
        const int32 Gift=What==EDebugDo::Cash?100:1000;
        // Written down as lost and found money. Cash always has to match the ledger.
        Register.Books.Record(Register.Day,ELedger::LostAndFound,Gift);
        return FString::Printf(TEXT("$%d in the till"),Register.Books.Cash);
    }
    case EDebugDo::GoodReviews:
    case EDebugDo::BadReview:
    {
        const bool Good=What==EDebugDo::GoodReviews;
        for(int32 I=0;I<(Good?10:1);++I)
            Register.Receipts.Add(FReceipt{Register.Receipts.Num()%FMotelGrowth::FirstGuests,0,0,FMath::Max(1,Register.Day-1),Good?5:1});
        NoteLevel();
        if(!Walking()) ShowCustomer();
        const int32 Rated=Register.Rating();
        return FString::Printf(TEXT("%d.%d stars  /  Level %d, %d review stars"),Rated/10,Rated%10,Register.Level(),Register.LifetimeStars());
    }
    case EDebugDo::ReadyRooms:
    {
        int32 N=0;
        for(int32 I=0;I<Register.Rooms();++I)
        {
            if(Rooms[I].State()!=ERoomState::Dirty) continue;
            RevealFind(I,0);
            Rooms[I].Restore(int32(ERoomState::Ready),0);
            Partial[I]=FWorkProgress{};
            Refresh(I);
            ++N;
        }
        SetActorTickEnabled(true);
        return N?FString::Printf(TEXT("%d %s ready"),N,N==1?TEXT("room"):TEXT("rooms")):FString(TEXT("Every empty room was ready already"));
    }
    case EDebugDo::Restock:
        for(int32 I=0;I<3;++I)
        {
            Bag.Item(I)=FMath::Max(Bag.Item(I),Tools.BagCapacity());
            Store.Rack[I]=Store.Cases[I]=FSupplyStock::Limit;
        }
        if(Vending.Has(Machine::Vending)) Vending.Stock=FVending::Capacity;
        DisplayStock();
        ShowMachines();
        SetActorTickEnabled(true);
        return TEXT("Everything is full");
    case EDebugDo::Deliver:
        if(Shipments.IsEmpty()) return TEXT("Nothing is on the way");
        for(FShipment& Order:Shipments) Order.Arrives=GetWorld()->GetTimeSeconds();
        Deliver();
        return TEXT("At the lobby entrance");
    case EDebugDo::BreakThing:
    {
        const int32 From=FMath::RandHelper(Fault::Count);
        for(int32 I=0;I<Fault::Count;++I)
        {
            const int32 Thing=(From+I)%Fault::Count;
            if(!Repairs.Break(Thing,Register,Vending)) continue;
            ShowRepairs();
            if(!Walking()) ShowCustomer();
            SetActorTickEnabled(true);
            AMotelSound::Play(this,EMotelSound::Break);
            return FRepairs::Broke(Thing);
        }
        return TEXT("Everything is broken already");
    }
    case EDebugDo::MendAll:
    {
        const int32 N=Repairs.Count()+Bulbs.Count();
        Repairs.Broken=0;
        for(uint8& Go:Repairs.Progress) Go=0;
        Repairs.Tell(Register,Vending);
        for(int32 I=0;I<MotelPlan::MaxRooms;++I)
        {
            if(!Bulbs.Dark(I)) continue;
            Bulbs.Since[I]=0;
            SetShade(Fixtures[I],TEXT("BBBBA4"));
        }
        ShowRepairs();
        if(!Walking()) ShowCustomer();
        SetActorTickEnabled(true);
        return N?FString::Printf(TEXT("%d %s mended"),N,N==1?TEXT("thing"):TEXT("things")):FString(TEXT("Nothing was broken"));
    }
    case EDebugDo::BringVip:
    {
        if(Register.Vip!=INDEX_NONE) return FString::Printf(TEXT("%s is here already"),FReception::Profile(Register.Vip).Name);
        // Whoever has stayed least, of those whose wish this motel can grant today.
        int32 Best=INDEX_NONE;
        for(int32 V=0;V<FVips::Count;++V)
            if(!Vips.Memory[V].Seated && FVips::CanHost(Register,Vending,V) && (Best==INDEX_NONE || Vips.Memory[V].Visits<Vips.Memory[Best].Visits)) Best=V;
        // A VIP lets an ordinary walk-in have the last place of the day.
        if(Best==INDEX_NONE || Register.Arrivals()-Register.Walkins<2) return TEXT("Too few guests still to come today  /  Try tomorrow morning");
        Register.Vip=FVips::Visitor(Best);
        Regulars.News.Add(FString(FVips::Card(Best).Arrival));
        if(!Walking()) ShowCustomer();
        return FString::Printf(TEXT("%s is here"),FVips::Name(Best));
    }
    case EDebugDo::OfferEvent:
    {
        if(Events.Offered() || Events.Booked()) return TEXT("There is one on the board already");
        int32 Best=INDEX_NONE;
        for(int32 E=0;E<FMotelEvents::Count;++E)
            if(FMotelEvents::Suits(E,Register,Vending) && (Best==INDEX_NONE || Events.Held[E]<Events.Held[Best])) Best=E;
        if(Best==INDEX_NONE) return TEXT("Nothing suits this motel yet");
        Events.Which=Best;
        Events.Stage=EMotelEventStage::Offered;
        Events.Date=Register.Day+FMotelEvents::Lead;
        Events.Until=Register.Day+FMotelEvents::OfferDays-1;
        Events.Done=0;
        ShowEvents();
        return FString::Printf(TEXT("A %s is on offer at the events board"),FMotelEvents::Plan(Best).Short);
    }
    case EDebugDo::NextMorning: return SkipNight();
    case EDebugDo::UnlockAll:
        Tools.Owned=uint8((1<<FToolkit::Count)-1);
        Register.Refurbished=uint8((1<<FReception::FirstRooms)-1);
        Vending.Owned=uint8((1<<FVending::Count)-1);
        Register.Works=uint8((1<<SiteWork::Count)-1);
        SwimPool.Built=PoolStage::Count;
        SwimPool.Left=0;
        ShowPool();
        Kitchen.Owned=true;
        if(!Register.Wing)
        {
            Register.Wing=true;
            for(int32 I=MotelPlan::FirstRooms;I<MotelPlan::MaxRooms;++I) Rooms[I].Restore(int32(ERoomState::Dirty),Chore::Full);
        }
        ShowOwned();
        return TEXT("All yours  /  The wing needs its first clean");
    default: return {};
    }
}

// ----- The owner's side -----

void ACaretaker::StartTuning()
{
    FTuning& T=FTuning::Get();
    T.Bind(TEXT("you.walk"),&GetCharacterMovement()->MaxWalkSpeed);
    T.Bind(TEXT("you.reach"),&Reach);
    T.Bind(TEXT("mouse"),&Sensitivity);
}

void ACaretaker::EndPlay(const EEndPlayReason::Type Reason)
{
    CloseDebug();
    FTuning& T=FTuning::Get();
    for(const float* Mine:{&GetCharacterMovement()->MaxWalkSpeed,&Reach,&Sensitivity}) T.Unbind(Mine);
    Super::EndPlay(Reason);
}

void ACaretaker::ToggleDebug()
{
    if(Debug.Open) { CloseDebug(); return; }
    if(!Site || Site->InOpening() || Site->FameCardUp()) return;
    if(Paused) PauseDemo();
    if(Site->Working()) LeaveWork();
    InventoryOpen=false;
    Debug.Open=true;
    Debug.Note.Empty();
    Debug.LetGo();
}

void ACaretaker::CloseDebug()
{
    Debug.Open=false;
    LetGoDebug();
}

// The mouse button or an arrow key came up: a held number stops, and what changed is written down.
void ACaretaker::LetGoDebug()
{
    Debug.LetGo();
    if(!bDebugChanged || !Site) return;
    bDebugChanged=false;
    if(!Site->KeepTuning()) Debug.Note=TEXT("The numbers couldn't be saved for next time");
}

void ACaretaker::DebugChanged(int32 Knob)
{
    bDebugChanged=true;
    if(Site) Site->Retune();
    // A sound plays as it is turned up or down. The loops are always playing.
    const auto& All=FTuning::Get().Knobs;
    if(!All.IsValidIndex(Knob)) return;
    if(const EMotelSound Which=FTuning::SoundOf(All[Knob]); Which!=EMotelSound::Count) AMotelSound::Play(this,Which);
}

void ACaretaker::PressDebug()
{
    const FDebugMenu::FHit Hit=Debug.At(Debug.Cursor);
    using EHit=FDebugMenu::EHit;
    if(Hit.Kind==EHit::Nothing) return;
    if(Hit.Kind==EHit::Tab) { Debug.Show(EDebugPage(Hit.Index)); return; }
    if(Hit.Kind==EHit::UsualPage)
    {
        if(FTuning::Get().ResetPage(Debug.Page)) DebugChanged(INDEX_NONE);
        return;
    }
    Debug.Pick(Hit.Index);
    const int32 Knob=Debug.Picked();
    if(Hit.Kind==EHit::Less || Hit.Kind==EHit::More) HoldDebug(Hit.Kind==EHit::More?1:-1);
    else if(Hit.Kind==EHit::Usual) { if(FTuning::Get().Reset(Knob)) DebugChanged(Knob); }
    else RunDebug();
}

void ACaretaker::HoldDebug(int32 Way)
{
    if(Debug.Open && Debug.Hold(Way)) DebugChanged(Debug.Picked());
}

void ACaretaker::UsualDebug()
{
    if(!Debug.Open) return;
    const int32 Knob=Debug.Picked();
    if(FTuning::Get().Reset(Knob)) DebugChanged(Knob);
    LetGoDebug();
}

// Does the picked row's shortcut, if it is one.
void ACaretaker::RunDebug()
{
    const auto& All=FTuning::Get().Knobs;
    const int32 Knob=Debug.Picked();
    if(!Debug.Open || !Site || !All.IsValidIndex(Knob) || All[Knob].IsNumber()) return;
    const EDebugDo What=All[Knob].Do;
    AMotelSound::Play(this,EMotelSound::Click);
    switch(What)
    {
    case EDebugDo::PlayOpening:
        if(Site->Carrying()!=INDEX_NONE) { Debug.Note=TEXT("Put the box down first"); return; }
        CloseDebug();
        NoticeEnd=0.f;
        Site->PlayOpening();
        return;
    case EDebugDo::ShowEnding:
        CloseDebug();
        Site->DebugDo(What);
        return;
    case EDebugDo::FrameRate:
        if(auto* PC=Cast<APlayerController>(Controller)) PC->ConsoleCommand(TEXT("stat fps"));
        return;
    case EDebugDo::ResetAll:
    {
        const int32 N=FTuning::Get().Moved();
        if(FTuning::Get().ResetAll()) DebugChanged(INDEX_NONE);
        LetGoDebug();
        Debug.Note=N?FString::Printf(TEXT("%d %s back to usual"),N,N==1?TEXT("number"):TEXT("numbers")):FString(TEXT("Every number was at its usual value"));
        return;
    }
    default:
        Debug.Note=Site->DebugDo(What);
        // A box in the owner's hands can be gone after going back.
        RefreshCarry();
        // Nor may a room that is shut again keep the owner inside.
        if(What==EDebugDo::GoBack && Debug.Note.StartsWith(TEXT("Back to"))) ToLobby();
        SeenDeliveries=FMath::Min(SeenDeliveries,Site->Deliveries());
    }
}

void ACaretaker::TickDebug()
{
    // The five-star card wants the whole screen and its own key.
    if(Site && Site->FameCardUp()) { CloseDebug(); return; }
    // Real seconds, so a held button moves at the same pace whatever the game speed is.
    if(Debug.Tick(float(FApp::GetDeltaTime()))) DebugChanged(Debug.HoldKnob);
}

// ----- On screen -----

void AShiftHUD::DrawDebug(ACaretaker& P)
{
    FDebugMenu& M=P.Debug;
    if(!M.Open || !Canvas) return;
    P.TickDebug();
    if(!M.Open) return;
    using D=FDebugMenu;
    const float S=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const FLinearColor Navy(.008f,.027f,.035f,.98f), Ink(.02f,.03f,.04f), Cream(1,.92f,.72f), Gold(1,.52f,.105f), White(1,1,.94f), Mint(.32f,.93f,.68f), Muted(.64f,.72f,.72f);
    UFont* Font=GEngine->GetLargeFont();
    auto Panel=[&](double X,double Y,double Width,double Height,FLinearColor Tint)
    {
        DrawRect(Tint,float(X)*S,float(Y)*S,float(Width)*S,float(Height)*S);
    };
    // A line that shrinks rather than run past Room. Side is 0 from the left, 1 centred and 2 up to the right.
    auto Line=[&](const FString& Text,double X,double Y,float Height,double Room,FLinearColor Tint,int32 Side=0)
    {
        float TW,TH;
        GetTextSize(Text,TW,TH,Font,1);
        const float Scale=FMath::Min(Height/FMath::Max(TH,1.f),float(Room)/FMath::Max(TW,1.f));
        DrawText(Text,Tint,(float(X)-TW*Scale*Side/2)*S,(float(Y)+(Height-TH*Scale)/2)*S,Font,Scale*S);
    };
    const FTuning& T=FTuning::Get();
    const D::FHit Over=M.At(M.Cursor);
    Panel(D::Left,D::Top,D::Wide,D::High,Navy);
    Panel(D::Left,D::Top,D::Wide,4,Gold);
    Line(TEXT("DEBUG MENU"),D::Left+12,D::Top+11,20,200,Gold);
    const int32 Changed=T.Moved();
    Line(Changed?FString::Printf(TEXT("%d changed   /   F8 closes"),Changed):FString(TEXT("F8 closes")),D::Left+D::Wide-12,D::Top+13,15,250,Muted,2);
    for(int32 I=0;I<int32(EDebugPage::Count);++I)
    {
        const bool Here=int32(M.Page)==I, Hot=Over.Kind==D::EHit::Tab && Over.Index==I;
        bool Moved=false;
        for(const FKnob& K:T.Knobs) Moved|=int32(K.Page)==I && K.Moved();
        Panel(D::TabX(I)+1,D::TabY(I)+1,D::TabWide-2,D::TabHigh-2,Here?Gold:FLinearColor(1,1,1,Hot?.2f:.08f));
        Line(FTuning::PageName(EDebugPage(I)),D::TabX(I)+D::TabWide/2,D::TabY(I)+5,15,D::TabWide-14,Here?Ink:Moved?Mint:White,1);
    }
    const TArray<int32> Rows=M.Rows();
    for(int32 Shown=0;Shown<D::RowsShown && Rows.IsValidIndex(M.First+Shown);++Shown)
    {
        const int32 Which=M.First+Shown;
        const FKnob& K=T.Knobs[Rows[Which]];
        const double Y=D::RowY(Shown);
        const bool Hot=Over.Index==Which && Over.Kind!=D::EHit::Tab;
        if(Which==M.Row) Panel(D::Left+6,Y+1,D::Wide-12,D::RowHigh-2,FLinearColor(1,.52f,.105f,.24f));
        else if(Hot) Panel(D::Left+6,Y+1,D::Wide-12,D::RowHigh-2,FLinearColor(1,1,1,.07f));
        if(!K.IsNumber())
        {
            Line(K.Label,D::Left+14,Y+4,16,D::Wide-28,Cream);
            continue;
        }
        const bool Moved=K.Moved();
        Line(K.Label,D::Left+14,Y+4,16,D::LessX-D::Left-20,Moved?Mint:Cream);
        auto Button=[&](double X,double Width,const TCHAR* Text,D::EHit Kind)
        {
            const bool Lit=Hot && Over.Kind==Kind;
            Panel(X,Y+3,Width,D::RowHigh-6,Lit?Gold:FLinearColor(1,1,1,.14f));
            Line(Text,X+Width/2,Y+5,14,Width-6,Lit?Ink:White,1);
        };
        Button(D::LessX,D::ButtonWide,TEXT("-"),D::EHit::Less);
        Button(D::MoreX,D::ButtonWide,TEXT("+"),D::EHit::More);
        const double From=D::LessX+D::ButtonWide;
        Line(K.Text(),(From+D::MoreX)/2,Y+4,16,D::MoreX-From-6,Moved?Mint:White,1);
        if(Moved) Button(D::UsualX,D::UsualWide,TEXT("reset"),D::EHit::Usual);
    }
    // More rows than fit: a bar down the side says where these are.
    if(Rows.Num()>D::RowsShown)
    {
        const double Track=D::RowsShown*D::RowHigh, Long=Track*D::RowsShown/Rows.Num();
        Panel(D::Left+D::Wide-4,D::RowTop,3,Track,FLinearColor(1,1,1,.1f));
        Panel(D::Left+D::Wide-4,D::RowTop+Track*M.First/Rows.Num(),3,Long,Gold);
    }
    // The picked number's usual value and range, or what the last shortcut did.
    const int32 Picked=M.Picked();
    FString Foot=M.Note;
    if(Foot.IsEmpty() && Picked!=INDEX_NONE && T.Knobs[Picked].IsNumber())
    {
        FKnob Shown=T.Knobs[Picked];
        Shown.Whole=nullptr;
        Shown.Part=nullptr;
        auto As=[&Shown](float V) { Shown.Held=V; return Shown.Text(); };
        const FString Usual=As(Shown.Usual), Low=As(Shown.Low), High=As(Shown.High);
        Foot=FString::Printf(TEXT("Usually %s   /   %s to %s"),*Usual,*Low,*High);
    }
    const bool Numbers=M.Page!=EDebugPage::Shortcuts;
    Line(Foot,D::Left+14,D::FootTop+4,15,Numbers?D::Wide-196:D::Wide-28,Mint);
    if(Numbers)
    {
        const bool Lit=Over.Kind==D::EHit::UsualPage;
        Panel(D::Left+D::Wide-170,D::FootTop+2,160,D::RowHigh-4,Lit?Gold:FLinearColor(1,1,1,.14f));
        Line(TEXT("Reset this page"),D::Left+D::Wide-90,D::FootTop+5,14,150,Lit?Ink:White,1);
    }
    Line(TEXT("Mouse or arrow keys   /   Tab: next page   /   Enter: do it   /   Backspace: reset"),D::Left+14,D::FootTop+31,13,D::Wide-28,Muted);
    Line(TEXT("WASD still walks   /   Hold the right mouse button to look around"),D::Left+14,D::FootTop+49,13,D::Wide-28,Muted);
    // The pointer.
    const float X=float(M.Cursor.X)*S, Y=float(M.Cursor.Y)*S;
    for(int32 Pass=0;Pass<2;++Pass)
    {
        const FLinearColor Tint=Pass?White:FLinearColor(0,0,0,1);
        const float Thick=(Pass?2.f:5.f)*S;
        DrawLine(X,Y,X+13*S,Y+6*S,Tint,Thick);
        DrawLine(X,Y,X+6*S,Y+13*S,Tint,Thick);
        DrawLine(X+13*S,Y+6*S,X+6*S,Y+13*S,Tint,Thick);
    }
}
