#pragma once
#include "CoreMinimal.h"
#include "Reception.h"
#include "Themes.h"
#include "Events.h"
#include "Vip.h"
#include "GoldStars.h"
#include "Pool.h"

// What a famous motel has besides a 5.0 rating (blueprint section 6, "The climb"): a list the owner can see from the
// first day on the Tab panel, each line with a tick or the one thing it still needs. Fame.h asks for all of it.
// Every line is something the owner builds up and keeps: none of them can be lost again, and nothing the owner
// chose earlier rules one out. A room's kit makes way for a suite, a VIP who left unhappy comes back, a refused
// or badly run event is followed by another offer, and money always comes in.
namespace RoadStep
{
    // In the order the Tab panel lists them.
    constexpr int32 Level = 0, Wing = 1, Donut = 2, Suites = 3, Photos = 4, Events = 5, Stars = 6, Pool = 7, Count = 8;
}

struct FRoadToFive
{
    // All the tuning is here, with GoldStars.h for what the stars cost. Two suites, so the owner still chooses, and
    // the dearest one is never needed. Five photos, so two VIPs can go home unhappy without holding anything up.
    static constexpr int32 GateLevel = FMotelGrowth::Levels;
    static inline int32 NeedSuites = 2;
    static inline int32 NeedPhotos = 5;
    // Of any kind: which one is offered is up to Events.h, and a kind that went badly may not come round for months.
    static inline int32 NeedEvents = 3;
    static inline int32 NeedStars = FReception::MaxRooms;
    // Stages of the swimming pool (Pool.h), finished and not only paid for.
    static inline int32 NeedPool = PoolStage::Count;
    // An event counts once it went fine or better: 1 is fair and 2 is great (Events.h).
    static constexpr int32 GoodGrade = 1;

    // The motel as it stands.
    int32 Level = 1, Rating = 0, StarsToGo = 0;
    bool Wing = false, Donut = false;
    // Whether some room could take the next gold star, guests aside, and whether one is still to be refurbished for it.
    bool StarReady = false, StarNeedsWork = false;
    int32 Suites = 0, Photos = 0, Events = 0, Golden = 0, NextStar = FGoldStars::FirstPrice;
    // Stages of the pool finished, and whether the builders are at the next one.
    int32 Pool = 0;
    bool PoolBusy = false;

    // Hosted is how many weekend events have gone well here (Fame.h).
    static FRoadToFive Of(const FReception& Desk, const FRoomThemes& Themes, const FGoldStars& Gold, int32 Hosted, const FSwimPool& Swim = FSwimPool())
    {
        FRoadToFive Out;
        Out.Level = Desk.Level();
        Out.Rating = Desk.Rating();
        Out.StarsToGo = FMath::Max(0, FMotelGrowth::StarsFor(GateLevel) - Desk.LifetimeStars());
        Out.Wing = Desk.Wing;
        Out.Donut = Desk.HasWork(SiteWork::Donut);
        for (int32 S = 0; S < Suite::Count; ++S) Out.Suites += Themes.Built(S);
        Out.Photos = Desk.Photos;
        Out.Golden = Gold.Count();
        Out.NextStar = Gold.Price();
        Out.Events = Hosted;
        Out.Pool = Swim.Built;
        Out.PoolBusy = Swim.Working();
        for (int32 I = 0; I < FReception::MaxRooms; ++I)
        {
            if (!Desk.IsOpen(I) || Gold.In(I)) continue;
            const bool Fit = I >= FReception::FirstRooms || Desk.IsRefurbished(I);
            Out.StarReady |= Fit;
            Out.StarNeedsWork |= !Fit;
        }
        return Out;
    }
    bool Met(int32 Step) const
    {
        switch (Step)
        {
        case RoadStep::Level: return Level >= GateLevel;
        case RoadStep::Wing: return Wing;
        case RoadStep::Donut: return Donut;
        case RoadStep::Suites: return Suites >= NeedSuites;
        case RoadStep::Photos: return Photos >= NeedPhotos;
        case RoadStep::Events: return Events >= NeedEvents;
        case RoadStep::Stars: return Golden >= NeedStars;
        case RoadStep::Pool: return Pool >= NeedPool;
        default: return false;
        }
    }
    int32 Mask() const
    {
        int32 Bits = 0;
        for (int32 I = 0; I < RoadStep::Count; ++I) if (Met(I)) Bits |= 1 << I;
        return Bits;
    }
    int32 Done() const
    {
        int32 N = 0;
        for (int32 I = 0; I < RoadStep::Count; ++I) N += Met(I);
        return N;
    }
    bool All() const { return Done() == RoadStep::Count; }

    // What a line is called: for the notice when it is done, and the ticks on the ending's card.
    static const TCHAR* Name(int32 Step)
    {
        static const TCHAR* Names[RoadStep::Count] = {TEXT("Level 4"), TEXT("The wing"), TEXT("The donut"), TEXT("Two suites"),
            TEXT("Five photos"), TEXT("Three events"), TEXT("Gold stars"), TEXT("The pool")};
        // A count changed on the debug menu isn't the one in the name.
        if (Step == RoadStep::Suites && NeedSuites != 2) return TEXT("Suites");
        if (Step == RoadStep::Photos && NeedPhotos != 5) return TEXT("Photos");
        if (Step == RoadStep::Events && NeedEvents != 3) return TEXT("Events");
        return Names[FMath::Clamp(Step, 0, RoadStep::Count - 1)];
    }
    // One line of the list. Done says what stands, and anything else the one thing it needs next.
    FString Line(int32 Step) const
    {
        switch (Step)
        {
        case RoadStep::Level:
            return Met(Step) ? FString::Printf(TEXT("Motel level %d"), GateLevel) :
                FString::Printf(TEXT("Motel level %d  /  %d more review stars"), GateLevel, StarsToGo);
        case RoadStep::Wing:
            return Met(Step) ? FString(TEXT("The closed wing is open")) :
                FString(TEXT("The closed wing  /  ")) + Need(MotelPlan::WingLevel, MotelPlan::WingRating, MotelPlan::WingPrice, TEXT("at its doors"));
        case RoadStep::Donut:
        {
            const FSiteWorkPlan& Plan = FSiteWorks::Plan(SiteWork::Donut);
            return Met(Step) ? FString(TEXT("The giant donut is up")) :
                FString(TEXT("The giant donut  /  ")) + Need(Plan.Level, Plan.Rating, Plan.Price, TEXT("at its board"));
        }
        case RoadStep::Suites:
            return Tally(TEXT("Themed suites"), Suites, NeedSuites, Level < FSuites::Plan(Suite::Cowboy).Level ? FSuites::Plan(Suite::Cowboy).Level : 0);
        case RoadStep::Photos:
            return Tally(TEXT("Signed VIP photos"), Photos, NeedPhotos, Level < FVips::TierLevel(0) ? FVips::TierLevel(0) : 0);
        case RoadStep::Events:
            return Tally(TEXT("Weekend events done well"), Events, NeedEvents, Level < FMotelEvents::HostLevel ? FMotelEvents::HostLevel : 0);
        case RoadStep::Pool:
        {
            const FPoolPlan& Next = FSwimPool::Plan(Pool);
            const FString Count = Tally(TEXT("Swimming pool"), Pool, NeedPool, !Pool && !PoolBusy && Level < Next.Level ? Next.Level : 0);
            if (Met(Step) || (!Pool && !PoolBusy && Level < Next.Level)) return Count;
            return PoolBusy ? Count + TEXT(", builders at work") : Count + TEXT(", ") + Need(Next.Level, Next.Rating, Next.Price, TEXT("at its board"));
        }
        default:
        {
            const FString Count = Tally(TEXT("Gold star rooms"), Golden, NeedStars, Level < FGoldStars::GateLevel ? FGoldStars::GateLevel : 0);
            return Met(Step) || Level < FGoldStars::GateLevel ? Count : Count + FString::Printf(TEXT(", next $%d"), NextStar);
        }
        }
    }

    // The same for the to-do line, which breaks its rows at a slash. Only the things collected ever get there.
    FString Short(int32 Step) const
    {
        if (Step == RoadStep::Photos) return FString::Printf(TEXT("signed VIP photos, %d of %d"), Photos, NeedPhotos);
        if (Step == RoadStep::Events) return FString::Printf(TEXT("weekend events, %d of %d"), Events, NeedEvents);
        if (Step == RoadStep::Pool && PoolBusy) return TEXT("the pool's builders to finish");
        return FString(Name(Step));
    }

private:
    // A thing bought once: the level, the rating or the money it is waiting for.
    FString Need(int32 AtLevel, int32 AtRating, int32 Price, const TCHAR* Where) const
    {
        if (Level < AtLevel) return FString::Printf(TEXT("needs level %d"), AtLevel);
        if (Rating < AtRating) return FString::Printf(TEXT("needs %d.%d stars"), AtRating / 10, AtRating % 10);
        return FString::Printf(TEXT("$%d %s"), Price, Where);
    }
    // A thing collected: how many, and the level it starts at while the motel is below it.
    static FString Tally(const TCHAR* What, int32 Have, int32 Want, int32 FromLevel)
    {
        const FString Text = FString::Printf(TEXT("%s  /  %d of %d"), What, FMath::Min(Have, Want), Want);
        return Have < Want && FromLevel ? Text + FString::Printf(TEXT(", from level %d"), FromLevel) : Text;
    }
};
