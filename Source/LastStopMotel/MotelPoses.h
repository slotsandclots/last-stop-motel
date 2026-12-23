#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "MotelPoses.generated.h"

class UAnimSequence;

// Hands the two clips to the thread that works out poses.
USTRUCT()
struct FMotelPosesProxy : public FAnimInstanceProxy
{
    GENERATED_BODY()
    FMotelPosesProxy() = default;
    explicit FMotelPosesProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
    virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override;
    virtual bool Evaluate(FPoseContext& Output) override;

private:
    TObjectPtr<UAnimSequence> Clip;
    TObjectPtr<UAnimSequence> Last;
    float At = 0;
    float LastAt = 0;
    float Share = 1;
};

// Plays one clip at a time, and melts each into the next instead of snapping to it. Used for every character
// (AMotelSite::Animate), with no animation blueprint.
UCLASS(Transient, NotBlueprintable)
class UMotelPoses : public UAnimInstance
{
    GENERATED_BODY()
public:
    // Starts a looping clip. Melt is how long the change takes, in seconds.
    void Play(UAnimSequence* Next, float Melt);
    // How fast the clip runs. 0 leaves it to SetAt.
    float Rate = 1;
    void SetAt(float Seconds) { At = Seconds; }
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FMotelPosesProxy(this); }

private:
    friend struct FMotelPosesProxy;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Clip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Last;
    float At = 0;
    float LastAt = 0;
    float LastRate = 1;
    float Since = 0;
    float Over = 0;
};
