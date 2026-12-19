#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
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
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& View) override;
    FName Focus() const;
    void Use();
    UPROPERTY() TObjectPtr<AMotelSite> Site;
    FString Notice;
    float NoticeEnd = 0;
    bool Paused = false;
    bool InventoryOpen = false;
private:
    void Forward(const FInputActionValue& Value);
    void Strafe(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void Grab();
    void ReleaseTool();
    void LeaveWork();
    void ToggleInventory();
    void Order();
    void Feedback(FString Result);
    void PauseDemo();
    void QuitDemo();
    void RunCheck();
    int32 CheckStep = 0;
    int32 WaitChecks = 0;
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
};



