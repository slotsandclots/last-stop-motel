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
    // Taps are 0 to 3, one for each of the first four rooms. The wing's two taps (Rooms 105 and 106) came
    // later and sit after the sign, so a save from before the wing still means what it meant.
    constexpr int32 Tap = 0, IceMachine = 4, DrinksMachine = 5, Sign = 6, WingTap = 7, Count = 9;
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
    // A sign nobody can read from the road brings one walk-in fewer, though never fewer than two
    // (FReception::Arrivals).

    static bool IsTap(int32 Thing) { return TapRoom(Thing) != INDEX_NONE; }
    // The room a tap is in, or INDEX_NONE for anything that isn't a tap.
    static int32 TapRoom(int32 Thing)
    {
        if (Thing >= Fault::Tap && Thing < Fault::Tap + MotelPlan::FirstRooms) return Thing - Fault::Tap;
        if (Thing >= Fault::WingTap && Thing < Fault::WingTap + MotelPlan::WingRooms) return MotelPlan::FirstRooms + Thing - Fault::WingTap;
        return INDEX_NONE;
    }
    // The fault that is a room's tap.
    static int32 TapOf(int32 Room) { return Room < MotelPlan::FirstRooms ? Fault::Tap + Room : Fault::WingTap + Room - MotelPlan::FirstRooms; }
    static bool Known(int32 Thing) { return Thing >= 0 && Thing < Fault::Count; }
    // What the parts cost to mend each thing.
    static int32 Parts(int32 Thing) { return IsTap(Thing) ? 10 : Thing == Fault::Sign ? 15 : 20; }
    static FString Name(int32 Thing)
    {
        if (IsTap(Thing)) return FString::Printf(TEXT("Room %d's tap"), 101 + TapRoom(Thing));
        return Thing == Fault::IceMachine ? TEXT("the ice machine") : Thing == Fault::DrinksMachine ? TEXT("the drinks machine") : TEXT("the sign");
    }
    // What went wrong, for the morning's notice. Short enough for the notice panel with its cost.
    static FString Broke(int32 Thing)
    {
        if (IsTap(Thing)) return FString::Printf(TEXT("Room %d's tap is dripping"), 101 + TapRoom(Thing));
        return Thing == Fault::IceMachine ? TEXT("The ice machine froze up") :
            Thing == Fault::DrinksMachine ? TEXT("The drinks machine ate a coin") : TEXT("The sign is flickering");
    }
    // What leaving it costs, in a few words.
    static FString Cost(int32 Thing)
    {
        if (IsTap(Thing)) return FString::Printf(TEXT("$%d a night"), DripCost);
        return Thing == Fault::IceMachine ? TEXT("No ice sales") : Thing == Fault::DrinksMachine ? TEXT("No sales") : TEXT("Fewer walk-ins");
    }
    // The line for each go with the toolbox. The last one mends it.
    static const TCHAR* StepLine(int32 Thing, int32 Step)
    {
        static const TCHAR* Tap[Steps] = {TEXT("You shut the water off"), TEXT("You swap the worn washer"), TEXT("Not a drip  /  Tap mended")};
        static const TCHAR* Ice[Steps] = {TEXT("You chip ice off the coils"), TEXT("You fit a new thermostat"), TEXT("It hums again  /  Ice machine mended")};
        static const TCHAR* Drinks[Steps] = {TEXT("You open the coin box"), TEXT("So many buttons. You free the coin"), TEXT("A can drops  /  Drinks machine mended")};
        static const TCHAR* Letters[Steps] = {TEXT("You open the sign's panel"), TEXT("You swap the tired starter"), TEXT("Every letter glows  /  Sign mended")};
        Step = FMath::Clamp(Step, 0, Steps - 1);
        return IsTap(Thing) ? Tap[Step] : Thing == Fault::IceMachine ? Ice[Step] : Thing == Fault::DrinksMachine ? Drinks[Step] : Letters[Step];
    }

    // One bit for each broken thing.
    uint16 Broken = 0;
    // Goes with the toolbox so far on each broken thing. Kept in a save, so parts are never paid for twice.
    uint8 Progress[Fault::Count] = {};
    // Nights closed since something last broke, not counting nights when nothing more could.
    int32 Calm = 0;
    // Things mended so far, and things that have broken.
    int32 Mended = 0;
    int32 Breakdowns = 0;
    // The last night a drip was charged for and what it cost, so that day's summary can say why the
    // water cost more.
    int32 DripDay = 0;
    int32 DripBill = 0;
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
        for (int32 I = 0; I < MotelPlan::MaxRooms; ++I) N += IsBroken(TapOf(I));
        return N;
    }
    // The first broken thing, for the objective line. Machines and the sign come first: they cost the most.
    int32 First() const
    {
        for (int32 Thing : {Fault::Sign, Fault::DrinksMachine, Fault::IceMachine, 0, 1, 2, 3, Fault::WingTap, Fault::WingTap + 1})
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
    // Whether a thing is there to break: the sign always, a tap once its room is open, a machine once it
    // is bought.
    static bool Exists(int32 Thing, const FReception& Desk, const FVending& Machines)
    {
        if (IsTap(Thing)) return Desk.IsOpen(TapRoom(Thing));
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
        if (!Exists(Thing, Desk, Machines) || IsBroken(Thing)) return false;
        Broken |= uint16(1 << Thing);
        Progress[Thing] = 0;
        Calm = 0;
        ++Breakdowns;
        Tell(Desk, Machines);
        return true;
    }

    // The water a dripping tap wastes through the night, paid before the night's own bills. It only
    // ever comes out of spendable cash, never out of the money kept back for tonight's power, water and
    // wages, so a drip can't leave the till short for them or for the morning's supplies. A till with
    // nothing to spare is let off. Call it before the desk ends the day. Returns what was paid.
    int32 PayDrips(FReception& Desk)
    {
        const int32 Bill = FMath::Min(Drips() * DripCost, Desk.Spendable());
        if (Bill > 0)
        {
            Desk.Books.Record(Desk.Day, ELedger::Operating, -Bill);
            DripDay = Desk.Day;
            DripBill = Bill;
        }
        return Bill;
    }
    // A night has closed (the desk's day has already moved on). Now and then something gives out.
    // Returns the thing that broke, or INDEX_NONE.
    int32 Night(FReception& Desk, FVending& Machines)
    {
        // While as much is broken as can be, the nights don't count, so mending everything after a long
        // spell of neglect isn't answered with a breakdown the very next night.
        if (Count() >= MostBroken) return INDEX_NONE;
        ++Calm;
        if (Desk.Day < FirstDay || Calm <= QuietNights) return INDEX_NONE;
        if (Calm < SureNights && Roll(Odds) != 0) return INDEX_NONE;
        int32 Working[Fault::Count], N = 0;
        for (int32 I = 0; I < Fault::Count; ++I)
            if (Exists(I, Desk, Machines) && !IsBroken(I)) Working[N++] = I;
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
        Broken = uint16(Broken & ~(1 << Thing));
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
        if (Progress[Thing] == 0) return FString::Printf(TEXT("Mend %s  /  $%d parts"), *Name(Thing), Parts(Thing));
        return FString::Printf(TEXT("Keep mending %s  /  %d of %d"), *Name(Thing), Progress[Thing] + 1, Steps);
    }
};
