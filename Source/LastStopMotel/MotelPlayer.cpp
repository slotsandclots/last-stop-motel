#include "MotelPlayer.h"
#include "MotelSite.h"
#include "MotelSound.h"
#include "OpeningPlan.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AMotelMode::AMotelMode()
{
    DefaultPawnClass=ACaretaker::StaticClass();
    HUDClass=AShiftHUD::StaticClass();
}
void AMotelMode::InitGame(const FString& Map,const FString& Options,FString& Error)
{
    Super::InitGame(Map,Options,Error);
    if (!UGameplayStatics::GetActorOfClass(this,AMotelSite::StaticClass()))
        GetWorld()->SpawnActor<AMotelSite>();
    if (!UGameplayStatics::GetActorOfClass(this,APlayerStart::StaticClass()))
        GetWorld()->SpawnActor<APlayerStart>(FVector(-1110,-195,100),FRotator(0,14,0));
    GetWorld()->SpawnActor<AMotelSound>();
}

ACaretaker::ACaretaker()
{
    GetCapsuleComponent()->InitCapsuleSize(30,90);
    auto* View=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    View->SetupAttachment(GetCapsuleComponent());
    View->SetRelativeLocation({0,0,71});
    View->bUsePawnControlRotation=true;
    View->FieldOfView=90;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
    CarryPaint=Paint.Object;
    CarryRig=CreateDefaultSubobject<USceneComponent>(TEXT("CarryRig"));
    CarryRig->SetupAttachment(View);
    // Held low in front of the player, tilted so the labelled top faces the camera.
    CarryRig->SetRelativeLocationAndRotation({70,0,-34},FRotator(20,0,0));
    CarryRig->SetRelativeScale3D(FVector(.85));
    auto Piece=[&](const TCHAR* Name,FVector Pos,FVector Size)
    {
        auto* Shape=CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Shape->SetupAttachment(CarryRig);
        Shape->SetStaticMesh(Cube.Object);
        Shape->SetRelativeLocation(Pos);
        Shape->SetRelativeScale3D(Size/100.);
        Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Shape->SetCastShadow(false);
        return Shape;
    };
    Piece(TEXT("CarryBox"),{0,0,0},{42,52,34});
    Piece(TEXT("CarryTape"),{-12,0,17.3},{6,52,.8});
    CarryStripe=Piece(TEXT("CarryStripe"),{13,0,17.4},{9,52,.8});
    CarryLabel=CreateDefaultSubobject<UTextRenderComponent>(TEXT("CarryLabel"));
    CarryLabel->SetupAttachment(CarryRig);
    // Lies flat on the lid and reads left to right for the player.
    CarryLabel->SetRelativeLocationAndRotation({0,0,17.9},FRotator(90,180,0));
    CarryLabel->SetHorizontalAlignment(EHTA_Center);
    CarryLabel->SetVerticalAlignment(EVRTA_TextCenter);
    CarryLabel->SetWorldSize(8);
    // The text material takes the colour as linear, so sRGB (58,42,30) is decoded first or the label comes out pale.
    CarryLabel->SetTextRenderColor(FLinearColor::FromSRGBColor(FColor(58,42,30)).ToFColor(false));
    CarryLabel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CarryRig->SetVisibility(false,true);
    bUseControllerRotationYaw=true;
    GetCharacterMovement()->MaxWalkSpeed=320;
    GetCharacterMovement()->MaxAcceleration=2200;
    GetCharacterMovement()->BrakingDecelerationWalking=2300;
    GetCharacterMovement()->MaxStepHeight=23;
}

void ACaretaker::BeginPlay()
{
    Super::BeginPlay();
    Site=Cast<AMotelSite>(UGameplayStatics::GetActorOfClass(this,AMotelSite::StaticClass()));
    // The carried box's pieces only attach once play begins, so hiding it in the constructor misses them.
    RefreshCarry();
    StartTuning();
    if (FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")))
        GetWorldTimerManager().SetTimer(CheckTimer,this,&ACaretaker::RunCheck,0.85f,true,3.f);

}

void ACaretaker::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    auto* PC=CastChecked<APlayerController>(GetController());
    PC->SetInputMode(FInputModeGameOnly());
    auto* Subsystem=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
    auto* Controls=CastChecked<UEnhancedInputComponent>(Input);
    Mapping=NewObject<UInputMappingContext>(this);
    auto Action=[this](EInputActionValueType Type)
    {
        auto* A=NewObject<UInputAction>(Mapping);
        A->ValueType=Type;
        return A;
    };
    auto Axis=[&](FKey Positive,FKey Negative,auto Handler)
    {
        auto* A=Action(EInputActionValueType::Axis1D);
        Mapping->MapKey(A,Positive);
        Mapping->MapKey(A,Negative).Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
        Controls->BindAction(A,ETriggerEvent::Triggered,this,Handler);
    };
    Axis(EKeys::W,EKeys::S,&ACaretaker::Forward);
    Axis(EKeys::D,EKeys::A,&ACaretaker::Strafe);
    auto* Mouse=Action(EInputActionValueType::Axis2D);
    Mapping->MapKey(Mouse,EKeys::Mouse2D);
    Controls->BindAction(Mouse,ETriggerEvent::Triggered,this,&ACaretaker::Look);
    auto Button=[&](FKey Key,auto Handler,bool WhenPaused)
    {
        auto* A=Action(EInputActionValueType::Boolean);
        A->bTriggerWhenPaused=WhenPaused;
        Mapping->MapKey(A,Key);
        Controls->BindAction(A,ETriggerEvent::Started,this,Handler);
    };
    Button(UseKey,&ACaretaker::Use,false);
    Button(EKeys::RightMouseButton,&ACaretaker::LeaveWork,false);
    Button(EKeys::Tab,&ACaretaker::ToggleInventory,false);
    auto* Primary=Action(EInputActionValueType::Boolean);
    Mapping->MapKey(Primary,EKeys::LeftMouseButton);
    Controls->BindAction(Primary,ETriggerEvent::Started,this,&ACaretaker::Grab);
    Controls->BindAction(Primary,ETriggerEvent::Completed,this,&ACaretaker::ReleaseTool);
    Controls->BindAction(Primary,ETriggerEvent::Canceled,this,&ACaretaker::ReleaseTool);
    Button(EKeys::Escape,&ACaretaker::PauseDemo,true);
    Button(EKeys::Q,&ACaretaker::QuitDemo,true);
    // S also walks backwards, but these two only act on the pause screen.
    Button(EKeys::S,&ACaretaker::SaveDemo,true);
    Button(EKeys::L,&ACaretaker::LoadDemo,true);
    Button(EKeys::N,&ACaretaker::StartOverDemo,true);
    Button(EKeys::M,&ACaretaker::StepSound,true);
    Button(EKeys::O,&ACaretaker::ReplayOpening,true);
#if !UE_BUILD_SHIPPING
    // The debug menu. All but F8 do nothing while it is closed.
    Button(EKeys::F8,&ACaretaker::ToggleDebug,true);
    Button(EKeys::Up,&ACaretaker::DebugUp,false);
    Button(EKeys::Down,&ACaretaker::DebugDown,false);
    Button(EKeys::Enter,&ACaretaker::RunDebug,false);
    Button(EKeys::BackSpace,&ACaretaker::UsualDebug,false);
    auto Repeat=[&](FKey Key,auto Handler)
    {
        auto* A=Action(EInputActionValueType::Boolean);
        Mapping->MapKey(A,Key);
        Controls->BindAction(A,ETriggerEvent::Started,this,Handler);
        Controls->BindAction(A,ETriggerEvent::Completed,this,&ACaretaker::LetGoDebug);
        Controls->BindAction(A,ETriggerEvent::Canceled,this,&ACaretaker::LetGoDebug);
    };
    Repeat(EKeys::Left,&ACaretaker::DebugLess);
    Repeat(EKeys::Right,&ACaretaker::DebugMore);
    auto* Wheel=Action(EInputActionValueType::Axis1D);
    Mapping->MapKey(Wheel,EKeys::MouseWheelAxis);
    Controls->BindAction(Wheel,ETriggerEvent::Triggered,this,&ACaretaker::DebugWheel);
#endif
    Subsystem->AddMappingContext(Mapping,0);
}

void ACaretaker::CalcCamera(float DeltaTime,FMinimalViewInfo& View)
{
    Super::CalcCamera(DeltaTime,View);
    // The debug menu's lens. Close-ups and the cinematic set their own.
    View.FOV=FFeel::Fov;
    if(!FMath::IsNearlyEqual(FFeel::Bloom,.675f))
    {
        View.PostProcessBlendWeight=1.f;
        View.PostProcessSettings.bOverride_BloomIntensity=true;
        View.PostProcessSettings.BloomIntensity=FFeel::Bloom;
    }
    if(Site && Site->InOpening())
    {
        // The last shot glides into the view the owner has anyway, wherever they stand.
        const FTransform Place=Site->GetActorTransform();
        const double T=FMath::Max(0.,Site->OpeningClock());
        const FOpeningCamera Shot=FOpeningPlan::Camera(T,Place.InverseTransformPosition(View.Location),
            Place.InverseTransformPosition(View.Location+View.Rotation.Vector()*100.),View.FOV);
        View.Location=Place.TransformPosition(Shot.Eye);
        View.Rotation=(Place.TransformPosition(Shot.Look)-View.Location).Rotation();
        View.FOV=Shot.Fov;
        View.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
        View.bConstrainAspectRatio=false;
        if(const int32 Now=FOpeningPlan::ViewAt(T); Now!=LastShot)
        {
            // The title shot carries on from the time-lapse without a cut.
            auto* PC=Cast<APlayerController>(Controller);
            if(PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
            LastShot=Now;
        }
        return;
    }
    LastShot=INDEX_NONE;
    if(!Site || !Site->Working() || !Controller) return;
    const FHandWork& Work=Site->Work();
    int32 W=0,H=0;
    CastChecked<APlayerController>(Controller)->GetViewportSize(W,H);
    const double Aspect=H>0?double(W)/H:16./9.;
    const double HalfWidth=FMath::Max(640.,360.*Aspect);
    View.Location=Site->GetActorTransform().TransformPosition(Work.Eye+FVector(0,MotelPlan::RoomY(Work.Room),0));
    View.Rotation=Site->GetActorTransform().TransformRotation(Work.Aim.Quaternion()).Rotator();
    View.FOV=FMath::RadiansToDegrees(2.*FMath::Atan(HalfWidth/Work.Focal));
    View.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
    View.bConstrainAspectRatio=false;
}

bool ACaretaker::Held() const { return !Site || Site->Working() || Site->InOpening() || Site->FameCardUp(); }
void ACaretaker::SkipOpening()
{
    Site->EndOpening();
    SkipFade=.7f;
}
// From the pause screen: watch the opening again, then carry on from where the owner stands.
void ACaretaker::ReplayOpening()
{
    if(!Paused || !Site || Site->InOpening()) return;
    ConfirmLoad=ConfirmStartOver=false;
    if(Site->Working() || Site->Carrying()!=INDEX_NONE)
    {
        PauseNote=TEXT("Finish what's in your hands first, then watch the opening.");
        return;
    }
    if(Site->FameCardUp())
    {
        PauseNote=TEXT("Close the five-star card first, then watch the opening.");
        return;
    }
    PauseDemo();
    InventoryOpen=false;
    NoticeEnd=0.f;
    Site->PlayOpening();
}
void ACaretaker::Grab() { if(Site && Site->InOpening()) { if(!Paused) SkipOpening(); return; } if(Debug.Open) { PressDebug(); return; } if(Site && !Paused) Feedback(Site->Grip(true)); }
void ACaretaker::ToggleInventory() { if(Debug.Open) { Debug.Turn(1); return; } if(!Held() && !Paused) InventoryOpen=!InventoryOpen; }
void ACaretaker::ReleaseTool() { if(Debug.Open) { LetGoDebug(); return; } if(Site && !Paused) Feedback(Site->Grip(false)); }
void ACaretaker::LeaveWork()
{
    // With the debug menu open the right button looks around instead.
    if(!Site || Paused || Debug.Open || Site->InOpening() || Site->FameCardUp()) return;
    if(Site->Working()) Site->PutAway();
    else if(Site->Carrying()!=INDEX_NONE) Feedback(Site->DropParcel(this,GetControlRotation()));
    RefreshCarry();
}
void ACaretaker::Forward(const FInputActionValue& V)
{
    if(!Held()) AddMovementInput(GetActorForwardVector(),V.Get<float>());
}
void ACaretaker::Strafe(const FInputActionValue& V)
{
    if(!Held()) AddMovementInput(GetActorRightVector(),V.Get<float>());
}
void ACaretaker::Look(const FInputActionValue& V)
{
    if(Site && (Site->InOpening() || Site->FameCardUp())) return;
    if(Debug.Open)
    {
        const auto* PC=Cast<APlayerController>(Controller);
        if(!PC || !PC->IsInputKeyDown(EKeys::RightMouseButton))
        {
            // Not by the sensitivity, which may be the very number being changed.
            const FVector2D By=V.Get<FVector2D>();
            Debug.Move(FVector2D(By.X,-By.Y)*15.);
            return;
        }
    }
    FVector2D M=V.Get<FVector2D>()*Sensitivity;
    if(Site && Site->Working())
    {
        Feedback(Site->MoveTool(FVector2D(M.X,-M.Y)*10.));
        return;
    }
    AddControllerYawInput(M.X);
    AddControllerPitchInput(M.Y);
}
void ACaretaker::DebugWheel(const FInputActionValue& V)
{
    const float By=V.Get<float>();
    if(Debug.Open && By!=0.f) Debug.Scroll(By>0?-3:3);
}
void ACaretaker::PauseDemo()
{
    if(Debug.Open) { CloseDebug(); return; }
    if(Site) Site->CancelGrip();
    UGameplayStatics::SetGamePaused(this,!Paused);
    Paused=UGameplayStatics::IsGamePaused(this);
    PauseNote.Empty();
    ConfirmLoad=ConfirmStartOver=false;
}
void ACaretaker::SaveDemo()
{
    if(!Paused || !Site) return;
    ConfirmLoad=ConfirmStartOver=false;
    PauseNote=Site->SaveMotel();
}
void ACaretaker::LoadDemo()
{
    if(!Paused || !Site) return;
    ConfirmStartOver=false;
    if(!Site->SaveDay()) { PauseNote=TEXT("No saved game yet"); return; }
    if(!ConfirmLoad)
    {
        ConfirmLoad=true;
        PauseNote=FString::Printf(TEXT("Press L again to go back to the day %02d save. Play since then is lost."),Site->SaveDay());
        return;
    }
    ConfirmLoad=false;
    PauseNote=Site->LoadMotel();
    if(!PauseNote.StartsWith(TEXT("Loaded"))) return;
    InventoryOpen=false;
    RefreshCarry();
    ToLobby();
}
// Back to the lobby door, so a closed or occupied room never shuts the owner in.
void ACaretaker::ToLobby()
{
    if(const AActor* Start=UGameplayStatics::GetActorOfClass(this,APlayerStart::StaticClass()))
    {
        SetActorLocation(Start->GetActorLocation(),false,nullptr,ETeleportType::TeleportPhysics);
        if(Controller) Controller->SetControlRotation(Start->GetActorRotation());
    }
}
void ACaretaker::StartOverDemo()
{
    if(!Paused || !Site) return;
    ConfirmLoad=false;
    if(!ConfirmStartOver)
    {
        ConfirmStartOver=true;
        PauseNote=TEXT("Press N again to delete the save and start a new motel from day 01.");
        return;
    }
    Site->DeleteSave();
    UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this)));
}
// Steps the sound through off, low, medium and high on the pause screen.
void ACaretaker::StepSound()
{
    if(!Paused) return;
    ConfirmLoad=ConfirmStartOver=false;
    PauseNote=AMotelSound::StepVolume(this);
}
void ACaretaker::QuitDemo()
{
    if(Paused) UKismetSystemLibrary::QuitGame(this,Cast<APlayerController>(GetController()),EQuitPreference::Quit,false);
}

FName ACaretaker::Focus() const
{
    if(!Site||!Controller||Paused||Debug.Open||Site->InOpening()) return NAME_None;
    FVector Eye; FRotator Aim;
    CastChecked<APlayerController>(Controller)->GetPlayerViewPoint(Eye,Aim);
    FHitResult Hit;
    if(GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Aim.Vector()*Reach,ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(MotelUse),false,this)) && Hit.GetActor()==Site &&
        Hit.GetComponent() && Hit.GetComponent()->ComponentTags.Num())
        return Hit.GetComponent()->ComponentTags[0];
    return NAME_None;
}

void ACaretaker::Use()
{
    if(Site && Site->InOpening()) { SkipOpening(); return; }
    if(Debug.Open) return;
    if(Site && Site->Working()) { LeaveWork(); return; }
    if(Site && Site->FameCardUp()) { Feedback(Site->CloseFameCard()); return; }
    FName Id=Focus();
    if(Id.IsNone()) return;
    Feedback(Site->Use(Id,GetActorLocation()));
    RefreshCarry();
    if(Site->Working())
    {
        InventoryOpen=false;
        GetCharacterMovement()->StopMovementImmediately();
        NoticeEnd=0.f;
    }
}

void ACaretaker::Feedback(FString Result)
{
    // A long line gets longer on screen, so it can be read.
    const float Seconds=Result.Len()>44?4.5f:1.95f;
    if(!Result.IsEmpty()) Announce(MoveTemp(Result),Seconds,false);
}

void ACaretaker::Announce(FString Text,float Seconds,bool Chime)
{
    // A notice that comes back after being cut short has already had its chime.
    const double Now=GetWorld()->GetTimeSeconds();
    if(Chime && Text!=Notice && (Text!=Chimed || Now>ChimedAt+ChimeAgain))
    {
        AMotelSound::Play(this,EMotelSound::Notice);
        Chimed=Text;
        ChimedAt=Now;
    }
    Notice=MoveTemp(Text);
    // Time to read it, however fast the debug menu has the game running.
    NoticeEnd=Now+Seconds*FMath::Max(1.f,FFeel::GameSpeed);
}

UMaterialInstanceDynamic* ACaretaker::Tint(FColor Color)
{
    auto* MID=UMaterialInstanceDynamic::Create(CarryPaint,this);
    MID->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Color));
    return MID;
}

// Show the carried box with its product colour and name, or hide it when the hands are empty.
void ACaretaker::RefreshCarry()
{
    const int32 Item=Site?Site->Carrying():INDEX_NONE;
    CarryRig->SetVisibility(Item!=INDEX_NONE,true);
    if(Item==INDEX_NONE) return;
    if(!CarryStripe->GetMaterial(0) || !CarryStripe->GetMaterial(0)->IsA<UMaterialInstanceDynamic>())
    {
        TArray<USceneComponent*> Parts;
        CarryRig->GetChildrenComponents(false,Parts);
        for(USceneComponent* Part:Parts)
            if(auto* Shape=Cast<UStaticMeshComponent>(Part))
                Shape->SetMaterial(0,Tint(Shape==CarryStripe?FColor::White:
                    Shape->GetFName()==TEXT("CarryTape")?FColor(231,198,144):FColor(201,154,98)));
    }
    Cast<UMaterialInstanceDynamic>(CarryStripe->GetMaterial(0))->SetVectorParameterValue(TEXT("Color"),
        FLinearColor::FromSRGBColor(FColor::FromHex(FSupplier::Accent(Item))));
    CarryLabel->SetText(FText::FromString(FString(FSupplyStock::Name(Item)).ToUpper()));
}

