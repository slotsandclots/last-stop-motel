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

    for(int32 I=0;I<MotelDressing::SitePiecesCount;++I)
        Place(MotelDressing::SitePieces[I],FVector::ZeroVector,nullptr);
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
