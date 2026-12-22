#include "Repairs.h"
#include "MotelSite.h"
#include "MotelSound.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Things that break (Repairs.h): what the world shows for each fault, the owner's goes with the
// toolbox, and the night's chance of a new breakdown.
void AMotelSite::BuildRepairs()
{
    // A puddle on the floor in front of each room's vanity and a drop hanging from its tap, shown while
    // the tap drips. No collision, so they never block the aim dot or a walk.
    for(int32 I=0;I<MotelPlan::MaxRooms;++I)
    {
        USceneComponent* Group=Part(NewObject<USceneComponent>(this),{0,MotelPlan::RoomY(I),0});
        Box({398,68,1},{46,62,1.2},"6FB7D6",NAME_None,Group,Ball,false)->SetCastShadow(false);
        Box({412,92,1},{18,22,1.2},"6FB7D6",NAME_None,Group,Ball,false)->SetCastShadow(false);
        Box({462,68,108},{3,3,6},"8FD0EA",NAME_None,Group,Ball,false)->SetCastShadow(false);
        Group->SetVisibility(false,true);
        DripRigs[I]=Group;
    }
    // A grey service box on the sign's near post, with a yellow warning plate, is where the sign is
    // mended. It faces the parking lot and has no collision of its own.
    Box({-278,-414,112},{10,26,60},"8A9498",NAME_None,nullptr,nullptr,false);
    Box({-283.6,-414,124},{1,16,12},"F3C23A",NAME_None,nullptr,nullptr,false)->SetCastShadow(false);
    // A hidden panel in front of it takes the aim. It only answers the aim dot, and only while the sign
    // is broken, so the owner can always walk past it. A box can't be put down right against the
    // service box until the sign is mended.
    SignPanel=Box({-286,-414,112},{8,60,90},"164850","Sign");
    SignPanel->SetVisibility(false);
    SignPanel->SetCastShadow(false);
    SignPanel->SetCollisionResponseToAllChannels(ECR_Ignore);
    SignPanel->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    ShowRepairs();
}

void AMotelSite::ShowRepairs()
{
    for(int32 I=0;I<MotelPlan::MaxRooms;++I)
        if(DripRigs[I]) DripRigs[I]->SetVisibility(Repairs.IsBroken(FRepairs::TapOf(I)),true);
    if(SignLetters && !Repairs.IsBroken(Fault::Sign)) SignLetters->SetVisibility(true);
    if(SignPanel) SignPanel->SetCollisionEnabled(Repairs.IsBroken(Fault::Sign)?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    // The machines' OUT OF ORDER cards go back up while they are broken.
    ShowMachines();
    // The neon round the sign, once bought, goes dark with it.
    ShowWorks();
}

bool AMotelSite::TickSign(float Dt)
{
    if(!SignLetters || !Repairs.IsBroken(Fault::Sign)) return false;
    // Mostly lit, with a stutter and a longer blink, like a tired tube.
    SignClock+=Dt;
    const bool Lit=FMath::Fmod(SignClock,1.9f)<1.5f && FMath::Fmod(SignClock,.27f)<.2f;
    SignLetters->SetVisibility(Lit);
    return true;
}

FString AMotelSite::Mend(int32 Thing)
{
    const int32 Step=Repairs.NextStep(Thing);
    switch(Repairs.Fix(Thing,Register,Vending))
    {
    case FRepairs::EFix::Short:
        AMotelSound::Play(this,EMotelSound::Refused);
        return FString::Printf(TEXT("Parts cost $%d  /  You can spend $%d.%s"),FRepairs::Parts(Thing),Register.ProjectBudget(),*Register.ReserveWhy());
    case FRepairs::EFix::Working:
        AMotelSound::Play(this,EMotelSound::RepairTap);
        return Step?FString(FRepairs::StepLine(Thing,Step)):
            FString::Printf(TEXT("%s  /  $%d parts"),FRepairs::StepLine(Thing,0),FRepairs::Parts(Thing));
    case FRepairs::EFix::Mended:
        ShowMended(Thing);
        return FRepairs::StepLine(Thing,FRepairs::Steps-1);
    default: break;
    }
    return {};
}

void AMotelSite::ShowMended(int32 Thing)
{
    ShowRepairs();
    AMotelSound::PlayAt(this,EMotelSound::RepairDone,FHandyman::Facing(Thing)+FVector(0,0,100));
    // A mended sign can bring one more walk-in today: show them at the counter.
    if(Thing!=Fault::Sign || VisibleGuest==Register.Customer()) return;
    // The handyman can mend it while the owner is at the desk. A room picked for whoever stood there before
    // isn't a choice made for the new guest.
    Register.Selected=INDEX_NONE;
    Register.Note.Empty();
    if(Walking()) return;
    ShowCustomer();
    if(Hands.Task==Chore::Reception) GuestSpeaks();
}

void AMotelSite::RepairsNight()
{
    // The scripted playtest counts guests and sales, so nothing breaks during it.
    if(FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))) return;
    const int32 Thing=Repairs.Night(Register,Vending);
    if(Thing==INDEX_NONE) return;
    RepairNews=FString::Printf(TEXT("%s  /  %s"),*FRepairs::Broke(Thing),*FRepairs::Cost(Thing));
    ShowRepairs();
    SetActorTickEnabled(true);
}

FString AMotelSite::TakeRepairNews()
{
    FString Note=RepairNews;
    RepairNews.Empty();
    // Only a fresh breakdown clatters. A reminder after loading gets the usual chime.
    if(!Note.IsEmpty() && !Note.StartsWith(TEXT("Still broken"))) AMotelSound::Play(this,EMotelSound::Break);
    return Note;
}
