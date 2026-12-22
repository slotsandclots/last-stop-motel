#include "Handyman.h"
#include "MotelSite.h"
#include "MotelSound.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

// The handyman (Handyman.h): the figure that walks to whatever breaks, the comic extras they now and then
// leave behind, and the Staff page button.
void AMotelSite::BuildHandyman()
{
    // An orange work shirt, blue dungarees and a red cap, so the handyman never reads as a guest, the
    // housekeeper in teal or the clerk in burgundy.
    const int32 Mark=BuiltParts.Num();
    BuildStaffFigure(HandyRig,FHandyman::Home(),{TEXT("B9784F"),TEXT("6E5A4A"),TEXT("D9772B"),TEXT("35507A"),TEXT("35507A"),TEXT("B23A26")});
    // A wrench in the right hand.
    Box({8,0,-74},{4,4,26},TEXT("9AA7A6"),NAME_None,HandyRig.Arms[1],nullptr,false);
    Box({8,0,-88},{5,13,5},TEXT("9AA7A6"),NAME_None,HandyRig.Arms[1],nullptr,false);
    for(double Side:{-1.,1.}) Box({8,Side*5,-93},{5,3.5,7},TEXT("9AA7A6"),NAME_None,HandyRig.Arms[1],nullptr,false);
    DressFigure(HandyRig,TEXT("Handy"),Mark,true);
    HandyRig.Body->SetVisibility(false,true);
}

// One small prop for each thing that can break. None has collision, so they never block the aim dot or a walk.
void AMotelSite::BuildHandyExtras()
{
    for(int32 I=0;I<Fault::Count;++I)
    {
        const int32 Room=FRepairs::TapRoom(I);
        // A tap's prop is placed from its room's corner, the others from the motel's own middle.
        USceneComponent* Group=Part(NewObject<USceneComponent>(this),FVector(0,Room==INDEX_NONE?0.:MotelPlan::RoomY(Room),0));
        HandyExtras[I]=Group;
        auto Bit=[&](FVector P,FVector D,const TCHAR* Hex,UStaticMesh* Shape,double Roll)
        {
            UStaticMeshComponent* C=Box(P,D,Hex,NAME_None,Group,Shape,false);
            C->SetRelativeRotation(FRotator(0,0,Roll));
        };
        switch(I)
        {
        // Room 101: a rubber duck by the basin.
        case Fault::Tap:
            Bit({476,110,99.5},{13,11,9},TEXT("F7D23E"),Ball,0);
            Bit({472,110,106},{8,8,8},TEXT("F7D23E"),Ball,0);
            Bit({467,110,105.5},{4,4,2},TEXT("E8722A"),nullptr,0);
            break;
        // Room 102: a second tap beside the first. It does nothing.
        case Fault::Tap+1:
            Bit({480,104,103},{5,5,17},TEXT("D1DBD9"),Tube,0);
            Bit({472,104,111},{20,5,5},TEXT("D1DBD9"),nullptr,0);
            Bit({480,104,113.5},{7,7,4},TEXT("2E6FB0"),Ball,0);
            break;
        // Room 103: a paper umbrella on the tap.
        case Fault::Tap+2:
            Bit({476,68,128},{1.2,1.2,18},TEXT("F4E9D2"),nullptr,0);
            Bit({476,68,136},{20,20,7},TEXT("E8739A"),Ball,0);
            Bit({476,68,140},{3,3,3},TEXT("F7D23E"),Ball,0);
            break;
        // Room 104: a dinner bell on the counter.
        case Fault::Tap+3:
            Bit({478,107,96.5},{13,13,3},TEXT("8A5634"),Tube,0);
            Bit({478,107,101},{10,10,10},TEXT("E5B53A"),Ball,0);
            Bit({478,107,107},{3,3,3},TEXT("8A5634"),Ball,0);
            break;
        // The ice machine: a bobble hat, against the cold.
        case Fault::IceMachine:
            Bit({205,1883,154},{56,52,42},TEXT("C62D2D"),Ball,0);
            Bit({205,1883,153},{59,55,9},TEXT("F4E9D2"),Tube,0);
            Bit({205,1883,179},{14,14,14},TEXT("F4E9D2"),Ball,0);
            break;
        // The drinks machine: an old television aerial.
        case Fault::DrinksMachine:
            Bit({95,1885,182},{18,18,10},TEXT("2A2D31"),Ball,0);
            for(double Side:{-1.,1.})
            {
                Bit({95,1885+Side*10,204},{1.8,1.8,46},TEXT("A6B7B8"),nullptr,Side*24);
                Bit({95,1885+Side*19.5,225},{4,4,4},TEXT("B93F29"),Ball,0);
            }
            break;
        // The roadside sign: a weathervane, side on to the highway.
        case Fault::Sign:
            Bit({-264,-493,510},{4,4,66},TEXT("2A2D31"),nullptr,0);
            Bit({-264,-493,526},{3,66,3},TEXT("2A2D31"),nullptr,0);
            Bit({-264,-460,526},{3,13,13},TEXT("2A2D31"),nullptr,45);
            Bit({-264,-526,526},{3,10,16},TEXT("2A2D31"),nullptr,0);
            Bit({-264,-493,551},{7,28,20},TEXT("B93F29"),Ball,0);
            Bit({-264,-482,563},{6,11,11},TEXT("B93F29"),Ball,0);
            Bit({-264,-476,563},{3,6,3},TEXT("F7B451"),nullptr,0);
            Bit({-264,-507,559},{4,8,18},TEXT("1D8283"),Ball,20);
            break;
        // Room 105: racing stripes along the vanity's doors.
        case Fault::WingTap:
            Bit({430,68,27},{1,114,5},TEXT("C62D2D"),nullptr,0);
            Bit({430,68,19},{1,114,3},TEXT("FFF6DF"),nullptr,0);
            break;
        // Room 106: a tiny top hat on the tap.
        case Fault::WingTap+1:
            Bit({474,68,121},{15,15,1.5},TEXT("25202A"),Tube,0);
            Bit({474,68,127},{10,10,11},TEXT("25202A"),Tube,0);
            Bit({474,68,123.5},{10.6,10.6,2.5},TEXT("B93F29"),Tube,0);
            break;
        default: break;
        }
    }
    ShowHandyExtras();
}

void AMotelSite::ShowHandyExtras()
{
    for(int32 I=0;I<Fault::Count;++I)
        if(HandyExtras[I]) HandyExtras[I]->SetVisibility(Handyman.IsImproved(I),true);
}

void AMotelSite::ShowHandyman(bool Visible)
{
    if(!HandyRig.Body) return;
    HandyRoute.Reset();
    HandyGoal=INDEX_NONE;
    HandyExit=INDEX_NONE;
    HandyPace=0;
    const FVector Spot=FHandyman::Home();
    HandyRig.Body->SetRelativeLocationAndRotation(Spot,(FHandyman::Facing(INDEX_NONE)-Spot).Rotation());
    for(int32 J=0;J<2;++J)
    {
        HandyRig.Arms[J]->SetRelativeRotation(FRotator::ZeroRotator);
        HandyRig.Legs[J]->SetRelativeRotation(FRotator::ZeroRotator);
    }
    HandyRig.Body->SetVisibility(Visible,true);
}

bool AMotelSite::TickHandyman(float Dt)
{
    if(!Handyman.Hired() || !HandyRig.Body) return false;
    auto* Root=HandyRig.Body.Get();
    // The room the owner is in, and whether they are in a room or its doorway, so a door never shuts on them.
    const APlayerController* PC=GetWorld()->GetFirstPlayerController();
    const APawn* OwnerPawn=PC?PC->GetPawn():nullptr;
    const int32 OwnerRoom=OwnerPawn?InsideRoom(OwnerPawn->GetActorLocation()):INDEX_NONE;
    auto OwnerAt=[&](int32 I)
    {
        if(!OwnerPawn) return false;
        if(I==OwnerRoom) return true;
        const FVector P=GetActorTransform().InverseTransformPosition(OwnerPawn->GetActorLocation());
        return FMath::Abs(P.X)<=60 && FMath::Abs(P.Y-MotelPlan::DoorY(I))<104;
    };
    const bool There=HandyRoute.IsEmpty() && HandyGoal==Handyman.Thing;
    const float WorkRate=FHandyman::StepSeconds/FMath::Max(.1f,HandymanStepSeconds);
    const FHandyDeed Deed=Handyman.Work(Dt*WorkRate,Register,Vending,Repairs,Rooms,OwnerRoom,There);
    if(Deed.Mended!=INDEX_NONE)
    {
        ShowMended(Deed.Mended);
        if(Deed.Improved) ShowHandyExtras();
        HandyNews.Add(FHandyman::News(Deed));
    }
    const FVector Here=Root->GetRelativeLocation()*FVector(1,1,0);
    if(Handyman.Thing!=HandyGoal)
    {
        HandyGoal=Handyman.Thing;
        FHandyman::Path(Here,HandyGoal,HandyRoute);
        // Remember the room being left, so its door can be shut behind them.
        const int32 From=FHandyman::RoomAt(Here);
        if(From!=INDEX_NONE) HandyExit=From==FRepairs::TapRoom(HandyGoal)?INDEX_NONE:From;
    }
    if(HandyRoute.Num())
    {
        const FVector Pos=WalkStaff(HandyRig,HandyRoute,HandyPace,Dt);
        // Open the door of the room being entered or left. An occupied room's door only ever opens to let them
        // out, when a guest was given the room while they were in it.
        const int32 Entering=FRepairs::TapRoom(HandyGoal);
        for(int32 I=0;I<Register.Rooms();++I)
            if((I==Entering || I==HandyExit) && Pos.X>-110 && Pos.X<140 && FMath::Abs(Pos.Y-MotelPlan::DoorY(I))<95 &&
                !Doors[I].Open && (I==HandyExit || Rooms[I].State()!=ERoomState::Occupied))
                Doors[I].Open=true;
        // Shut the door behind them once they are out on the walkway, unless the owner is in that room.
        if(HandyExit!=INDEX_NONE && Pos.X<-60)
        {
            if(!OwnerAt(HandyExit)) Doors[HandyExit].Open=false;
            HandyExit=INDEX_NONE;
        }
        return true;
    }
    // Standing still: face the work, and turn the wrench while a repair is under way.
    const bool Busy=Handyman.State==EHandyState::Mending;
    const FRotator Turn=(FHandyman::Facing(HandyGoal)-FHandyman::Spot(HandyGoal)).Rotation();
    Root->SetRelativeLocationAndRotation(Here,FMath::RInterpConstantTo(Root->GetRelativeRotation(),Turn,Dt,300));
    const float PaceWas=HandyPace;
    HandyPace=Busy?HandyPace+Dt*7.f:0.f;
    // One tap for each full swing of the wrench.
    if(Busy && FFootfall::Landed(PaceWas*.5f,HandyPace*.5f)) AMotelSound::PlayAt(this,EMotelSound::RepairTap,Here+FVector(0,0,100));
    Animate(HandyRig,Busy?FName(TEXT("A_Fix")):HandyRig.Idle);
    for(int32 J=0;J<2;++J) HandyRig.Legs[J]->SetRelativeRotation(FRotator::ZeroRotator);
    HandyRig.Arms[0]->SetRelativeRotation(FRotator::ZeroRotator);
    HandyRig.Arms[1]->SetRelativeRotation(Busy?FRotator(-55+18*FMath::Sin(HandyPace),0,0):FRotator::ZeroRotator);
    return true;
}

FString AMotelSite::HandymanStatus() const
{
    return Handyman.Status(Repairs,HandyRoute.Num()>0);
}

FString AMotelSite::TakeHandymanNews()
{
    // One at a time, so two repairs finished during a close-up are both told.
    if(HandyNews.IsEmpty()) return {};
    const FString Note=HandyNews[0];
    HandyNews.RemoveAt(0);
    return Note;
}

void AMotelSite::HandymanClick()
{
    auto& S=Supplier;
    if(Handyman.Hired())
    {
        Handyman.LetGo();
        Register.Dismiss(Crew::Handyman);
        ShowHandyman(false);
        S.Note=(Register.Worked>>Crew::Handyman)&1?FString::Printf(TEXT("The handyman has gone home. Today's $%d is still paid tonight."),FHandyman::Wage):
            FString(TEXT("The handyman has gone home."));
        return;
    }
    if(!CanHireHandyman())
    {
        S.Note=TEXT("Hire a front desk clerk first. Repairs are the next job to hand over after the desk.");
        return;
    }
    const int32 Back=Register.BackPayOf(Crew::Handyman);
    if(!Register.Employ(Crew::Handyman))
    {
        S.Note=Back?FString::Printf(TEXT("Not enough cash. They're owed $%d back pay first, then today's $%d. You can spend $%d.%s"),
                Back,FHandyman::Wage,Register.ProjectBudget(),*Register.ReserveWhy()):
            FString::Printf(TEXT("Not enough cash. Today's $%d wage is kept in the till, and you can spend $%d."),
                FHandyman::Wage,Register.Spendable());
        return;
    }
    // A new handyman's dice start from the day and the till they walked in on, so no two motels are improved alike.
    if(!Handyman.Mends)
    {
        Handyman.Seed^=uint32(Register.Day)*2654435761u^uint32(Register.Books.Cash)*40503u;
        if(!Handyman.Seed) Handyman.Seed=FHandyman{}.Seed;
    }
    Handyman.Hire();
    ShowHandyman(true);
    SetActorTickEnabled(true);
    S.Note=Back?FString::Printf(TEXT("Hired, with $%d back pay settled. $%d is paid each time you end the night."),Back,FHandyman::Wage):
        FString::Printf(TEXT("Hired. $%d is paid each time you end the night. They mend whatever breaks from now on."),FHandyman::Wage);
}
