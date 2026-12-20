#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"

// The housekeeper hired on the Staff page of the front desk computer. They turn over one dirty room
// at a time with stock from the lobby shelf (never the owner's bag), then inspect it and mark it ready.
// This header holds only the rules; MotelSite moves the figure and asks Work what to do next.
enum class EStaffState : uint8 { Off, Idle, Walking, Cleaning, Blocked };

struct FHousekeeper
{
    // Paid once for every night the housekeeper is on staff, when the owner ends the night.
    static constexpr int32 Wage = 35;
    // Seconds of work per chore and for the final inspection, before MotelSite applies its own pace.
    static constexpr float ChoreSeconds = 10.f;
    static constexpr float InspectSeconds = 4.f;

    EStaffState State = EStaffState::Off;
    // The room being turned over or walked to. INDEX_NONE means the housekeeper's spot in the lobby.
    int32 Room = INDEX_NONE;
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
    // The first dirty room, leaving out the room the owner is working in.
    static int32 PickRoom(const FRoomTurnover* Rooms, int32 Count, int32 Avoid)
    {
        for (int32 I = 0; I < Count; ++I)
            if (I != Avoid && Rooms[I].State() == ERoomState::Dirty) return I;
        return INDEX_NONE;
    }
    // Trash first, then bed, vanity and towels. Skip is the chore the owner has in hand in this room.
    static uint8 NextChore(const FRoomTurnover& Room, uint8 Skip)
    {
        for (uint8 C : {Chore::Trash, Chore::Bed, Chore::Sink, Chore::Towels})
            if (C != Skip && Room.Needs(C)) return C;
        return 0;
    }

    // Advances the housekeeper by Dt seconds of work. There says whether the figure is standing at
    // Room (or at the lobby spot when Room is INDEX_NONE). OwnerRoom and OwnerTask describe the chore
    // the owner is doing by hand, if any, so the two never finish the same chore.
    // Returns true when a room changed, so the caller can refresh it.
    bool Work(float Dt, FRoomTurnover* Rooms, int32 Count, FSupplyStock& Stock, int32 OwnerRoom, uint8 OwnerTask, bool There)
    {
        if (!Hired()) return false;
        // Let go of a room that the owner has already finished.
        if (Room != INDEX_NONE && (Room < 0 || Room >= Count || Rooms[Room].State() != ERoomState::Dirty))
        {
            Room = INDEX_NONE;
            Task = 0;
            Clock = 0;
            Missing = INDEX_NONE;
            There = false;
        }
        if (Room == INDEX_NONE)
        {
            Room = PickRoom(Rooms, Count, OwnerTask ? OwnerRoom : INDEX_NONE);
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
        if (R.CanInspect())
        {
            // An owner holding a chore here still blocks nothing: the room has none left.
            Missing = INDEX_NONE;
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
        const uint8 Next = NextChore(R, Room == OwnerRoom ? OwnerTask : 0);
        if (!Next)
        {
            // The only chore left is in the owner's hands. Wait for them to finish it.
            State = EStaffState::Cleaning;
            Task = 0;
            Clock = 0;
            return false;
        }
        if (Next != Task)
        {
            Task = Next;
            Clock = 0;
        }
        const int32 Product = ProductFor(Task);
        if (!InStock(Stock, Product))
        {
            State = EStaffState::Blocked;
            Missing = Product;
            Clock = 0;
            return false;
        }
        Missing = INDEX_NONE;
        State = EStaffState::Cleaning;
        Clock += Dt;
        if (Clock < ChoreSeconds) return false;
        Clock = 0;
        // The unit is used only when the chore is finished, as it is for the owner.
        if (!R.Complete(Task)) return false;
        Take(Stock, Product);
        Task = 0;
        return true;
    }
};
