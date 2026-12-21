#include "HallOfFame.h"
#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

// The guest hall of fame on Room 101's lobby wall, between the lost and found case and the staff side.
// Seven frames, four over three. An empty one is a thin outline; a photo hangs over it once it is signed.
namespace
{
    constexpr double WallX = 276, WallY = -9.5;
    // The first photo is at the top left as you face the wall, which is the high X end.
    FVector FrameSpot(int32 V)
    {
        return V < 4 ? FVector(WallX + 54 - V * 36., WallY, 178) : FVector(WallX + 36 - (V - 4) * 36., WallY, 138);
    }
}

void AMotelSite::BuildHall()
{
    const FName Tag(TEXT("Fame"));
    // One solid board takes the aim for everything on it.
    Box({WallX, WallY + 1, 150}, {152, 2, 98}, TEXT("8F4A2E"), Tag);
    Label(TEXT("GUEST HALL OF FAME"), {WallX, WallY - .8, 109}, 7.5f, TEXT("FFF0C5"), -90);
    for (int32 V = 0; V < FHallOfFame::Count; ++V)
    {
        const FTraveler& Who = FReception::Profile(FVips::Visitor(V));
        const FVector Spot = FrameSpot(V);
        for (double Side : {-1., 1.})
        {
            Box(Spot + FVector(Side * 14.5, -.3, 0), {1, .6, 34}, TEXT("D8B98A"), NAME_None, nullptr, nullptr, false);
            Box(Spot + FVector(0, -.3, Side * 16.5), {30, .6, 1}, TEXT("D8B98A"), NAME_None, nullptr, nullptr, false);
        }
        USceneComponent* Photo = Part(NewObject<USceneComponent>(this), Spot);
        FamePhotos[V] = Photo;
        auto Piece = [&](FVector P, FVector D, FString Tint, UStaticMesh* Shape = nullptr)
        {
            Box(P, D, Tint, NAME_None, Photo, Shape, false);
        };
        // Frame, picture, a small portrait in the guest's own colours, and the caption plate.
        Piece({0, -.8, 0}, {31, 1.6, 35}, TEXT("D9A13B"));
        Piece({0, -1.8, 4}, {25, .6, 22}, TEXT("BFD9D4"));
        Piece({0, -2.4, -2}, {17, 1.4, 11}, Who.Coat, Ball.Get());
        Piece({0, -3, 6.5}, {9.5, 1.8, 11}, Who.Skin, Ball.Get());
        Piece({0, -3.4, 11}, {10.5, 1.6, 5.5}, Who.Hair, Ball.Get());
        Piece({0, -2, -12}, {27, .8, 6}, TEXT("2F3E44"));
        Label(Who.Name, {0, -2.8, -12}, 2.5f, TEXT("FFF0C5"), -90, Photo);
    }
    ShowFame();
}

void AMotelSite::ShowFame()
{
    for (int32 V = 0; V < FHallOfFame::Count; ++V)
        if (FamePhotos[V]) FamePhotos[V]->SetVisibility(Hall.Hung(V), true);
}

void AMotelSite::OpenFame()
{
    // The same kind of close-up as the lost and found beside it, with nothing to click.
    Hands = FHandWork{};
    Hands.Room = 0;
    Hands.Task = Chore::Finds;
    Hands.Fame = true;
    Hands.Frame({WallX, WallY - 165, 150}, {WallX, WallY, 150}, 700);
}
