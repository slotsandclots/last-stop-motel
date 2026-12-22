#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Reception.h"
#include "Supplier.h"

// The way out of the one dead end money can make: nobody is staying, no room is ready, and the till can't buy what
// the easiest dirty room still needs. With no guest the night can't end, so nothing would ever come in again. The
// money kept back for supplies (FReception::ProjectBudget) stops purchases from causing it, but the till can still go
// on the wrong supplies, and a save from before that rule may be stuck already. Then the store sends one case of each
// missing product for nothing. An owner who can still pay for them gets no help, so running dry is never worth it.
struct FSupplyRescue
{
    static constexpr uint8 ChoreOf(int32 Item) { return Item == 0 ? Chore::Bed : Item == 1 ? Chore::Sink : Chore::Towels; }
    // The products a room still needs that are nowhere: not in the bag, on the shelf, in a carton or in a box waiting or
    // on the way. One bit each.
    static uint8 Missing(const FRoomTurnover& Room, const FSupplyBag& Bag, const FSupplyStock& Store, const int32* Boxes)
    {
        uint8 Mask = 0;
        for (int32 I = 0; I < FSupplier::Products; ++I)
            if (Room.Needs(ChoreOf(I)) && !Bag.Item(I) && !Store.Rack[I] && !Store.Cases[I] && !Boxes[I]) Mask |= uint8(1 << I);
        return Mask;
    }
    static int32 Cost(uint8 Mask)
    {
        int32 Sum = 0;
        for (int32 I = 0; I < FSupplier::Products; ++I) if ((Mask >> I) & 1) Sum += FSupplier::Price(I);
        return Sum;
    }
    // The products to send, one bit each, or 0 when the motel can carry on by itself. Boxes counts the boxes of each
    // product waiting, carried or on the way.
    static uint8 Needed(const FReception& Desk, const FRoomTurnover* Rooms, const FSupplyBag& Bag, const FSupplyStock& Store, const int32* Boxes)
    {
        if (Desk.Staying()) return 0;
        uint8 Best = 0;
        for (int32 I = 0; I < Desk.Rooms(); ++I)
        {
            if (Rooms[I].State() != ERoomState::Dirty) return 0;
            const uint8 Mask = Missing(Rooms[I], Bag, Store, Boxes);
            if (Cost(Mask) <= Desk.Budget(ELedger::Supplies)) return 0;
            if (!Best || Cost(Mask) < Cost(Best)) Best = Mask;
        }
        return Best;
    }
    // The notice. The to-do line says the rest: a box is on the way, then where to take it.
    static FString News(uint8 Mask)
    {
        int32 Cases = 0;
        for (int32 I = 0; I < FSupplier::Products; ++I) Cases += (Mask >> I) & 1;
        return Cases == 1 ? FString(TEXT("Roadside Supply heard you're out  /  A case is on the way, on the house")) :
            FString::Printf(TEXT("Roadside Supply heard you're out  /  %d cases are on the way, on the house"), Cases);
    }
};
