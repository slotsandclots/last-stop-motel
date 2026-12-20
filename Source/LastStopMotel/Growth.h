#pragma once
#include "CoreMinimal.h"

// How the motel grows. Every star a guest leaves in a review counts toward the motel's level, for good:
// a bad week slows the climb but never takes a level away, and a five-star stay counts five times a
// one-star stay. Each level brings a new kind of guest to the desk, and later levels open bigger things
// to buy. Money can't buy a level; only reviews can. Levels are milestones on the way up; the motel's
// fame is still its star rating. The numbers here are placeholder tuning data.
struct FMotelGrowth
{
    static constexpr int32 Levels = 4;
    // The six travelers who stop from the first day. Each level after the first adds one more.
    static constexpr int32 FirstGuests = 6;
    static constexpr int32 Guests = FirstGuests + Levels - 1;
    // Review stars, counted over the motel's whole life, that reach each level.
    static constexpr int32 StarsFor(int32 Level) { return Level <= 1 ? 0 : Level == 2 ? 60 : Level == 3 ? 200 : 450; }
    static constexpr int32 LevelAt(int32 Stars)
    {
        int32 Level = 1;
        while (Level < Levels && Stars >= StarsFor(Level + 1)) ++Level;
        return Level;
    }
    // Stars still to earn for the next level, or 0 at the top level.
    static constexpr int32 ToNext(int32 Stars)
    {
        const int32 Level = LevelAt(Stars);
        return Level >= Levels ? 0 : StarsFor(Level + 1) - Stars;
    }
    // How many different travelers stop at a motel of this level.
    static constexpr int32 GuestsAt(int32 Level) { return FirstGuests + (Level < 1 ? 1 : Level > Levels ? Levels : Level) - 1; }
    // The level at which a traveler first stops: 1 for the first six.
    static constexpr int32 LevelOf(int32 Visitor) { return Visitor < FirstGuests ? 1 : Visitor - FirstGuests + 2; }
    static const TCHAR* Title(int32 Level)
    {
        return Level <= 1 ? TEXT("Roadside stop") : Level == 2 ? TEXT("Worth the detour") : Level == 3 ? TEXT("Local favorite") : TEXT("Talk of the highway");
    }
    // The kind of guest a level brings, for the notice when the motel reaches it. Level 1 brings nobody new.
    static const TCHAR* Brings(int32 Level)
    {
        return Level == 2 ? TEXT("Birdwatchers") : Level == 3 ? TEXT("Touring musicians") : Level >= 4 ? TEXT("Antique pickers") : TEXT("");
    }
};

// Where the guest rooms stand and how many there can be. Rooms 101 to 104 run north from the office in one
// block. The wing (Rooms 105 and 106) is a second block past the drinks corner. It is there from the first
// day, boarded up, and the owner pays to open it once the motel has the level and the rating for it.
namespace MotelPlan
{
    constexpr int32 FirstRooms = 4;
    constexpr int32 WingRooms = 2;
    constexpr int32 MaxRooms = FirstRooms + WingRooms;
    // Each room is 4.6 m wide. The drinks corner fills the gap between Room 104 and the wing.
    constexpr double RoomPitch = 460;
    constexpr double WingGap = 320;
    // The south wall of a room, as a distance north of Room 101's (centimetres along the site's Y).
    constexpr double RoomY(int32 Room) { return Room * RoomPitch + (Room >= FirstRooms ? WingGap : 0); }
    // The middle of a room's doorway.
    constexpr double DoorY(int32 Room) { return RoomY(Room) + 100; }
    // The north end of the building, past the last wing room.
    constexpr double NorthEnd = MaxRooms * RoomPitch + WingGap;
    // Which room a point that far north is in, or -1 for the lobby, the drinks corner and beyond the building.
    constexpr int32 RoomAtY(double Y)
    {
        for (int32 Room = 0; Room < MaxRooms; ++Room)
            if (Y >= RoomY(Room) && Y < RoomY(Room) + RoomPitch) return Room;
        return -1;
    }
    // Opening the wing: the price, and the motel level and rating (in tenths of a star) it needs.
    constexpr int32 WingPrice = 600;
    constexpr int32 WingLevel = 3;
    constexpr int32 WingRating = 40;
}

// Fixing up the place: one-time building works the owner buys out on the property, each at a sign board
// standing where the work will happen. Like the wing, each needs a motel level and a rating as well as the
// money, so cash alone can't rush them. Prices and requirements are placeholder tuning.
namespace SiteWork
{
    constexpr int32 Lot = 0, Sign = 1;
    constexpr int32 Count = 2;
}

struct FSiteWorkPlan
{
    const TCHAR* Title;
    // The board's two lines out on the property: what it is, then what it does.
    const TCHAR* Board;
    const TCHAR* Effect;
    // Said once it is paid for.
    const TCHAR* Done;
    int32 Price;
    int32 Level;
    // In tenths of a star.
    int32 Rating;
};

struct FSiteWorks
{
    // A repaved lot puts guests in a better mood before they reach the desk: each hopes to pay this much more.
    static constexpr int32 LotBudget = 5;
    // The neon sign is seen from the highway: this many more walk-ins a day, while there are rooms for them.
    static constexpr int32 SignArrivals = 1;
    static const FSiteWorkPlan& Plan(int32 Work)
    {
        static const FSiteWorkPlan Plans[SiteWork::Count] = {
            {TEXT("Repaved parking lot"), TEXT("REPAVE THE LOT"), TEXT("Guests hope to pay $5 more"),
                TEXT("Lot repaved  /  Guests now hope to pay $5 more"), 250, 2, 40},
            {TEXT("Neon sign"), TEXT("A NEON SIGN"), TEXT("One more walk-in a day"),
                TEXT("The neon is lit  /  One more walk-in a day, while there are rooms"), 350, 3, 43},
        };
        return Plans[Work < 0 ? 0 : Work >= SiteWork::Count ? SiteWork::Count - 1 : Work];
    }
};

static_assert(MotelPlan::RoomAtY(0) == 0 && MotelPlan::RoomAtY(MotelPlan::FirstRooms * MotelPlan::RoomPitch) == -1 &&
    MotelPlan::RoomAtY(MotelPlan::RoomY(MotelPlan::FirstRooms)) == MotelPlan::FirstRooms && MotelPlan::RoomAtY(MotelPlan::NorthEnd) == -1 &&
    MotelPlan::WingLevel <= FMotelGrowth::Levels, "The drinks corner lies between Room 104 and the wing, and the wing's level can be reached");

static_assert(FMotelGrowth::LevelAt(0) == 1 && FMotelGrowth::LevelAt(FMotelGrowth::StarsFor(FMotelGrowth::Levels)) == FMotelGrowth::Levels &&
    FMotelGrowth::GuestsAt(FMotelGrowth::Levels) == FMotelGrowth::Guests, "A new motel is level 1 and the top level brings the last guest");
