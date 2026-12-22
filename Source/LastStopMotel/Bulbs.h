#pragma once
#include "CoreMinimal.h"
#include "Ledger.h"
#include "Reception.h"
#include "Regulars.h"
#include "Vip.h"

// Bedside lamp bulbs. A guest who stays up late now and then blows the bulb in their lamp. The lamp stays
// dark until the owner takes the spare from the nightstand and fits it by hand.
// This is neither a room chore nor a breakdown: a dark lamp never holds up cleaning, an inspection or a
// sale, and it doesn't count toward the things broken at once. The staff leave it to the owner. Only an
// undercover critic minds one, and only when it has been dark since an earlier day (Critics.h).
struct FLampBulbs
{
    static constexpr int32 Price = 4;
    // Nothing blows while the owner is still learning the rooms.
    static constexpr int32 FirstDay = 3;
    // A guest who stays up late blows the bulb one time in Odds.
    static constexpr int32 Odds = 3;
    // Days from one blown bulb until another can go.
    static constexpr int32 QuietDays = 5;
    // At most this many lamps are dark at once.
    static constexpr int32 MostDark = 2;

    // The guests who stay up late, by their place in FReception::Profile.
    static constexpr int32 Sam = 5, Gus = 7;
    static constexpr int32 Vern = FReception::Count + FRegulars::Vern;
    static constexpr int32 GhostCrew = FReception::FirstVip + 5;
    static constexpr bool UpLate(int32 Visitor) { return Visitor == Sam || Visitor == Gus || Visitor == Vern || Visitor == GhostCrew; }

    // The day each room's bulb blew, or 0 while its lamp works.
    int32 Since[MotelPlan::MaxRooms] = {};
    // The last day a bulb blew anywhere, or 0 for never.
    int32 Last = 0;
    // Bulbs fitted so far.
    int32 Fitted = 0;

    bool Dark(int32 Room) const { return Room >= 0 && Room < MotelPlan::MaxRooms && Since[Room] > 0; }
    int32 Count() const
    {
        int32 N = 0;
        for (int32 I = 0; I < MotelPlan::MaxRooms; ++I) N += Dark(I);
        return N;
    }
    // Dark since before today, so the owner has had a day to see to it.
    bool Overdue(int32 Room, int32 Day) const { return Dark(Room) && Since[Room] < Day; }
    bool Blow(int32 Room, int32 Day)
    {
        if (Room < 0 || Room >= MotelPlan::MaxRooms || Dark(Room) || Day < 1) return false;
        Since[Room] = Last = Day;
        return true;
    }
    // Call once when a guest's bill is collected. Returns true if they blew the bulb. It depends only on the
    // day, the room and what is saved, so loading and collecting the bill again gives the same answer.
    bool CheckOut(int32 Room, int32 Visitor, int32 Day)
    {
        if (!UpLate(Visitor) || Day < FirstDay || Count() >= MostDark || (Last > 0 && Day - Last < QuietDays)) return false;
        return Dice(Day * MotelPlan::MaxRooms + Room) == 0 && Blow(Room, Day);
    }
    // What a new bulb takes from the till. It only ever comes out of cash the motel can spare tonight: a till
    // with less pays what it can, and an empty one pays nothing, so a bulb never waits for money.
    static int32 Charge(const FReception& Desk) { return FMath::Min(Price, Desk.ProjectBudget()); }
    static FString CostText(const FReception& Desk)
    {
        const int32 Cost = Charge(Desk);
        return Cost > 0 ? FString::Printf(TEXT("$%d"), Cost) : FString(TEXT("Free, the till is short"));
    }
    // Fits a new bulb. Returns what it cost, or INDEX_NONE when the lamp already works.
    int32 Fit(int32 Room, FReception& Desk)
    {
        if (!Dark(Room)) return INDEX_NONE;
        const int32 Cost = Charge(Desk);
        if (Cost > 0) Desk.Buy(ELedger::Upgrades, Cost);
        Since[Room] = 0;
        ++Fitted;
        return Cost;
    }
    // A room whose bulb the owner can fit now, for the to-do line, or INDEX_NONE. Rooms is the motel's
    // MaxRooms rooms. A guest isn't disturbed, and a dirty room is cleaned first.
    int32 ToFit(const FReception& Desk, const FRoomTurnover* Rooms) const
    {
        for (int32 I = 0; I < Desk.Rooms(); ++I)
            if (Dark(I) && Rooms[I].Available()) return I;
        return INDEX_NONE;
    }
    // The guest owns up on the way out.
    static FString Sorry(int32 Visitor, int32 Room)
    {
        const int32 Number = 101 + Room;
        if (Visitor == Gus) return FString::Printf(TEXT("Gus played until two. Room %d's lamp bulb blew on the high note."), Number);
        if (Visitor == Vern) return FString::Printf(TEXT("Vern left the lamp on for the ghosts. Room %d's bulb has passed on."), Number);
        if (Visitor == GhostCrew) return FString::Printf(TEXT("The TV crew filmed all night. Room %d's lamp bulb gave out on camera."), Number);
        return FString::Printf(TEXT("Sam worked past midnight. Room %d's lamp bulb clocked off early."), Number);
    }

    // Saving, the same way as Critics.h.
    template <typename TSave> void Write(TSave& S) const
    {
        for (int32 I = 0; I < MotelPlan::MaxRooms; ++I) S.Set(FString::Printf(TEXT("bulb.%d.since"), I), Since[I]);
        S.Set(TEXT("bulbs.last"), Last);
        S.Set(TEXT("bulbs.fitted"), Fitted);
    }
    // Desk must already hold the loaded day and wing. A save from before bulbs loads with every lamp working.
    template <typename TSave> void Read(const TSave& S, const FReception& Desk)
    {
        *this = FLampBulbs{};
        for (int32 I = 0; I < Desk.Rooms() && Count() < MostDark; ++I)
            Since[I] = S.Get(FString::Printf(TEXT("bulb.%d.since"), I), 0, 0, Desk.Day);
        Last = S.Get(TEXT("bulbs.last"), 0, 0, Desk.Day);
        Fitted = S.Get(TEXT("bulbs.fitted"), 0, 0, 1000000);
    }

private:
    // A number from 0 to Odds - 1 that depends only on Seed.
    static int32 Dice(int32 Seed)
    {
        uint32 X = uint32(Seed) * 2654435761u + 0x51ED270Bu;
        X ^= X >> 15;
        X *= 0x85EBCA6Bu;
        X ^= X >> 13;
        return int32((X >> 8) % uint32(Odds));
    }
};
