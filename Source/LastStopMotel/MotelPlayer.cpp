#include "MotelPlayer.h"
#include "MotelSite.h"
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
}

ACaretaker::ACaretaker()
{
    GetCapsuleComponent()->InitCapsuleSize(30,90);
    auto* View=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    View->SetupAttachment(GetCapsuleComponent());
    View->SetRelativeLocation({0,0,71});
    View->bUsePawnControlRotation=true;
    View->FieldOfView=90;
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
    Button(EKeys::R,&ACaretaker::Order,false);
    auto* Primary=Action(EInputActionValueType::Boolean);
    Mapping->MapKey(Primary,EKeys::LeftMouseButton);
    Controls->BindAction(Primary,ETriggerEvent::Started,this,&ACaretaker::Grab);
    Controls->BindAction(Primary,ETriggerEvent::Completed,this,&ACaretaker::ReleaseTool);
    Controls->BindAction(Primary,ETriggerEvent::Canceled,this,&ACaretaker::ReleaseTool);
    Button(EKeys::Escape,&ACaretaker::PauseDemo,true);
    Button(EKeys::Q,&ACaretaker::QuitDemo,true);
    Subsystem->AddMappingContext(Mapping,0);
}

void ACaretaker::CalcCamera(float DeltaTime,FMinimalViewInfo& View)
{
    Super::CalcCamera(DeltaTime,View);
    if(!Site || !Site->Working() || !Controller) return;
    const FHandWork& Work=Site->Work();
    int32 W=0,H=0;
    CastChecked<APlayerController>(Controller)->GetViewportSize(W,H);
    const double Aspect=H>0?double(W)/H:16./9.;
    const double HalfWidth=FMath::Max(640.,360.*Aspect);
    View.Location=Site->GetActorTransform().TransformPosition(Work.Eye+FVector(0,460.*Work.Room,0));
    View.Rotation=Site->GetActorTransform().TransformRotation(Work.Aim.Quaternion()).Rotator();
    View.FOV=FMath::RadiansToDegrees(2.*FMath::Atan(HalfWidth/Work.Focal));
    View.AspectRatioAxisConstraint=AspectRatio_MaintainXFOV;
    View.bConstrainAspectRatio=false;
}

void ACaretaker::Grab() { if(Site && !Paused) Feedback(Site->Grip(true)); }
void ACaretaker::ToggleInventory() { if(Site && !Site->Working() && !Paused) InventoryOpen=!InventoryOpen; }
void ACaretaker::Order() { if(Site && !Paused) Site->OrderEmptyCases(); }
void ACaretaker::ReleaseTool() { if(Site && !Paused) Feedback(Site->Grip(false)); }
void ACaretaker::LeaveWork() { if(Site && !Paused) Site->PutAway(); }
void ACaretaker::Forward(const FInputActionValue& V)
{
    if(Site && !Site->Working()) AddMovementInput(GetActorForwardVector(),V.Get<float>());
}
void ACaretaker::Strafe(const FInputActionValue& V)
{
    if(Site && !Site->Working()) AddMovementInput(GetActorRightVector(),V.Get<float>());
}
void ACaretaker::Look(const FInputActionValue& V)
{
    FVector2D M=V.Get<FVector2D>()*Sensitivity;
    if(Site && Site->Working())
    {
        Feedback(Site->MoveTool(FVector2D(M.X,-M.Y)*10.));
        return;
    }
    AddControllerYawInput(M.X);
    AddControllerPitchInput(M.Y);
}
void ACaretaker::PauseDemo()
{
    if(Site) Site->CancelGrip();
    UGameplayStatics::SetGamePaused(this,!Paused);
    Paused=UGameplayStatics::IsGamePaused(this);
}
void ACaretaker::QuitDemo()
{
    if(Paused) UKismetSystemLibrary::QuitGame(this,Cast<APlayerController>(GetController()),EQuitPreference::Quit,false);
}

FName ACaretaker::Focus() const
{
    if(!Site||!Controller||Paused) return NAME_None;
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
    if(Site && Site->Working()) { LeaveWork(); return; }
    FName Id=Focus();
    if(Id.IsNone()) return;
    Feedback(Site->Use(Id,GetActorLocation()));
    if(Site->Working())
    {
        InventoryOpen=false;
        GetCharacterMovement()->StopMovementImmediately();
        NoticeEnd=0.f;
    }
}

void ACaretaker::Feedback(FString Result)
{
    if(Result.IsEmpty()) return;
    Notice=MoveTemp(Result);
    NoticeEnd=GetWorld()->GetTimeSeconds()+1.95f;
}

