#include "MotelSite.h"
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
    for(int32 I=0;I<4;++I)
    {
        USceneComponent* Group=Part(NewObject<USceneComponent>(this),{0,460.*I,0});
        Box({398,68,1},{46,62,1.2},"6FB7D6",NAME_None,Group,Ball,false)->SetCastShadow(false);
        Box({412,92,1},{18,22,1.2},"6FB7D6",NAME_None,Group,Ball,false)->SetCastShadow(false);
        Box({462,68,108},{3,3,6},"8FD0EA",NAME_None,Group,Ball,false)->SetCastShadow(false);
        Group->SetVisibility(false,true);
        DripRigs[I]=Group;
    }
    // The panel at the foot of the roadside sign, between its posts, takes the aim for mending it.
    // It only answers the aim dot, so the owner can still walk under the sign.
    UStaticMeshComponent* Panel=Box({-290,-493,120},{12,150,200},"164850","Sign");
    Panel->SetVisibility(false);
    Panel->SetCastShadow(false);
    Panel->SetCollisionResponseToAllChannels(ECR_Ignore);
    Panel->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    ShowRepairs();
}

void AMotelSite::ShowRepairs()
{
    for(int32 I=0;I<4;++I)
        if(DripRigs[I]) DripRigs[I]->SetVisibility(Repairs.IsBroken(Fault::Tap+I),true);
    if(SignLetters && !Repairs.IsBroken(Fault::Sign)) SignLetters->SetVisibility(true);
    // The machines' OUT OF ORDER cards go back up while they are broken.
    ShowMachines();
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
        return FString::Printf(TEXT("Parts cost $%d  /  You can spend $%d"),FRepairs::Parts(Thing),Register.Spendable());
    case FRepairs::EFix::Working:
        return Step?FString(FRepairs::StepLine(Thing,Step)):
            FString::Printf(TEXT("%s  /  $%d in parts"),FRepairs::StepLine(Thing,0),FRepairs::Parts(Thing));
    case FRepairs::EFix::Mended:
        ShowRepairs();
        return FRepairs::StepLine(Thing,FRepairs::Steps-1);
    default: break;
    }
    return {};
}

void AMotelSite::RepairsNight()
{
    // The scripted playtest counts guests and sales, so nothing breaks during it.
    if(FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))) return;
    const int32 Thing=Repairs.Night(Register,Vending);
    if(Thing==INDEX_NONE) return;
    RepairNews=FString::Printf(TEXT("%s  /  %s until it's mended"),*FRepairs::Broke(Thing),*FRepairs::Cost(Thing));
    ShowRepairs();
    SetActorTickEnabled(true);
}

FString AMotelSite::TakeRepairNews()
{
    FString Note=RepairNews;
    RepairNews.Empty();
    return Note;
}
