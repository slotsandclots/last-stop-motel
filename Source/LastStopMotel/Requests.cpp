#include "MotelSite.h"
#include "MotelSound.h"
#include "Engine/World.h"
#include "TimerManager.h"

// Guests may call the desk once during their stay: they ask for towels (handed over at their door)
// or a wake-up call (booked by clicking their row at the reception desk).

void AMotelSite::QueueAsk(int32 I)
{
    if(I<0 || I>=MotelPlan::MaxRooms || !GetWorld()) return;
    const FStay& S=Register.Stays[I];
    if(S.Visitor==INDEX_NONE || S.Ask==GuestAsk::None || S.AskState!=EAskState::Quiet || S.Night!=Register.Day) return;
    AskAt[I]=GetWorld()->GetTimeSeconds()+AskSeconds;
    ScheduleAsks();
}

void AMotelSite::ScheduleAsks()
{
    auto& Timers=GetWorldTimerManager();
    double Soonest=0;
    for(double At:AskAt)
        if(At>0 && (Soonest==0 || At<Soonest)) Soonest=At;
    if(Soonest==0) { Timers.ClearTimer(AskTimer); return; }
    Timers.SetTimer(AskTimer,this,&AMotelSite::RaiseAsks,FMath::Max(.05f,float(Soonest-GetWorld()->GetTimeSeconds())),false);
}

void AMotelSite::RaiseAsks()
{
    const int32 Rang=Calls;
    const double Now=GetWorld()->GetTimeSeconds();
    for(int32 I=0;I<MotelPlan::MaxRooms;++I)
    {
        if(AskAt[I]<=0 || AskAt[I]>Now+.01) continue;
        AskAt[I]=0;
        if(Register.Raise(I))
        {
            ++Calls;
            LastCall=I;
        }
    }
    // The phone on the front desk, loud enough to hear from the far rooms.
    if(Calls!=Rang) AMotelSound::PlayAt(this,EMotelSound::Phone,{230,-270+FReception::DeskShift,115});
    ScheduleAsks();
}

void AMotelSite::ClearAsks()
{
    for(double& At:AskAt) At=0;
    if(GetWorld()) GetWorldTimerManager().ClearTimer(AskTimer);
}

FString AMotelSite::CallText() const
{
    if(LastCall==INDEX_NONE) return {};
    const FStay& S=Register.Stays[LastCall];
    return S.Ask==GuestAsk::Towels?FString::Printf(TEXT("Room %d called  /  Extra towels, please"),101+LastCall):
        FString::Printf(TEXT("Room %d called  /  A wake-up call, please"),101+LastCall);
}
