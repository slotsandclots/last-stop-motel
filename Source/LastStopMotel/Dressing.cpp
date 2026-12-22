#include "MotelSite.h"
#include "DressingData.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"

// Lived-in props, room dressing and small details. The pieces come from
// DressingData.h, which Tools/Art/motel_dressing.py writes. Nearly all of
// them have no collision, so they never block the aim dot, a drag or a walk.
void AMotelSite::Dressing()
{
    auto Place=[this](const MotelDressing::FPiece& P, FVector Shift, USceneComponent* Parent)
    {
        UStaticMesh* Shape=Cube.Get();
        if(P.Shape==MotelDressing::ShapeTube) Shape=Tube.Get();
        else if(P.Shape==MotelDressing::ShapeBall) Shape=Ball.Get();
        UStaticMeshComponent* C=Box(FVector(P.X,P.Y,P.Z)+Shift,FVector(P.SizeX,P.SizeY,P.SizeZ),
            FString(P.Hex),NAME_None,Parent,Shape,P.Solid);
        if(P.Pitch!=0.f || P.Yaw!=0.f || P.Roll!=0.f)
            C->SetRelativeRotation(FRotator(P.Pitch,P.Yaw,P.Roll));
        C->SetCastShadow(P.Shadow);
    };
    auto Lamp=[this](const MotelDressing::FLamp& L, FVector Shift)
    {
        Glow(FVector(L.X,L.Y,L.Z)+Shift,L.Strength,L.Radius,FColor(L.R,L.G,L.B));
    };
    auto Sign=[this](const MotelDressing::FSign& S, FVector Shift)
    {
        Label(FString(S.Text),FVector(S.X,S.Y,S.Z)+Shift,S.Height,FString(S.Hex),S.Yaw);
    };

    const int32 First=BuiltParts.Num();
    for(int32 I=0;I<MotelDressing::SitePiecesCount;++I)
        Place(MotelDressing::SitePieces[I],FVector::ZeroVector,nullptr);
    // Props with a model of their own. Each stands in for the pieces whose centres lie in its bounds, which stay
    // solid where they were. The lettering is kept.
    struct FProp { const TCHAR* Slot; FVector Pivot; FBox Bounds; };
    static const FProp Props[]=
    {
        {TEXT("Site_CoffeeBar"),{490,-495,0},FBox(FVector(470,-535,30),FVector(510,-450,115))},
        {TEXT("Site_CeilingFan"),{300,-470,265},FBox(FVector(260,-510,260),FVector(340,-430,280))},
        {TEXT("Site_PotCactus"),{-38,-250,0},FBox(FVector(-40,-270,10),FVector(-36,-230,110))},
        {TEXT("Site_NewsBox"),{-35,-205,0},FBox(FVector(-55,-206,45),FVector(-34,-204,105))},
        {TEXT("Site_Bench"),{-45,-125,0},FBox(FVector(-63,-161,20),FVector(-25,-89,90))},
        {TEXT("Site_AshCan"),{-35,-40,0},FBox(FVector(-36,-41,30),FVector(-34,-39,80))},
        {TEXT("Site_AshCan"),{-30,650,0},FBox(FVector(-31,649,30),FVector(-29,651,85))},
        {TEXT("Site_PayPhone"),{140,-840,150},FBox(FVector(130,-855,115),FVector(160,-839,190))},
        {TEXT("Site_DrinksMachine"),{95,1885,0},FBox(FVector(75,1884,20),FVector(125,1925,145))},
        {TEXT("Site_IceMachine"),{205,1883,0},FBox(FVector(204,1882,60),FVector(206,1920,130))},
        {TEXT("Site_Bin"),{290,1880,0},FBox(FVector(289,1879,30),FVector(291,1881,70))},
        {TEXT("Site_Chair"),{-42,430,0},FBox(FVector(-60,412,18),FVector(-23,448,68))},
        {TEXT("Site_Chair"),{-42,1350,0},FBox(FVector(-60,1332,18),FVector(-23,1368,68))},
        {TEXT("Site_Wagon"),{-570,1491,0},FBox(FVector(-815,1390,25),FVector(-335,1595,170))},
    };
    for(const FProp& Prop:Props)
        if(PlaceArt(Prop.Slot,Prop.Pivot,BuiltParts.Num()))
            for(int32 I=0;I<MotelDressing::SitePiecesCount;++I)
            {
                const MotelDressing::FPiece& P=MotelDressing::SitePieces[I];
                if(Prop.Bounds.IsInsideOrOn(FVector(P.X,P.Y,P.Z))) Retire(BuiltParts[First+I]);
            }
    for(int32 I=0;I<MotelDressing::SiteLampsCount;++I)
        Lamp(MotelDressing::SiteLamps[I],FVector::ZeroVector);
    for(int32 I=0;I<MotelDressing::SiteSignsCount;++I)
        Sign(MotelDressing::SiteSigns[I],FVector::ZeroVector);

    for(int32 Room=0;Room<MotelPlan::MaxRooms;++Room)
    {
        const FVector Shift(0,MotelPlan::RoomY(Room),0);
        for(int32 I=0;I<MotelDressing::RoomPiecesCount;++I)
        {
            const MotelDressing::FPiece& P=MotelDressing::RoomPieces[I];
            if(P.Only>=0 && P.Only!=Room) continue;
            // Door pieces ride on the sliding door, in the door's own frame.
            if(P.Parent==MotelDressing::OnDoor) Place(P,FVector::ZeroVector,Pivots[Room]);
            else Place(P,Shift,nullptr);
        }
        for(int32 I=0;I<MotelDressing::RoomLampsCount;++I)
            if(MotelDressing::RoomLamps[I].Only<0 || MotelDressing::RoomLamps[I].Only==Room)
                Lamp(MotelDressing::RoomLamps[I],Shift);
        for(int32 I=0;I<MotelDressing::RoomSignsCount;++I)
            if(MotelDressing::RoomSigns[I].Only<0 || MotelDressing::RoomSigns[I].Only==Room)
                Sign(MotelDressing::RoomSigns[I],Shift);
    }
}
