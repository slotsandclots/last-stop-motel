#pragma once
#include "CoreMinimal.h"

// How the motel grows. Every star a guest leaves in a review counts toward the motel's level, for good:
// a bad week slows the climb but never takes a level away, and a five-star stay counts five times a
// one-star stay. Each level brings a new kind of guest to the desk, and later levels open bigger things
// to buy. Money can't buy a level; only reviews can. Levels are milestones on the way up; the motel's
// fame is still its star rating. The numbers here are placeholder tuning data. Any number in the game that is
// "static inline" instead of "static constexpr" can be changed while playing, on the debug menu (Tuning.h).
struct FMotelGrowth
{
    static constexpr int32 Levels = 4;
    // The six travelers who stop from the first day. Each level after the first adds one more.
    static constexpr int32 FirstGuests = 6;
    static constexpr int32 Guests = FirstGuests + Levels - 1;
    // Review stars, counted over the motel's whole life, that reach each level.
    static constexpr int32 UsualStars[Levels + 1] = {0, 0, 60, 200, 450};
    static inline int32 LevelStars[Levels + 1] = {0, 0, 60, 200, 450};
    // A level never needs fewer stars than the one before it, wherever the debug menu puts them.
    static int32 StarsFor(int32 Level)
    {
        int32 Most = 0;
        for (int32 I = 2; I <= Levels && I <= Level; ++I) Most = LevelStars[I] > Most ? LevelStars[I] : Most;
        return Most;
    }
    // Whether the debug menu has moved a level. A save then keeps everything it owns (FReception::Loose).
    static bool StarsMoved()
    {
        for (int32 I = 2; I <= Levels; ++I) if (LevelStars[I] != UsualStars[I]) return true;
        return false;
    }
    static int32 LevelAt(int32 Stars)
    {
        int32 Level = 1;
        while (Level < Levels && Stars >= StarsFor(Level + 1)) ++Level;
        return Level;
    }
    // Stars still to earn for the next level, or 0 at the top level.
    static int32 ToNext(int32 Stars)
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
    // Opening the wing, the big goal of level 2: the price, and the motel level and rating (in tenths of a star) it needs.
    inline int32 WingPrice = 1200;
    constexpr int32 WingLevel = 2;
    constexpr int32 WingRating = 40;
}

// Fixing up the place: one-time building works the owner buys out on the property, each at a sign board
// standing where the work will happen. Like the wing, each needs a motel level and a rating as well as the
// money, so cash alone can't rush them. Prices and requirements are placeholder tuning.
namespace SiteWork
{
    constexpr int32 Lot = 0, Sign = 1, Donut = 2;
    constexpr int32 Count = 3;
}

struct FSiteWorkPlan
{
    const TCHAR* Title;
    // A short name for the narrow aim prompt, and what buying it is called there.
    const TCHAR* Short;
    const TCHAR* Verb;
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
    // The owner still has to raise the room rates to collect it.
    static inline int32 LotBudget = 5;
    // The neon sign is seen from the highway at night. Drivers pull in for a cold can from the drinks machine
    // and drive on: more of them the better the motel's name, so the sign pays best for a motel that keeps
    // its rating up. Each wants this many items and pays at most this much for one. They buy after the
    // guests, from what is left, so the machine needs filling more often (Machines.h, FVending::Sell).
    static constexpr int32 DriverWants = 2;
    static constexpr int32 DriverMost = 3;
    static constexpr int32 DriversAt(int32 Tenths) { return Tenths >= 48 ? 5 : Tenths >= 44 ? 4 : Tenths >= 38 ? 3 : 2; }
    // The World's Largest Donut on the lobby roof, the biggest work of all. The neon only brings drivers
    // who drive on; the donut is what makes people stay. It brings this many more walk-ins a day, on top of
    // whatever the rating, the road report and a flickering sign leave, but never more guests than rooms
    // (FReception::Arrivals). So it fills a room on a slow day, and a full motel stays full.
    static constexpr int32 DonutWalkins = 1;
    // Day-trippers pull over for a photo whether there is a room or not, more of them the better the motel's
    // name, and each buys one souvenir at this price. The day's sales go in the till as the night is closed
    // (FReception::EndDay). A dead roadside sign doesn't stop them: nobody misses a donut that size.
    static inline int32 SouvenirPrice = 5;
    static constexpr int32 DayTrippersAt(int32 Tenths) { return Tenths >= 48 ? 10 : Tenths >= 44 ? 8 : Tenths >= 38 ? 6 : 4; }
    static const FSiteWorkPlan& Plan(int32 Work) { return Live(Work); }
    // The plan itself, for the debug menu to change.
    static FSiteWorkPlan& Live(int32 Work)
    {
        static FSiteWorkPlan Plans[SiteWork::Count] = {
            {TEXT("Repaved parking lot"), TEXT("Lot"), TEXT("Repave the lot"), TEXT("REPAVE THE LOT"), TEXT("Guests will pay $5 more"),
                TEXT("Goodbye, potholes  /  Guests pay $5 more: raise your rates"), 250, 2, 35},
            {TEXT("Neon sign"), TEXT("Neon"), TEXT("Light the neon"), TEXT("A NEON SIGN"), TEXT("Night drivers stop for drinks"),
                TEXT("The neon buzzes on  /  Drivers stop for cans at $3 or less"), 350, 3, 43},
            {TEXT("World's Largest Donut"), TEXT("Donut"), TEXT("Raise the donut"), TEXT("A GIANT DONUT"), TEXT("Fills a room on slow days"),
                TEXT("The donut is up  /  Day-trippers are already taking photos"), 2400, 3, 40},
        };
        return Plans[Work < 0 ? 0 : Work >= SiteWork::Count ? SiteWork::Count - 1 : Work];
    }
};

static_assert(MotelPlan::RoomAtY(0) == 0 && MotelPlan::RoomAtY(MotelPlan::FirstRooms * MotelPlan::RoomPitch) == -1 &&
    MotelPlan::RoomAtY(MotelPlan::RoomY(MotelPlan::FirstRooms)) == MotelPlan::FirstRooms && MotelPlan::RoomAtY(MotelPlan::NorthEnd) == -1 &&
    MotelPlan::WingLevel <= FMotelGrowth::Levels, "The drinks corner lies between Room 104 and the wing, and the wing's level can be reached");

static_assert(FMotelGrowth::GuestsAt(FMotelGrowth::Levels) == FMotelGrowth::Guests, "The top level brings the last guest");
