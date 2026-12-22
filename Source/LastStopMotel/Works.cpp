#include "MotelSite.h"
#include "MotelSound.h"
#include "RoadSigns.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"

// Fixing up the place (Growth.h, FSiteWorks): the repaved parking lot, the neon sign and the World's Largest
// Donut on the lobby roof. Each has a small sign board standing where the work will happen. The owner buys it
// there the way the wing is bought: one press names the price, a second a moment later pays. The rules are in
// Reception.h.

namespace
{
    constexpr double WorkConfirmSeconds=8;
    constexpr double WorkConfirmPause=.75;
    // Where each board stands: by the wheel stops in front of Room 102, under the pylon sign by the drive,
    // and in front of the lobby windows, below the roof the donut will stand on.
    const FVector BoardSpot[SiteWork::Count]={{-300,504,0},{-292,-493,0},{-292,-140,0}};
}

void AMotelSite::BuildWorks()
{
    for(int32 I=0;I<SiteWork::Count;++I)
    {
        const FSiteWorkPlan& Plan=FSiteWorks::Plan(I);
        const FName Tag(*FString::Printf(TEXT("Work%d"),I));
        // A sandwich board: a cream panel on two legs, lettered on both faces.
        USceneComponent* Board=Part(NewObject<USceneComponent>(this),BoardSpot[I]);
        WorkBoards[I]=Board;
        Box({0,0,74},{6,74,84},TEXT("F2EBD8"),Tag,Board);
        Box({0,0,119},{8,78,6},TEXT("8A5634"),Tag,Board);
        // The legs reach the lot, which lies a little below the walkway.
        for(double Side:{-1.,1.}) Box({0,Side*30,15},{6,6,34},TEXT("8A5634"),Tag,Board);
        for(int32 Face=0;Face<2;++Face)
        {
            const double X=Face?-3.4:3.4;
            const float Yaw=Face?180.f:0.f;
            Label(Plan.Board,{X,0,100},7,TEXT("B23A26"),Yaw,Board);
            Label(FString::Printf(TEXT("$%d"),Plan.Price),{X,0,82},11,TEXT("2A1E12"),Yaw,Board);
            Label(Plan.Effect,{X,0,66},3.8f,TEXT("2A1E12"),Yaw,Board);
            // The donut does two things, so its board has a line more and the level sits lower.
            const bool Two=I==SiteWork::Donut;
            if(Two) Label(TEXT("Day-trippers buy souvenirs"),{X,0,59},3.8f,TEXT("2A1E12"),Yaw,Board);
            Label(FString::Printf(TEXT("LEVEL %d + %d.%d STARS"),Plan.Level,Plan.Rating/10,Plan.Rating%10),{X,0,Two?48.:54.},3.8f,TEXT("2A1E12"),Yaw,Board);
            if(I==SiteWork::Sign) Label(TEXT("AND THE DRINKS MACHINE"),{X,0,46},3.8f,TEXT("2A1E12"),Yaw,Board);
        }
        WorkDone[I]=Part(NewObject<USceneComponent>(this),FVector::ZeroVector);
    }
    auto Piece=[this](int32 Which,FVector P,FVector D,const TCHAR* Hex)
    {
        UStaticMeshComponent* C=Box(P,D,Hex,NAME_None,WorkDone[Which],nullptr,false);
        C->SetCastShadow(false);
        return C;
    };
    // The repaved lot: a thin coat of fresh asphalt over the cracks, oil drips and drifted sand, under the
    // wheel stops, with bright new stall lines. It covers the whole lot, wing end included.
    const double North=MotelPlan::NorthEnd-MotelPlan::FirstRooms*MotelPlan::RoomPitch;
    Piece(SiteWork::Lot,{-880,472.5+North/2,-1.3},{2000,3345+North,.4},TEXT("3A3D45"));
    // The new lines are a touch longer, wider and thicker than the old ones, which stay buried inside them.
    for(int32 K=0;K<12;++K) Piece(SiteWork::Lot,{-550,-60+K*282.,-.5},{516,11,1},TEXT("FFFFFF"));
    // The neon sign: pink tubes round both faces of the pylon sign and a warm pink glow.
    for(double Face:{-1.,1.})
    {
        const double X=-264+Face*23;
        for(double Z:{274.,474.}) Piece(SiteWork::Sign,{X,-493,Z},{5,304,6},TEXT("FF4FA3"));
        for(double Y:{-643.,-343.}) Piece(SiteWork::Sign,{X,Y,374},{5,6,194},TEXT("FF4FA3"));
    }
    NeonGlow=Glow({-340,-493,374},2600,760,FColor(255,120,180));
    BuildDonut();
    ShowWorks();
}

// The World's Largest Donut, standing on edge on the lobby roof and facing the highway. The ring is a chain of
// overlapping balls: golden dough, a layer of pink icing on the road side, and sprinkles laid on the icing.
// Bulbs run round the outer rim. It stands beside the pylon sign as the road sees it, on a frame tall enough
// to clear the canopy. It all hangs off WorkDone[SiteWork::Donut], which ShowWorks hides until it is bought.
void AMotelSite::BuildDonut()
{
    USceneComponent* Built=WorkDone[SiteWork::Donut];
    // The roof's top is 306 cm up. Stand is how high the frame lifts the bottom of the donut above that.
    constexpr double Roof=306, Stand=150, Ring=150, Dough=124, Icing=100, Side=-130;
    const FVector Middle(250,Side,Roof+Stand+Ring+Dough/2);
    USceneComponent* Donut=Part(NewObject<USceneComponent>(this),Middle,Built);
    // A point on the ring's centre line, at an angle around it (0 is the top), in the donut's own space.
    auto At=[](double Degrees,double Radius,double X)
    {
        const double A=FMath::DegreesToRadians(Degrees);
        return FVector(X,Radius*FMath::Sin(A),Radius*FMath::Cos(A));
    };
    constexpr int32 Beads=28;
    for(int32 K=0;K<Beads;++K)
    {
        const double Angle=K*360./Beads;
        Box(At(Angle,Ring,0),FVector(Dough),TEXT("F7B451"),NAME_None,Donut,Ball,false);
        // The icing stands proud of the dough's road side and stops short of its edge, so a golden rim shows.
        Box(At(Angle,Ring,-36),FVector(60,Icing,Icing),TEXT("FF6FB0"),NAME_None,Donut,Ball,false)->SetCastShadow(false);
    }
    // Sprinkles in the motel's colours, laid flat on the icing at every angle.
    FRandomStream Dice(5150);
    const TCHAR* Colors[]={TEXT("FFEECE"),TEXT("1D8283"),TEXT("F7B451"),TEXT("FFFFFF"),TEXT("CD7342")};
    for(int32 K=0;K<64;++K)
    {
        const double Angle=K*137.5+Dice.FRandRange(-8,8), Off=Dice.FRandRange(-34,34);
        // How far the icing stands out at that distance from the centre line of the ring.
        const double Front=-37-30*FMath::Sqrt(1-FMath::Square(Off/(Icing/2)));
        UStaticMeshComponent* Bit=Box(At(Angle,Ring+Off,Front),{5,6,22},Colors[K%5],NAME_None,Donut,nullptr,false);
        Bit->SetRelativeRotation(FRotator(0,0,Dice.FRandRange(0,180)));
        Bit->SetCastShadow(false);
    }
    // Bulbs round the outer rim, on the dough just past the icing.
    for(int32 K=0;K<24;++K)
        Box(At(K*15.+7.5,Ring+54,-32),FVector(12),TEXT("FFDC82"),NAME_None,Donut,Ball,false)->SetCastShadow(false);
    // Two teal posts hold it up, each with a foot on the roof and a strut leaning in from behind.
    for(double Way:{-1.,1.})
    {
        const double Y=Side+Way*95;
        Box({250,Y,Roof+Stand/2+12},{36,36,Stand+24},TEXT("1D8283"),NAME_None,Built,nullptr,false);
        Box({250,Y,Roof+5},{90,70,10},TEXT("235259"),NAME_None,Built,nullptr,false);
        UStaticMeshComponent* Strut=Box({330,Y,Roof+110},{14,14,250},TEXT("1D8283"),NAME_None,Built,nullptr,false);
        Strut->SetRelativeRotation(FRotator(28,0,0));
    }
    // The billing hangs on the posts under the donut, high enough to read over the canopy from the drive.
    Box(FRoadSigns::Billing().Middle,FRoadSigns::Billing().Size,TEXT("FFEECE"),NAME_None,Built,nullptr,false);
    Box({216,Side,Roof+104},{8,408,56},TEXT("1D8283"),NAME_None,Built,nullptr,false)->SetCastShadow(false);
    Label(TEXT("WORLD'S LARGEST DONUT"),{210,Side,Roof+104},30,TEXT("FFEECE"),180,Built);
    // A pink wash over the road side. It hangs off the work like the rest, so it shows and hides with it.
    UPointLightComponent* Wash=NewObject<UPointLightComponent>(this);
    Wash->SetCastShadows(false);
    Wash->SetLightColor(FColor(255,130,190));
    Wash->SetIntensity(3200);
    Wash->SetAttenuationRadius(900);
    Part(Wash,{0,Side,Middle.Z},Built);
}

// A board stands, with its collision, until its work is bought; then the finished work shows in its place.
void AMotelSite::ShowWorks()
{
    for(int32 I=0;I<SiteWork::Count;++I)
    {
        const bool Built=Register.HasWork(I);
        if(USceneComponent* Board=WorkBoards[I])
        {
            Board->SetVisibility(!Built,true);
            for(USceneComponent* C:Board->GetAttachChildren())
                if(auto* Mesh=Cast<UStaticMeshComponent>(C)) Mesh->SetCollisionEnabled(Built?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
        }
        // The neon goes dark with the rest of the roadside sign while it is out of order (Repairs.h).
        if(USceneComponent* Shown=WorkDone[I]) Shown->SetVisibility(Built && !(I==SiteWork::Sign && Register.SignOut),true);
    }
    if(NeonGlow) NeonGlow->SetVisibility(Register.HasWork(SiteWork::Sign) && !Register.SignOut);
}

FString AMotelSite::WorkPrompt(int32 I) const
{
    if(I<0 || I>=SiteWork::Count || Register.HasWork(I)) return {};
    const FSiteWorkPlan& Plan=FSiteWorks::Plan(I);
    // Say the one thing still missing, in few words: the prompt is narrow. The level first, then the
    // rating, then the drinks machine the neon needs, then the cash.
    if(Register.Level()<Plan.Level) return FString::Printf(TEXT("%s  /  Needs level %d (now %d)"),Plan.Short,Plan.Level,Register.Level());
    const int32 Rated=Register.Rating();
    if(Rated<Plan.Rating) return FString::Printf(TEXT("%s  /  Needs %d.%d stars (now %d.%d)"),Plan.Short,Plan.Rating/10,Plan.Rating%10,Rated/10,Rated%10);
    if(!Vending.WorkReady(I)) return FString::Printf(TEXT("%s  /  Needs a drinks machine"),Plan.Short);
    if(Register.ProjectBudget()<Plan.Price) return FString::Printf(TEXT("%s $%d  /  Can spend $%d"),Plan.Short,Plan.Price,Register.ProjectBudget());
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
    if(Now<WorkConfirmUntil[I]) return FString::Printf(TEXT("Press again to pay $%d"),Plan.Price);
    return FString::Printf(TEXT("%s  /  $%d"),Plan.Verb,Plan.Price);
}

FString AMotelSite::WorkClick(int32 I)
{
    if(I<0 || I>=SiteWork::Count || Register.HasWork(I)) return {};
    const FSiteWorkPlan& Plan=FSiteWorks::Plan(I);
    if(!Register.WorkEarned(I))
    {
        const int32 Rated=Register.Rating();
        return FString::Printf(TEXT("%s needs level %d and %d.%d stars  /  Now level %d, %d.%d"),Plan.Short,Plan.Level,Plan.Rating/10,Plan.Rating%10,
            Register.Level(),Rated/10,Rated%10);
    }
    if(!Vending.WorkReady(I)) return TEXT("Drivers stop for a cold can  /  Buy the drinks machine first");
    const FString Short=FString::Printf(TEXT("%s costs $%d  /  You can spend $%d"),Plan.Short,Plan.Price,Register.ProjectBudget());
    if(Register.ProjectBudget()<Plan.Price)
    {
        AMotelSound::Play(this,EMotelSound::Refused);
        return Short;
    }
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
    // As with the wing: the first press names the price, and a second one a moment later pays.
    if(Now>=WorkConfirmUntil[I] || Now<WorkConfirmFrom[I])
    {
        if(Now>=WorkConfirmUntil[I]) WorkConfirmFrom[I]=Now+WorkConfirmPause;
        WorkConfirmUntil[I]=Now+WorkConfirmSeconds;
        return FString::Printf(TEXT("%s for $%d?  /  Press again to pay"),Plan.Verb,Plan.Price);
    }
    WorkConfirmUntil[I]=0;
    if(!Vending.BuyWork(I,Register)) return Short;
    AMotelSound::Play(this,EMotelSound::Purchase);
    ShowWorks();
    // The donut can bring one more walk-in the moment it is up, so put them at the counter.
    if(!Walking() && VisibleGuest!=Register.Customer()) ShowCustomer();
    NoteFame();
    return Plan.Done;
}
