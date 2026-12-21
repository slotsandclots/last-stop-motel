#pragma once
#include "CoreMinimal.h"
#include "Machines.h"
#include "Reception.h"
#include "Themes.h"

// What the to-do line says while the staff have everything in hand: what the motel could go for next. The line
// before it says who is busy with what (Shift.cpp). It only ever reads the prices and rules kept elsewhere.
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
        bool Earned(const FReception& Desk) const { return Desk.Level() >= Level && Desk.Rating() >= Rating; }
    };
    // Everything big the motel doesn't have yet.
    static TArray<FGoal> Goals(const FReception& Desk, const FVending& Vending, const FRoomThemes& Decor)
    {
        TArray<FGoal> List;
        const int32 Big = Desk.ProjectBudget();
        if (!Vending.Has(Machine::Vending)) List.Add(FGoal{TEXT("a drinks machine"), FVending::Price(Machine::Vending), 0, 0, Desk.Spendable()});
        if (!Vending.Has(Machine::Ice)) List.Add(FGoal{TEXT("an ice machine"), FVending::Price(Machine::Ice), 0, 0, Desk.Spendable()});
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
        return List;
    }
    // Never empty.
    static FString Next(const FReception& Desk, const FVending& Vending, const FRoomThemes& Decor)
    {
        // The next rung of the staff ladder first: help is what frees the owner to do anything else.
        for (int32 Job = 0; Job < Crew::Count; ++Job)
            if (!Desk.Employs(Job)) return FString::Printf(TEXT("Next hire: a %s, $%d a night"), Crew::Name(Job), FReception::WageOf(Job));
        const TArray<FGoal> List = Goals(Desk, Vending, Decor);
        // The cheapest thing the motel has earned, or else the first it could earn.
        int32 Best = INDEX_NONE;
        for (int32 I = 0; I < List.Num(); ++I)
        {
            if (Best == INDEX_NONE) { Best = I; continue; }
            const FGoal& A = List[I];
            const FGoal& B = List[Best];
            const bool Mine = A.Earned(Desk), Theirs = B.Earned(Desk);
            if (Mine != Theirs) { if (Mine) Best = I; continue; }
            if (Mine ? A.Price < B.Price : A.Level != B.Level ? A.Level < B.Level : A.Rating != B.Rating ? A.Rating < B.Rating : A.Price < B.Price) Best = I;
        }
        if (Best != INDEX_NONE)
        {
            const FGoal& Goal = List[Best];
            if (!Goal.Earned(Desk))
                return FString::Printf(TEXT("Next: %s, at level %d and %d.%d stars"), *Goal.Name, Goal.Level, Goal.Rating / 10, Goal.Rating % 10);
            if (Goal.Purse >= Goal.Price) return FString::Printf(TEXT("You can afford %s: $%d"), *Goal.Name, Goal.Price);
            return FString::Printf(TEXT("Save $%d more for %s"), Goal.Price - Goal.Purse, *Goal.Name);
        }
        return Desk.Rating() < 50 ? TEXT("Next: a 5.0 rating") : TEXT("Nothing left to buy. Enjoy the view.");
    }
};
