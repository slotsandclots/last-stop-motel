#include "Fame.h"
#include "MotelSite.h"
#include "MotelSound.h"
#include "RoadSigns.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// The five-star ending (Fame.h): the FIVE STARS banner, the fireworks and confetti, and when the card
// that tells the story of the run is up. ShiftHUD.cpp draws the card.

namespace
{
    // Seconds of fireworks before the card comes up, and how long it stays before E can close it.
    constexpr float CardDelay=2.5f;
    constexpr float CardHold=1.f;
    // One firework: it climbs, bursts and fades, then the next goes up somewhere else.
    constexpr float ShellPeriod=2.4f, ShellClimb=.6f, ShellFade=1.5f;
    const FVector ShellSpot[]={{-264,-493,900},{-700,-300,820},{-900,300,960},{-600,900,860},{-1100,-700,920},{-800,1500,900}};
    constexpr int32 ShellSpots=int32(UE_ARRAY_COUNT(ShellSpot));
    const TCHAR* const ShellHex[]={TEXT("FFD24A"),TEXT("FF4FA3"),TEXT("52E0C4"),TEXT("FF7A3C"),TEXT("8FC4FF")};
    constexpr int32 ShellHues=int32(UE_ARRAY_COUNT(ShellHex));
    const TCHAR* BulbHex=TEXT("FFDC82");
}

void AMotelSite::BuildFame()
{
    // The banner stands on top of the roadside sign, lettered on both faces, and a string of five gold stars hangs
    // over the lobby door, under RECEPTION. RoadSigns.h says why there.
    FameBanner=Part(NewObject<USceneComponent>(this),FVector::ZeroVector);
    auto Piece=[this](FVector P,FVector D,const TCHAR* Hex)
    {
        UStaticMeshComponent* C=Box(P,D,Hex,NAME_None,FameBanner,nullptr,false);
        C->SetCastShadow(false);
        return C;
    };
    auto Star=[&Piece](FVector P,double Size)
    {
        Piece(P,{4,Size,Size},TEXT("FFC93C"));
        Piece(P,{5,Size,Size},TEXT("FFC93C"))->SetRelativeRotation(FRotator(0,0,45));
    };
    const FRoadSigns::FBoard Banner=FRoadSigns::Banner(), Wire=FRoadSigns::DoorString();
    for(int32 I=0;I<2;++I) Piece(FRoadSigns::BannerPost(I).Middle,FRoadSigns::BannerPost(I).Size,TEXT("704335"));
    Piece(Banner.Middle,Banner.Size,TEXT("FFF0D0"));
    Piece(Banner.Middle,Banner.Size+FVector(2,-10,-10),TEXT("B93F29"));
    Label(TEXT("FIVE STARS"),Banner.Middle-FVector(5.5,0,0),38,TEXT("FFF5C8"),180,FameBanner);
    Label(TEXT("FIVE STARS"),Banner.Middle+FVector(5.5,0,0),38,TEXT("FFF5C8"),0,FameBanner);
    Piece(Wire.Middle,Wire.Size,TEXT("704335"));
    // Two hangers hold the string up to the trim under RECEPTION.
    for(double Side:{-1.,1.}) Piece(Wire.Middle+FVector(-3,Side*(Wire.Size.Y/2-2),6),{2,2,13},TEXT("704335"));
    for(int32 I=0;I<FRoadSigns::Stars;++I)
    {
        Star(FRoadSigns::BannerStarAt(I),FRoadSigns::BannerStar);
        Star(FRoadSigns::DoorStarAt(I),FRoadSigns::DoorStar);
    }
    // Fireworks and confetti, hidden until the day.
    FameSparks.Reset();
    for(int32 I=0;I<FameShells*ShellSparks;++I)
    {
        UStaticMeshComponent* C=Box({0,0,0},{22,22,22},ShellHex[0],NAME_None,nullptr,Ball,false);
        C->SetCastShadow(false);
        C->SetVisibility(false);
        FameSparks.Add(C);
    }
    FameConfetti.Reset();
    for(int32 I=0;I<ConfettiPieces;++I)
    {
        UStaticMeshComponent* C=Box({0,0,0},{10,7,1.5},ShellHex[I%ShellHues],NAME_None,nullptr,nullptr,false);
        C->SetCastShadow(false);
        C->SetVisibility(false);
        FameConfetti.Add(C);
    }
    for(int32 I=0;I<FameShells;++I)
    {
        FameGlow[I]=Glow({0,0,900},0,1500,FColor(255,214,150));
        FameGlow[I]->SetVisibility(false);
    }
    EndFameShow();
}

// Ends any celebration in progress and leaves the banner up only for a famous motel.
void AMotelSite::EndFameShow()
{
    FameLeft=FameClock=FameShown=0;
    FameCardDue=false;
    for(UStaticMeshComponent* C:FameSparks) if(C) C->SetVisibility(false);
    for(UStaticMeshComponent* C:FameConfetti) if(C) C->SetVisibility(false);
    for(UPointLightComponent* C:FameGlow) if(C) C->SetVisibility(false);
    for(UStaticMeshComponent* C:SignBulbs) if(C) C->SetMaterial(0,Color(BulbHex));
    if(FameBanner) FameBanner->SetVisibility(Fame.Famous(),true);
}

void AMotelSite::StartFameShow()
{
    EndFameShow();
    FameStory=FFame::Story(Register,Regulars,Finds,Tools,Themes,Vending,GoldRooms,SwimPool.Built);
    FameLeft=FFame::AfterSeconds;
    FameCardDue=true;
    SetActorTickEnabled(true);
}

// Called after every bill, whoever took it, and after anything big is bought. Says so when a line of the road to five
// stars is done, and starts the ending when that was the last thing missing.
void AMotelSite::NoteFame()
{
    // The scripted playtest stages the ending itself, at the very end.
    if(FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))) return;
    const FRoadToFive Ahead=RoadAhead();
    const int32 Fresh=Ahead.Mask()&~KnownRoad;
    KnownRoad=Ahead.Mask();
    if(Fame.Check(Register,Ahead))
    {
        StartFameShow();
        return;
    }
    if(Fame.Famous()) return;
    for(int32 I=0;I<RoadStep::Count;++I)
        if((Fresh>>I)&1) Regulars.News.Add(FString::Printf(TEXT("Road to five stars  /  %s: done, %d of %d"),FRoadToFive::Name(I),Ahead.Done(),RoadStep::Count));
}

bool AMotelSite::StageFame()
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")) || Fame.Famous()) return false;
    Fame.Day=Register.Day;
    StartFameShow();
    return true;
}

// The card waits for the owner to step back from any close-up.
bool AMotelSite::FameCardUp() const
{
    return FameCardDue && FameClock>=CardDelay && !Working();
}

FString AMotelSite::CloseFameCard()
{
    if(!FameCardUp() || FameShown<CardHold) return {};
    FameCardDue=false;
    return TEXT("Step outside and look up");
}

bool AMotelSite::TickFame(float Dt)
{
    if(FameLeft<=0) return false;
    // A moment in, so it also plays when a loaded game starts with the card still to be read.
    if(FameClock<.3f && FameClock+Dt>=.3f) AMotelSound::Play(this,EMotelSound::Fanfare);
    FameClock+=Dt;
    if(FameCardUp()) FameShown+=Dt;
    if(!FameCardDue) FameLeft-=Dt;
    if(FameLeft<=0)
    {
        EndFameShow();
        return false;
    }
    for(int32 S=0;S<FameShells;++S)
    {
        const float Time=FameClock+S*ShellPeriod/FameShells;
        const int32 Round=FMath::FloorToInt32(Time/ShellPeriod);
        const float Into=Time-Round*ShellPeriod, Age=Into-ShellClimb;
        const FVector Spot=ShellSpot[(Round*5+S*2)%ShellSpots];
        UMaterialInstanceDynamic* Hue=Color(ShellHex[(Round*2+S)%ShellHues]);
        if(Age>=0 && Age<Dt) AMotelSound::PlayAt(this,EMotelSound::Firework,Spot);
        const bool Climbing=Age<0, Burst=!Climbing && Age<ShellFade;
        const float Fade=Burst?1.f-Age/ShellFade:0.f;
        const double Reach=Burst?270.*(1.-FMath::Exp(-3.*Age)):0.;
        for(int32 K=0;K<ShellSparks;++K)
        {
            UStaticMeshComponent* C=FameSparks[S*ShellSparks+K];
            const bool Shown=Burst || (Climbing && K==0);
            C->SetVisibility(Shown);
            if(!Shown) continue;
            C->SetMaterial(0,Hue);
            if(Climbing)
            {
                C->SetRelativeLocation({Spot.X,Spot.Y,Spot.Z*Into/ShellClimb});
                C->SetRelativeScale3D(FVector(.1));
                continue;
            }
            // Sparks spread evenly over a ball, then sag as they fade.
            const double Up=1.-2.*(K+.5)/ShellSparks, Flat=FMath::Sqrt(1.-Up*Up), Turn=K*2.39996;
            C->SetRelativeLocation(Spot+FVector(Flat*FMath::Cos(Turn),Flat*FMath::Sin(Turn),Up)*Reach-FVector(0,0,70.*Age*Age));
            C->SetRelativeScale3D(FVector(.05+.2*Fade));
        }
        FameGlow[S]->SetVisibility(Burst);
        if(Burst)
        {
            FameGlow[S]->SetRelativeLocation(Spot);
            FameGlow[S]->SetIntensity(9000.f*Fade);
        }
    }
    // Confetti drifts down over the lot in front of the lobby and the rooms, clear of the canopy.
    for(int32 K=0;K<ConfettiPieces;++K)
    {
        const double A=FMath::Frac(K*.61803), B=FMath::Frac(K*.75488), Fall=FMath::Fmod(FameClock*(90.+40.*A)+620.*B,620.);
        UStaticMeshComponent* C=FameConfetti[K];
        C->SetVisibility(true);
        C->SetRelativeLocation({-1000.+720.*A+18.*FMath::Sin(FameClock*2.+K),-800.+1600.*B,620.-Fall});
        C->SetRelativeRotation(FRotator(FameClock*140.+K*31.,K*47.,FameClock*90.));
    }
    // The bulbs down the sides of the sign chase.
    for(int32 K=0;K<SignBulbs.Num();++K)
        SignBulbs[K]->SetMaterial(0,Color((K+FMath::FloorToInt32(FameClock*6.f))%3?TEXT("B93F29"):TEXT("FFF8DC")));
    return true;
}
