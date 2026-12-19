#pragma once
#include "CoreMinimal.h"

enum class ELedger : uint8 { RoomPayment, Supplies };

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
};
