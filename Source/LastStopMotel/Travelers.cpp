#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"

namespace
{
    // Guests wait in front of the counter, in line with the lobby entrance.
    const FVector Counter(144,-281+FReception::DeskShift,0);
}

void AMotelSite::BuildGuests()
{
    for(int32 I=0;I<FReception::Count;++I)
    {
        const FTraveler& Data=FReception::Profile(I);
        const int32 Mark=Built.Num();
        BuildFigure(Figures[I],I,Data.Coat,Data.Hair,Data.Skin);
        DressFigure(Figures[I],*FReception::FirstName(I),Mark,false);
    }
    // Dot, the housekeeper: a teal work smock, an apron and a headscarf. Hidden until hired.
    const int32 Mark=Built.Num();
    BuildFigure(StaffRig,StaffLook,TEXT("2F7F86"),TEXT("3A2A24"),TEXT("C98B62"));
    DressFigure(StaffRig,FHousekeeper::Name(),Mark,true);
}

void AMotelSite::BuildFigure(FTravelerRig& Rig,int32 I,FString Coat,FString Hair,FString Skin)
{
    {
        // Looks follow the person: Ria (3) has long hair and glasses, Cal (4) wears the hat.
        const bool LongHair=I==0 || I==2 || I==3;
        const bool Specs=I==1 || I==3 || I==5;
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
        if(I==4)
        {
            Round({0,0,177},{43,47,21},"925134");
            Round({16,0,171},{38,48,3},"AF6C3F");
        }
        if(I==1 || I==5)
        {
            Round({2,0,140},{26,31,13},Hair);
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
            if(J==1 && I==StaffLook)
            {
                // A cleaning caddy: a blue tub with a spray bottle and a handle.
                Trim({6,5,-70},{2,3,22},"5B6168",Arm);
                Round({6,5,-88},{26,22,18},"3E7CB1",Arm);
                Round({6,12,-78},{7,7,16},"F2E6CF",Arm);
                Trim({6,12,-68},{4,3,5},"C2493C",Arm);
            }
            else if(J==1)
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
        if(I==StaffLook)
        {
            // Work apron with a pocket, and a headscarf knotted at the back.
            Trim({17.5,0,104},{2,34,46},"F2E6CF");
            Trim({18.7,0,98},{1,18,12},"D9C7A6");
            Round({-3,0,174},{38,44,16},"C2493C");
            Round({-22,0,168},{10,12,10},"C2493C");
        }
        Rig.Hit=Trim({0,0,111},{46,61,144},Coat);
        Rig.Hit->SetHiddenInGame(true);
        Rig.Hit->SetCastShadow(false);
        // Talking to a guest means using the desk; the housekeeper is not a desk target.
        if(I!=StaffLook) Rig.Hit->ComponentTags.Add("Desk");
        Rig.Hit->SetCollisionResponseToAllChannels(ECR_Ignore);
        Rig.Hit->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        if(I==StaffLook) Rig.Hit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetVisibility(false,true);
    }
}

void AMotelSite::ShowCustomer()
{
    if(VisibleGuest!=INDEX_NONE)
    {
        Figures[VisibleGuest].Body->SetVisibility(false,true);
        Figures[VisibleGuest].Hit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    VisibleGuest=Register.Customer();
    if(VisibleGuest==INDEX_NONE) return;
    auto& Rig=Figures[VisibleGuest];
    Rig.Body->SetRelativeLocationAndRotation(Counter,FRotator::ZeroRotator);
    for(int J=0;J<2;++J)
    {
        Rig.Arms[J]->SetRelativeRotation(FRotator::ZeroRotator);
        Rig.Legs[J]->SetRelativeRotation(FRotator::ZeroRotator);
    }
    Rig.Body->SetVisibility(true,true);
    Rig.Hit->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Animate(Rig,TEXT("A_Idle"));
}

void AMotelSite::SendGuest(int32 Room)
{
    Destination=Room;
    Pace=0;
    Figures[VisibleGuest].Hit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Route.Reset();
    Route.Add({-100,Counter.Y,0});
    if(Room>=0)
    {
        const double Y=100.+460*Room;
        Route.Add({-100,Y,0});
        Route.Add({130,Y,0});
    }
    else Route.Add({-1660,Counter.Y,0});
    SetActorTickEnabled(true);
}

// Moves a figure one tick along its path with a swinging stride, turning on the spot at corners.
// Shared by guests and staff. Returns whether any of the path is left.
bool AMotelSite::StepFigure(FTravelerRig& Rig,TArray<FVector>& Path,float& Stride,float Speed,float Dt)
{
    if(Path.IsEmpty()) return false;
    auto* Root=Rig.Body.Get();
    const FVector Here=Root->GetRelativeLocation()*FVector(1,1,0);
    const FVector Goal=Path[0];
    const FVector Dir=Goal-Here;
    const FRotator Facing=FMath::RInterpConstantTo(Root->GetRelativeRotation(),Dir.Rotation(),Dt,760);
    const bool Turning=FMath::Abs(FRotator::NormalizeAxis(Dir.Rotation().Yaw-Facing.Yaw))>45;
    const float Travel=Turning?0.f:Speed*Dt;
    const FVector Pos=Here+Dir.GetClampedToMaxSize(Travel);
    Stride+=Travel*UE_PI/96.f;
    if(Rig.Mesh)
    {
        // The skinned walk is scrubbed by distance, so the planted foot stays put on the ground. Stride is
        // in radians of the old limb swing, where one turn covered 192 cm.
        Root->SetRelativeLocationAndRotation(Pos,Facing);
        Animate(Rig,Rig.Gait,0.f);
        if(Rig.Playing==Rig.Gait)
            Rig.Mesh->SetPosition(FMath::Frac(Stride*96.f/UE_PI/Rig.Cycle)*Rig.Length,false);
    }
    else
    {
        Root->SetRelativeLocationAndRotation(Pos+FVector(0,0,2*FMath::Abs(FMath::Sin(Stride))),Facing);
        for(int J=0;J<2;++J)
        {
            const float Swing=(J?1.f:-1.f)*FMath::Sin(Stride);
            Rig.Legs[J]->SetRelativeRotation(FRotator(26*Swing,0,0));
            Rig.Arms[J]->SetRelativeRotation(FRotator(-Swing*(J?6:20),0,0));
        }
    }
    if(Pos.Equals(Goal,.1)) Path.RemoveAt(0);
    return !Path.IsEmpty();
}

bool AMotelSite::WalkGuest(float Dt)
{
    if(!Walking()) return false;
    auto& Rig=Figures[VisibleGuest];
    // A brisk walk: playtesters found the earlier stroll slow. Leaving guests walk faster still.
    StepFigure(Rig,Route,Pace,Destination<0?440.f:360.f,Dt);
    const FVector Pos=Rig.Body->GetRelativeLocation();
    // Open the door a few steps early (keys out) so it has swung clear by the time the guest reaches it.
    if(Destination>=0 && FMath::Abs(Pos.Y-(100.+460*Destination))<250)
        Doors[Destination].Open=true;
    if(!Walking())
    {
        if(Destination>=0) Doors[Destination].Open=false;
        Destination=INDEX_NONE;
        // A note about the guest who just left would confuse the next one, unless the player has
        // already picked a room for the newcomer while waiting.
        if(Register.Selected==INDEX_NONE) Register.Note.Empty();
        ShowCustomer();
    }
    return Walking();
}

float AMotelSite::WalkSecondsLeft() const
{
    if(!Walking()) return 0.f;
    FVector From=Figures[VisibleGuest].Body->GetRelativeLocation()*FVector(1,1,0);
    double Left=0;
    for(const FVector& Stop:Route)
    {
        Left+=FVector::Dist(From,Stop);
        From=Stop;
    }
    // Each corner costs a short turn on the spot.
    return float(Left/(Destination<0?440.:360.))+.15f*Route.Num();
}

