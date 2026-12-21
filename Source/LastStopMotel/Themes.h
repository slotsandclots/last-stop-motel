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
// These are the small, early makeovers. The three big themed suites (Suites.h) are themes too, numbered after
// the kits, so a room wears a kit or a suite but never both. Their prices, gates and lines are in Suites.h;
// buying them, their fans and their centrepieces are the second half of FRoomThemes.
// This header holds only the rules; Themes.cpp and Suites.cpp build the decor from ThemeData.h and SuiteData.h.
namespace RoomTheme
{
    constexpr int32 None = INDEX_NONE;
    constexpr int32 Flamingo = 0, Fishing = 1, Parlor = 2, Atomic = 3;
    // Then the suites, in the order of Suite in Suites.h. Saves keep these numbers, so they never move.
    constexpr int32 FirstSuite = 4, All = FirstSuite + Suite::Count;
    // Which suite a theme is, or Suite::None for a kit or a plain room.
    constexpr int32 SuiteOf(int32 Theme) { return Theme >= FirstSuite && Theme < All ? Theme - FirstSuite : Suite::None; }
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
    // The suite whose centrepiece started playing up as this guest left, or Suite::None.
    int32 Quirk = Suite::None;
};

// Suite is a kit refused because a themed suite is in the room.
enum class EThemeSale : uint8 { Done, Unknown, Same, Occupied, Short, Suite };
// Why a suite can't go up in a room right now, in the order the shop says it. Taken is another suite in that
// room. Away is a guest in the room a move would take the suite from.
enum class ESuiteSale : uint8 { Done, Unknown, Here, Level, Rating, Taken, Occupied, Away, Short };

struct FRoomThemes
{
    static constexpr int32 Count = 4;
    // Every room keeps each theme's decor built and hidden: one rig per room and theme.
    static constexpr int32 Rigs = FReception::MaxRooms * Count;
    // The largest tip any theme earns, so a save knows how big a receipt's tip can be.
    static constexpr int32 BestTip = FSuites::BestTip > 10 ? FSuites::BestTip : 10;

    // A kit's details, or a suite's in the same form.
    static const FThemeKit& Kit(int32 Theme)
    {
        if (const int32 S = RoomTheme::SuiteOf(Theme); S != Suite::None)
        {
            static const FThemeKit Suites[Suite::Count] = {AsKit(Suite::Cowboy), AsKit(Suite::Haunted), AsKit(Suite::Ufo)};
            return Suites[S];
        }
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
    // Whether a guest enjoys the room's theme enough to tip. Nobody does while a suite's centrepiece plays up.
    bool Loves(int32 Visitor, int32 Room) const
    {
        const int32 Theme = In(Room);
        if (const int32 S = RoomTheme::SuiteOf(Theme); S != Suite::None) return Adores(Visitor, S) && !PlayingUp(S);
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
        // A kit would throw away a suite that cost hundreds. Move the suite to another room first.
        if (SuiteIn(Room) != Suite::None) return EThemeSale::Suite;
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

    // ----- Themed suites (Suites.h) -----

    // The suite whose centrepiece is playing up, one bit each, and how many stays each suite has had.
    uint8 Quirks = 0;
    int32 SuiteStays[Suite::Count] = {0, 0, 0};

    // Who loves which suite, in the order of FReception::Profile: the walk-ins, the regulars, then the VIPs.
    static bool Adores(int32 Visitor, int32 S)
    {
        static_assert(FReception::Everyone == 19, "The suites' taste table lists every guest in the order of FReception::Profile");
        static constexpr int32 Tastes[FReception::Everyone] = {
            Suite::Cowboy,   // June Ellis, road trip
            Suite::Ufo,      // Ben Ortiz, field engineer
            Suite::Haunted,  // Maya Reed, weekend traveler
            Suite::Ufo,      // Cal Bennett, photographer
            Suite::Cowboy,   // Ria Shah, road trip
            Suite::Haunted,  // Sam Brooks, sales rep
            Suite::Ufo,      // Opal Finch, birdwatcher
            Suite::Haunted,  // Gus Novak, touring accordionist
            Suite::Cowboy,   // Lena Marsh, antique picker
            Suite::Cowboy,   // Dale Pruitt, long-haul trucker
            Suite::Haunted,  // Vern Whitlow, ghost enthusiast
            Suite::None,     // Dot Kowalski, retired bookkeeper
            Suite::Ufo,      // Rusty Dial, radio host
            Suite::Cowboy,   // Marge Pettibone, pie champion
            Suite::None,     // Buck the Jackalope
            Suite::None,     // the Gravel Saints
            Suite::Ufo,      // Pip Larkin, who films rooms
            Suite::Haunted,  // the Ghost O'Clock TV crew
            Suite::None,     // Lorenzo Dashwell, who would rather not be noticed
        };
        return S != Suite::None && Visitor >= 0 && Visitor < FReception::Everyone && Tastes[Visitor] == S;
    }

    // The suite in a room, or Suite::None, and the room a suite is in, or INDEX_NONE before it is built.
    int32 SuiteIn(int32 Room) const { return RoomTheme::SuiteOf(In(Room)); }
    int32 RoomOf(int32 S) const
    {
        for (int32 I = 0; I < FReception::MaxRooms; ++I)
            if (S != Suite::None && SuiteIn(I) == S) return I;
        return INDEX_NONE;
    }
    bool Built(int32 S) const { return RoomOf(S) != INDEX_NONE; }
    bool PlayingUp(int32 S) const { return S >= 0 && S < Suite::Count && (Quirks >> S) & 1 && Built(S); }
    static bool Earned(int32 S, const FReception& Desk)
    {
        return S >= 0 && S < Suite::Count && Desk.Level() >= FSuites::Plan(S).Level && Desk.Rating() >= FSuites::Plan(S).Rating;
    }
    // What the button charges: the price, or the fee for moving a suite the motel already has.
    int32 SuiteCost(int32 S) const { return Built(S) ? FSuites::MoveFee : FSuites::Plan(S).Price; }

    // Whether a suite could be built in, or moved to, a room right now, and if not the first reason why.
    ESuiteSale CheckSuite(int32 Room, int32 S, const FReception& Desk) const
    {
        if (!Desk.IsOpen(Room) || S < 0 || S >= Suite::Count) return ESuiteSale::Unknown;
        const int32 Old = RoomOf(S);
        if (Old == Room) return ESuiteSale::Here;
        // The level and the rating are only for building. A suite the motel has can always be moved.
        if (Old == INDEX_NONE && Desk.Level() < FSuites::Plan(S).Level) return ESuiteSale::Level;
        if (Old == INDEX_NONE && Desk.Rating() < FSuites::Plan(S).Rating) return ESuiteSale::Rating;
        if (SuiteIn(Room) != Suite::None) return ESuiteSale::Taken;
        if (Desk.Stays[Room].Visitor != INDEX_NONE) return ESuiteSale::Occupied;
        if (Old != INDEX_NONE && Desk.Stays[Old].Visitor != INDEX_NONE) return ESuiteSale::Away;
        // A suite leaves in the till what the wing and the building works leave.
        return SuiteCost(S) > Desk.ProjectBudget() ? ESuiteSale::Short : ESuiteSale::Done;
    }
    // Pays for a suite and builds it in a room, or moves it there. The room's kit is gone for good; its
    // refurbishment stays. The room's nightly rate goes up by the suite's Extra, and a room it leaves goes
    // back down by as much. Anything refused charges nothing and changes nothing.
    ESuiteSale BuySuite(int32 Room, int32 S, FReception& Desk)
    {
        const ESuiteSale Can = CheckSuite(Room, S, Desk);
        if (Can != ESuiteSale::Done) return Can;
        if (!Desk.Buy(ELedger::Upgrades, SuiteCost(S))) return ESuiteSale::Short;
        const int32 Extra = FSuites::Plan(S).Extra;
        if (const int32 Old = RoomOf(S); Old != INDEX_NONE)
        {
            Rooms[Old] = RoomTheme::None;
            Desk.Prices[Old] = FMath::Max(FReception::MinRate, Desk.Prices[Old] - Extra);
        }
        Rooms[Room] = RoomTheme::FirstSuite + S;
        // Whoever set the suite up again put everything back where it belongs.
        Quirks &= uint8(~(1 << S));
        Desk.Prices[Room] = FMath::Max(Desk.Prices[Room], Desk.Floor()) + Extra;
        Tell(Desk);
        return ESuiteSale::Done;
    }
    // Tells the desk what each room's suite is worth, and brings any rate above a room's top rate back to it.
    void Tell(FReception& Desk) const
    {
        for (int32 I = 0; I < FReception::MaxRooms; ++I)
        {
            const int32 S = SuiteIn(I);
            Desk.SuiteExtra[I] = S == Suite::None ? 0 : FSuites::Plan(S).Extra;
            Desk.Prices[I] = FMath::Min(Desk.Prices[I], Desk.TopRate(I));
        }
    }
    // The owner sets a suite's centrepiece right. Returns false when nothing was wrong with it.
    bool Settle(int32 S)
    {
        if (!PlayingUp(S)) return false;
        Quirks &= uint8(~(1 << S));
        return true;
    }
    // The first suite playing up in a room with nobody in it, for the to-do line, or Suite::None.
    int32 ToSettle(const FReception& Desk) const
    {
        for (int32 S = 0; S < Suite::Count; ++S)
            if (PlayingUp(S) && Desk.Stays[RoomOf(S)].Visitor == INDEX_NONE) return S;
        return Suite::None;
    }
    // The first suite the motel has earned, hasn't built and can pay for with an empty room to put it in.
    int32 ToBuild(const FReception& Desk) const
    {
        for (int32 S = 0; S < Suite::Count; ++S)
        {
            if (Built(S)) continue;
            for (int32 I = 0; I < Desk.Rooms(); ++I)
                if (CheckSuite(I, S, Desk) == ESuiteSale::Done) return S;
        }
        return Suite::None;
    }
    // ----- What the Suites sheet says. Every line that takes money or refuses it is here. -----

    // Under the price: the one thing in the way, or what the money is for.
    FString SuiteTag(int32 Room, int32 S, const FReception& Desk) const
    {
        const FSuitePlan& P = FSuites::Plan(S);
        switch (CheckSuite(Room, S, Desk))
        {
        case ESuiteSale::Level: return FString::Printf(TEXT("Needs motel level %d"), P.Level);
        case ESuiteSale::Rating: return FString::Printf(TEXT("Needs %d.%d stars"), P.Rating / 10, P.Rating % 10);
        case ESuiteSale::Taken: return FString::Printf(TEXT("Room %d is a suite"), 101 + Room);
        case ESuiteSale::Occupied: return FString::Printf(TEXT("Room %d has a guest"), 101 + Room);
        case ESuiteSale::Away: return FString::Printf(TEXT("Room %d has a guest"), 101 + RoomOf(S));
        case ESuiteSale::Short: return TEXT("Not enough cash");
        case ESuiteSale::Here: return PlayingUp(S) ? TEXT("Playing up: go and see") : TEXT("Built");
        default: return Built(S) ? FString::Printf(TEXT("to move from %d"), 101 + RoomOf(S)) : FString::Printf(TEXT("for Room %d"), 101 + Room);
        }
    }
    // The first click: what the second one will do, with the price and what goes.
    FString SuiteAsk(int32 Room, int32 S) const
    {
        const int32 Old = In(Room);
        const FString Goes = Old == RoomTheme::None ? FString() : FString::Printf(TEXT(" The %s kit goes, with no refund."), Kit(Old).Short);
        if (Built(S)) return FString::Printf(TEXT("Move the %s to Room %d for $%d?%s Click again to pay."), FSuites::Plan(S).Name, 101 + Room, FSuites::MoveFee, *Goes);
        return FString::Printf(TEXT("Build the %s in Room %d for $%d?%s Click again to pay."), FSuites::Plan(S).Name, 101 + Room, FSuites::Plan(S).Price, *Goes);
    }
    // Why a click was refused, naming the one thing that is missing.
    FString SuiteRefusal(ESuiteSale Why, int32 Room, int32 S, const FReception& Desk) const
    {
        const FSuitePlan& P = FSuites::Plan(S);
        const int32 Rated = Desk.Rating();
        switch (Why)
        {
        case ESuiteSale::Here: return FString::Printf(TEXT("The %s is already in Room %d."), P.Name, 101 + Room);
        case ESuiteSale::Level: return FString::Printf(TEXT("The %s needs motel level %d. You are at level %d."), P.Name, P.Level, Desk.Level());
        case ESuiteSale::Rating: return FString::Printf(TEXT("The %s needs %d.%d stars. The motel has %d.%d."), P.Name, P.Rating / 10, P.Rating % 10, Rated / 10, Rated % 10);
        case ESuiteSale::Taken: return FString::Printf(TEXT("Room %d is the %s. Pick another room."), 101 + Room, Kit(In(Room)).Name);
        case ESuiteSale::Occupied: return FString::Printf(TEXT("Room %d has a guest. The builders can start after they check out."), 101 + Room);
        case ESuiteSale::Away: return FString::Printf(TEXT("The %s has a guest in Room %d. Move it after they check out."), P.Name, 101 + RoomOf(S));
        case ESuiteSale::Short: return FString::Printf(TEXT("Not enough cash. This costs $%d and you can put in $%d."), SuiteCost(S), Desk.ProjectBudget());
        default: return {};
        }
    }
    // After paying. Starts with "Paid", which the page shows as good news.
    FString SuiteDone(int32 S, int32 Paid, const FReception& Desk) const
    {
        const int32 Room = RoomOf(S);
        return FString::Printf(TEXT("Paid $%d. Room %d is the %s now, at $%d a night."), Paid, 101 + Room, FSuites::Plan(S).Name, Desk.Price(Room));
    }
    // What one of the motel's better known guests says about a suite they loved, or nothing.
    static const TCHAR* FanLine(int32 Visitor)
    {
        switch (Visitor)
        {
        case FReception::Count: return TEXT("Dale: \"Slept with my hat on. Nobody minded.\"");
        case FReception::Count + 1: return TEXT("Vern: \"I asked Gerald eleven questions. Very professional.\"");
        case FReception::FirstVip: return TEXT("Rusty: \"Woke up in space. Still had to read the traffic.\"");
        case FReception::FirstVip + 1: return TEXT("Marge: \"That cactus is a gentleman. I left him a slice.\"");
        case FReception::FirstVip + 4: return TEXT("Pip: \"The saucer is getting its own channel.\"");
        case FReception::FirstVip + 5: return TEXT("Ghost O'Clock: \"We interviewed the bedsheet. Huge get.\"");
        default: return nullptr;
        }
    }

    // A few words after a regular's or VIP's own line when they love the suite in a room, if there is space.
    FString FanNote(const FString& Said, const FReception& Desk, int32 Room) const
    {
        constexpr int32 LongestLine = 78;
        const int32 Guest = Desk.Customer();
        if (Said.IsEmpty() || SuiteIn(Room) == Suite::None || Guest == INDEX_NONE || !Loves(Guest, Room)) return Said;
        const FString Both = Said + FString::Printf(TEXT(" +$%d suite tip."), Kit(In(Room)).Tip);
        return Both.Len() <= LongestLine ? Both : Said;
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
    bool Collect(FReception& Desk, int32 Room, FRoomTurnover& Turnover, FThemeThanks* Thanks = nullptr)
    {
        if (Thanks) *Thanks = FThemeThanks{};
        if (!Desk.Collect(Room, Turnover)) return false;
        FReceipt& Bill = Desk.Receipts.Last();
        // This guest's thanks are for the suite as they found it, so they are settled before it plays up.
        const bool Glowing = Loves(Bill.Visitor, Room);
        FThemeThanks Glad;
        if (const int32 S = SuiteIn(Room); S != Suite::None)
        {
            ++SuiteStays[S];
            if (!PlayingUp(S) && FSuites::PlaysUp(S, SuiteStays[S]))
            {
                Quirks |= uint8(1 << S);
                Glad.Quirk = S;
            }
        }
        if (Thanks) *Thanks = Glad;
        if (!Glowing) return true;
        Glad.Theme = In(Room);
        Glad.Tip = Kit(Glad.Theme).Tip;
        Bill.Amount += Glad.Tip;
        Bill.Tip += Glad.Tip;
        // The bill was recorded on the desk's current day, and so is the tip.
        Desk.Books.Record(Desk.Day, ELedger::RoomPayment, Glad.Tip);
        // A VIP's call is their wish, and Vip.h takes the star for that, so it is not given back here.
        const bool Call = Bill.Missed != GuestAsk::None && Bill.Visitor < FReception::FirstVip;
        if (Bill.Noisy || Call)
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
        if (Base.IsEmpty() || Guest == INDEX_NONE || Desk.Due() != INDEX_NONE || Desk.TooDear(Room)) return Base;
        if (const int32 S = SuiteIn(Room); S != Suite::None && !Loves(Guest, Room))
        {
            // Everyone pays more for a suite. Only its fans tip, and not while its centrepiece plays up.
            if (Desk.Price(Room) > Desk.WillPayIn(Guest, Room) || (FReception::Profile(Guest).Quiet && Desk.Noisy(Room))) return Base;
            if (Adores(Guest, S)) return FString::Printf(TEXT("A fan of the %s suite, but %s. No tip."), Kit(In(Room)).Short, FSuites::Plan(S).Trouble);
            return FString::Printf(TEXT("This room matches the request. Hopes to pay $%d for the %s suite."), Desk.WillPayIn(Guest, Room), Kit(In(Room)).Short);
        }
        if (!Loves(Guest, Room)) return Base;
        const FTraveler& G = FReception::Profile(Guest);
        // The price comes first, and a theme never forgives it.
        if (Desk.Price(Room) > Desk.WillPayIn(Guest, Room)) return Base;
        if (G.Quiet && Desk.Noisy(Room)) return TEXT("Hears the office, but they love the theme. No star lost.");
        if (SuiteIn(Room) != Suite::None) return FString::Printf(TEXT("%s will love the %s suite. Expect a $%d tip."), G.Name, Kit(In(Room)).Short, Kit(In(Room)).Tip);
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
        S.Set(TEXT("suite.quirk"), Quirks);
        for (int32 I = 0; I < Suite::Count; ++I) S.Set(FString::Printf(TEXT("suite.%d.stays"), I), SuiteStays[I]);
    }
    // Call once the desk's level, open rooms and rates are loaded. A suite is kept only where one can be: the
    // first of each, in an open room, in a motel with the level for it. A save from before suites has none.

    template <typename TSave> void Load(const TSave& S, FReception& Desk)
    {
        *this = FRoomThemes{};
        for (int32 I = 0; I < FReception::MaxRooms; ++I)
        {
            const int32 Theme = S.Get(FString::Printf(TEXT("theme.%d.kit"), I), RoomTheme::None);
            const int32 Grand = RoomTheme::SuiteOf(Theme);
            const bool Fine = Grand == Suite::None ? Theme >= 0 && Theme < Count :
                Desk.IsOpen(I) && !Built(Grand) && Desk.Level() >= FSuites::Plan(Grand).Level;
            Rooms[I] = Fine ? Theme : RoomTheme::None;
        }
        const int32 Odd = S.Get(TEXT("suite.quirk"), 0, 0, (1 << Suite::Count) - 1);
        for (int32 I = 0; I < Suite::Count; ++I)
        {
            SuiteStays[I] = S.Get(FString::Printf(TEXT("suite.%d.stays"), I), 0, 0, 1000000);
            if ((Odd >> I) & 1 && Built(I)) Quirks |= uint8(1 << I);
        }
        Tell(Desk);
    }

private:
    static FThemeKit AsKit(int32 S)
    {
        const FSuitePlan& P = FSuites::Plan(S);
        return {P.Name, P.Short, P.Pitch, P.Fans, P.Accent, P.Price, P.Tip};
    }
};
