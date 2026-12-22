#pragma once
#include "CoreMinimal.h"

enum class ERoomState : uint8 { Ready, Occupied, Dirty };

namespace Chore
{
    constexpr uint8 Trash = 1, Bed = 2, Sink = 4, Towels = 8;
    constexpr uint8 Full = Trash | Bed | Sink | Towels;
    constexpr uint8 Light = Bed | Sink | Towels;
    constexpr uint8 Stockroom = 16;
    constexpr uint8 Reception = 32;
    constexpr uint8 Computer = 64;
    // The lost and found case in the lobby.
    constexpr uint8 Finds = 128;
    // Fitting a new lamp bulb (Bulbs.h). It is a close-up like the others but never a chore a room keeps, so
    // it sits above the bits a room can hold.
    constexpr uint16 Bulb = 256;
    // Making breakfast at the counter in the lobby (Breakfast.h).
    constexpr uint16 Breakfast = 512;
}

struct FRoomTurnover
{
    ERoomState State() const { return Status; }
    bool Available() const { return Status == ERoomState::Ready; }
    bool Needs(uint8 Task) const { return (Remaining & Task) != 0; }
    bool CanInspect() const { return Status == ERoomState::Dirty && Remaining == 0; }
    bool Occupy()
    {
        if (!Available()) return false;
        Status = ERoomState::Occupied;
        return true;
    }
    bool Checkout(uint8 Tasks)
    {
        if (Status != ERoomState::Occupied || (Tasks & ~Chore::Full)) return false;
        Status = ERoomState::Dirty;
        Remaining = Tasks;
        return true;
    }
    bool Complete(uint8 Task)
    {
        if (Status != ERoomState::Dirty || !Needs(Task)) return false;
        Remaining &= ~Task;
        return true;
    }
    bool Inspect()
    {
        if (!CanInspect()) return false;
        Status = ERoomState::Ready;
        return true;
    }
    // Chores still to do, as Chore bits. Ready and occupied rooms have none.
    uint8 Left() const { return Remaining; }
    // Rebuilds a room from a saved game. A dirty room keeps only real chores; a dirty room with none left
    // waits for inspection. Unknown states come back dirty with a full turnover, never ready.
    void Restore(int32 SavedState, int32 SavedLeft)
    {
        Remaining = 0;
        if (SavedState == int32(ERoomState::Ready)) Status = ERoomState::Ready;
        else if (SavedState == int32(ERoomState::Occupied)) Status = ERoomState::Occupied;
        else
        {
            Status = ERoomState::Dirty;
            Remaining = SavedState == int32(ERoomState::Dirty) ? uint8(SavedLeft & Chore::Full) : Chore::Full;
        }
    }
private:
    ERoomState Status = ERoomState::Ready;
    uint8 Remaining = 0;
};

struct FSupplyBag
{
    static constexpr int32 BaseCapacity = 2;
    // Units of each product the bag holds. The cleaning cart upgrade raises it.
    int32 Capacity = BaseCapacity;
    int32 Sheets = 0, Cleaner = 0, Towels = 0;
    int32& Item(int32 I) { return I==0?Sheets:I==1?Cleaner:Towels; }
    int32 Item(int32 I) const { return I==0?Sheets:I==1?Cleaner:Towels; }
    bool Full() const { return Sheets == Capacity && Cleaner == Capacity && Towels == Capacity; }
    bool ShortFor(const FRoomTurnover& Room) const
    {
        return (!Sheets && Room.Needs(Chore::Bed)) || (!Cleaner && Room.Needs(Chore::Sink))
            || (!Towels && Room.Needs(Chore::Towels));
    }
};

struct FSupplyStock
{
    static constexpr int32 Limit=4;
    // The supply shelf stands against the lobby's end wall.
    static constexpr double ShelfShift=-330;
    int32 Rack[3]={3,1,2};
    int32 Cases[3]={4,4,4};
    static const TCHAR* Name(int32 Index)
    {
        return Index==0?TEXT("Sheets"):Index==1?TEXT("Cleaner"):Index==3?TEXT("Vending"):TEXT("Towels");
    }
    // A transfer can never produce a negative source or overfill its destination.
    static int32 Transfer(int32& From,int32& To,int32 Max,int32 Requested)
    {
        const int32 Units=FMath::Max(0,FMath::Min3(From,Max-To,Requested));
        From-=Units;
        To+=Units;
        return Units;
    }
    static FVector2D ShelfPoint(int32 Index) { return {158.*(Index-1),-86.}; }
    static FVector2D CasePoint(int32 Index) { return {158.*(Index-1),145.}; }
    static FVector2D BagPoint(int32 Index) { return {448.,(Index-1)*78.}; }
};

