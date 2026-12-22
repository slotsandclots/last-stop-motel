#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "DebugMenu.h"
#include "MotelPlayer.generated.h"

class AMotelSite;
struct FInputActionValue;

UCLASS()
class AMotelMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AMotelMode();
    virtual void InitGame(const FString& Map, const FString& Options, FString& Error) override;
};

UCLASS()
class ACaretaker : public ACharacter
{
    GENERATED_BODY()
public:
    ACaretaker();
    UPROPERTY(EditDefaultsOnly, Category="Controls")
    float Reach = 260;
    UPROPERTY(EditDefaultsOnly, Category="Controls")
    float Sensitivity = 1.5f;
    UPROPERTY(EditDefaultsOnly, Category="Controls")
    FKey UseKey = EKeys::E;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& View) override;
    FName Focus() const;
    void Use();
    UPROPERTY() TObjectPtr<AMotelSite> Site;
    FString Notice;
    float NoticeEnd = 0;
    // The last notice that chimed and when, so one that comes back after being cut short stays quiet.
    FString Chimed;
    double ChimedAt = 0;
    static constexpr double ChimeAgain = 30;
    // A new motel level being announced, and the seconds it still has on screen (see ShiftHUD.cpp).
    FString LevelNotice;
    float LevelNoticeLeft = 0;
    bool Paused = false;
    // The result of the last save or load, shown on the pause screen.
    FString PauseNote;
    bool InventoryOpen = false;
    // Deliveries already announced to the player.
    int32 SeenDeliveries = 0;
    // Guest calls already announced to the player.
    int32 SeenCalls = 0;
    // Left-behind finds already shown, and the card for the newest one: which find and until when.
    int32 SeenFinds = 0;
    int32 RevealFind = INDEX_NONE;
    float RevealEnd = 0;
    // Chime is for news the game brings up by itself. Answers to the owner's own actions have their own sounds.
    void Announce(FString Text, float Seconds = 1.95f, bool Chime = true);
    void RefreshCarry();
    // Seconds of black left to clear after the opening cinematic is skipped.
    float SkipFade = 0;
    // The debug menu (DebugMenu.h), which the HUD draws and keeps ticking.
    FDebugMenu Debug;
    void TickDebug();
private:
    // The owner can't walk, look or reach during close-up work or the opening cinematic.
    bool Held() const;
    void SkipOpening();
    void ReplayOpening();
    // The debug menu's keys and mouse (DebugMenu.cpp). Knob is a place in FTuning::Knobs.
    void ToLobby();
    void StartTuning();
    void ToggleDebug();
    void CloseDebug();
    void PressDebug();
    void HoldDebug(int32 Way);
    void LetGoDebug();
    void UsualDebug();
    void RunDebug();
    void DebugChanged(int32 Knob);
    void DebugUp() { if(Debug.Open) Debug.Pick(Debug.Row - 1); }
    void DebugDown() { if(Debug.Open) Debug.Pick(Debug.Row + 1); }
    void DebugLess() { HoldDebug(-1); }
    void DebugMore() { HoldDebug(1); }
    void DebugWheel(const FInputActionValue& Value);
    // A number was changed and isn't on disk yet.
    bool bDebugChanged = false;
    // The cinematic shot drawn last, so each cut is a clean one.
    int32 LastShot = INDEX_NONE;
    void Forward(const FInputActionValue& Value);
    void Strafe(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void Grab();
    void ReleaseTool();
    void LeaveWork();
    void ToggleInventory();
    void Feedback(FString Result);
    // A delivery box held in front of the camera while carrying.
    UPROPERTY() TObjectPtr<USceneComponent> CarryRig;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> CarryStripe;
    UPROPERTY() TObjectPtr<class UTextRenderComponent> CarryLabel;
    UPROPERTY() TObjectPtr<class UMaterialInterface> CarryPaint;
    class UMaterialInstanceDynamic* Tint(FColor Color);
    void PauseDemo();
    void QuitDemo();
    void SaveDemo();
    void LoadDemo();
    void StartOverDemo();
    void StepSound();
    // Load and start over each need a second press, so one stray key never throws away play.
    bool ConfirmLoad = false;
    bool ConfirmStartOver = false;
    void RunCheck();
    int32 CheckStep = 0;
    int32 WaitChecks = 0;
    // The cash, day and reviews one step leaves for a later one to compare.
    int32 CheckNotes[3] = {};
    bool CheckOK = true;
    FTimerHandle CheckTimer;
    UPROPERTY() TObjectPtr<class UInputMappingContext> Mapping;
};

UCLASS()
class AShiftHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void DrawDebug(ACaretaker& P);
};



