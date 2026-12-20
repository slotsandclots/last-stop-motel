#include "Staff.h"
#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

namespace
{
    // Dot waits in the lobby between jobs and leaves through its entrance, like the guests.
    const FVector StaffHome(300,-580,0);
    // Rounds the end of the front desk on the way to and from the entrance.
    const FVector DeskEnd(150,-560,0);
    const FVector LobbyInside(60,-381,0);
    const FVector LobbyOutside(-100,-381,0);
    double DoorY(int32 Room) { return 100.+460*Room; }
    // Where she works inside a room: between the doorway and the foot of the bed.
    FVector WorkSpot(int32 Room) { return {200,460.*Room+190,0}; }
}

// A help-wanted board above the waiting-corner sofa. The card states the wage before hiring.
void AMotelSite::BuildStaff()
{
    Box({491,-660,168},{6,132,92},"6B4330","Hire");
    Box({487.5,-660,168},{3,120,80},"C9A06A","Hire");
    Box({485.5,-660,158},{1.5,112,46},"FFF8E6","Hire");
    for(double Y:{-700.,-620.}) Box({485,Y,203},{2,6,6},"C2493C","Hire",nullptr,Ball);
    Label(TEXT("HELP WANTED"),{485,-660,196},12,"B93F29");
    HireCard=Label(FString::Printf(TEXT("Housekeeper  $%d a night"),FHousekeeper::Wage),{484.5,-660,158},6.5f,"3A2A24");
}

FString AMotelSite::ToggleHire()
{
    FHousekeeper& S=Staff;
    FTravelerRig& Rig=StaffRig;
    if(!S.Hired)
    {
        // Her first night's wage has to be covered, so hiring never sends the books straight into debt.
        if(Register.Books.Cash<FHousekeeper::Wage)
            return FString::Printf(TEXT("Need %s for her first night  /  you have %s"),
                *FLedger::Money(FHousekeeper::Wage),*FLedger::Money(Register.Books.Cash));
        S=FHousekeeper{};
        S.Hired=true;
        S.State=EStaffState::Idle;
        Register.Payroll=FHousekeeper::Wage;
        Rig.Body->SetRelativeLocationAndRotation(StaffHome,FRotator(0,180,0));
        Rig.Body->SetVisibility(true,true);
        HireCard->SetText(FText::FromString(FString::Printf(TEXT("Dot is on staff  $%d a night"),FHousekeeper::Wage)));
        SetActorTickEnabled(true);
        return FString::Printf(TEXT("Hired Dot  /  $%d a night, paid at each night's close"),FHousekeeper::Wage);
    }
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.0;
    if(Now>S.ConfirmUntil)
    {
        S.ConfirmUntil=Now+4.0;
        return FString::Printf(TEXT("Press again to let Dot go  /  saves $%d a night"),FHousekeeper::Wage);
    }
    // Letting her go mid-job leaves the room exactly as it was: she only changes a room when she finishes.
    if(S.Room!=INDEX_NONE) Doors[S.Room].Open=false;
    S=FHousekeeper{};
    Register.Payroll=0;
    Rig.Body->SetVisibility(false,true);
    HireCard->SetText(FText::FromString(FString::Printf(TEXT("Housekeeper  $%d a night"),FHousekeeper::Wage)));
    SetActorTickEnabled(true);
    return TEXT("Dot has finished her last shift  /  no more wages");
}

bool AMotelSite::PlayerWorkingIn(int32 Room) const
{
    return Working() && Hands.Room==Room && (Hands.Task&(Chore::Full|Chore::Repair));
}

// The job queue is the dirty rooms in order. She skips rooms that only need a repair (that is the
// owner's job) and the room the owner is working in, and names the product that stops her.
void AMotelSite::StaffPickJob()
{
    FHousekeeper& S=Staff;
    int32 Short=INDEX_NONE, ShortRoom=INDEX_NONE, Yielded=INDEX_NONE;
    for(int32 I=0;I<4;++I)
    {
        const FRoomTurnover& R=Rooms[I];
        if(R.State()!=ERoomState::Dirty || !(R.Needs(Chore::Full) || R.CanInspect())) continue;
        if(PlayerWorkingIn(I)) { Yielded=I; continue; }
        const int32 Missing=FHousekeeper::MissingFor(R,Store);
        if(Missing!=INDEX_NONE)
        {
            if(ShortRoom==INDEX_NONE) { Short=Missing; ShortRoom=I; }
            continue;
        }
        S.Room=I;
        S.State=EStaffState::ToRoom;
        S.Yielded=INDEX_NONE;
        S.Blocker.Empty();
        StaffWalk(true);
        return;
    }
    if(ShortRoom!=INDEX_NONE)
    {
        S.State=EStaffState::Blocked;
        S.Blocker=FString::Printf(TEXT("No %s left for %d"),
            *FString(FSupplyStock::Name(Short)).ToLower(),101+ShortRoom);
        return;
    }
    S.State=EStaffState::Idle;
    S.Yielded=Yielded;
}

void AMotelSite::StaffWalk(bool ToRoom)
{
    FHousekeeper& S=Staff;
    const double Y=DoorY(S.Room);
    S.Route.Reset();
    if(ToRoom)
        S.Route={DeskEnd,LobbyInside,LobbyOutside,{-100,Y,0},{130,Y,0},WorkSpot(S.Room)};
    else
        S.Route={{130,Y,0},{-100,Y,0},LobbyOutside,LobbyInside,DeskEnd,StaffHome};
    Doors[S.Room].Open=!ToRoom;
}

// The room was finished by someone else on her way over: retrace her steps home from wherever she is.
void AMotelSite::StaffTurnBack()
{
    FHousekeeper& S=Staff;
    S.State=EStaffState::Returning;
    S.Blocker.Empty();
    const int32 Left=S.Route.Num();
    if(Left<=2) { StaffWalk(false); return; }
    // Points still ahead on the way out map onto the same points in reverse on the way back.
    const FVector Back[]={LobbyOutside,LobbyInside,DeskEnd,StaffHome};
    S.Route.Reset();
    for(int32 I=Left-3;I<4;++I) S.Route.Add(Back[I]);
}

// Completes every chore she can stock from the shelf. A chore whose product has gone (the owner may
// have packed the last one meanwhile) is left undone and named, never marked done without supplies.
void AMotelSite::StaffFinishJob()
{
    FHousekeeper& S=Staff;
    const int32 I=S.Room;
    FRoomTurnover& R=Rooms[I];
    if(R.State()!=ERoomState::Dirty) return;
    R.Complete(Chore::Trash);
    int32 Short=INDEX_NONE;
    for(int32 Item=0;Item<3;++Item)
    {
        const uint8 Task=FHousekeeper::ChoreFor(Item);
        if(!R.Needs(Task)) continue;
        int32& From=Store.Rack[Item]?Store.Rack[Item]:Store.Cases[Item];
        if(!From) { if(Short==INDEX_NONE) Short=Item; continue; }
        --From;
        R.Complete(Task);
    }
    Partial[I]=FWorkProgress{};
    DisplayStock();
    if(Short!=INDEX_NONE)
        S.Note=FString::Printf(TEXT("Ran out of %s in %d"),*FString(FSupplyStock::Name(Short)).ToLower(),101+I);
    else if(R.Needs(Chore::Repair))
        S.Note=FString::Printf(TEXT("%d clean, lamp needs a bulb"),101+I);
    else
    {
        R.Inspect();
        ++S.RoomsDone;
        S.Note=FString::Printf(TEXT("Finished %d  /  ready"),101+I);
    }
    S.NoteUntil=GetWorld()?GetWorld()->GetTimeSeconds()+8.0:0.0;
    Refresh(I);
}

bool AMotelSite::TickStaff(float Dt)
{
    FHousekeeper& S=Staff;
    if(!S.Hired) return false;
    switch(S.State)
    {
    case EStaffState::Off:
        break;
    case EStaffState::Idle:
    case EStaffState::Blocked:
        StaffPickJob();
        break;
    case EStaffState::ToRoom:
        // The owner may have finished the room while she walked over.
        if(Rooms[S.Room].State()!=ERoomState::Dirty) { StaffTurnBack(); break; }
    {
        // Keys out a few steps before the door, as the guests do, once she turns along the walkway.
        const int32 Before=S.Route.Num();
        const bool Walking=StepFigure(StaffRig,S.Route,S.Pace,FHousekeeper::Speed,Dt);
        if(Before==3 && S.Route.Num()==2) Doors[S.Room].Open=true;
        if(!Walking)
        {
            S.State=EStaffState::Cleaning;
            S.Timer=FHousekeeper::CleanTime(Rooms[S.Room]);
            // The door stays propped open while she works, so the owner can see which room she is in.
            Doors[S.Room].Open=true;
        }
        break;
    }
    case EStaffState::Cleaning:
        // A gentle sway while she works, and she waits for the owner to step out of a close-up.
        StaffRig.Arms[0]->SetRelativeRotation(FRotator(-35+20*FMath::Sin(S.Timer*5),0,0));
        StaffRig.Arms[1]->SetRelativeRotation(FRotator(-35+20*FMath::Cos(S.Timer*5),0,0));
        S.Timer=FMath::Max(0.f,S.Timer-Dt);
        if(Rooms[S.Room].State()!=ERoomState::Dirty) { S.State=EStaffState::Returning; StaffWalk(false); break; }
        if(S.Timer<=0 && !PlayerWorkingIn(S.Room))
        {
            StaffFinishJob();
            S.State=EStaffState::Returning;
            StaffWalk(false);
        }
        break;
    case EStaffState::Returning:
    {
        // Shut the door once, as she steps back out onto the walkway.
        const int32 Before=S.Route.Num();
        const bool Walking=StepFigure(StaffRig,S.Route,S.Pace,FHousekeeper::Speed,Dt);
        if(Before==5 && S.Route.Num()==4) Doors[S.Room].Open=false;
        if(!Walking)
        {
            S.Room=INDEX_NONE;
            S.State=EStaffState::Idle;
            StaffPickJob();
        }
        break;
    }
    }
    return true;
}


FVector AMotelSite::StaffPosition() const
{
    return StaffRig.Body?StaffRig.Body->GetRelativeLocation():FVector::ZeroVector;
}

// Short enough for the HUD panel; the panel's label already names her.
FString AMotelSite::StaffStatus() const
{
    const FHousekeeper& S=Staff;
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.0;
    const bool Fresh=!S.Note.IsEmpty() && Now<S.NoteUntil;
    switch(S.State)
    {
    case EStaffState::Blocked: return S.Blocker;
    case EStaffState::ToRoom: return FString::Printf(TEXT("Heading to %d"),101+S.Room);
    case EStaffState::Cleaning: return FString::Printf(TEXT("Cleaning %d  /  %ds"),101+S.Room,FMath::CeilToInt(S.Timer));
    case EStaffState::Returning: return Fresh?S.Note:FString(TEXT("Heading back"));
    case EStaffState::Idle:
        if(Fresh) return S.Note;
        if(S.Yielded!=INDEX_NONE) return FString::Printf(TEXT("Leaving %d to you"),101+S.Yielded);
        return TEXT("Free, no rooms to clean");
    default: return {};
    }
}
