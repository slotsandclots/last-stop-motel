#pragma once
#include "CoreMinimal.h"

// Machines is what guests spent at the ice and vending machines overnight.
// LostAndFound: tips from guests whose things went back to them, and sales of things nobody claimed.
// Souvenirs: what day-trippers paid for souvenirs of the giant donut.
// Events: money up front for a weekend event, and what the event paid (Events.h).
// NightDesk: what odd guests who turned up at 3 AM paid (NightDesk.h).
// Breakfast: ingredients for the breakfast counter (Breakfast.h). The tips it earns are part of the room payments.
enum class ELedger : uint8 { RoomPayment, Supplies, Operating, Upgrades, Wages, Machines, LostAndFound, Souvenirs, Events, NightDesk, Breakfast };

struct FLedgerEntry
{
    int32 Day;
    ELedger Kind;
    int32 Amount;
};

// The motel's only cash balance. Every payment and purchase goes through Record,
// so the balance always matches the entries and a later day summary can reconcile.
struct FLedger
{
    static constexpr int32 StartingCash = 150;
    int32 Cash = StartingCash;
    TArray<FLedgerEntry> Entries;

    void Record(int32 Day, ELedger Kind, int32 Amount)
    {
        Cash += Amount;
        Entries.Add({Day, Kind, Amount});
    }
    bool Spend(int32 Day, ELedger Kind, int32 Cost)
    {
        if (Cost <= 0 || Cost > Cash) return false;
        Record(Day, Kind, -Cost);
        return true;
    }
    int32 Total(ELedger Kind) const
    {
        int32 Sum = 0;
        for (const FLedgerEntry& E : Entries)
            if (E.Kind == Kind) Sum += E.Amount;
        return Sum;
    }
    int32 DayTotal(int32 Day, ELedger Kind) const
    {
        int32 Sum = 0;
        for (const FLedgerEntry& E : Entries)
            if (E.Day == Day && E.Kind == Kind) Sum += E.Amount;
        return Sum;
    }
    // Both balances are derived from the entries, so the day summary cannot drift from the books.
    int32 Closing(int32 Day) const
    {
        int32 Balance = Cash;
        for (const FLedgerEntry& E : Entries)
            if (E.Day > Day) Balance -= E.Amount;
        return Balance;
    }
    int32 Opening(int32 Day) const { return Closing(Day - 1); }
};
