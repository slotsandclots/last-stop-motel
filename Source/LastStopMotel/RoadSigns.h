#pragma once
#include "CoreMinimal.h"

// Where the five-star banner and stars stand among the motel's other big signs (Fame.cpp and Works.cpp), in the
// site's own space. The front faces -X. The cloud checks look at them from all over the lot.
struct FRoadSigns
{
    struct FBoard
    {
        FVector Middle;
        FVector Size;
        double Low(int32 Axis) const { return Axis == 0 ? Middle.X - Size.X / 2 : Axis == 1 ? Middle.Y - Size.Y / 2 : Middle.Z - Size.Z / 2; }
        double High(int32 Axis) const { return Axis == 0 ? Middle.X + Size.X / 2 : Axis == 1 ? Middle.Y + Size.Y / 2 : Middle.Z + Size.Z / 2; }
    };
    // The billing under the giant donut, on the lobby roof.
    static FBoard Billing() { return {FVector(222, -130, 410), FVector(12, 424, 72)}; }
    // FIVE STARS stands on top of the roadside sign, high enough to leave room under it for the handyman's
    // weathervane. It is nearer the road than the donut's billing and higher, so from the lot it is always seen above it.
    static FBoard Banner() { return {FVector(-264, -493, 615), FVector(6, 264, 62)}; }
    // The banner's posts, one each side of the weathervane, from inside the sign's top up to the banner.
    static FBoard BannerPost(int32 I) { return {FVector(-264, I ? -377 : -609, 529), FVector(8, 8, 110)}; }
    static constexpr int32 Stars = 5;
    static constexpr double BannerStar = 22, DoorStar = 13;
    static FVector BannerStarAt(int32 I) { return FVector(-264, -593 + I * 50, 661); }
    // The small stars hang under RECEPTION in the half of the entrance nearest the rooms: the sign's near post
    // stands in front of the other half.
    static FVector DoorStarAt(int32 I) { return FVector(-38, -368 + I * 34, 198); }
    static FBoard DoorString() { return {FVector(-34, -300, 198), FVector(3, 160, 2)}; }
    // The roadside sign's post on that side.
    static FBoard SignPost() { return {FVector(-264, -414, 202), FVector(17, 17, 420)}; }
    // A star is two squares, one turned 45 degrees, so its points reach this far out.
    static double Reach(double Star) { return Star * .70710678; }
};
