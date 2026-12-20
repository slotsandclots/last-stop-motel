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

static_assert(FMotelGrowth::LevelAt(0) == 1 && FMotelGrowth::LevelAt(FMotelGrowth::StarsFor(FMotelGrowth::Levels)) == FMotelGrowth::Levels &&
    FMotelGrowth::GuestsAt(FMotelGrowth::Levels) == FMotelGrowth::Guests, "A new motel is level 1 and the top level brings the last guest");
