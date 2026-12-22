#include "Breakfast.h"
#include "MotelSite.h"
#include "MotelSound.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// The breakfast counter in the lobby, under the front window: the crate it comes in, the counter itself, and the
// close-up in which the owner makes breakfast (batter, coffee, fruit, and the waffle out in time). The rules, the money
// and where everything stands are in Breakfast.h.

namespace
{
    using FPlan=FBreakfastPlan;
    constexpr double AskSecondsLeft=8;
    constexpr double AskPause=.75;
    // What the owner can take hold of.
    constexpr int32 HoldPot=0, HoldJug=1, HoldHandle=2, HoldFruit=3;
    // How far the lid tips back, in degrees, and how much of that pull opens it.
    constexpr double LidUp=68;
    constexpr float LidEnough=.72f;
    // The waffle lies here in the iron, and here on its plate.
    FVector InIron() { return FPlan::On(FPlan::Iron,12.8); }
    FVector OnPlate() { return FPlan::On(FPlan::Plate,2.2); }
    // The waffle's colours from batter to charcoal: the waffle, then the pattern standing up out of it.
    struct FCrust { const TCHAR* Flat; const TCHAR* Raised; };
    const FCrust Crusts[5]={{TEXT("F3E1B0"),TEXT("F0DAA2")},{TEXT("EED08C"),TEXT("DDB668")},{TEXT("DC9A44"),TEXT("A9631F")},
        {TEXT("5E3823"),TEXT("38201A")},{TEXT("322725"),TEXT("191515")}};
    int32 CrustOf(float Cook)
    {
        return Cook<FBreakfastWork::SetAt?0:Cook<FBreakfastWork::Golden()?1:Cook<FBreakfastWork::Burnt()?2:Cook<FBreakfastWork::Coal()?3:4;
    }
    double SweepDistance(FVector2D P,FVector2D A,FVector2D B)
    {
        const FVector2D V=B-A;
        const double T=FMath::Clamp(FVector2D::DotProduct(P-A,V)/FMath::Max(.0001,V.SizeSquared()),0.,1.);
        return (P-A-V*T).Size();
    }
    // Where the lid's handle is with the lid this far open, 0 to 1.
    FVector HandleAt(double Open)
    {
        const double A=FMath::DegreesToRadians(LidUp*Open);
        return FPlan::Hinge()+FVector(FPlan::HandleOut*FMath::Cos(A)-2*FMath::Sin(A),0,FPlan::HandleOut*FMath::Sin(A)+2*FMath::Cos(A));
    }
}

void AMotelSite::BuildBreakfast()
{
    const FName Tag(TEXT("Breakfast"));
    const double Middle=FPlan::MiddleY, Top=FPlan::Top;
    auto Prop=[this](FVector P,FVector D,const TCHAR* Hex,USceneComponent* Parent,UStaticMesh* Shape=nullptr)
    {
        return Box(P,D,Hex,NAME_None,Parent,Shape,false);
    };

    // Until it is bought: a long crate against the wall with the waffle iron waiting on top under a dust sheet.
    BreakfastCover=Part(NewObject<USceneComponent>(this),FVector::ZeroVector);
    Box({32,Middle,31},{36,144,62},TEXT("B5824E"),Tag,BreakfastCover);
    for(double Z:{8.,31.,54.}) Prop({50.5,Middle,Z},{1.4,144,11},TEXT("9C6B3C"),BreakfastCover);
    for(double Side:{-1.,1.}) Prop({51,Middle+Side*66,31},{2.4,10,62},TEXT("8A5634"),BreakfastCover);
    Prop({32,Middle,63},{34,50,2},TEXT("E9E2D2"),BreakfastCover);
    Prop({31,Middle,69},{33,44,30},TEXT("E9E2D2"),BreakfastCover,Ball);
    // It is awake under there.
    for(double Side:{-1.,1.})
    {
        Prop({44.6,Middle+Side*7,72},{6,7,7},TEXT("FFFFFF"),BreakfastCover,Ball);
        Prop({47,Middle+Side*7,72.5},{2.4,3,3},TEXT("1F1A1C"),BreakfastCover,Ball);
    }
    Box({52.2,Middle,34},{1.6,66,40},TEXT("F2EBD8"),Tag,BreakfastCover);
    Label(TEXT("BREAKFAST COUNTER"),{53.3,Middle,48},5.4f,TEXT("B23A26"),0,BreakfastCover);
    Label(FString::Printf(TEXT("$%d"),FBreakfast::Price),{53.3,Middle,37.5},9,TEXT("2A1E12"),0,BreakfastCover);
    Label(TEXT("Waffle iron included"),{53.3,Middle,27},3.8f,TEXT("2A1E12"),0,BreakfastCover);
    Label(FString::Printf(TEXT("LEVEL %d"),FBreakfast::GateLevel),{53.3,Middle,20},3.8f,TEXT("2A1E12"),0,BreakfastCover);

    // The counter, built like the front desk: dark base, orange slats and a walnut top.
    BreakfastRig=Part(NewObject<USceneComponent>(this),FVector::ZeroVector);
    USceneComponent* Rig=BreakfastRig;
    Box({31,Middle,4},{30,137,8},TEXT("472F28"),Tag,Rig);
    Box({32,Middle,46},{36,141,76},TEXT("955436"),Tag,Rig);
    for(int32 I=0;I<9;++I) Prop({50.8,Middle+(I-4)*15.4,46},{1.6,11,70},TEXT("D0854A"),Rig);
    Box({FPlan::MiddleX,Middle,Top-3},{FPlan::Deep,FPlan::Long,6},TEXT("472F28"),Tag,Rig);
    Prop(FPlan::Spot(-22,52.2,64),{1.4,80,15},TEXT("165959"),Rig);
    Label(TEXT("BREAKFAST"),FPlan::Spot(-22,53.3,64),11,TEXT("FFEAC3"),0,Rig);
    // The card for guests to help themselves. ShowBreakfast letters it.
    Box(FPlan::Spot(48,52.4,60),{1.8,40,34},TEXT("F2EBD8"),FName(TEXT("BreakfastSign")),Rig);
    for(int32 I=0;I<3;++I) BreakfastCard[I]=Label(FString(),FPlan::Spot(48,53.7,70-10.*I),4,TEXT("2A1E12"),0,Rig);

    // The coffee maker, and the pot on its warmer.
    auto At=[](int32 Thing,double Right,double Out,double Z) { return FPlan::On(Thing,Z)+FVector(Out,-Right,0); };
    Prop(At(FPlan::Maker,0,0,2),{34,24,4},TEXT("2B2724"),Rig);
    Prop(At(FPlan::Maker,0,-10.5,18),{12,24,28},TEXT("C9CCD0"),Rig);
    Prop(At(FPlan::Maker,0,-2,34),{29,24,7},TEXT("2B2724"),Rig);
    Prop(At(FPlan::Maker,8,13,34),{2,3,3},TEXT("FF6B4A"),Rig);
    Prop(At(FPlan::Maker,0,8,4.4),{17,17,1},TEXT("8A5634"),Rig,Tube);
    BreakfastPot=Part(NewObject<USceneComponent>(this),FPlan::Pot(),Rig);
    Prop({0,0,-1},{14,14,10},TEXT("3B2318"),BreakfastPot,Tube);
    Prop({0,0,5},{10,10,3},TEXT("C9CCD0"),BreakfastPot,Tube);
    Prop({0,0,7.2},{7,7,1.6},TEXT("2B2724"),BreakfastPot,Tube);
    Prop({9,0,0},{3,2.4,11},TEXT("2B2724"),BreakfastPot);
    Prop({7,0,4.6},{5,2.4,2},TEXT("2B2724"),BreakfastPot);

    // Three mugs, and the coffee in each once it is poured.
    const TCHAR* const MugPaint[3]={TEXT("1D8283"),TEXT("F2B84B"),TEXT("D0854A")};
    for(int32 I=0;I<3;++I)
    {
        const int32 Mug=FPlan::MugA+I;
        Prop(At(Mug,0,0,4.5),{8.6,8.6,9},MugPaint[I],Rig,Tube);
        Prop(At(Mug,0,0,8.8),{7.4,7.4,.7},TEXT("FFF8EA"),Rig,Tube);
        Prop(At(Mug,0,4.6,5),{1.4,2,5},MugPaint[I],Rig);
        BreakfastCoffee[I]=Prop(At(Mug,0,0,9),{7.4,7.4,.8},TEXT("3A2116"),Rig,Tube);
    }

    // The fruit bowl, never quite empty, and the crate the rest comes from.
    Prop(At(FPlan::Bowl,0,0,1.5),{12,12,3},TEXT("165959"),Rig,Tube);
    Prop(At(FPlan::Bowl,0,0,5.5),{22,22,5},TEXT("1D8283"),Rig,Tube);
    Prop(At(FPlan::Bowl,-5,-5,9),{8,8,8},TEXT("B23A26"),Rig,Ball);
    Prop(At(FPlan::Bowl,5.5,-4.5,9),{8,8,8},TEXT("8FA23C"),Rig,Ball);
    Prop(At(FPlan::Bowl,-4.5,5.5,8.6),{7.6,7.6,7.6},TEXT("B23A26"),Rig,Ball);
    Prop(At(FPlan::Crate,0,0,1),{27,15,2},TEXT("8A5634"),Rig);
    for(double Side:{-1.,1.})
    {
        Prop(At(FPlan::Crate,Side*7.2,0,5.5),{28,1.4,8},TEXT("B5824E"),Rig);
        Prop(At(FPlan::Crate,0,Side*13.2,5.5),{1.4,13,8},TEXT("B5824E"),Rig);
    }
    Prop(At(FPlan::Crate,-2,-8,6),{8,8,8},TEXT("E8842A"),Rig,Ball);
    Prop(At(FPlan::Crate,3,1,6),{8,8,8},TEXT("E8842A"),Rig,Ball);
    Prop(At(FPlan::Crate,-2,8,6),{8,8,8},TEXT("E8842A"),Rig,Ball);
    // A banana from three short lengths, and an orange.
    BreakfastFruit[0]=Part(NewObject<USceneComponent>(this),FPlan::Fruit(0),Rig);
    for(int32 I=-1;I<=1;++I)
    {
        UStaticMeshComponent* Length=Prop({I*5.,0,I?1.2:0.},{7.4,3.6,3.6},TEXT("F2CF3F"),BreakfastFruit[0],Ball);
        Length->SetRelativeRotation(FRotator(I*26.,0,0));
    }
    Prop({8.4,0,3.4},{2,1.4,1.4},TEXT("5B4526"),BreakfastFruit[0]);
    BreakfastFruit[1]=Part(NewObject<USceneComponent>(this),FPlan::Fruit(1),Rig);
    Prop({0,0,0},{8.4,8.4,8.4},TEXT("E8842A"),BreakfastFruit[1],Ball);
    Prop({0,0,4.2},{1.6,1.6,1},TEXT("5E7A34"),BreakfastFruit[1]);

    // The waffle iron. Its lid is a face, so opening it opens its mouth.
    for(double Side:{-1.,1.}) for(double Out:{-1.,1.}) Prop(At(FPlan::Iron,Side*9,Out*9,1),{4,4,2},TEXT("2B2724"),Rig);
    Prop(At(FPlan::Iron,0,0,5.5),{29,29,7},TEXT("B23A26"),Rig,Tube);
    Prop(At(FPlan::Iron,0,0,10),{30,30,2},TEXT("C9CCD0"),Rig,Tube);
    Prop(At(FPlan::Iron,0,0,11.4),{27,27,1.2},TEXT("2B2724"),Rig,Tube);
    Prop(At(FPlan::Iron,0,-14.5,8),{3,12,12},TEXT("C9CCD0"),Rig);
    BreakfastLight=Prop(At(FPlan::Iron,8,12.3,5.5),{3.4,3.4,3.4},TEXT("5B4A44"),Rig,Ball);
    BreakfastLid=Part(NewObject<USceneComponent>(this),FPlan::Hinge(),Rig);
    Prop({14,0,1},{30,30,4},TEXT("C9CCD0"),BreakfastLid,Tube);
    Prop({14,0,4.6},{28,28,9.4},TEXT("B23A26"),BreakfastLid,Ball);
    Prop({14,0,-1.4},{26,26,1},TEXT("2B2724"),BreakfastLid,Tube);
    Prop({30,0,2},{7,3,2},TEXT("C9CCD0"),BreakfastLid);
    Prop({FPlan::HandleOut,0,2},{4,14,4},TEXT("2B2724"),BreakfastLid);
    for(double Side:{-1.,1.})
    {
        Prop({22,Side*6,9},{6.4,6.4,6.4},TEXT("FFFFFF"),BreakfastLid,Ball);
        Prop({24.4,Side*5.6,10.6},{2.8,2.8,2.8},TEXT("1F1A1C"),BreakfastLid,Ball);
    }

    Prop(At(FPlan::Plate,0,0,.6),{26,26,1.2},TEXT("FFF8EA"),Rig,Tube);
    BreakfastJug=Part(NewObject<USceneComponent>(this),FPlan::JugRest(),Rig);
    Prop({0,0,-1.5},{8.6,8.6,13},TEXT("F2E3C0"),BreakfastJug,Tube);
    Prop({0,0,5.2},{7.4,7.4,.8},TEXT("F3E1B0"),BreakfastJug,Tube);
    Prop({0,3.6,4.4},{3,4,2.2},TEXT("F2E3C0"),BreakfastJug);
    Prop({0,-5.4,-1},{2,2,8},TEXT("1D8283"),BreakfastJug);

    // One waffle, whose raised bits are set out afresh for each pattern.
    BreakfastWaffle=Part(NewObject<USceneComponent>(this),OnPlate(),Rig);
    BreakfastFlat=Prop({0,0,0},{Waffle::Across,Waffle::Across,1.6},Crusts[2].Flat,BreakfastWaffle,Tube);
    for(auto& Bit:BreakfastBumps) Bit=Prop({0,0,1},{2,2,1},Crusts[2].Raised,BreakfastWaffle);
    for(auto& Puff:BreakfastPuffs)
    {
        Puff=Prop(FPlan::IronMiddle(),{5,5,5},TEXT("F4F1EA"),Rig,Ball);
        Puff->SetCastShadow(false);
    }
    ShowBreakfast();
}

// Brings the lobby in line with what is owned and what has been made today.
void AMotelSite::ShowBreakfast()
{
    if(!BreakfastRig || !BreakfastCover) return;
    for(USceneComponent* Set:{BreakfastCover.Get(),BreakfastRig.Get()})
    {
        const bool Shown=(Set==BreakfastRig.Get())==Kitchen.Owned;
        Set->SetVisibility(Shown,true);
        for(USceneComponent* C:Set->GetAttachChildren())
            if(auto* Mesh=Cast<UStaticMeshComponent>(C); Mesh && Mesh->ComponentTags.Num())
                Mesh->SetCollisionEnabled(Shown?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    }
    for(USceneComponent* C:BreakfastCover->GetAttachChildren())
        if(auto* Line=Cast<UTextRenderComponent>(C); Line && Line->Text.ToString().StartsWith(TEXT("$")))
            Line->SetText(FText::FromString(FString::Printf(TEXT("$%d"),FBreakfast::Price)));
    const FString Card[3]={Kitchen.Sign?TEXT("HELP"):TEXT("SELF-SERVE SIGN"),Kitchen.Sign?FString(TEXT("YOURSELF")):FString::Printf(TEXT("$%d"),FBreakfast::SignPrice),
        Kitchen.Sign?FString(TEXT("Mind the eyes")):FString::Printf(TEXT("after %d breakfasts"),FBreakfast::SignAfter)};
    const float Size[3]={Kitchen.Sign?7.f:4.1f,7.f,3.4f};
    for(int32 I=0;I<3;++I)
        if(BreakfastCard[I])
        {
            BreakfastCard[I]->SetText(FText::FromString(Card[I]));
            BreakfastCard[I]->SetWorldSize(Size[I]);
        }
    // A box the owner had left where the counter now stands moves out in front of it.
    if(Kitchen.Owned)
    {
        bool Moved=false;
        for(int32 I=0;I<MaxParcels;++I)
        {
            FParcel& P=Parcels[I];
            if(I==HeldParcel || P.Item==INDEX_NONE || P.Spot.X<0 || P.Spot.X>78 || FMath::Abs(P.Spot.Y-FPlan::MiddleY)>FPlan::Long/2+24) continue;
            P.Spot.X=96;
            Moved=true;
        }
        if(Moved) ShowParcels();
    }
    BreakfastShow.Crust=INDEX_NONE;
    MoveBreakfast();
}

// Puts every loose thing on the counter where the morning has got to.
void AMotelSite::MoveBreakfast()
{
    if(!BreakfastRig || !Kitchen.Owned) return;
    const FHandWork& H=Hands;
    FBreakfastShow& S=BreakfastShow;
    const bool Here=H.Task==Chore::Breakfast, Made=Kitchen.MadeToday(Register);
    const bool Cooking=Pan.Batter && !Pan.Out && !Made;
    const bool Cooked=Made || Pan.Out;
    const int32 Held=Here?H.Grab:INDEX_NONE;

    for(int32 I=0;I<3;++I) BreakfastCoffee[I]->SetVisibility(Made || ((Pan.Mugs>>I)&1));
    for(int32 I=0;I<2;++I)
    {
        const bool Out=Made || ((Pan.Fruit>>I)&1);
        BreakfastFruit[I]->SetRelativeLocation(Held==HoldFruit && Pan.ToPeel()==I?H.AtDepth(H.Cursor,FMath::Lerp(FPlan::Fruit(I),FPlan::FruitOut(I),.5)+FVector(0,0,8)):
            Out?FPlan::FruitOut(I):FPlan::Fruit(I));
    }
    // The pot and the jug hang a little above the pointer and tip over whatever they are for.
    if(Held==HoldPot)
    {
        double Nearest=1e9;
        for(int32 I=0;I<3;++I) Nearest=FMath::Min(Nearest,(H.Project(FPlan::Mug(I))-H.Cursor).Size());
        BreakfastPot->SetRelativeLocationAndRotation(H.AtDepth(H.Cursor,FPlan::Mug(1))+FVector(0,0,15),FRotator(0,0,Nearest<70?-32.f:0.f));
    }
    else BreakfastPot->SetRelativeLocationAndRotation(FPlan::Pot(),FRotator::ZeroRotator);
    if(Held==HoldJug)
    {
        const bool Over=(H.Project(FPlan::IronMiddle())-H.Cursor).Size()<150;
        BreakfastJug->SetRelativeLocationAndRotation(H.AtDepth(H.Cursor,FPlan::IronMiddle())+FVector(0,0,14),FRotator(0,0,Over?40.f:0.f));
    }
    else BreakfastJug->SetRelativeLocationAndRotation(FPlan::JugRest(),FRotator::ZeroRotator);

    // The lid shakes as it cooks, more so once there is something to see to.
    const double Shake=Cooking && S.Lid<.02f?FMath::Abs(FMath::Sin(S.Clock*19))*(Pan.Kind()==Fed::Soft?.8:2.4):0.;
    BreakfastLid->SetRelativeRotation(FRotator(LidUp*S.Lid+Shake,0,0));
    const TCHAR* Lamp=!Cooking?TEXT("5B4A44"):Pan.Kind()==Fed::Soft?TEXT("FF9A3D"):Pan.Kind()==Fed::Golden?TEXT("5BE07A"):TEXT("FF3B30");
    if(S.Lamp!=Lamp) { S.Lamp=Lamp; BreakfastLight->SetMaterial(0,Color(Lamp)); }

    // The waffle: in the iron, on its way across, or on its plate for the rest of the morning.
    BreakfastWaffle->SetVisibility(Cooked || (Cooking && S.Lid>.04f),true);
    const float Hop=Cooked?FMath::SmoothStep(.4f,1.f,Made && !Here?1.f:S.Hop):0.f;
    BreakfastWaffle->SetRelativeLocationAndRotation(FMath::Lerp(InIron(),OnPlate(),double(Hop))+FVector(0,0,26*FMath::Sin(UE_PI*Hop)),FRotator(0,360*Hop,0));
    const int32 Pattern=Made?Kitchen.Pattern:Kitchen.NextPattern();
    const int32 Crust=Made && !Pan.Out?(Kitchen.Kind==Fed::Soft?1:Kitchen.Kind==Fed::Burnt?3:2):CrustOf(Pan.Cook);
    if(S.Crust!=Crust || S.Pattern!=Pattern)
    {
        S.Crust=Crust;
        S.Pattern=Pattern;
        BreakfastFlat->SetMaterial(0,Color(Crusts[Crust].Flat));
        TArray<Waffle::FBump> Mine;
        for(const Waffle::FBump& Bump:Waffle::Bumps()) if(Bump.Pattern==Pattern) Mine.Add(Bump);
        for(int32 I=0;I<BreakfastBits;++I)
        {
            UStaticMeshComponent* Bit=BreakfastBumps[I];
            const bool Used=I<Mine.Num();
            Bit->SetHiddenInGame(!Used);
            if(!Used) continue;
            const Waffle::FBump& Bump=Mine[I];
            Bit->SetStaticMesh(Bump.Round?Ball:Cube);
            Bit->SetMaterial(0,Color(Crusts[Crust].Raised));
            // A hair apart in height, so bits that cross don't flicker.
            Bit->SetRelativeLocationAndRotation(FVector(-Bump.Up,-Bump.Right,.9+.02*I),FRotator(0,-Bump.Turn,0));
            Bit->SetRelativeScale3D(FVector(Bump.Tall,Bump.Wide,Bump.Round?2.2:1.4)/100.);
        }
    }

    // Steam while it cooks, smoke once it burns.
    const bool Burnt=Pan.Kind()==Fed::Burnt;
    const bool Puffing=Cooking || (Pan.Out && !Made && Burnt && S.Hop<1) || (Here && Made && Burnt && S.Hop<1);
    // See-through cards turned to the owner's eyes, in the opening's dust material. Without it they stay little balls.
    UStaticMesh* Card=Puffing?LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"),nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
    UMaterialInterface* Haze=Card?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Art/Opening/Materials/M_Opening_Dust.M_Opening_Dust"),nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
    FVector Eye=FPlan::IronMiddle()+FVector(100,0,60);
    if(const APlayerController* PC=Haze && GetWorld()?GetWorld()->GetFirstPlayerController():nullptr)
    {
        FRotator Aim;
        PC->GetPlayerViewPoint(Eye,Aim);
        Eye=GetActorTransform().InverseTransformPosition(Eye);
    }
    for(int32 I=0;I<BreakfastPuffCount;++I)
    {
        UStaticMeshComponent* Puff=BreakfastPuffs[I];
        Puff->SetVisibility(Puffing);
        if(!Puffing) continue;
        if(Haze && Puff->GetStaticMesh()!=Card)
        {
            Puff->SetStaticMesh(Card);
            auto* Skin=UMaterialInstanceDynamic::Create(Haze,this);
            Skin->SetVectorParameterValue(TEXT("Tint"),FLinearColor::FromSRGBColor(FColor::FromHex(S.Smoke?TEXT("5B5652"):TEXT("F4F1EA"))));
            Puff->SetMaterial(0,Skin);
        }
        const double Age=FMath::Frac(S.Clock*(Burnt?.7:.45)+double(I)/BreakfastPuffCount);
        const double Wide=(Burnt?1.7:1.)*(3+7*Age)*(Age>.75?(1-Age)*4:1.);
        Puff->SetRelativeLocation(FPlan::IronMiddle()+FVector(-3+3*FMath::Sin(Age*7+I*2.),(I%2?1:-1)*(5+4*Age),7+40*Age));
        if(!Haze)
        {
            Puff->SetRelativeScale3D(FVector(FMath::Max(.5,Wide)/100.));
            continue;
        }
        // Soft at the edges, so wider than a ball would be. It swells and thins away as it climbs.
        const FVector To=(Eye-Puff->GetRelativeLocation()).GetSafeNormal();
        Puff->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(To.Z,-1.,1.)))-90.,FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)),0));
        Puff->SetRelativeScale3D(FVector((Burnt?1.5:1.)*(9+15*Age)/100.));
        auto* Skin=Cast<UMaterialInstanceDynamic>(Puff->GetMaterial(0));
        if(!Skin) continue;
        Skin->SetScalarParameterValue(TEXT("Alpha"),float((Burnt?.85:.6)*FMath::Min(1.,Age*6)*(1-Age)));
        Skin->SetScalarParameterValue(TEXT("Spin"),float(I*.37+Age*.15));
    }
    if(S.Smoke!=Burnt)
    {
        S.Smoke=Burnt;
        const TCHAR* Hex=Burnt?TEXT("5B5652"):TEXT("F4F1EA");
        for(auto& Puff:BreakfastPuffs)
        {
            auto* Skin=Puff->GetStaticMesh()!=Ball?Cast<UMaterialInstanceDynamic>(Puff->GetMaterial(0)):nullptr;
            if(Skin) Skin->SetVectorParameterValue(TEXT("Tint"),FLinearColor::FromSRGBColor(FColor::FromHex(Hex)));
            else Puff->SetMaterial(0,Color(Hex));
        }
    }
}

bool AMotelSite::TickBreakfast(float Dt)
{
    if(!Kitchen.Owned || !BreakfastRig) return false;
    FBreakfastShow& S=BreakfastShow;
    const bool Here=Hands.Task==Chore::Breakfast;
    bool Moving=false;
    const bool Cooking=Pan.Batter && !Pan.Out;
    if(Cooking)
    {
        const float Was=Pan.Cook;
        Pan.Tick(Dt);
        if(Was<FBreakfastWork::Golden() && Pan.Cook>=FBreakfastWork::Golden()) AMotelSound::PlayAt(this,EMotelSound::DeskBell,FPlan::IronMiddle());
        // A burnt one shakes and smokes until the owner sees to it or the day ends.
        Moving=true;
    }
    if(!(Here && Hands.Grab==HoldHandle))
    {
        const float Goal=Here && !Cooking?1.f:0.f;
        if(S.Lid!=Goal)
        {
            S.Lid=FMath::FInterpConstantTo(S.Lid,Goal,Dt,3.2f);
            if(S.Lid==0.f && Goal==0.f) AMotelSound::PlayAt(this,EMotelSound::Pat,FPlan::IronMiddle());
            Moving=true;
        }
    }
    if(Pan.Out && S.Hop<1) { S.Hop=FMath::Min(1.f,S.Hop+Dt/1.1f); Moving=true; }
    if(S.Close>0)
    {
        S.Close-=Dt;
        Moving=true;
        if(S.Close<=0 && Here) PutAway();
    }
    if(!Moving) return false;
    S.Clock+=Dt;
    if(Hands.Task==Chore::Breakfast) GuideBreakfast();
    MoveBreakfast();
    return true;
}

// A new day, a loaded game: yesterday's half-made breakfast is cleared away.
void AMotelSite::ClearBreakfast()
{
    Pan=FBreakfastWork{};
    // The steam keeps its colour until it is next painted.
    const bool Smoke=BreakfastShow.Smoke;
    BreakfastShow=FBreakfastShow{};
    BreakfastShow.Smoke=Smoke;
    ShowBreakfast();
}

void AMotelSite::OpenBreakfast()
{
    if(Pan.Day!=Register.Day)
    {
        // The clerk's patience is not renewed by looking.
        const int32 HeldDay=BreakfastShow.HeldDay;
        const float Waited=BreakfastShow.Held;
        ClearBreakfast();
        BreakfastShow.HeldDay=HeldDay;
        BreakfastShow.Held=Waited;
        Pan.Day=Register.Day;
    }
    Hands=FHandWork{};
    Hands.Room=0;
    Hands.Task=Chore::Breakfast;
    FPlan::Frame(Hands);
    Hands.Cursor={0,60};
    Hands.Title=FString::Printf(TEXT("BREAKFAST FOR %d"),FBreakfast::Guests(Register));
    GuideBreakfast();
    SetActorTickEnabled(true);
}

void AMotelSite::GuideBreakfast()
{
    FHandWork& H=Hands;
    H.Guides.Reset();
    H.Hint=Pan.Hint();
    H.Fraction=float(Pan.Steps())/FBreakfastWork::AllSteps;
    H.Meter=FString::Printf(TEXT("%d of %d done"),Pan.Steps(),FBreakfastWork::AllSteps);
    if(BreakfastShow.Close>0) return;
    // The batter goes in first, so the rest can be done while it cooks.
    if(!Pan.Batter)
    {
        H.Guides.Add({H.Project(FPlan::JugRest()),H.Project(FPlan::IronMiddle()),TEXT("Batter"),70,HoldJug});
        return;
    }
    if(Pan.CanOpen()) H.Guides.Add({H.Project(HandleAt(BreakfastShow.Lid)),H.Project(HandleAt(1)),TEXT("Lift the lid"),62,HoldHandle});
    if(const int32 Mug=Pan.ToPour(); Mug!=INDEX_NONE) H.Guides.Add({H.Project(FPlan::Pot()),H.Project(FPlan::Mug(Mug)),TEXT("Coffee"),78,HoldPot});
    if(const int32 Bit=Pan.ToPeel(); Bit!=INDEX_NONE) H.Guides.Add({H.Project(FPlan::Fruit(Bit)),H.Project(FPlan::FruitOut(Bit)),TEXT("Fruit"),72,HoldFruit});
}

void AMotelSite::GripBreakfast(bool Pressed)
{
    FHandWork& H=Hands;
    H.Grab=INDEX_NONE;
    if(Pressed)
    {
        double Nearest=1e9;
        for(const FHandGuide& G:H.Guides)
        {
            const double Away=(G.From-H.Cursor).Size();
            if(Away>G.Radius || Away>=Nearest) continue;
            Nearest=Away;
            H.Grab=G.Item;
        }
        H.StartAmount=BreakfastShow.Lid;
        if(H.Grab!=INDEX_NONE) AMotelSound::Play(this,EMotelSound::Rustle);
    }
    // A lid let go too soon drops shut again.
    SetActorTickEnabled(true);
    MoveBreakfast();
}

void AMotelSite::StirBreakfast(FVector2D Previous)
{
    FHandWork& H=Hands;
    if(H.Grab==HoldJug && SweepDistance(H.Project(FPlan::IronMiddle()),Previous,H.Cursor)<70)
    {
        Pan.Batter=true;
        H.Grab=INDEX_NONE;
        AMotelSound::Play(this,EMotelSound::Wipe);
    }
    else if(H.Grab==HoldPot)
    {
        for(int32 I=0;I<3;++I)
        {
            if(((Pan.Mugs>>I)&1) || SweepDistance(H.Project(FPlan::Mug(I)),Previous,H.Cursor)>46) continue;
            Pan.Mugs|=uint8(1<<I);
            AMotelSound::Play(this,EMotelSound::Pat);
        }
        if(Pan.Mugs==FBreakfastWork::AllMugs) H.Grab=INDEX_NONE;
    }
    else if(H.Grab==HoldFruit)
    {
        const int32 Bit=Pan.ToPeel();
        if(Bit!=INDEX_NONE && SweepDistance(H.Project(FPlan::FruitOut(Bit)),Previous,H.Cursor)<64)
        {
            Pan.Fruit|=uint8(1<<Bit);
            H.Grab=INDEX_NONE;
            AMotelSound::Play(this,EMotelSound::Toss);
        }
    }
    else if(H.Grab==HoldHandle)
    {
        const double Travel=FMath::Max(40.,H.Project(HandleAt(0)).Y-H.Project(HandleAt(1)).Y);
        BreakfastShow.Lid=FMath::Clamp(H.StartAmount+float((H.Down.Y-H.Cursor.Y)/Travel),0.f,1.f);
        if(BreakfastShow.Lid>=LidEnough)
        {
            Pan.Out=true;
            BreakfastShow.Hop=0;
            H.Grab=INDEX_NONE;
            const uint8 How=Pan.Kind();
            AMotelSound::Play(this,How==Fed::Golden?EMotelSound::Happy:How==Fed::Burnt?EMotelSound::Complaint:EMotelSound::Pat,.4f);
        }
    }
    else return;
    if(Pan.Complete() && BreakfastShow.Close<=0)
    {
        BreakfastNews=ServeBreakfast();
        // A moment to look at it before stepping back.
        BreakfastShow.Close=Pan.Unpaid?1.2f:2.4f;
    }
    SetActorTickEnabled(true);
    GuideBreakfast();
    MoveBreakfast();
}

FString AMotelSite::ServeBreakfast()
{
    const int32 For=FBreakfast::Guests(Register);
    const bool New=!((Kitchen.Seen>>Kitchen.NextPattern())&1);
    Pan.Unpaid=!Kitchen.Serve(Register,Pan.Kind());
    if(Pan.Unpaid) return Kitchen.Refusal(Register);
    AMotelSound::Play(this,EMotelSound::ChoreDone,.5f);
    return Kitchen.News(For,New);
}

FString AMotelSite::BreakfastPrompt(bool ForSign) const
{
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
    if(Now<BreakfastShow.AskUntil[ForSign]) return FString::Printf(TEXT("Press again to pay $%d"),ForSign?FBreakfast::SignPrice:FBreakfast::Price);
    return ForSign?Kitchen.SignPrompt(Register):Kitchen.Prompt(Register,Pan);
}

FString AMotelSite::UseBreakfast(bool ForSign)
{
    if(!ForSign && Kitchen.Owned)
    {
        if(!Kitchen.Ready(Register)) return Kitchen.Refusal(Register);
        // All of it has been waiting for a bill to come in.
        if(Pan.Day==Register.Day && Pan.Complete())
        {
            const FString Reply=ServeBreakfast();
            ShowBreakfast();
            return Reply;
        }
        OpenBreakfast();
        return {};
    }
    const EBreakfastSale Can=ForSign?Kitchen.CheckSign(Register):Kitchen.Check(Register);
    const int32 Cost=ForSign?FBreakfast::SignPrice:FBreakfast::Price;
    switch(Can)
    {
    case EBreakfastSale::Here: return ForSign?TEXT("Guests help themselves when you don't make breakfast  /  Yours still tips best"):TEXT("");
    case EBreakfastSale::Level: return FString::Printf(TEXT("The breakfast counter needs level %d  /  Now level %d"),FBreakfast::GateLevel,Register.Level());
    case EBreakfastSale::Early: return FString::Printf(TEXT("Make %d breakfasts by hand first  /  %d so far"),FBreakfast::SignAfter,Kitchen.Made);
    case EBreakfastSale::Short:
        AMotelSound::Play(this,EMotelSound::Refused);
        return FString::Printf(TEXT("That costs $%d  /  You can spend $%d"),Cost,Register.ProjectBudget());
    default: break;
    }
    // As with the works outside: the first press names the price, and a second one a moment later pays.
    double& From=BreakfastShow.AskFrom[ForSign];
    double& Until=BreakfastShow.AskUntil[ForSign];
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
    if(Now>=Until || Now<From)
    {
        if(Now>=Until) From=Now+AskPause;
        Until=Now+AskSecondsLeft;
        return ForSign?FString::Printf(TEXT("Hang a Help Yourself sign for $%d?  /  Press again to pay"),Cost):FString::Printf(TEXT("Set up breakfast for $%d?  /  Press again to pay"),Cost);
    }
    Until=0;
    if((ForSign?Kitchen.BuySign(Register):Kitchen.Buy(Register))!=EBreakfastSale::Done) return {};
    AMotelSound::Play(this,EMotelSound::Purchase);
    ShowBreakfast();
    if(ForSign) return TEXT("HELP YOURSELF  /  Guests make a plain waffle on mornings you don't");
    return FBreakfast::Leaving(Register)?TEXT("Breakfast counter ready  /  Make some before guests check out"):TEXT("Breakfast counter ready  /  Make some tomorrow before checkout");
}

// The clerk gives the owner a little time to make breakfast before collecting the morning's first bills, and doesn't
// check anyone out from under them while they do.
bool AMotelSite::ClerkWaits(float Dt)
{
    if(Hands.Task==Chore::Breakfast) return true;
    FBreakfastShow& S=BreakfastShow;
    if(S.HeldDay!=Register.Day) { S.HeldDay=Register.Day; S.Held=0; }
    if(!Clerk.Hired() || !Kitchen.Ready(Register) || S.Held>=FBreakfast::ClerkWaits) return false;
    // The wait starts once the owner has read the day's summary.
    if(!Register.Report) S.Held+=Dt;
    return true;
}

// What the to-do line adds while there is breakfast to make.
FString AMotelSite::BreakfastLine() const
{
    if(!Kitchen.Ready(Register) || Kitchen.Sign) return {};
    return FString::Printf(TEXT("Make breakfast first?  $%d"),FBreakfast::Cost(Register));
}

// For the scripted playtest: the counter, for nothing, on a morning with three guests to check out.
bool AMotelSite::StageBreakfast()
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")) || Working() || !BreakfastRig) return false;
    Clerk=FDeskClerk{};
    ShowClerk(false);
    Route.Reset();
    Destination=INDEX_NONE;
    Register.Report=0;
    Register.ConfirmMorning=false;
    if(Register.Day<2) Register.Day=2;
    for(int32 I=0;I<MotelPlan::MaxRooms;++I)
    {
        Register.Stays[I]=FStay{};
        const bool Leaving=I<3;
        Rooms[I].Restore(int32(Leaving?ERoomState::Occupied:ERoomState::Ready),0);
        if(Leaving) Register.Stays[I]={I,FReception::Rate(I),Register.Day-1,FReception::Profile(I).Budget};
        Partial[I]=FWorkProgress{};
        Doors[I].Open=false;
        Refresh(I);
    }
    Register.OwedPower=Register.OwedWages=0;
    if(Register.Books.Cash<2000) Register.Books.Record(Register.Day,ELedger::RoomPayment,2000-Register.Books.Cash);
    Kitchen=FBreakfast{};
    Kitchen.Owned=true;
    ShowCustomer();
    ClearBreakfast();
    return true;
}
