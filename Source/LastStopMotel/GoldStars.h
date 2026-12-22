#pragma once
#include "CoreMinimal.h"
#include "Reception.h"

// Gold star rooms: the last thing the motel saves for. Once it is level 4 the owner can finish its rooms one at a
// time, on the Gold stars sheet of the desk computer's Rooms page, until every door has a gold star beside it.
// All six are part of the road to five stars (Fame.h).
//   - One for each room, for good. It stays through a new kit or suite, and it can't be sold.
//   - Every star costs PriceStep more than the one before, whichever room it is for, so there is always a next one
//     a few days of takings away.
//   - Rooms 101 to 104 are refurbished first. The wing's rooms are ready as they are.
//   - It adds nothing to the rate, and the sheet says so. A guest in one forgives a call nobody answered.
// Prices are paced by Tests/LogicChecks/PacingChecks.inl. GoldStars.cpp builds the stars and runs the sheet.

// Why a room can't have its star right now, in the order the sheet says it.
enum class EGoldSale : uint8 { Done, Unknown, Here, Level, Refurbish, Occupied, Short };

struct FGoldStars
{
    static constexpr int32 GateLevel = FMotelGrowth::Levels;
    static constexpr int32 FirstPrice = 2400;
    static constexpr int32 PriceStep = 700;

    // One bit for each finished room.
    uint8 Rooms = 0;

    bool In(int32 Room) const { return Room >= 0 && Room < FReception::MaxRooms && ((Rooms >> Room) & 1) != 0; }
    int32 Count() const
    {
        int32 N = 0;
        for (int32 I = 0; I < FReception::MaxRooms; ++I) N += In(I);
        return N;
    }
    bool All() const { return Count() >= FReception::MaxRooms; }
    // What the next star costs.
    int32 Price() const { return FirstPrice + PriceStep * Count(); }
    // What goes into each room, for the sheet.
    static const TCHAR* Extra(int32 Room)
    {
        static const TCHAR* Lines[FReception::MaxRooms] = {
            TEXT("Proper bathrobes. Someone will take one home. Let them."),
            TEXT("A mattress so good it has a name. It is called Harold."),
            TEXT("Towels so thick that the drawer has opinions about them."),
            TEXT("A rubber duck, painted by hand. It looks a little stern."),
            TEXT("Hot water that is hot the first time you ask for it."),
            TEXT("A mint on the pillow. This year's mint."),
        };
        return Lines[FMath::Clamp(Room, 0, FReception::MaxRooms - 1)];
    }

    EGoldSale Check(int32 Room, const FReception& Desk) const
    {
        if (!Desk.IsOpen(Room)) return EGoldSale::Unknown;
        if (In(Room)) return EGoldSale::Here;
        if (Desk.Level() < GateLevel) return EGoldSale::Level;
        if (Room < FReception::FirstRooms && !Desk.IsRefurbished(Room)) return EGoldSale::Refurbish;
        if (Desk.Stays[Room].Visitor != INDEX_NONE) return EGoldSale::Occupied;
        // It leaves in the till what the wing, the building works and the suites leave.
        return Price() > Desk.ProjectBudget() ? EGoldSale::Short : EGoldSale::Done;
    }
    // Pays for a room's star. Anything refused charges nothing and changes nothing.
    EGoldSale Buy(int32 Room, FReception& Desk)
    {
        const EGoldSale Can = Check(Room, Desk);
        if (Can != EGoldSale::Done) return Can;
        if (!Desk.Buy(ELedger::Upgrades, Price())) return EGoldSale::Short;
        Rooms |= uint8(1 << Room);
        return EGoldSale::Done;
    }
    // Call right after a bill is collected and the room's theme has had its thanks, before a critic's or a regular's
    // own say. A guest in a finished room gives back the star for a call nobody answered, and the reason comes off
    // the review with it. A VIP's call is their wish (Vip.h), so theirs stands. Returns true when a star came back.
    bool Forgive(FReception& Desk) const
    {
        if (Desk.Receipts.IsEmpty()) return false;
        FReceipt& Bill = Desk.Receipts.Last();
        if (!In(Bill.Room) || Bill.Missed == GuestAsk::None || Bill.Visitor >= FReception::FirstVip) return false;
        const int32 Was = Bill.Stars;
        Bill.Missed = GuestAsk::None;
        // Counted again from the reasons left, so a stay already at one star only rises if it earned it.
        Bill.Stars = FMath::Max(1, 5 - int32(Bill.Noisy) - FReception::PriceStars(Bill.Over));
        return Bill.Stars > Was;
    }

    // ----- What the sheet says -----

    // Under the price: the one thing in the way, or what the money is for.
    FString Tag(int32 Room, const FReception& Desk) const
    {
        switch (Check(Room, Desk))
        {
        case EGoldSale::Unknown: return TEXT("Open the wing first");
        case EGoldSale::Here: return TEXT("Finished");
        case EGoldSale::Level: return FString::Printf(TEXT("Needs motel level %d"), GateLevel);
        case EGoldSale::Refurbish: return TEXT("Refurbish it first");
        case EGoldSale::Occupied: return TEXT("Has a guest");
        case EGoldSale::Short: return TEXT("Not enough cash");
        default: return TEXT("the next star");
        }
    }
    // The first click: what the second one will do.
    FString Ask(int32 Room) const { return FString::Printf(TEXT("Give Room %d its gold star for $%d? Click again to pay."), 101 + Room, Price()); }
    FString Refusal(EGoldSale Why, int32 Room, const FReception& Desk) const
    {
        switch (Why)
        {
        case EGoldSale::Unknown: return FString::Printf(TEXT("Room %d is still boarded up. Open the closed wing first."), 101 + Room);
        case EGoldSale::Here: return FString::Printf(TEXT("Room %d has its gold star. It keeps it, whatever you do to the room."), 101 + Room);
        case EGoldSale::Level: return FString::Printf(TEXT("Gold stars need motel level %d. You are at level %d."), GateLevel, Desk.Level());
        case EGoldSale::Refurbish: return FString::Printf(TEXT("Room %d has to be refurbished first. That is $%d, on the sheet before this one."), 101 + Room, FReception::RefurbPrice);
        case EGoldSale::Occupied: return FString::Printf(TEXT("Room %d has a guest. The painter can start after they check out."), 101 + Room);
        case EGoldSale::Short: return FString::Printf(TEXT("Not enough cash. This star costs $%d and you can put in $%d.%s"), Price(), Desk.ProjectBudget(), *Desk.ReserveWhy());
        default: return {};
        }
    }
    // After paying. Starts with "Paid", which the page shows as good news.
    FString Done(int32 Room, int32 Paid) const
    {
        return All() ? FString::Printf(TEXT("Paid $%d. Room %d has its star, and that is every room in the motel."), Paid, 101 + Room) :
            FString::Printf(TEXT("Paid $%d. Room %d has its gold star. %d of %d done."), Paid, 101 + Room, Count(), FReception::MaxRooms);
    }

    // Saving. TSave is FSaveText (SaveState.h); a template so this header doesn't need that one.
    template <typename TSave> void Save(TSave& S) const { S.Set(TEXT("gold.rooms"), Rooms); }
    // Desk must already hold the open rooms. The level isn't looked at, so retuning GateLevel can never take a star
    // away. A star is only kept in an open room, and a value no save could have written counts as none.
    template <typename TSave> void Load(const TSave& S, const FReception& Desk)
    {
        Rooms = 0;
        const int32 Saved = S.Get(TEXT("gold.rooms"), 0);
        if (Saved < 0 || Saved >= (1 << FReception::MaxRooms)) return;
        for (int32 I = 0; I < Desk.Rooms(); ++I) if ((Saved >> I) & 1) Rooms |= uint8(1 << I);
    }
};
