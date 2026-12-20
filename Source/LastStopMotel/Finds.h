#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Ledger.h"
#include "Reception.h"

// Things guests leave behind. Some checkouts hide one item in the room: under the pillow, in the waste bin
// or behind the TV. Whoever turns the room over finds it (the pillow with the bed, the bin with the trash,
// the TV at the final inspection) and it goes into the lost and found box in the lobby. For three nights the
// guest may call back for it, which brings a tip and an extra star on their rating. After that it is the
// motel's: put it in the lobby display case, which has one spot for every item there is, or sell it.
// This header holds only the rules; LostAndFound.cpp builds the case and the close-up panel.
enum class EFindTier : uint8 { Common, Uncommon, Rare, OneOfAKind };
enum class EFindSpot : uint8 { Pillow, Bin, Television };
// Hidden: still in the room. Waiting: in the box, the guest may call. Unclaimed: in the box, the motel's to keep.
enum class EFindState : uint8 { Hidden, Waiting, Unclaimed, Displayed, Sold, Returned };

struct FFindItem
{
    const TCHAR* Name;
    const TCHAR* Note;
    EFindTier Tier;
    // What a collector pays for it, and what the guest tips when it goes back to them.
    int32 Value;
    int32 Tip;
    // Colour and shape of the small model in the display case: 0 block, 1 cylinder, 2 ball.
    const TCHAR* Color;
    uint8 Shape;
};

struct FFind
{
    int32 Item = INDEX_NONE;
    int32 Room = INDEX_NONE;
    int32 Guest = INDEX_NONE;
    // The guest's receipt, so a call back can add a star to that stay's rating. INDEX_NONE if unknown.
    int32 Receipt = INDEX_NONE;
    EFindSpot Spot = EFindSpot::Television;
    EFindState State = EFindState::Hidden;
    // Nights spent in the lost and found box.
    int32 Nights = 0;
    // Day the guest left it, and the day it was returned, sold or put on display (0 until then).
    int32 Day = 0;
    int32 Settled = 0;
};

struct FLostAndFound
{
    static constexpr int32 Items = 12;
    // Share of checkouts that leave something behind, in percent.
    static constexpr int32 LeaveChance = 40;
    // Nights a find waits in the box for its guest before the motel may keep or sell it.
    static constexpr int32 HoldNights = 3;
    // Rows of the box shown on the panel at once.
    static constexpr int32 BoxRows = 5;

    // Original items, grouped by tier: four common, four uncommon, three rare and one of a kind.
    // The display case and the collection board use this order, one row per tier.
    static const FFindItem& Item(int32 I)
    {
        static const FFindItem Catalog[Items] = {
            {TEXT("Coffee can of loose change"), TEXT("Mostly quarters, and two arcade tokens."), EFindTier::Common, 6, 3, TEXT("B7B2A4"), 1},
            {TEXT("Dog-eared paperback"), TEXT("A western, with a bus ticket for a bookmark."), EFindTier::Common, 3, 2, TEXT("C26C3B"), 0},
            {TEXT("Gas station snow globe"), TEXT("A tiny pump island in tiny snow."), EFindTier::Common, 5, 3, TEXT("9CD3E0"), 2},
            {TEXT("Hand-knitted mitten"), TEXT("Just the left one. Someone will miss it."), EFindTier::Common, 2, 4, TEXT("D9743D"), 0},
            {TEXT("Dented brass harmonica"), TEXT("Key of G. Still plays."), EFindTier::Uncommon, 18, 8, TEXT("D9A13B"), 0},
            {TEXT("Hand-drawn diner map"), TEXT("Every diner from here to the coast, each one rated."), EFindTier::Uncommon, 14, 10, TEXT("F2E3C0"), 0},
            {TEXT("Wind-up tin rocket"), TEXT("Sparks when it waddles."), EFindTier::Uncommon, 22, 8, TEXT("C4402F"), 1},
            {TEXT("Pocket compass"), TEXT("The lid reads: for the long way home."), EFindTier::Uncommon, 16, 8, TEXT("52826C"), 1},
            {TEXT("Engraved pocket watch"), TEXT("Silver, still ticking, initials on the back."), EFindTier::Rare, 60, 25, TEXT("D7DDE0"), 2},
            {TEXT("Unreleased demo tape"), TEXT("Hand-labelled: Gravel Saints, take three."), EFindTier::Rare, 75, 20, TEXT("2A2D31"), 0},
            {TEXT("Tin of hand-tied fishing flies"), TEXT("Feathers, thread and forty years of patience."), EFindTier::Rare, 55, 25, TEXT("278C9A"), 1},
            {TEXT("Meteorite in a velvet box"), TEXT("The card says it fell one county over in 1971."), EFindTier::OneOfAKind, 240, 60, TEXT("5B3F8C"), 2},
        };
        return Catalog[FMath::Clamp(I, 0, Items - 1)];
    }
    static const TCHAR* TierName(EFindTier T)
    {
        return T == EFindTier::Common ? TEXT("Common") : T == EFindTier::Uncommon ? TEXT("Uncommon")
            : T == EFindTier::Rare ? TEXT("Rare") : TEXT("One of a kind");
    }
    static const TCHAR* TierColor(EFindTier T)
    {
        return T == EFindTier::Common ? TEXT("9AA7A6") : T == EFindTier::Uncommon ? TEXT("3BA37A")
            : T == EFindTier::Rare ? TEXT("3E7BD6") : TEXT("E0A21F");
    }
    static const TCHAR* SpotName(EFindSpot S)
    {
        return S == EFindSpot::Pillow ? TEXT("under the pillow") : S == EFindSpot::Bin ? TEXT("in the waste bin") : TEXT("behind the TV");
    }
    // Chance, in percent, that the guest calls about it on each night it waits in the box.
    static int32 CallChance(EFindTier T)
    {
        return T == EFindTier::Common ? 30 : T == EFindTier::Uncommon ? 25 : T == EFindTier::Rare ? 20 : 15;
    }
    // The chore that turns up a find in this spot. 0 means the final inspection.
    static uint8 FoundBy(EFindSpot S) { return S == EFindSpot::Pillow ? Chore::Bed : S == EFindSpot::Bin ? Chore::Trash : 0; }

    TArray<FFind> Finds;
    // Every roll comes from this, so a run of the game is repeatable and the save carries on the same way.
    uint32 Seed = 0x2F6E73u;
    // Finds turned up so far this session, and the newest one, so the HUD can show each one once.
    int32 Revealed = 0;
    int32 LastFound = INDEX_NONE;

    // A whole number from 0 to Range - 1.
    int32 Roll(int32 Range)
    {
        Seed ^= Seed << 13;
        Seed ^= Seed >> 17;
        Seed ^= Seed << 5;
        if (!Seed) Seed = 0x2F6E73u;
        return Range > 0 ? int32(Seed % uint32(Range)) : 0;
    }

    // Called at checkout, once the room is dirty. Maybe hides one item where this turnover will find it.
    // Returns the new find's index, or INDEX_NONE when the guest left nothing.
    int32 Leave(int32 Room, int32 Guest, int32 Receipt, int32 Day, uint8 Turnover)
    {
        if (Room < 0 || Room >= FReception::MaxRooms || HiddenIn(Room) != INDEX_NONE) return INDEX_NONE;
        if (Roll(100) >= LeaveChance) return INDEX_NONE;
        const int32 TierRoll = Roll(100);
        int32 Item;
        if (TierRoll < 55) Item = Roll(4);
        else if (TierRoll < 85) Item = 4 + Roll(4);
        else if (TierRoll < 97) Item = 8 + Roll(3);
        else Item = 11;
        // Only spots this turnover's chores will reach; the TV is checked at every inspection.
        EFindSpot Spots[3];
        int32 Count = 0;
        if (Turnover & Chore::Bed) Spots[Count++] = EFindSpot::Pillow;
        if (Turnover & Chore::Trash) Spots[Count++] = EFindSpot::Bin;
        Spots[Count++] = EFindSpot::Television;
        FFind F;
        F.Item = Item;
        F.Room = Room;
        F.Guest = Guest;
        F.Receipt = Receipt;
        F.Spot = Spots[Roll(Count)];
        F.Day = Day;
        Finds.Add(F);
        return Finds.Num() - 1;
    }

    int32 HiddenIn(int32 Room) const
    {
        for (int32 I = 0; I < Finds.Num(); ++I)
            if (Finds[I].State == EFindState::Hidden && Finds[I].Room == Room) return I;
        return INDEX_NONE;
    }

    // A chore was finished in a room (Task is its Chore bit), or the room passed inspection (Task 0).
    // Moves the hidden item to the box when this is the job that reaches it; the inspection catches anything
    // still in the room. Returns the find's index, or INDEX_NONE.
    int32 Discover(int32 Room, uint8 Task)
    {
        const int32 I = HiddenIn(Room);
        if (I == INDEX_NONE || (Task && FoundBy(Finds[I].Spot) != Task)) return INDEX_NONE;
        Finds[I].State = EFindState::Waiting;
        Finds[I].Nights = 0;
        ++Revealed;
        LastFound = I;
        return I;
    }

    struct FCall
    {
        int32 Find;
        int32 Tip;
    };
    // Runs when a night closes, with Closed the day that just ended. Each find in the box ages a night; its
    // guest may call, in which case it goes back with a tip (recorded on the closed day) and their stay gains
    // a star. Finds that reach HoldNights unclaimed become the motel's.
    TArray<FCall> Night(FReception& Desk, int32 Closed)
    {
        TArray<FCall> Calls;
        for (int32 I = 0; I < Finds.Num(); ++I)
        {
            FFind& F = Finds[I];
            if (F.State != EFindState::Waiting) continue;
            ++F.Nights;
            const FFindItem& What = Item(F.Item);
            if (Roll(100) < CallChance(What.Tier))
            {
                F.State = EFindState::Returned;
                F.Settled = Closed;
                Desk.Books.Record(Closed, ELedger::LostAndFound, What.Tip);
                if (F.Receipt >= 0 && F.Receipt < Desk.Receipts.Num())
                {
                    FReceipt& Stay = Desk.Receipts[F.Receipt];
                    Stay.Stars = FMath::Min(5, Stay.Stars + 1);
                }
                Calls.Add({I, What.Tip});
            }
            else if (F.Nights >= HoldNights) F.State = EFindState::Unclaimed;
        }
        return Calls;
    }

    // The find of this item in the display case, else INDEX_NONE. The case has one spot per item.
    int32 InCase(int32 ItemIndex) const
    {
        for (int32 I = 0; I < Finds.Num(); ++I)
            if (Finds[I].State == EFindState::Displayed && Finds[I].Item == ItemIndex) return I;
        return INDEX_NONE;
    }
    int32 Collected() const
    {
        int32 N = 0;
        for (int32 I = 0; I < Items; ++I) N += InCase(I) != INDEX_NONE;
        return N;
    }
    // Puts an unclaimed find in the case. Refused while the guest may still call, or if one is already there.
    bool Display(int32 I, int32 Day)
    {
        if (I < 0 || I >= Finds.Num() || Finds[I].State != EFindState::Unclaimed || InCase(Finds[I].Item) != INDEX_NONE) return false;
        Finds[I].State = EFindState::Displayed;
        Finds[I].Settled = Day;
        return true;
    }
    // Sells an unclaimed or displayed find for its value. Returns the dollars paid, or 0 when refused.
    int32 Sell(int32 I, FReception& Desk)
    {
        if (I < 0 || I >= Finds.Num()) return 0;
        FFind& F = Finds[I];
        if (F.State != EFindState::Unclaimed && F.State != EFindState::Displayed) return 0;
        const int32 Value = Item(F.Item).Value;
        F.State = EFindState::Sold;
        F.Settled = Desk.Day;
        Desk.Books.Record(Desk.Day, ELedger::LostAndFound, Value);
        return Value;
    }
    // What is in the lost and found box, oldest first: finds waiting for a call, then unclaimed ones.
    TArray<int32> Box() const
    {
        TArray<int32> List;
        for (int32 I = 0; I < Finds.Num(); ++I)
            if (Finds[I].State == EFindState::Waiting || Finds[I].State == EFindState::Unclaimed) List.Add(I);
        return List;
    }
    // Returned finds settled on a day, for the day summary.
    int32 ReturnedOn(int32 Day) const
    {
        int32 N = 0;
        for (const FFind& F : Finds) N += F.State == EFindState::Returned && F.Settled == Day;
        return N;
    }

    // Close-up panel layout, relative to the centre of the 1280 x 720 reference view.
    // Left: the box, one row per find with Display and Sell buttons. Right: the display case as a
    // collection board, four spots a row, one row per tier, each kept item with its own Sell button.
    static constexpr double BoxTop = -146;
    static constexpr double BoxStep = 74;
    static constexpr double DisplayX = -150;
    static constexpr double SellX = -42;
    static constexpr double ButtonHalfWidth = 50;
    static constexpr double ButtonHalfHeight = 21;
    static constexpr double ButtonDrop = 8;
    static constexpr double BoardLeft = 46;
    static constexpr double CellStep = 126;
    static constexpr double CellWidth = 118;
    static constexpr double BoardTop = -140;
    static constexpr double RowStep = 104;
    static constexpr double CellHeight = 94;
    static constexpr double CaseSellDrop = 30;
    static constexpr double CaseSellHalfWidth = 50;
    static constexpr double CaseSellHalfHeight = 13;
    // Buttons: 0-4 display box row n, 10-14 sell box row n, 20-31 sell item n from the case.
    static constexpr int32 FirstDisplay = 0;
    static constexpr int32 FirstSell = 10;
    static constexpr int32 FirstCaseSell = 20;
    static FVector2D RowButton(int32 Row, bool Sell) { return {Sell ? SellX : DisplayX, BoxTop + Row * BoxStep + ButtonDrop}; }
    static FVector2D Cell(int32 ItemIndex) { return {BoardLeft + CellWidth / 2 + (ItemIndex % 4) * CellStep, BoardTop + (ItemIndex / 4) * RowStep}; }
    static FVector2D CaseSellButton(int32 ItemIndex) { const FVector2D C = Cell(ItemIndex); return {C.X, C.Y + CaseSellDrop}; }
    static int32 Button(FVector2D Cursor)
    {
        auto Over = [&](FVector2D At, double HalfW, double HalfH)
        {
            return FMath::Abs(Cursor.X - At.X) <= HalfW && FMath::Abs(Cursor.Y - At.Y) <= HalfH;
        };
        for (int32 R = 0; R < BoxRows; ++R)
        {
            if (Over(RowButton(R, false), ButtonHalfWidth, ButtonHalfHeight)) return FirstDisplay + R;
            if (Over(RowButton(R, true), ButtonHalfWidth, ButtonHalfHeight)) return FirstSell + R;
        }
        for (int32 I = 0; I < Items; ++I)
            if (Over(CaseSellButton(I), CaseSellHalfWidth, CaseSellHalfHeight)) return FirstCaseSell + I;
        return INDEX_NONE;
    }
    // Acts on a panel button. Returns a short line for the panel, empty when the button does nothing now.
    FString Click(int32 Button, FReception& Desk)
    {
        if (Button >= FirstCaseSell && Button < FirstCaseSell + Items)
        {
            const int32 I = InCase(Button - FirstCaseSell);
            if (I == INDEX_NONE) return {};
            const int32 Paid = Sell(I, Desk);
            return FString::Printf(TEXT("Sold the %s from the case for $%d"), Item(Finds[I].Item).Name, Paid);
        }
        const bool Selling = Button >= FirstSell && Button < FirstSell + BoxRows;
        if (!Selling && (Button < FirstDisplay || Button >= FirstDisplay + BoxRows)) return {};
        const TArray<int32> List = Box();
        const int32 Row = Button - (Selling ? FirstSell : FirstDisplay);
        if (Row < 0 || Row >= List.Num()) return {};
        const int32 I = List[Row];
        const FFindItem& What = Item(Finds[I].Item);
        if (Finds[I].State == EFindState::Waiting)
            return FString::Printf(TEXT("Hold it for now. The guest may still call (night %d of %d)."), Finds[I].Nights + 1, HoldNights);
        if (Selling) return FString::Printf(TEXT("Sold the %s for $%d"), What.Name, Sell(I, Desk));
        if (!Display(I, Desk.Day)) return FString::Printf(TEXT("A %s is already in the case. Sell this one?"), What.Name);
        return FString::Printf(TEXT("The %s is on display  /  %d of %d collected"), What.Name, Collected(), Items);
    }
};
