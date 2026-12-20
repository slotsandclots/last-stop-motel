#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Ledger.h"
#include "Reception.h"

// Room themes: decor kits sold on the Themes page of the desk computer. A kit restyles one guest room
// with wall art, a rug, a few props and a small plaque by the door. A room wears one theme at a time;
// buying another replaces it. Every theme has guests who love it: when one of them stays in the room
// they leave a tip with the bill and forgive one star they would have taken off for office noise or
// a call nobody answered. A star lost to the price is never forgiven, so a theme is no licence to overcharge.
// These are the small, early makeovers. The big themed suites planned for the climb to five stars
// (Docs/DesignPack/blueprint.md) come later and can build on this.
// This header holds only the rules; Themes.cpp builds the decor from ThemeData.h.
namespace RoomTheme
{
    constexpr int32 None = INDEX_NONE;
    constexpr int32 Flamingo = 0, Fishing = 1, Parlor = 2, Atomic = 3;
}

struct FThemeKit
{
    const TCHAR* Name;
    // One word for tight spots: the room picker, the door plaque and desk notes.
    const TCHAR* Short;
    // Store page: what goes in the room, then who loves it.
    const TCHAR* Pitch;
    const TCHAR* Fans;
    const TCHAR* Accent;
    int32 Price;
    // What a guest who loves the theme adds to their bill.
    int32 Tip;
};

// What a guest who loved the room's theme did at checkout. Theme is None when nothing happened.
struct FThemeThanks
{
    int32 Theme = RoomTheme::None;
    int32 Tip = 0;
    // A star they would have taken off, for noise or an unanswered call, was forgiven.
    bool Star = false;
};

enum class EThemeSale : uint8 { Done, Unknown, Same, Occupied, Short };

struct FRoomThemes
{
    static constexpr int32 Count = 4;
    // Every room keeps each theme's decor built and hidden: one rig per room and theme.
    static constexpr int32 Rigs = FReception::MaxRooms * Count;
    // The largest tip any theme earns, so a save knows how big a receipt's tip can be.
    static constexpr int32 BestTip = 10;

    static const FThemeKit& Kit(int32 Theme)
    {
        static const FThemeKit Kits[Count] = {
            {TEXT("Flamingo Paradise"), TEXT("Flamingo"), TEXT("A pink rug, a paper palm and far more flamingos than anyone asked for."),
                TEXT("Road trippers and birdwatchers love it"), TEXT("E8739A"), 90, 5},
            {TEXT("Gone Fishin'"), TEXT("Fishing"), TEXT("Plaid, a rod on the wall and a trophy trout that seems to be judging you."),
                TEXT("Field engineers and sales reps love it"), TEXT("3F6B4A"), 90, 5},
            {TEXT("Grandma's Parlor"), TEXT("Parlor"), TEXT("Doilies, a braided rug and a portrait of a cat called Mr. Biscuit."),
                TEXT("Weekend travelers and antique pickers love it"), TEXT("9C7BB8"), 70, 6},
            {TEXT("Atomic Age"), TEXT("Atomic"), TEXT("A starburst clock, a lava lamp and a rug shaped like a boomerang."),
                TEXT("Photographers and touring accordionists love it"), TEXT("2FA39B"), 120, 10},
        };
        return Kits[FMath::Clamp(Theme, 0, Count - 1)];
    }

    // The theme a guest loves, or None, in the order of FReception::Profile. The last three guests arrive
    // as the motel's level rises (Growth.h), so the kits earn more as the motel grows. Guests added after
    // this table was written have no favourite until someone gives them one here.
    static int32 Favourite(int32 Visitor)
    {
        static constexpr int32 Known = 9;
        static_assert(Known <= FReception::Count, "The taste table lists guests in the order of FReception::Profile");
        static constexpr int32 Tastes[Known] = {
            RoomTheme::Flamingo,  // June Ellis, road trip
            RoomTheme::Fishing,   // Ben Ortiz, field engineer
            RoomTheme::Parlor,    // Maya Reed, weekend traveler
            RoomTheme::Atomic,    // Cal Bennett, photographer
            RoomTheme::Flamingo,  // Ria Shah, road trip
            RoomTheme::Fishing,   // Sam Brooks, sales rep
            RoomTheme::Flamingo,  // Opal Finch, birdwatcher
            RoomTheme::Atomic,    // Gus Novak, touring accordionist
            RoomTheme::Parlor,    // Lena Marsh, antique picker
        };
        return Visitor >= 0 && Visitor < Known ? Tastes[Visitor] : RoomTheme::None;
    }

    // The theme each room wears now, or None for the plain motel look.
    // The wing's rooms (105 and 106) have a place here too and take themes once the wing is open.
    int32 Rooms[FReception::MaxRooms] = {RoomTheme::None, RoomTheme::None, RoomTheme::None, RoomTheme::None, RoomTheme::None, RoomTheme::None};

    int32 In(int32 Room) const { return Room >= 0 && Room < FReception::MaxRooms ? Rooms[Room] : RoomTheme::None; }
    bool Loves(int32 Visitor, int32 Room) const
    {
        const int32 Theme = In(Room);
        return Theme != RoomTheme::None && Favourite(Visitor) == Theme;
    }
    int32 Themed() const
    {
        int32 N = 0;
        for (int32 I = 0; I < FReception::MaxRooms; ++I) N += In(I) != RoomTheme::None;
        return N;
    }

    // Whether a kit could go up in a room right now, leaving the money aside. A room is not redecorated
    // around a guest, so the theme a guest checked in to is the one they check out of.
    EThemeSale Check(int32 Room, int32 Theme, const FReception& Desk) const
    {
        if (!Desk.IsOpen(Room) || Theme < 0 || Theme >= Count) return EThemeSale::Unknown;
        if (In(Room) == Theme) return EThemeSale::Same;
        if (Desk.Stays[Room].Visitor != INDEX_NONE) return EThemeSale::Occupied;
        return EThemeSale::Done;
    }
    // Pays for a kit through the desk, which keeps tonight's power, water and wages in the till, and puts
    // it up in the room in place of whatever was there. Anything refused charges nothing.
    EThemeSale Buy(int32 Room, int32 Theme, FReception& Desk)
    {
        const EThemeSale Can = Check(Room, Theme, Desk);
        if (Can != EThemeSale::Done) return Can;
        if (!Desk.Buy(ELedger::Upgrades, Kit(Theme).Price)) return EThemeSale::Short;
        Rooms[Room] = Theme;
        return EThemeSale::Done;
    }

    // The tip the guest staying in a room will add to their bill for its theme, or 0.
    int32 TipDue(const FReception& Desk, int32 Room) const
    {
        if (Room < 0 || Room >= FReception::MaxRooms || Desk.Stays[Room].Visitor == INDEX_NONE || !Loves(Desk.Stays[Room].Visitor, Room)) return 0;
        return Kit(In(Room)).Tip;
    }
    // Everything this morning's bills will bring in: the desk's own figure plus the theme tips.
    int32 Owed(const FReception& Desk) const
    {
        int32 Sum = Desk.Owed();
        for (int32 I = 0; I < FReception::MaxRooms; ++I)
            if (Desk.Stays[I].Visitor != INDEX_NONE && Desk.Stays[I].Night < Desk.Day) Sum += TipDue(Desk, I);
        return Sum;
    }

    // Collects a room's bill at the desk. A guest who loved the room's theme adds its tip to the bill and
    // forgives one star lost to office noise or, failing that, to a call nobody answered. The forgiven
    // reason comes off the receipt, so the review never lists a complaint next to a star it didn't cost.
    // Use this in place of FReception::Collect so the thanks happen exactly once.
    bool Collect(FReception& Desk, int32 Room, FRoomTurnover& Turnover, FThemeThanks* Thanks = nullptr) const
    {
        if (Thanks) *Thanks = FThemeThanks{};
        if (!Desk.Collect(Room, Turnover)) return false;
        FReceipt& Bill = Desk.Receipts.Last();
        if (!Loves(Bill.Visitor, Room)) return true;
        FThemeThanks Glad;
        Glad.Theme = In(Room);
        Glad.Tip = Kit(Glad.Theme).Tip;
        Bill.Amount += Glad.Tip;
        Bill.Tip += Glad.Tip;
        // The bill was recorded on the desk's current day, and so is the tip.
        Desk.Books.Record(Desk.Day, ELedger::RoomPayment, Glad.Tip);
        if (Bill.Noisy || Bill.Missed != GuestAsk::None)
        {
            if (Bill.Noisy) Bill.Noisy = false;
            else Bill.Missed = GuestAsk::None;
            // Counted again from the reasons left, so a stay already at one star only rises if it earned it.
            Bill.Stars = FMath::Max(1, 5 - int32(Bill.Noisy) - FReception::PriceStars(Bill.Over) - int32(Bill.Missed != GuestAsk::None) - int32(Bill.Snubbed));
            Glad.Star = true;
        }
        if (Thanks) *Thanks = Glad;
        return true;
    }

    // The desk's advice about offering this room to the waiting guest, with a word about the theme
    // when they love it.
    FString Advice(const FReception& Desk, int32 Room) const
    {
        const FString Base = Desk.Advice(Room);
        const int32 Guest = Desk.Customer();
        if (Base.IsEmpty() || Guest == INDEX_NONE || Desk.Due() != INDEX_NONE || !Loves(Guest, Room) || Desk.TooDear(Room)) return Base;
        const FTraveler& G = FReception::Profile(Guest);
        // The price comes first, and a theme never forgives it.
        if (Desk.Price(Room) > Desk.WillPay(Guest)) return Base;
        if (G.Quiet && Desk.Noisy(Room)) return TEXT("Hears the office, but they love the theme. No star lost.");
        return FString::Printf(TEXT("%s will love the %s room. Expect a tip."), G.Name, Kit(In(Room)).Short);
    }
    // After the checkout notice: what the theme did, or an empty string.
    static FString ThanksText(const FThemeThanks& Thanks)
    {
        if (Thanks.Theme == RoomTheme::None) return {};
        return FString::Printf(TEXT("%s fan: +$%d%s"), Kit(Thanks.Theme).Short, Thanks.Tip, Thanks.Star ? TEXT(", star back") : TEXT(""));
    }

    // Saved as one whole number per room. Anything a save gets wrong falls back to a plain room.
    template <typename TSave> void Save(TSave& S) const
    {
        for (int32 I = 0; I < FReception::MaxRooms; ++I) S.Set(FString::Printf(TEXT("theme.%d.kit"), I), In(I));
    }
    template <typename TSave> void Load(const TSave& S)
    {
        for (int32 I = 0; I < FReception::MaxRooms; ++I)
        {
            const int32 Theme = S.Get(FString::Printf(TEXT("theme.%d.kit"), I), RoomTheme::None);
            Rooms[I] = Theme >= 0 && Theme < Count ? Theme : RoomTheme::None;
        }
    }
};
