#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Reception.h"

// The housekeeper hired on the Staff page of the front desk computer. They turn over one dirty room
// at a time with stock from the lobby shelf (never the owner's bag), then inspect it and mark it ready.
// This header holds only the rules; MotelSite moves the figure and asks Work what to do next.
enum class EStaffState : uint8 { Off, Idle, Walking, Cleaning, Blocked };

struct FHousekeeper
{
    // Paid once for every night the housekeeper is on staff, when the owner ends the night.
    static constexpr int32 Wage = FReception::WageOf(Crew::Housekeeper);
    // Seconds of work per chore and for the final inspection, before MotelSite applies its own pace.
    static constexpr float ChoreSeconds = 10.f;
    static constexpr float InspectSeconds = 4.f;
    // Wages and power the till can't cover at night come out of the next bill, so every room must earn more.
    // Even the cheapest bill (MinRate, and more while staff are on the books: see FReception::Floor)
    // covers a night's power and wages left unpaid, so cash never goes below zero.
    static_assert(FReception::NightlyCost + Wage <= FReception::MinRate, "The lowest room rate must cover a night's power and wages");

    EStaffState State = EStaffState::Off;
    // The room being turned over or walked to. INDEX_NONE means the housekeeper's spot in the lobby.
    int32 Room = INDEX_NONE;
    // A room to start ahead of the others: the one a waiting regular wants. Set by the site each tick.
    int32 Prefer = INDEX_NONE;
    // The chore in hand, or 0 while inspecting or between chores.
    uint8 Task = 0;
    float Clock = 0;
    // The product the shelf and carton have run out of while Blocked, else INDEX_NONE.
    int32 Missing = INDEX_NONE;
    // Rooms this housekeeper has made ready since being hired.
    int32 Turned = 0;

    bool Hired() const { return State != EStaffState::Off; }
    void Hire()
    {
        if (Hired()) return;
        *this = FHousekeeper{};
        State = EStaffState::Idle;
    }
    void LetGo() { *this = FHousekeeper{}; }

    // Shelf product used by a chore: 0 sheets, 1 cleaner, 2 towels. Trash needs nothing.
    static int32 ProductFor(uint8 Job)
    {
        return Job == Chore::Bed ? 0 : Job == Chore::Sink ? 1 : Job == Chore::Towels ? 2 : INDEX_NONE;
    }
    static bool InStock(const FSupplyStock& Stock, int32 Product)
    {
        return Product == INDEX_NONE || Stock.Rack[Product] > 0 || Stock.Cases[Product] > 0;
    }
    // Uses one unit, from the shelf first and then the carton behind it.
    static bool Take(FSupplyStock& Stock, int32 Product)
    {
        if (Product == INDEX_NONE) return true;
        if (Stock.Rack[Product] > 0) { --Stock.Rack[Product]; return true; }
        if (Stock.Cases[Product] > 0) { --Stock.Cases[Product]; return true; }
        return false;
    }
    // A chore in this room that the stock allows, skipping the one in the owner's hands (Skip).
    // Order: trash, bed, vanity, towels.
    static uint8 NextChore(const FRoomTurnover& Where, uint8 Skip, const FSupplyStock& Stock)
    {
        for (uint8 C : {Chore::Trash, Chore::Bed, Chore::Sink, Chore::Towels})
            if (C != Skip && Where.Needs(C) && InStock(Stock, ProductFor(C))) return C;
        return 0;
    }
    // The first chore still needed whose product has run out, for telling the owner what to restock.
    static int32 FirstMissing(const FRoomTurnover& Where, const FSupplyStock& Stock)
    {
        for (uint8 C : {Chore::Bed, Chore::Sink, Chore::Towels})
            if (Where.Needs(C) && !InStock(Stock, ProductFor(C))) return ProductFor(C);
        return INDEX_NONE;
    }
    static bool CanProgress(const FRoomTurnover& Where, const FSupplyStock& Stock)
    {
        return Where.CanInspect() || NextChore(Where, 0, Stock) != 0;
    }
    // The first dirty room the stock lets the housekeeper work on, else the first dirty room at all.
    // Avoid is the room the owner is in.
    // First is a room to do ahead of the others when it can be worked on (a waiting regular's room).
    static int32 PickRoom(const FRoomTurnover* Rooms, int32 Count, int32 Avoid, const FSupplyStock& Stock, int32 First = INDEX_NONE)
    {
        if (First >= 0 && First < Count && First != Avoid && Rooms[First].State() == ERoomState::Dirty && CanProgress(Rooms[First], Stock)) return First;
        int32 Fallback = INDEX_NONE;
        for (int32 I = 0; I < Count; ++I)
        {
            if (I == Avoid || Rooms[I].State() != ERoomState::Dirty) continue;
            if (CanProgress(Rooms[I], Stock)) return I;
            if (Fallback == INDEX_NONE) Fallback = I;
        }
        // Nothing can be worked on: wait at the room that matters most, so the STAFF line names what it needs.
        if (First >= 0 && First < Count && First != Avoid && Rooms[First].State() == ERoomState::Dirty) return First;
        return Fallback;
    }

    // Advances the housekeeper by Dt seconds of work. There says whether the figure is standing at
    // Room (or at the lobby spot when Room is INDEX_NONE). OwnerRoom is the room the owner is in, and
    // OwnerTask the chore in their hands, if any, so the two never finish the same chore.
    // Returns true when a room changed, so the caller can refresh it.
    bool Work(float Dt, FRoomTurnover* Rooms, int32 Count, FSupplyStock& Stock, int32 OwnerRoom, uint8 OwnerTask, bool There)
    {
        if (!Hired()) return false;
        // Drop a room the owner has finished, or one the owner walked into before the housekeeper got there.
        if (Room != INDEX_NONE && (Room < 0 || Room >= Count || Rooms[Room].State() != ERoomState::Dirty || (!There && Room == OwnerRoom)))
            Drop();
        // Move on from a room that is stuck for stock when another one can be worked on.
        if (Room != INDEX_NONE && !CanProgress(Rooms[Room], Stock))
        {
            const int32 Better = PickRoom(Rooms, Count, OwnerRoom, Stock);
            if (Better != INDEX_NONE && Better != Room && CanProgress(Rooms[Better], Stock)) Drop();
        }
        if (Room == INDEX_NONE)
        {
            Room = PickRoom(Rooms, Count, OwnerRoom, Stock, Prefer);
            if (Room == INDEX_NONE)
            {
                State = EStaffState::Idle;
                return false;
            }
            There = false;
        }
        if (!There)
        {
            State = EStaffState::Walking;
            return false;
        }
        FRoomTurnover& R = Rooms[Room];
        Missing = INDEX_NONE;
        if (R.CanInspect())
        {
            State = EStaffState::Cleaning;
            Task = 0;
            Clock += Dt;
            if (Clock < InspectSeconds) return false;
            Clock = 0;
            if (!R.Inspect()) return false;
            ++Turned;
            Room = INDEX_NONE;
            return true;
        }
        const uint8 Skip = Room == OwnerRoom ? OwnerTask : 0;
        const uint8 Next = NextChore(R, Skip, Stock);
        if (!Next)
        {
            Task = 0;
            Clock = 0;
            Missing = FirstMissing(R, Stock);
            // Out of stock for everything left here; otherwise the owner holds the last chore.
            State = Missing != INDEX_NONE ? EStaffState::Blocked : EStaffState::Cleaning;
            return false;
        }
        // Progress on a chore restarts if the housekeeper has to switch chores; a chore is short.
        if (Next != Task)
        {
            Task = Next;
            Clock = 0;
        }
        State = EStaffState::Cleaning;
        Clock += Dt;
        if (Clock < ChoreSeconds) return false;
        Clock = 0;
        // The unit is used only when the chore is finished, as it is for the owner.
        if (!R.Complete(Task)) return false;
        Take(Stock, ProductFor(Task));
        Task = 0;
        return true;
    }
private:
    void Drop()
    {
        Room = INDEX_NONE;
        Task = 0;
        Clock = 0;
        Missing = INDEX_NONE;
    }
};
