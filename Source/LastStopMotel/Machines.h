#pragma once
#include "CoreMinimal.h"
#include "Reception.h"

// The ice machine and the cold drinks and snacks machine in the drinks corner past Room 104.
// Both are bought once on the Machines page of the desk computer. Guests staying the night use them
// while the owner sleeps, and the takings go into the till as their own line in the ledger.
namespace Machine
{
    constexpr int32 Ice = 0, Vending = 1;
}

// What one guest does at the machines on a night they stay. Every guest is the same each visit,
// so the owner can learn who buys what and price for the guests they get.
struct FSnackHabit
{
    // Cans and snacks this guest buys from the vending machine on a night.
    int32 Wants;
    // The most this guest pays for one item. Above it they buy nothing from the machine.
    int32 MostPrice;
    // Whether this guest fills a bag at the ice machine.
    bool Ice;
};

// One night at the machines, kept so the Machines page and the day summary can say what happened.
struct FNightSales
{
    int32 Night = 0;
    int32 Items = 0;
    int32 IceBags = 0;
    int32 Takings = 0;
    // Guests who walked away from the vending machine because of the price, and the first of them.
    int32 Passed = 0;
    int32 PassedGuest = INDEX_NONE;
    // Items guests wanted after the machine was empty.
    int32 Missed = 0;
    // With the neon sign lit: night drivers who pulled in off the highway, what they bought (counted in
    // Items and Takings too), and how many drove on because of the price.
    int32 Drivers = 0;
    int32 DriverItems = 0;
    int32 DroveOn = 0;
};

struct FVending
{
    static constexpr int32 Count = 2;
    // Items the vending machine holds: four shelves of six behind the glass.
    static constexpr int32 Capacity = 24;
    // A case of cans and snacks from the supply store: 12 items for $12, so each item costs the motel $1.
    static constexpr int32 CaseUnits = 12;
    static inline int32 CasePrice = 12;
    // Vending cases waiting at the lobby door, carried or on the way, at most.
    static constexpr int32 MaxBoxes = 2;
    // The parcel item number of a vending case. Supply products are 0 to 2.
    static constexpr int32 BoxItem = 3;
    static constexpr int32 IcePrice = 2;
    static constexpr int32 LowestPrice = 1;
    static constexpr int32 HighestPrice = 5;
    static constexpr int32 StartPrice = 2;
    // The most a night can leave unsold for want of stock: three items a room at most (see Habit), and
    // every night driver's cans. A save keeps the count within this.
    static constexpr int32 MostMissed = MotelPlan::MaxRooms * 3 + 5 * FSiteWorks::DriverWants;

    static inline int32 Prices[Count] = {40, 100};
    static int32 Price(int32 I) { return Prices[I == Machine::Ice ? Machine::Ice : Machine::Vending]; }
    static const TCHAR* Title(int32 I) { return I == Machine::Ice ? TEXT("Ice machine") : TEXT("Drinks + snacks machine"); }
    static const TCHAR* Pitch(int32 I)
    {
        return I == Machine::Ice ? TEXT("Makes its own ice from the motel's water. Nothing to restock.")
            : TEXT("Cold cans and snacks behind glass. Holds 24, stocked from cases you order.");
    }
    static const TCHAR* Effect(int32 I)
    {
        return I == Machine::Ice ? TEXT("Road trippers with coolers each buy a $2 bag of ice overnight.")
            : TEXT("Guests buy overnight at the price you set. Each item costs you $1.");
    }
    static const TCHAR* Accent(int32 I) { return I == Machine::Ice ? TEXT("5FA8C9") : TEXT("B93F29"); }

    static const FSnackHabit& Habit(int32 Visitor)
    {
        static_assert(FReception::Everyone == 19, "Give every guest a habit at the machines");
        static const FSnackHabit Habits[FReception::Everyone] = {
            {2, 3, true},   // June Ellis, road trip
            {2, 4, false},  // Ben Ortiz, field engineer
            {1, 2, true},   // Maya Reed, weekend traveler on a budget
            {1, 3, false},  // Cal Bennett, photographer
            {2, 2, true},   // Ria Shah, road trip
            {3, 4, false},  // Sam Brooks, sales rep
            {1, 3, false},  // Opal Finch, birdwatcher with her own thermos
            {3, 3, true},   // Gus Novak, touring accordionist
            {2, 5, false},  // Lena Marsh, antique picker
            {2, 3, false},  // Dale Pruitt, regular: coffee in a can for the road
            {1, 2, true},   // Vern Whitlow, regular: ice for the cold spots
            {1, 1, false},  // Dot Kowalski, regular: a soda was a dollar last time
            {2, 3, false},  // Rusty Dial, VIP: anything with caffeine
            {1, 2, false},  // Marge Pettibone, VIP: disapproves of the snack cakes
            {3, 4, true},   // Buck the Jackalope, VIP: it is hot in there
            {3, 5, true},   // The Gravel Saints, VIP: the rider says so
            {2, 5, false},  // Pip Larkin, VIP: for the camera
            {3, 4, false},  // Ghost O'Clock, VIP: a long quiet night
            {2, 5, true},   // Lorenzo Dashwell, VIP: Norman loves ice
        };
        return Habits[FMath::Clamp(Visitor, 0, FReception::Everyone - 1)];
    }

    uint8 Owned = 0;
    // Machines that are owned but out of order tonight, one bit each (Repairs.h keeps this up to date).
    // A machine that is down sells nothing until it is mended.
    uint8 Down = 0;
    bool Runs(int32 I) const { return Has(I) && !((Down >> I) & 1); }
    int32 Stock = 0;
    int32 ItemPrice = StartPrice;
    FNightSales Last;

    bool Has(int32 I) const { return I >= 0 && I < Count && (Owned & (1 << I)) != 0; }
    // Pays for a machine once through the desk, which keeps tonight's power and water money back.
    bool Buy(int32 I, FReception& Desk)
    {
        if (I < 0 || I >= Count || Has(I)) return false;
        if (!Desk.Buy(ELedger::Upgrades, Price(I))) return false;
        Owned |= 1 << I;
        return true;
    }
    bool SetPrice(int32 Price)
    {
        if (Price < LowestPrice || Price > HighestPrice || Price == ItemPrice) return false;
        ItemPrice = Price;
        return true;
    }
    // Pays for a case of cans and snacks. It is written down as supplies, but never touches what an empty motel
    // keeps back for the supplies that clean its rooms.
    static bool OrderCase(FReception& Desk) { return CasePrice <= Desk.ProjectBudget() && Desk.Buy(ELedger::Supplies, CasePrice); }
    // A full case only goes in when all twelve fit, like a supply carton that must be used up first.
    bool CanLoad() const { return Has(Machine::Vending) && Stock + CaseUnits <= Capacity; }
    bool Load()
    {
        if (!CanLoad()) return false;
        Stock += CaseUnits;
        return true;
    }
    // The neon sign needs the drinks machine: night drivers pull in for a can, and with no machine the sign
    // would earn nothing. The lot needs nothing but its level, rating and price.
    bool WorkReady(int32 Work) const { return Work != SiteWork::Sign || Has(Machine::Vending); }
    bool BuyWork(int32 Work, FReception& Desk) { return WorkReady(Work) && Desk.BuyWork(Work); }
    // Night drivers the lit sign brings tonight: more for a better rating. While the roadside sign is out
    // of order (Repairs.h) its neon is dark too, and nobody pulls in.
    static int32 Drivers(const FReception& Desk) { return Desk.HasWork(SiteWork::Sign) && !Desk.SignOut ? FSiteWorks::DriversAt(Desk.Rating()) : 0; }
    // What the vending machine would sell tonight at a given price, to the guests staying and to any
    // night drivers. Ignores stock, so the Machines page can show what a price change would do.
    static int32 Demand(const FReception& Desk, int32 Price)
    {
        int32 N = 0;
        for (const FStay& Stay : Desk.Stays)
            if (Stay.Visitor != INDEX_NONE && Price <= Habit(Stay.Visitor).MostPrice) N += Habit(Stay.Visitor).Wants;
        if (Price <= FSiteWorks::DriverMost) N += Drivers(Desk) * FSiteWorks::DriverWants;
        return N;
    }

    // Guests use the machines through the night, room by room, before the night's power and water are
    // paid, so the takings can help cover them. Records one ledger entry for the night's takings.
    FNightSales Sell(FReception& Desk)
    {
        FNightSales Night;
        Night.Night = Desk.Day;
        for (const FStay& Stay : Desk.Stays)
        {
            if (Stay.Visitor == INDEX_NONE) continue;
            const FSnackHabit& H = Habit(Stay.Visitor);
            if (H.Ice && Runs(Machine::Ice)) ++Night.IceBags;
            if (!Runs(Machine::Vending)) continue;
            if (ItemPrice > H.MostPrice)
            {
                if (!Night.Passed++) Night.PassedGuest = Stay.Visitor;
                continue;
            }
            const int32 Bought = FMath::Min(H.Wants, Stock);
            Stock -= Bought;
            Night.Items += Bought;
            Night.Missed += H.Wants - Bought;
        }
        // Night drivers come after the guests and take what is left. A machine that is out of order sells
        // them nothing, like the guests.
        if (Runs(Machine::Vending))
        {
            Night.Drivers = Drivers(Desk);
            if (ItemPrice > FSiteWorks::DriverMost) Night.DroveOn = Night.Drivers;
            else
            {
                const int32 Wanted = Night.Drivers * FSiteWorks::DriverWants, Bought = FMath::Min(Wanted, Stock);
                Stock -= Bought;
                Night.Items += Bought;
                Night.DriverItems = Bought;
                Night.Missed += Wanted - Bought;
            }
        }
        Night.Takings = Night.Items * ItemPrice + Night.IceBags * IcePrice;
        if (Night.Takings) Desk.Books.Record(Desk.Day, ELedger::Machines, Night.Takings);
        Last = Night;
        return Night;
    }
    // Ends the night at the desk: the machines sell first, then the desk pays the night's bills.
    // Does nothing and returns false when the desk cannot end the night yet.
    bool CloseNight(FReception& Desk)
    {
        if (Desk.Due() != INDEX_NONE || !Desk.Staying()) return false;
        Sell(Desk);
        return Desk.EndDay();
    }
};
