#include "MotelPoses.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"

namespace
{
    float Wrapped(float Seconds, const UAnimSequence* Clip)
    {
        const float Length=Clip?Clip->GetPlayLength():0.f;
        if(Length<=0.f) return 0.f;
        const float Rest=FMath::Fmod(Seconds,Length);
        return Rest<0.f?Rest+Length:Rest;
    }
}

void UMotelPoses::Play(UAnimSequence* Next,float Melt)
{
    if(Next==Clip) return;
    if(Next && Next==Last && Since<Over && Melt>0.f)
    {
        // Back to the clip it was still leaving: turn the melt around where it stands.
        Swap(Clip,Last);
        Swap(At,LastAt);
        LastRate=Rate;
        Since=Over-Since;
        return;
    }
    Last=Clip;
    LastAt=At;
    // A walk is moved along by the ground covered, so once left behind it holds its last pose.
    LastRate=Rate;
    Clip=Next;
    At=0.f;
    Since=0.f;
    Over=Last?Melt:0.f;
}

void UMotelPoses::NativeUpdateAnimation(float Dt)
{
    Super::NativeUpdateAnimation(Dt);
    // Let go here and not when the melt ends, because the pose thread may still be reading the clip then.
    if(Last && Since>=Over) Last=nullptr;
    At=Wrapped(At+Dt*Rate,Clip);
    if(!Last) return;
    LastAt=Wrapped(LastAt+Dt*LastRate,Last);
    Since+=Dt;
}

void FMotelPosesProxy::PreUpdate(UAnimInstance* Instance,float Dt)
{
    Super::PreUpdate(Instance,Dt);
    const UMotelPoses* Poses=CastChecked<UMotelPoses>(Instance);
    Clip=Poses->Clip;
    Last=Poses->Last;
    At=Poses->At;
    LastAt=Poses->LastAt;
    Share=Last && Poses->Over>0.f?FMath::SmoothStep(0.f,1.f,Poses->Since/Poses->Over):1.f;
}

bool FMotelPosesProxy::Evaluate(FPoseContext& Output)
{
    if(!Clip)
    {
        Output.ResetToRefPose();
        return true;
    }
    if(!Last || Share>=1.f)
    {
        FAnimationPoseData Pose(Output);
        Clip->GetAnimationPose(Pose,FAnimExtractContext(double(At),false));
        return true;
    }
    FPoseContext From(Output),To(Output);
    FAnimationPoseData FromPose(From),ToPose(To),Mixed(Output);
    Last->GetAnimationPose(FromPose,FAnimExtractContext(double(LastAt),false));
    Clip->GetAnimationPose(ToPose,FAnimExtractContext(double(At),false));
    FAnimationRuntime::BlendTwoPosesTogether(FromPose,ToPose,1.f-Share,Mixed);
    return true;
}
