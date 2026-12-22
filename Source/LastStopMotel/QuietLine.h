#pragma once
#include "CoreMinimal.h"
#include "Breakfast.h"
#include "Machines.h"
#include "Reception.h"
#include "RoadToFive.h"
#include "Themes.h"

// What the motel could go for next, for the to-do line (Shift.cpp). Goal is the one big thing to save for, shown at the
// end of every day with the way to morning, whether anybody is on staff or not. Next is for a quiet moment in the day,
// after who is busy with what, and has room for the next hire too. Both take
// the road to five stars, for the gold stars and whatever else it asks for. They only read prices and rules kept elsewhere.
struct FQuietLine
{
    struct FGoal
    {
        FString Name;
        int32 Price = 0;
        int32 Level = 0;
        int32 Rating = 0;
        // What the till can put toward it.
        int32 Purse = 0;
        // The wing, the works outside and the suites, as against a machine for the drinks corner.
        bool Big = true;
        bool Earned(const FReception& Desk) const { return Desk.Level() >= Level && Desk.Rating() >= Rating; }
    };
    // Everything big the motel doesn't have yet.
    static TArray<FGoal> Goals(const FReception& Desk, const FVending& Vending, const FRoomThemes& Decor, const FRoadToFive* Road = nullptr, const FBreakfast* Kitchen = nullptr)
    {
        TArray<FGoal> List;
        const int32 Big = Desk.ProjectBudget();
        if (!Vending.Has(Machine::Vending)) List.Add(FGoal{TEXT("a drinks machine"), FVending::Price(Machine::Vending), 0, 0, Big, false});
        if (!Vending.Has(Machine::Ice)) List.Add(FGoal{TEXT("an ice machine"), FVending::Price(Machine::Ice), 0, 0, Big, false});
        if (Kitchen && !Kitchen->Owned) List.Add(FGoal{TEXT("the breakfast counter"), FBreakfast::Price, FBreakfast::GateLevel, 0, Big});
        if (!Desk.Wing) List.Add(FGoal{TEXT("the closed wing"), MotelPlan::WingPrice, MotelPlan::WingLevel, MotelPlan::WingRating, Big});
        for (int32 I = 0; I < SiteWork::Count; ++I)
        {
            // The neon waits for the drinks machine, which is on the list itself until then.
            if (Desk.HasWork(I) || !Vending.WorkReady(I)) continue;
            const FSiteWorkPlan& Plan = FSiteWorks::Plan(I);
            List.Add(FGoal{I == SiteWork::Lot ? TEXT("a repaved lot") : I == SiteWork::Sign ? TEXT("the neon sign") : TEXT("the giant donut"),
                Plan.Price, Plan.Level, Plan.Rating, Big});
        }
        for (int32 S = 0; S < Suite::Count; ++S)
            if (!Decor.Built(S))
                List.Add(FGoal{FString::Printf(TEXT("the %s"), FSuites::Plan(S).Name), FSuites::Plan(S).Price, FSuites::Plan(S).Level, FSuites::Plan(S).Rating, Big});
        // The pool's next stage, once the builders are done with the last one.
        if (Road && !Road->PoolBusy && Road->Pool < PoolStage::Count)
        {
            const FPoolPlan& Next = FSwimPool::Plan(Road->Pool);
            List.Add(FGoal{Next.Goal, Next.Price, Next.Level, Next.Rating, Big});
        }
        // A gold star only while some room can take one. Otherwise the next step is getting a room fit for it, or
        // opening the wing, which is on the list already.
        if (Road && !Road->Met(RoadStep::Stars))
        {
            if (Road->StarReady) List.Add(FGoal{TEXT("a gold star room"), Road->NextStar, FGoldStars::GateLevel, 0, Big});
            else if (Road->StarNeedsWork && Desk.Level() >= FGoldStars::GateLevel) List.Add(FGoal{TEXT("a refurbished room"), FReception::RefurbPrice, 0, 0, Big});
        }
        return List;
    }
    // What to go for, or INDEX_NONE when it is all bought. Something big the motel has earned comes first: one the till
    // can pay for, or else the cheapest. Until then a machine for the drinks corner, then the big thing it could earn first.
    static int32 Pick(const TArray<FGoal>& List, const FReception& Desk)
    {
        auto Rank = [&](const FGoal& G) { return !G.Earned(Desk) ? 3 : !G.Big ? 2 : G.Purse >= G.Price ? 0 : 1; };
        int32 Best = INDEX_NONE;
        for (int32 I = 0; I < List.Num(); ++I)
        {
            if (Best == INDEX_NONE) { Best = I; continue; }
            const FGoal& A = List[I];
            const FGoal& B = List[Best];
            const int32 Mine = Rank(A), Theirs = Rank(B);
            if (Mine != Theirs) { if (Mine < Theirs) Best = I; continue; }
            // Of two still to earn, the one with the lower level, then the lower rating.
            if (Mine == 3 && A.Level != B.Level) { if (A.Level < B.Level) Best = I; continue; }
            if (Mine == 3 && A.Rating != B.Rating) { if (A.Rating < B.Rating) Best = I; continue; }
            if (A.Price < B.Price) Best = I;
        }
        return Best;
    }
    // The current goal in a few words. Never empty. With everything bought, it is what the road to five stars still asks for.
    static FString Goal(const FReception& Desk, const FVending& Vending, const FRoomThemes& Decor, const FRoadToFive* Road = nullptr, const FBreakfast* Kitchen = nullptr)
    {
        const TArray<FGoal> List = Goals(Desk, Vending, Decor, Road, Kitchen);
        const int32 Best = Pick(List, Desk);
        if (Best == INDEX_NONE && Road)
            for (int32 Step = 0; Step < RoadStep::Count; ++Step)
                if (!Road->Met(Step)) return FString::Printf(TEXT("Next: %s"), *Road->Short(Step));
        if (Best == INDEX_NONE) return Desk.Rating() < 50 ? TEXT("Next: a 5.0 rating") : TEXT("Nothing left to buy. Enjoy the view.");
        const FGoal& G = List[Best];
        if (!G.Earned(Desk) && !G.Rating) return FString::Printf(TEXT("Next: %s, at level %d"), *G.Name, G.Level);
        if (!G.Earned(Desk)) return FString::Printf(TEXT("Next: %s, at level %d and %d.%d stars"), *G.Name, G.Level, G.Rating / 10, G.Rating % 10);
        if (G.Purse >= G.Price) return FString::Printf(TEXT("You can afford %s: $%d"), *G.Name, G.Price);
        return FString::Printf(TEXT("Save $%d more for %s"), G.Price - G.Purse, *G.Name);
    }
    // Something big the till can already pay for, or else the next rung of the staff ladder, which frees the owner for
    // everything else, or else the goal to save for. Never empty.
    static FString Next(const FReception& Desk, const FVending& Vending, const FRoomThemes& Decor, const FRoadToFive* Road = nullptr, const FBreakfast* Kitchen = nullptr)
    {
        const TArray<FGoal> List = Goals(Desk, Vending, Decor, Road, Kitchen);
        const int32 Best = Pick(List, Desk);
        if (Best == INDEX_NONE || !List[Best].Big || !List[Best].Earned(Desk) || List[Best].Purse < List[Best].Price)
            // The night auditor frees nobody and costs more than they bring in, so they only come up once it is all bought.
            for (int32 Job = 0; Job < (Best == INDEX_NONE ? Crew::Count : Crew::Auditor); ++Job)
                if (!Desk.Employs(Job)) return FString::Printf(TEXT("Next hire: a %s, $%d a night"), Crew::Name(Job), FReception::WageOf(Job));
        return Goal(Desk, Vending, Decor, Road, Kitchen);
    }
};
