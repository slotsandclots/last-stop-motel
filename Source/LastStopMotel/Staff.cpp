#include "Staff.h"
#include "MotelSite.h"
#include "LobbyWay.h"
#include "MotelSound.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
    // The housekeeper waits beside the cleaning cart spot, clear of the shelf and the desk walkway.
    const FVector Home(300,-680,0);
    // Lobby side of the entrance and the walkway in front of the rooms, clear of a guest at the front desk.
    const FVector LobbyDoor=FLobbyWay::DoorIn();
    const FVector Outside=FLobbyWay::DoorOut();
    double DoorY(int32 Room) { return MotelPlan::DoorY(Room); }
    // Inside a room, between the door and the foot of the bed.
    FVector WorkSpot(int32 Room) { return {190,MotelPlan::RoomY(Room)+170,0}; }
    FRotator WorkFacing(int32 Room) { return (FVector(368,MotelPlan::RoomY(Room)+317,0)-WorkSpot(Room)).Rotation(); }
    // Which room a point lies in, or INDEX_NONE for the lobby and the walkway outside.
    // The housekeeper only ever stands in the lobby, on the walkway or in a room, never in the drinks corner.
    int32 RoomAt(const FVector& P) { return P.X>-40 ? MotelPlan::RoomAtY(P.Y) : INDEX_NONE; }
    const TCHAR* Doing(uint8 Task)
    {
        return Task==Chore::Trash?TEXT("Clearing trash"):Task==Chore::Bed?TEXT("Changing linens"):
            Task==Chore::Sink?TEXT("Scrubbing the vanity"):TEXT("Setting out towels");
    }
}

void AMotelSite::BuildStaffFigure(FTravelerRig& Rig,const FVector& Spot,const FStaffLook& Look)
{
    const FString Skin=Look.Skin, Hair=Look.Hair, Tunic=Look.Top, Trousers=Look.Trousers, Apron=Look.Apron, Cap=Look.Cap;
    auto* Body=Part(NewObject<USceneComponent>(this),Spot);
    Rig.Body=Body;
    auto Round=[&](FVector P,FVector D,FString Tint,USceneComponent* Parent=nullptr)
    {
        return Box(P,D,Tint,NAME_None,Parent?Parent:Body,Ball,false);
    };
    auto Trim=[&](FVector P,FVector D,FString Tint,USceneComponent* Parent=nullptr)
    {
        return Box(P,D,Tint,NAME_None,Parent?Parent:Body,nullptr,false);
    };
    // Work clothes with an apron and a cap, so staff never read as guests.
    Round({0,0,111},{34,50,68},Tunic);
    Round({0,0,89},{31,45,31},Trousers);
    Trim({16.5,0,104},{2,32,44},Apron);
    Trim({16.5,0,127},{1.5,20,3},Apron);
    Trim({17.6,-10,124},{1,9,4},"FFF1CA");
    Round({0,0,140},{18,19,25},Skin);
    Round({0,0,157},{36,40,44},Skin);
    Round({-5,0,166},{36,43,30},Hair);
    Round({-14,0,155},{20,40,34},Hair);
    Round({-1,0,175},{36,41,15},Cap);
    Trim({15,0,171},{16,32,3},Cap);
    for(int32 J=0;J<2;++J)
    {
        const double Side=J?1.:-1.;
        Round({1,19*Side,154},{7,5,10},Skin);
        Round({16.4,Side*7.3,157},{3.8,4.6,6.1},"25202A");
        Round({18.2,Side*7.3-.4,158.1},{.9,1.4,1.5},"FFF8DC");
        auto* Leg=Part(NewObject<USceneComponent>(this),{0,Side*10,86},Body);
        Rig.Legs[J]=Leg;
        Round({0,0,-21},{20,20,54},Trousers,Leg);
        Round({-.5,0,-57},{16,16,51},Trousers,Leg);
        Round({5,0,-79},{29,17,14},"2B2B2E",Leg);
        auto* Arm=Part(NewObject<USceneComponent>(this),{0,Side*23,130},Body);
        Rig.Arms[J]=Arm;
        Round({0,0,-15},{17,16,44},Tunic,Arm);
        Round({2,0,-41},{14,14,36},Skin,Arm)->SetRelativeRotation({12,0,0});
        Round({6,0,-60},{12,11,17},Skin,Arm);
    }
    Round({18,0,152},{6,5,5},Skin);
    Round({15.65,0,146.3},{2,5,1.5},"783B34");
    Body->SetVisibility(false,true);
}

void AMotelSite::BuildKeeper()
{
    // Teal tunic with a cream apron and a gold cap.
    const int32 Mark=BuiltParts.Num();
    BuildStaffFigure(KeeperRig,Home,{TEXT("C98B62"),TEXT("3A2A25"),TEXT("1F6E73"),TEXT("2A3A44"),TEXT("F4E9D2"),TEXT("D9A13B")});
    // A spray bottle in the right hand.
    Box({8,0,-72},{7,7,17},"278C9A",NAME_None,KeeperRig.Arms[1],Tube,false);
    Box({8,0,-62},{4,4,5},"F5CC6A",NAME_None,KeeperRig.Arms[1],Tube,false);
    DressFigure(KeeperRig,TEXT("Dot"),Mark,true);
    KeeperRig.Body->SetVisibility(false,true);
}

FVector AMotelSite::WalkStaff(FTravelerRig& Rig,TArray<FVector>& Path,float& Steps,float Dt)
{
    auto* Root=Rig.Body.Get();
    const FVector Here=Root->GetRelativeLocation()*FVector(1,1,0);
    if(Path.IsEmpty()) return Here;
    const FVector Dir=Path[0]-Here;
    const FRotator Facing=FMath::RInterpConstantTo(Root->GetRelativeRotation(),Dir.Rotation(),Dt,440);
    const bool Turning=FMath::Abs(FRotator::NormalizeAxis(Dir.Rotation().Yaw-Facing.Yaw))>45;
    const float Travel=Turning?0.f:210.f*FFeel::StaffWalk/100.f*Dt;
    const FVector Pos=Here+Dir.GetClampedToMaxSize(Travel);
    const float StepsWas=Steps;
    Steps+=Travel*UE_PI/79.f;
    AMotelSound::Walk(this,StepsWas,Steps,Pos);
    Root->SetRelativeLocationAndRotation(Pos+FVector(0,0,Rig.Mesh?0.:2*FMath::Abs(FMath::Sin(Steps))),Facing);
    AMotelSite::Stride(Rig,Steps*79.f/UE_PI);
    for(int32 J=0;J<2;++J)
    {
        const float Swing=(J?1.f:-1.f)*FMath::Sin(Steps);
        Rig.Legs[J]->SetRelativeRotation(FRotator(26*Swing,0,0));
        Rig.Arms[J]->SetRelativeRotation(FRotator(-Swing*16,0,0));
    }
    if(Pos.Equals(Path[0],.1)) Path.RemoveAt(0);
    return Pos;
}

void AMotelSite::ShowKeeper(bool Visible)
{
    if(!KeeperRig.Body) return;
    KeeperRoute.Reset();
    KeeperGoal=INDEX_NONE;
    KeeperExit=INDEX_NONE;
    KeeperPace=0;
    KeeperRig.Body->SetRelativeLocationAndRotation(Home,FRotator(0,120,0));
    for(int32 J=0;J<2;++J)
    {
        KeeperRig.Arms[J]->SetRelativeRotation(FRotator::ZeroRotator);
        KeeperRig.Legs[J]->SetRelativeRotation(FRotator::ZeroRotator);
    }
    KeeperRig.Body->SetVisibility(Visible,true);
}

FVector AMotelSite::KeeperSpot() const
{
    return KeeperRig.Body?KeeperRig.Body->GetRelativeLocation()*FVector(1,1,0):Home;
}

void AMotelSite::RouteKeeper(int32 Goal)
{
    KeeperGoal=Goal;
    KeeperRoute.Reset();
    KeeperExit=INDEX_NONE;
    const FVector Here=KeeperSpot();
    const int32 From=RoomAt(Here);
    const bool InLobby=From==INDEX_NONE && Here.X>-40;
    // Out of the current room or the lobby to the walkway, along it, then in through the right door.
    if(From!=INDEX_NONE)
    {
        if(From==Goal) { KeeperRoute.Add(WorkSpot(Goal)); return; }
        KeeperExit=From;
        KeeperRoute.Add({130,DoorY(From),0});
        KeeperRoute.Add({-100,DoorY(From),0});
    }
    else if(InLobby)
    {
        if(Goal==INDEX_NONE) { KeeperRoute.Add(Home); return; }
        KeeperRoute.Add(LobbyDoor);
        KeeperRoute.Add(Outside);
    }
    if(Goal==INDEX_NONE)
    {
        KeeperRoute.Add(Outside);
        KeeperRoute.Add(LobbyDoor);
        KeeperRoute.Add(Home);
        return;
    }
    KeeperRoute.Add({-100,DoorY(Goal),0});
    KeeperRoute.Add({130,DoorY(Goal),0});
    KeeperRoute.Add(WorkSpot(Goal));
}

bool AMotelSite::TickStaff(float Dt)
{
    if(!Staff.Hired() || !KeeperRig.Body) return false;
    auto* Root=KeeperRig.Body.Get();
    // The owner's own chore, so the housekeeper never finishes the one in their hands.
    const bool OwnerChore=Hands.Task && (Hands.Task&~Chore::Full)==0;
    const int32 Before=Staff.Room;
    const bool There=KeeperRoute.IsEmpty() && KeeperGoal==Staff.Room;
    // The room the owner is standing in, or working in up close.
    int32 OwnerRoom=OwnerChore?Hands.Room:INDEX_NONE;
    if(OwnerRoom==INDEX_NONE)
        if(const APlayerController* PC=GetWorld()->GetFirstPlayerController())
            if(const APawn* OwnerPawn=PC->GetPawn()) OwnerRoom=InsideRoom(OwnerPawn->GetActorLocation());
    const int32 Readied=Staff.Turned;
    // What each room still needed, so anything the housekeeper turns up goes to the lost and found too.
    const int32 Open=Register.Rooms();
    uint8 LeftBefore[MotelPlan::MaxRooms];
    bool DirtyBefore[MotelPlan::MaxRooms];
    for(int32 I=0;I<Open;++I) { LeftBefore[I]=Rooms[I].Left(); DirtyBefore[I]=Rooms[I].State()==ERoomState::Dirty; }
    const float WorkRate=FHousekeeper::ChoreSeconds/FMath::Max(.1f,StaffChoreSeconds);
    // A waiting regular's room is the next one the housekeeper starts.
    Staff.Prefer=Regulars.RoomToReady(Register,Rooms);
    // Then a room that suits a waiting VIP.
    if(Staff.Prefer==INDEX_NONE) Staff.Prefer=FVips::RoomToReady(Register,Rooms);
    const EStaffState StateWas=Staff.State;
    if(Staff.Work(Dt*WorkRate,Rooms,Open,Store,OwnerRoom,OwnerChore?Hands.Task:0,There))
    {
        if(Before!=INDEX_NONE) Refresh(Before);
        DisplayStock();
    }
    for(int32 I=0;I<Open;++I)
    {
        if(!DirtyBefore[I]) continue;
        const uint8 Finished=uint8(LeftBefore[I]&~Rooms[I].Left());
        for(uint8 Job:{Chore::Trash,Chore::Bed}) if(Finished&Job) RevealFind(I,Job);
        if(Rooms[I].Available())
        {
            RevealFind(I,0);
            AMotelSound::PlayAt(this,EMotelSound::Inspected,{0,MotelPlan::DoorY(I),130});
        }
    }
    // The housekeeper has run out of something.
    if(Staff.State==EStaffState::Blocked && StateWas!=EStaffState::Blocked) AMotelSound::Play(this,EMotelSound::LowStock);
    Register.StaffRooms+=Staff.Turned-Readied;
    if(Staff.Room!=KeeperGoal) RouteKeeper(Staff.Room);

    const FVector Here=Root->GetRelativeLocation()*FVector(1,1,0);
    if(KeeperRoute.Num())
    {
        const FVector Pos=WalkStaff(KeeperRig,KeeperRoute,KeeperPace,Dt);
        // Open the door of the room being entered or left, as the guests do. Doors passed on the walkway stay shut.
        for(int32 I=0;I<Open;++I)
            if((I==KeeperGoal || I==RoomAt(Pos)) && Pos.X>-110 && Pos.X<140 && FMath::Abs(Pos.Y-DoorY(I))<95 &&
                !Doors[I].Open && Rooms[I].State()!=ERoomState::Occupied)
                Doors[I].Open=true;
        // Shut the door behind them once they are out on the walkway, unless the owner is in that room.
        if(KeeperExit!=INDEX_NONE && Pos.X<-60)
        {
            if(KeeperExit!=OwnerRoom) Doors[KeeperExit].Open=false;
            KeeperExit=INDEX_NONE;
        }
        return true;
    }
    // Standing still: face the work, and scrub with the right arm while a chore is under way.
    const bool Busy=Staff.State==EStaffState::Cleaning && Staff.Room!=INDEX_NONE;
    const FRotator Goal=Staff.Room==INDEX_NONE?FRotator(0,120,0):WorkFacing(Staff.Room);
    Root->SetRelativeLocationAndRotation(Here,FMath::RInterpConstantTo(Root->GetRelativeRotation(),Goal,Dt,300));
    KeeperPace=Busy?KeeperPace+Dt*7.f:0.f;
    Animate(KeeperRig,Busy?FName(TEXT("A_Clean")):KeeperRig.Idle);
    for(int32 J=0;J<2;++J) KeeperRig.Legs[J]->SetRelativeRotation(FRotator::ZeroRotator);
    KeeperRig.Arms[0]->SetRelativeRotation(FRotator::ZeroRotator);
    KeeperRig.Arms[1]->SetRelativeRotation(Busy?FRotator(-55+18*FMath::Sin(KeeperPace),0,0):FRotator::ZeroRotator);
    return true;
}

FString AMotelSite::StaffStatus() const
{
    const FHousekeeper& K=Staff;
    switch(K.State)
    {
    case EStaffState::Off: return TEXT("Not hired");
    case EStaffState::Idle:
        return KeeperRoute.Num()?TEXT("Walking back to the lobby"):TEXT("Waiting in the lobby for a room to clean");
    case EStaffState::Walking:
        return K.Room==INDEX_NONE?FString(TEXT("Walking back to the lobby")):FString::Printf(TEXT("Walking to Room %d"),101+K.Room);
    case EStaffState::Blocked:
        return FString::Printf(TEXT("Room %d  /  Out of %s"),101+K.Room,*FString(FSupplyStock::Name(K.Missing)).ToLower());
    default: break;
    }
    if(K.Room==INDEX_NONE) return TEXT("Walking back to the lobby");
    if(Rooms[K.Room].CanInspect()) return FString::Printf(TEXT("Room %d  /  Final inspection"),101+K.Room);
    if(!K.Task) return FString::Printf(TEXT("Room %d  /  Waiting for you to finish"),101+K.Room);
    return FString::Printf(TEXT("Room %d  /  %s"),101+K.Room,Doing(K.Task));
}

void AMotelSite::StaffClick()
{
    auto& S=Supplier;
    if(Staff.Hired())
    {
        Staff.LetGo();
        Register.Dismiss(Crew::Housekeeper);
        ShowKeeper(false);
        S.Note=(Register.Worked>>Crew::Housekeeper)&1?FString::Printf(TEXT("The housekeeper has gone home. Today's $%d is still paid tonight."),FHousekeeper::Wage):
            FString(TEXT("The housekeeper has gone home."));
        return;
    }
    if(!OwnerInspections)
    {
        S.Note=TEXT("Turn over one room yourself first, so you know the job you're handing over.");
        return;
    }
    if(!Register.Employ(Crew::Housekeeper))
    {
        S.Note=FString::Printf(TEXT("Not enough cash. Today's $%d wage is kept in the till, and you can spend $%d."),
            FHousekeeper::Wage,Register.Spendable());
        return;
    }
    Staff.Hire();
    ShowKeeper(true);
    SetActorTickEnabled(true);
    S.Note=FString::Printf(TEXT("Hired. $%d is paid each time you end the night. They start on the next dirty room."),FHousekeeper::Wage);
}
