#include "Themes.h"
#include "MotelSite.h"
#include "ThemeData.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

static_assert(MotelThemes::Kits==FRoomThemes::Count,"Tools/Art/room_themes.py needs one decor kit for every theme in Themes.h");

// Every room gets each theme's decor once, hidden, from ThemeData.h (written by Tools/Art/room_themes.py).
// ShowThemes turns on the kit a room wears. None of it has collision, so it never blocks the aim dot,
// a drag or a walk, and it keeps clear of the bed covers and of everything a refurbished room adds.
void AMotelSite::BuildThemes(int32 I)
{
    for(int32 T=0;T<FRoomThemes::Count;++T)
    {
        auto* G=Part(NewObject<USceneComponent>(this),{0,MotelPlan::RoomY(I),0});
        ThemeRigs[I*FRoomThemes::Count+T]=G;
        for(int32 K=MotelThemes::PieceStart[T];K<MotelThemes::PieceStart[T+1];++K)
        {
            const MotelThemes::FPiece& P=MotelThemes::Pieces[K];
            UStaticMesh* Shape=Cube.Get();
            if(P.Shape==MotelThemes::ShapeTube) Shape=Tube.Get();
            else if(P.Shape==MotelThemes::ShapeBall) Shape=Ball.Get();
            UStaticMeshComponent* C=Box(FVector(P.X,P.Y,P.Z),FVector(P.SizeX,P.SizeY,P.SizeZ),FString(P.Hex),NAME_None,G,Shape,false);
            if(P.Pitch!=0.f || P.Yaw!=0.f || P.Roll!=0.f) C->SetRelativeRotation(FRotator(P.Pitch,P.Yaw,P.Roll));
            C->SetCastShadow(P.Shadow);
        }
        for(int32 K=MotelThemes::SignStart[T];K<MotelThemes::SignStart[T+1];++K)
        {
            const MotelThemes::FSign& S=MotelThemes::Signs[K];
            Label(FString(S.Text),FVector(S.X,S.Y,S.Z),S.Height,FString(S.Hex),S.Yaw,G);
        }
        G->SetVisibility(false,true);
    }
}

void AMotelSite::ShowThemes()
{
    // The desk knows which rooms are themed, for a VIP who asks for one.
    Register.Decor=FVips::Decor(Themes);
    for(int32 I=0;I<MotelPlan::MaxRooms;++I)
        for(int32 T=0;T<FRoomThemes::Count;++T)
            if(USceneComponent* G=ThemeRigs[I*FRoomThemes::Count+T]) G->SetVisibility(Themes.In(I)==T,true);
    ShowSuites();
}

// A theme row's button on the Themes page: puts that kit up in the room picked at the top of the page.
void AMotelSite::ThemeClick(int32 T)
{
    auto& S=Supplier;
    const int32 Room=S.ThemeRoom;
    if(T<0 || T>=FRoomThemes::Count || !Register.IsOpen(Room)) return;
    const FThemeKit& Kit=FRoomThemes::Kit(T);
    const int32 Old=Themes.In(Room);
    switch(Themes.Buy(Room,T,Register))
    {
    case EThemeSale::Done:
        ShowThemes();
        S.Note=Old==RoomTheme::None?FString::Printf(TEXT("Paid $%d. Room %d is %s now. %s."),Kit.Price,101+Room,Kit.Name,Kit.Fans):
            FString::Printf(TEXT("Paid $%d. Room %d: %s replaces %s."),Kit.Price,101+Room,Kit.Name,FRoomThemes::Kit(Old).Name);
        break;
    case EThemeSale::Same:
        S.Note=FString::Printf(TEXT("Room %d is already %s."),101+Room,Kit.Name);
        break;
    case EThemeSale::Occupied:
        S.Note=FString::Printf(TEXT("Room %d has a guest. Redecorate after they check out."),101+Room);
        break;
    case EThemeSale::Suite:
        S.Note=FString::Printf(TEXT("Room %d is the %s. Move the suite first, on the Suites sheet."),101+Room,FRoomThemes::Kit(Old).Name);
        break;
    case EThemeSale::Short:
        S.Note=FString::Printf(TEXT("Not enough cash. This costs $%d and you can spend $%d.%s"),Kit.Price,Register.ProjectBudget(),*Register.ReserveWhy());
        break;
    default:
        break;
    }
}
