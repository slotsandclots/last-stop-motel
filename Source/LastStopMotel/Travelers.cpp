#include "MotelSite.h"
#include "LobbyWay.h"
#include "MotelSound.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
    // Guests wait in front of the counter, in line with the lobby entrance.
    const FVector Counter=FLobbyWay::Guest();
}

void AMotelSite::BuildGuests()
{
    for(int32 I=0;I<GuestFigures;++I)
    {
        auto& Rig=Figures[I];
        const FTraveler& Data=FReception::Profile(I);
        const int32 Mark=BuiltParts.Num();
        const FString Skin=Data.Skin, Hair=Data.Hair, Coat=Data.Coat;
        // The regulars: Dale (9) in a trucker cap, Vern (10) in glasses, Dot (11) with long grey hair and glasses.
        const bool LongHair=I==0 || I==2 || I==4 || I==8 || I==11;
        const bool Specs=I==1 || I==4 || I==5 || I==6 || I==10 || I==11;
        auto* Body=Part(NewObject<USceneComponent>(this),Counter);
        Rig.Body=Body;
        auto Round=[&](FVector P,FVector D,FString Tint,USceneComponent* Parent=nullptr)
        {
            return Box(P,D,Tint,NAME_None,Parent?Parent:Body,Ball,false);
        };
        auto Trim=[&](FVector P,FVector D,FString Tint,USceneComponent* Parent=nullptr)
        {
            return Box(P,D,Tint,NAME_None,Parent?Parent:Body,nullptr,false);
        };
        // Soft shapes and large features keep faces legible across the counter.
        Round({0,0,111},{34,50,68},Coat);
        Round({0,0,89},{31,45,31},"303D4C");
        Round({0,0,140},{18,19,25},Skin);
        Round({0,0,157},{36,40,44},Skin);
        Round({-4,0,169},{37,44,29},Hair);
        Round({-12,0,157},{22,42,38},Hair);
        if(LongHair)
        {
            Round({-15,0,145},{20,45,50},Hair);
            Round({-16,4,176},{24,22,22},Hair);
        }
        if(I==2)
            for(int32 J=-3;J<=3;++J)
                Round({0,6.*J,177.-J*J*.8},{22,16,16},Hair);
        Round({10,-7,172},{15,26,13},Hair)->SetRelativeRotation({0,0,18});
        Round({9,12,170},{14,16,14},Hair);
        if(I==3)
        {
            Round({0,0,177},{43,47,21},"925134");
            Round({16,0,171},{38,48,3},"AF6C3F");
        }
        // The birdwatcher's sun hat and the accordionist's flat cap.
        if(I==6)
        {
            Round({0,0,178},{40,44,18},"D8C79A");
            Round({0,0,172},{62,66,3},"C9B683");
        }
        if(I==7)
        {
            Round({-2,0,178},{40,44,13},"3A3F45");
            Round({17,0,174},{20,34,3},"2B2F34");
        }
        if(I==1 || I==5 || I==7 || I==9)
        {
            Round({2,0,140},{26,31,13},Hair);
        }
        if(I==9)
        {
            // Trucker cap: a crown and a bill out over the eyes.
            Round({-1,0,178},{41,45,19},"2F5D8A");
            Trim({22,0,172},{20,26,3},"2F5D8A");
        }
        for(int J=0;J<2;++J)
        {
            const double Side=J?1.:-1.;
            Round({1,19*Side,154},{7,5,10},Skin);
            if(LongHair) Round({1,20*Side,149},{3,3,4},"F1BD5D");
            Round({1,Side*17,163},{14,9,LongHair?35.:20.},Hair);
            Round({16.4,Side*7.3,157},{3.8,4.6,6.1},"25202A");
            Round({18.2,Side*7.3-.4,158.1},{.9,1.4,1.5},"FFF8DC");
            Round({15.75,Side*7.8,163},{2.9,8.6,1.65},Hair)->SetRelativeRotation({0,0,Side*9});
            if(Specs)
            {
                for(int K=0;K<16;++K)
                {
                    const float T=K*UE_PI/8;
                    Trim({19,Side*8+FMath::Cos(T)*6.6,157+FMath::Sin(T)*6.1},{1.15,1.25,2.95},"3D2D2B")
                        ->SetRelativeRotation(FRotator(0,0,-T*180/UE_PI));
                }
                Trim({9,16*Side,157},{21,1,1.2},"3D2D2B");
            }
            Round({15.55,Side*3.2,146.75},{1.8,4.6,1.1},"723C36")->SetRelativeRotation({0,0,-Side*15});
            // Jacket collar, pockets and straps.
            Round({9,Side*9,134},{10,12,22},I==0?"E3B47B":Coat)->SetRelativeRotation({0,0,-Side*35});
            Trim({15,Side*10,115},{1.3,9,2.3},"E3B47B");
            auto* Leg=Part(NewObject<USceneComponent>(this),{0,Side*10,86},Body);
            Rig.Legs[J]=Leg;
            Round({0,0,-21},{20,20,54},"354455",Leg);
            Round({-.5,0,-57},{16,16,51},"303C4D",Leg);
            Round({5,0,-79},{29,17,14},"452F28",Leg);
            Trim({5,0,-84},{26,15,3},"C9A37A",Leg);
            auto* Arm=Part(NewObject<USceneComponent>(this),{0,Side*23,130},Body);
            Rig.Arms[J]=Arm;
            Round({0,0,-15},{17,16,44},Coat,Arm);
            Round({2,0,-41},{14,14,36},Coat,Arm)->SetRelativeRotation({12,0,0});
            Round({6,0,-60},{12,11,17},Skin,Arm);
            if(J==1)
            {
                for(double X:{-2.,14.}) Trim({X,4,-71},{2,3,18},"4C3930",Arm);
                Trim({6,4,-63},{19,4,4},"4C3930",Arm);
                Trim({6,5,-94},{48,17,34},"904D30",Arm);
                for(double X:{-9.,21.}) Trim({X,5,-94},{4,18,35},"D29450",Arm);
            }
        }
        if(Specs) Trim({19,0,158},{1,4,1.2},"3D2D2B");
        Round({18,0,152},{6,5,5},Skin);
        Round({15.65,0,146.3},{2,5,1.5},"783B34");
        Trim({16.4,0,113},{1.8,2,39},"FAD896");
        for(double Z:{103.,116.,129.}) Round({17.7,0,Z},{2,2,2},"614536");
        Rig.Hit=Trim({0,0,111},{46,61,144},Coat);
        Rig.Hit->SetHiddenInGame(true);
        Rig.Hit->SetCastShadow(false);
        Rig.Hit->ComponentTags.Add("Desk");
        Rig.Hit->SetCollisionResponseToAllChannels(ECR_Ignore);
        Rig.Hit->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        DressFigure(Rig,GuestLook(I),Mark,false);
        Body->SetVisibility(false,true);
    }
}

void AMotelSite::ShowCustomer()
{
    const int32 Before=VisibleGuest;
    if(VisibleGuest!=INDEX_NONE)
    {
        Figures[VisibleGuest].Body->SetVisibility(false,true);
        Figures[VisibleGuest].Hit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    VisibleGuest=Register.Customer();
    // Nobody speaks with the last guest's voice.
    if(VisibleGuest!=Before) AMotelSound::ForgetLine(this,true);
    if(VisibleGuest==INDEX_NONE) return;
    // Someone new at the counter rings the bell. Someone notable gets a little more.
    if(VisibleGuest!=Before)
    {
        if(VisibleGuest==Register.Vip) AMotelSound::Play(this,EMotelSound::VipArrival);
        else AMotelSound::PlayAt(this,EMotelSound::DeskBell,Counter+FVector(80,0,110));
    }
    auto& Rig=Figures[VisibleGuest];
    Rig.Body->SetRelativeLocationAndRotation(Counter,FRotator::ZeroRotator);
    for(int J=0;J<2;++J)
    {
        Rig.Arms[J]->SetRelativeRotation(FRotator::ZeroRotator);
        Rig.Legs[J]->SetRelativeRotation(FRotator::ZeroRotator);
    }
    Rig.Body->SetVisibility(true,true);
    Rig.Hit->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    if(VisibleGuest!=Before) GuestQuiet=1.f;
    // Someone in the middle of a line keeps talking (TickFaces).
    if(VisibleGuest!=Before || Rig.Playing!=FName(TEXT("A_Talk"))) Animate(Rig,Rig.Idle);
    bGuestTurning=false;
    // Keeps the site ticking while someone waits, so they can follow the player with a turn.
    if(Rig.Mesh && HasActorBegunPlay()) SetActorTickEnabled(true);
}

bool AMotelSite::FacePlayer(float Dt)
{
    if(VisibleGuest==INDEX_NONE || Walking()) return false;
    auto& Rig=Figures[VisibleGuest];
    if(!Rig.Mesh) return false;
    const APlayerController* PC=GetWorld()->GetFirstPlayerController();
    const APawn* Player=PC?PC->GetPawn():nullptr;
    if(!Player) return true;
    const FVector To=GetActorTransform().InverseTransformPosition(Player->GetActorLocation())-Rig.Body->GetRelativeLocation();
    // Only as far as someone standing at a counter would turn, and straight ahead when the player is behind them or away.
    const double Angle=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X));
    // At the desk the view is the counter's own, whichever side the owner opened it from.
    const bool Near=Hands.Task!=Chore::Reception && To.Size2D()<600 && FMath::Abs(Angle)<100;
    const float Goal=Near?FMath::Clamp(float(Angle),-38.f,38.f):0.f;
    const float Yaw=Rig.Body->GetRelativeRotation().Yaw;
    const float Off=FMath::Abs(Goal-Yaw);
    // A small step to the side isn't worth a turn; once started, a turn is finished.
    if(Off>9) bGuestTurning=true;
    if(Off<.5f) bGuestTurning=false;
    if(bGuestTurning) Rig.Body->SetRelativeRotation(FRotator(0,FMath::FInterpTo(Yaw,Goal,Dt,3.5f),0));
    return true;
}

void AMotelSite::SendGuest(int32 Room)
{
    // Nobody at the counter to send: the callers show the guest before they get here.
    if(VisibleGuest==INDEX_NONE) return;
    Destination=Room;
    Pace=0;
    // The next time they are at the counter they speak again, even if the words are the same.
    AMotelSound::ForgetLine(this);
    Figures[VisibleGuest].Hit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Route.Reset();
    Route.Add({-100,Counter.Y,0});
    if(Room>=0)
    {
        const double Y=MotelPlan::DoorY(Room);
        Route.Add({-100,Y,0});
        Route.Add({130,Y,0});
    }
    else Route.Add({-1660,Counter.Y,0});
    SetActorTickEnabled(true);
}

bool AMotelSite::WalkGuest(float Dt)
{
    if(!Walking()) return false;
    auto& Rig=Figures[VisibleGuest];
    auto* Root=Rig.Body.Get();
    const FVector Here=Root->GetRelativeLocation()*FVector(1,1,0);
    const FVector Goal=Route[0];
    const FVector Dir=Goal-Here;
    const FRotator Facing=FMath::RInterpConstantTo(Root->GetRelativeRotation(),Dir.Rotation(),Dt,440);
    const bool Turning=FMath::Abs(FRotator::NormalizeAxis(Dir.Rotation().Yaw-Facing.Yaw))>45;
    // A purposeful walk. Much faster and the legs have to run while the rest of the body strolls.
    const float Speed=(Destination<0?230.f:175.f)*FFeel::GuestWalk/100.f;
    const float Travel=Turning?0.f:Speed*Dt;
    const float PaceWas=Pace;
    const FVector Pos=Here+Dir.GetClampedToMaxSize(Travel);
    Pace+=Travel*UE_PI/79.f;
    AMotelSound::Walk(this,PaceWas,Pace,Pos);
    AMotelSound::FollowSpeaker(this,Pos+FVector(0,0,160));
    // The placeholder bobs as it swings its limbs; a skinned character's walk has its own rise and fall.
    Root->SetRelativeLocationAndRotation(Pos+FVector(0,0,Rig.Mesh?0.:2*FMath::Abs(FMath::Sin(Pace))),Facing);
    Stride(Rig,Pace*79.f/UE_PI);
    for(int J=0;J<2;++J)
    {
        const float Swing=(J?1.f:-1.f)*FMath::Sin(Pace);
        Rig.Legs[J]->SetRelativeRotation(FRotator(26*Swing,0,0));
        Rig.Arms[J]->SetRelativeRotation(FRotator(-Swing*(J?6:20),0,0));
    }
    if(Destination>=0 && FMath::Abs(Pos.Y-MotelPlan::DoorY(Destination))<95)
        Doors[Destination].Open=true;
    if(Pos.Equals(Goal,.1)) Route.RemoveAt(0);
    if(!Walking())
    {
        // The door shuts behind the guest, unless the owner is in the doorway or the room.
        if(Destination>=0 && OwnerDoorway()!=Destination) Doors[Destination].Open=false;
        // Settled in: the guest may call the desk later.
        QueueAsk(Destination);
        Destination=INDEX_NONE;
        ShowCustomer();
    }
    return Walking();
}

