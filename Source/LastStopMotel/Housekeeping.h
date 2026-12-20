#pragma once
#include "CoreMinimal.h"
#include "Ledger.h"

enum class ERoomState : uint8 { Ready, Occupied, Dirty };

namespace Chore
{
    constexpr uint8 Trash = 1, Bed = 2, Sink = 4, Towels = 8;
    constexpr uint8 Full = Trash | Bed | Sink | Towels;
    constexpr uint8 Light = Bed | Sink | Towels;
    constexpr uint8 Stockroom = 16;
    constexpr uint8 Reception = 32;
    constexpr uint8 Computer = 64;
    // A guest who stays up late leaves a blown bulb in the bedside lamp. Room chores and the
    // close-up screens share these bits, so every value must stay distinct.
    constexpr uint8 Repair = 128;
    static_assert(Trash+Bed+Sink+Towels+Stockroom+Reception+Computer+Repair==
        (Trash|Bed|Sink|Towels|Stockroom|Reception|Computer|Repair),"Chore bits must not overlap");
}

struct FRoomTurnover
{
    ERoomState State() const { return Status; }
    bool Available() const { return Status == ERoomState::Ready; }
    bool Needs(uint8 Task) const { return (Remaining & Task) != 0; }
    // Whether this turnover included the chore at all. A tidy guest leaves no trash, so that
    // chore reads "Not needed" rather than "Done".
    bool Expected(uint8 Task) const { return (Assigned & Task) != 0; }
    bool CanInspect() const { return Status == ERoomState::Dirty && Remaining == 0; }
    bool Occupy()
    {
        if (!Available()) return false;
        Status = ERoomState::Occupied;
        return true;
    }
    bool Checkout(uint8 Tasks)
    {
        if (Status != ERoomState::Occupied || (Tasks & ~(Chore::Full | Chore::Repair))) return false;
        Status = ERoomState::Dirty;
        Remaining = Tasks;
        Assigned = Tasks;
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
private:
    ERoomState Status = ERoomState::Ready;
    uint8 Remaining = 0;
    uint8 Assigned = 0;
};

struct FSupplyBag
{
    // A shoulder bag holds two of each product. The housekeeping cart, bought on the desk
    // computer, holds four, so one trip to the shelf covers two room turnovers.
    static constexpr int32 BaseCapacity = 2;
    static constexpr int32 CartCapacity = 4;
    static constexpr int32 CartCost = 180;
    // A replacement bulb for a bedside lamp, paid when it is fitted.
    static constexpr int32 BulbCost = 4;
    int32 Capacity = BaseCapacity;
    int32 Sheets = 0, Cleaner = 0, Towels = 0;
    bool HasCart() const { return Capacity == CartCapacity; }
    bool BuyCart(FLedger& Books, int32 Day)
    {
        if (HasCart() || !Books.Spend(Day, ELedger::Upgrade, CartCost)) return false;
        Capacity = CartCapacity;
        return true;
    }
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
        return Index==0?TEXT("Sheets"):Index==1?TEXT("Cleaner"):TEXT("Towels");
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

