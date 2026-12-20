#pragma once
#include "CoreMinimal.h"
#include "Reception.h"
#include "Machines.h"

// Things around the motel that wear out and break: a dripping tap in a room, the ice machine, the
// drinks machine and the letters of the roadside sign. Something gives out every few nights. Each
// fault costs a little every night it is left, and never stops the motel from selling rooms. The owner
// mends it on the spot: a few parts from the till and three goes with the toolbox.
// This header holds only the rules; MotelSite shows the faults and takes the owner's presses.
namespace Fault
{
    // Taps are 0 to 3, one for each room.
    constexpr int32 Tap = 0, IceMachine = 4, DrinksMachine = 5, Sign = 6, Count = 7;
}

struct FRepairs
{
    // Presses of the use key that a repair takes. Parts are paid for on the first.
    static constexpr int32 Steps = 3;
    // At most this many things are broken at once, so repairs never pile up into a chore list.
    static constexpr int32 MostBroken = 2;
    // Nothing breaks in the first days of a new motel, while the owner is still learning the rooms.
    static constexpr int32 FirstDay = 3;
    // After a breakdown nothing else breaks for QuietNights. Then each night has one chance in Odds,
    // and after SureNights with nothing broken new, something gives out for certain.
    static constexpr int32 QuietNights = 1;
    static constexpr int32 Odds = 3;
    static constexpr int32 SureNights = 5;
    // A dripping tap adds this much to the night's water bill.
    static constexpr int32 DripCost = 5;
    // A sign nobody can read from the road brings one walk-in fewer (FReception::Arrivals).

    static bool IsTap(int32 Thing) { return Thing >= Fault::Tap && Thing < Fault::Tap + 4; }
    static bool Known(int32 Thing) { return Thing >= 0 && Thing < Fault::Count; }
    // What the parts cost to mend each thing.
    static int32 Parts(int32 Thing) { return IsTap(Thing) ? 10 : Thing == Fault::Sign ? 15 : 20; }
    static FString Name(int32 Thing)
    {
        if (IsTap(Thing)) return FString::Printf(TEXT("the tap in Room %d"), 101 + Thing);
        return Thing == Fault::IceMachine ? TEXT("the ice machine") : Thing == Fault::DrinksMachine ? TEXT("the drinks machine") : TEXT("the roadside sign");
    }
    // What went wrong, for the morning's notice.
    static FString Broke(int32 Thing)
    {
        if (IsTap(Thing)) return FString::Printf(TEXT("The tap in Room %d has started to drip"), 101 + Thing);
        return Thing == Fault::IceMachine ? TEXT("The ice machine has frozen solid") :
            Thing == Fault::DrinksMachine ? TEXT("The drinks machine has swallowed a coin and jammed") : TEXT("The sign's letters are flickering");
    }
    // What leaving it costs, in a few words.
    static FString Cost(int32 Thing)
    {
        if (IsTap(Thing)) return FString::Printf(TEXT("$%d of water a night"), DripCost);
        return Thing == Fault::IceMachine ? TEXT("No ice sold") : Thing == Fault::DrinksMachine ? TEXT("No drinks or snacks sold") : TEXT("One guest fewer a day");
    }
    // The line for each go with the toolbox. The last one mends it.
    static const TCHAR* StepLine(int32 Thing, int32 Step)
    {
        static const TCHAR* Tap[Steps] = {TEXT("You shut off the water under the sink"), TEXT("You swap the worn washer for a new one"), TEXT("Not a drip  /  Tap mended")};
        static const TCHAR* Ice[Steps] = {TEXT("You chip the ice off the coils"), TEXT("You fit a new thermostat"), TEXT("It hums back to life  /  Ice machine mended")};
        static const TCHAR* Drinks[Steps] = {TEXT("You open the coin box. So many buttons"), TEXT("You free the jammed coin and fit a new chute"), TEXT("A can drops with a clunk  /  Drinks machine mended")};
        static const TCHAR* Letters[Steps] = {TEXT("You open the panel at the foot of the sign"), TEXT("You swap the tired starter"), TEXT("Every letter glows  /  Sign mended")};
        Step = FMath::Clamp(Step, 0, Steps - 1);
        return IsTap(Thing) ? Tap[Step] : Thing == Fault::IceMachine ? Ice[Step] : Thing == Fault::DrinksMachine ? Drinks[Step] : Letters[Step];
    }

    // One bit for each broken thing.
    uint8 Broken = 0;
    // Goes with the toolbox so far on each broken thing. Not kept in a save: a half-done repair starts again.
    uint8 Progress[Fault::Count] = {0, 0, 0, 0, 0, 0, 0};
    // Nights closed since something last broke.
    int32 Calm = 0;
    // Things mended so far, and things that have broken, so the HUD can announce each breakdown once.
    int32 Mended = 0;
    int32 Breakdowns = 0;
    int32 Newest = INDEX_NONE;
    uint32 Seed = 0x7A9C31u;

    bool IsBroken(int32 Thing) const { return Known(Thing) && (Broken >> Thing) & 1; }
    int32 Count() const
    {
        int32 N = 0;
        for (int32 I = 0; I < Fault::Count; ++I) N += IsBroken(I);
        return N;
    }
    int32 Drips() const
    {
        int32 N = 0;
        for (int32 I = 0; I < 4; ++I) N += IsBroken(Fault::Tap + I);
        return N;
    }
    // The first broken thing, for the objective line. Machines and the sign come first: they cost the most.
    int32 First() const
    {
        for (int32 Thing : {Fault::Sign, Fault::DrinksMachine, Fault::IceMachine, 0, 1, 2, 3})
            if (IsBroken(Thing)) return Thing;
        return INDEX_NONE;
    }
    int32 Roll(int32 Range)
    {
        Seed ^= Seed << 13;
        Seed ^= Seed >> 17;
        Seed ^= Seed << 5;
        if (!Seed) Seed = 0x7A9C31u;
        return Range > 0 ? int32(Seed % uint32(Range)) : 0;
    }
    // Whether a thing is there to break: taps and the sign always, a machine once it is bought.
    static bool Exists(int32 Thing, const FVending& Machines)
    {
        if (Thing == Fault::IceMachine) return Machines.Has(Machine::Ice);
        if (Thing == Fault::DrinksMachine) return Machines.Has(Machine::Vending);
        return Known(Thing);
    }
    // Tells the machines and the desk what is out of order, so their own rules can leave it out.
    void Tell(FReception& Desk, FVending& Machines) const
    {
        Machines.Down = uint8((IsBroken(Fault::IceMachine) ? 1 << Machine::Ice : 0) | (IsBroken(Fault::DrinksMachine) ? 1 << Machine::Vending : 0));
        Desk.SignOut = IsBroken(Fault::Sign);
    }
    // Breaks a thing now. Returns false if it is already broken or isn't there.
    bool Break(int32 Thing, FReception& Desk, FVending& Machines)
    {
        if (!Exists(Thing, Machines) || IsBroken(Thing)) return false;
        Broken |= uint8(1 << Thing);
        Progress[Thing] = 0;
        Calm = 0;
        ++Breakdowns;
        Newest = Thing;
        Tell(Desk, Machines);
        return true;
    }

    // The water a dripping tap wastes through the night, paid before the night's own bills from what
    // the till holds. Call it before the desk ends the day. Returns what was paid.
    int32 PayDrips(FReception& Desk) const
    {
        const int32 Bill = FMath::Min(Drips() * DripCost, Desk.Books.Cash);
        if (Bill > 0) Desk.Books.Record(Desk.Day, ELedger::Operating, -Bill);
        return Bill;
    }
    // A night has closed (the desk's day has already moved on). Now and then something gives out.
    // Returns the thing that broke, or INDEX_NONE.
    int32 Night(FReception& Desk, FVending& Machines)
    {
        ++Calm;
        if (Desk.Day < FirstDay || Count() >= MostBroken || Calm <= QuietNights) return INDEX_NONE;
        if (Calm < SureNights && Roll(Odds) != 0) return INDEX_NONE;
        int32 Working[Fault::Count], N = 0;
        for (int32 I = 0; I < Fault::Count; ++I)
            if (Exists(I, Machines) && !IsBroken(I)) Working[N++] = I;
        if (!N) return INDEX_NONE;
        const int32 Thing = Working[Roll(N)];
        return Break(Thing, Desk, Machines) ? Thing : INDEX_NONE;
    }

    enum class EFix : uint8 { NotBroken, Short, Working, Mended };
    // One go with the toolbox. The first go buys the parts through the desk, which keeps tonight's
    // power, water and wages in the till; without the cash nothing happens. The last go mends it.
    EFix Fix(int32 Thing, FReception& Desk, FVending& Machines)
    {
        if (!IsBroken(Thing)) return EFix::NotBroken;
        if (Progress[Thing] == 0 && !Desk.Buy(ELedger::Upgrades, Parts(Thing))) return EFix::Short;
        if (++Progress[Thing] < Steps) return EFix::Working;
        Broken &= uint8(~(1 << Thing));
        Progress[Thing] = 0;
        ++Mended;
        Tell(Desk, Machines);
        return EFix::Mended;
    }
    // Which go the next press is, from 0.
    int32 NextStep(int32 Thing) const { return Known(Thing) ? Progress[Thing] : 0; }
    // What aiming at a broken thing shows.
    FString Prompt(int32 Thing) const
    {
        if (!IsBroken(Thing)) return {};
        if (Progress[Thing] == 0) return FString::Printf(TEXT("Mend %s  /  $%d in parts"), *Name(Thing), Parts(Thing));
        return FString::Printf(TEXT("Keep mending %s  /  %d of %d"), *Name(Thing), Progress[Thing] + 1, Steps);
    }
};
