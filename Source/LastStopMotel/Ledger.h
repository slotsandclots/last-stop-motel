#pragma once
#include "CoreMinimal.h"

// Running costs are the motel's nightly bills (power, water, laundry), charged when a night closes.
enum class ELedger : uint8 { RoomPayment, Supplies, Tip, Upgrade, Running, Repairs, Wages };

struct FLedgerEntry
{
    int32 Day;
    ELedger Kind;
    int32 Amount;
};

// The motel's only cash balance. Every payment and purchase goes through Record,
// so the balance always matches the entries and the day summary reconciles.
struct FLedger
{
    static constexpr int32 StartingCash = 150;
    static constexpr int32 Kinds = 7;
    static_assert(Kinds == int32(ELedger::Wages) + 1, "Kinds must count every ELedger value");
    int32 Cash = StartingCash;
    TArray<FLedgerEntry> Entries;
    // "$150", or "-$14" when the motel owes money, never "$-14".
    static FString Money(int32 Amount)
    {
        return Amount < 0 ? FString::Printf(TEXT("-$%d"), -Amount) : FString::Printf(TEXT("$%d"), Amount);
    }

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
    // One kind of entry on one business day; Day 0 never occurs, so it is never matched.
    int32 DayTotal(int32 Day, ELedger Kind) const
    {
        int32 Sum = 0;
        for (const FLedgerEntry& E : Entries)
            if (E.Day == Day && E.Kind == Kind) Sum += E.Amount;
        return Sum;
    }
    int32 DayNet(int32 Day) const
    {
        int32 Sum = 0;
        for (const FLedgerEntry& E : Entries)
            if (E.Day == Day) Sum += E.Amount;
        return Sum;
    }
    // Cash when the given day opened: the starting cash plus everything recorded on earlier days.
    int32 OpeningCash(int32 Day) const
    {
        int32 Sum = StartingCash;
        for (const FLedgerEntry& E : Entries)
            if (E.Day < Day) Sum += E.Amount;
        return Sum;
    }
};
