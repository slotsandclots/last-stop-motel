#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Ledger.h"
#include "Reception.h"
#include "Machines.h"
#include "Themes.h"

// Strange VIP guests: seven notable people who turn up once the motel has made a name for itself, each with
// one odd request and a big tip for it. They come because the place is charming and odd, or because nobody
// would look for them here, never for luxury. A VIP takes the place of one ordinary walk-in, right after a
// regular if one is due, and never on a day that would leave no ordinary walk-in at all.
// Every wish uses something the motel can already do, and a VIP only comes on a day it can be granted.
// Missing it costs one star and the review says why. This header holds only the rules and the lines.
enum class EVipWish : uint8 { WakeUp, Towels, Rate, Snacks, Themed, Quiet, FarRoom };

struct FVipCard
{
    EVipWish Wish;
    // 0 locally famous, 1 quirky famous, 2 actually famous.
    int32 Tier;
    // Added to the bill when the wish was granted.
    int32 Tip;
    // The morning notice, hello on a later visit, the counter in the morning (happy, not), and the way out.
    const TCHAR* Arrival;
    const TCHAR* Again;
    const TCHAR* Glad;
    const TCHAR* Sad;
    const TCHAR* Thanks;
    const TCHAR* Grumble;
};

struct FVipMemory
{
    // Stays finished, and how many of them granted the wish.
    int32 Visits = 0;
    int32 Kept = 0;
    // The first day they might come (again).
    int32 Due = 0;
    // The stay in progress: 0 not staying, 1 wish granted, 2 missed, 3 settled when the night ends.
    uint8 Seated = 0;
};

struct FVips
{
    static constexpr int32 Count = FReception::Vips;
    static constexpr int32 Tiers = 3;
    // All the tuning is here. A tier needs the rating (tenths of a star) and the motel level, so a new
    // motel's borrowed 4.0 stars bring nobody famous.
    static constexpr int32 TierRating(int32 Tier) { return Tier <= 0 ? 30 : Tier == 1 ? 40 : 47; }
    static constexpr int32 TierLevel(int32 Tier) { return Tier <= 0 ? 2 : Tier == 1 ? 3 : 4; }
    static constexpr int32 FirstDay = 7;
    // Days from one VIP's check-in to the next VIP: MinGap, or up to GapSpread - 1 days more.
    static inline int32 MinGap = 3;
    static constexpr int32 GapSpread = 3;
    // Days before the same VIP may return. One who missed their wish gives the motel another chance sooner.
    static constexpr int32 HappyGap = 40;
    static constexpr int32 MissedGap = 12;
    // The most the pie champion pays, and what the band wants to find in the drinks machine.
    static constexpr int32 PrizeRate = 70;
    static constexpr int32 SnackStock = 6;
    // The biggest tip on any card, so a save knows how big a receipt's tip can be.
    static constexpr int32 BestTip = 80;
    // What a happy VIP leaves, as a percentage of their card.
    static inline int32 TipPercent = 100;
    static int32 Tip(int32 V) { return Card(V).Tip * TipPercent / 100; }

    static const FVipCard& Card(int32 V)
    {
        // In the order of the VIPs in FReception::Profile.
        static const FVipCard Cards[Count] = {
            {EVipWish::WakeUp, 0, 25, TEXT("A van with a giant plastic ear is in the lot. It's Rusty Dial, from the radio."),
                TEXT("Me again. Same show, same problem."), TEXT("I'm awake! On purpose! Bill, please."), TEXT("Is it noon? It feels like noon."),
                TEXT("First show I ever made on time. My producer cried on air."), TEXT("I woke up to my own show. The weatherman was doing my voice.")},
            {EVipWish::Rate, 0, 30, TEXT("Marge Pettibone, county fair pie champion, is here. The ribbon is on."),
                TEXT("Won again. Still $70. Still a ribbon."), TEXT("Morning. I left a pie on the TV."), TEXT("Morning. I'm short one pie's worth."),
                TEXT("A fair price and a firm mattress. That's a blue ribbon."), TEXT("There goes the prize money. The ribbon is not for sale.")},
            {EVipWish::Towels, 0, 25, TEXT("Buck the Jackalope is in the lot, in full costume. No game today. Just Buck."),
                TEXT("(Waves both paws. Points at the towels.)"), TEXT("(Two thumbs up. They are small thumbs.)"), TEXT("(Pays in silence. Drips a little.)"),
                TEXT("(Bows, gets an antler stuck in the door, bows again.)"), TEXT("(Shakes his head slowly. A little steam comes out.)")},
            {EVipWish::Snacks, 1, 60, TEXT("A tour bus with one working headlight is here: the Gravel Saints are back."),
                TEXT("Still touring. Still hungry. Same rider."), TEXT("The band's asleep in the bus. I'll pay."), TEXT("The band would like it known: we're hungry."),
                TEXT("We wrote a second song. It's about your vending machine."), TEXT("Our rider had one line on it. One.")},
            {EVipWish::Themed, 1, 45, TEXT("Pip Larkin is filming the ice bucket. Four million people watch this."),
                TEXT("Part two! They keep asking about the room."), TEXT("Say bye to everyone! And the bill, please."), TEXT("I'll fix it in the edit. Bill, please."),
                TEXT("Best thumbnail of my career, and it's mostly your wall."), TEXT("I filmed a plain wall for an hour. The wall won.")},
            {EVipWish::Quiet, 1, 50, TEXT("The Ghost O'Clock TV crew is here. Vern has been told to act natural."),
                TEXT("Season two. Same silence, please."), TEXT("Shh. We're still rolling. Bill, please."), TEXT("We got your phone on tape. Eleven times."),
                TEXT("Eight hours of nothing at all. Our best episode yet."), TEXT("The ghost said 'front desk, how can I help?' We packed up.")},
            {EVipWish::FarRoom, 2, 80, TEXT("Someone in two pairs of sunglasses says they are not Lorenzo Dashwell."),
                TEXT("Norman again. Still normal. Far room?"), TEXT("Norman is checking out. Quietly."), TEXT("Someone waved at me. I had to wave back."),
                TEXT("Nobody recognized me once. I cried. Keep the change."), TEXT("I was seen. They only wanted ice, but I was seen.")},
        };
        return Cards[FMath::Clamp(V, 0, Count - 1)];
    }
    static const TCHAR* TierName(int32 Tier)
    {
        return Tier <= 0 ? TEXT("LOCALLY FAMOUS") : Tier == 1 ? TEXT("QUIRKY FAMOUS") : TEXT("ACTUALLY FAMOUS");
    }

    FVipMemory Memory[Count];
    // The first day the next VIP may turn up.
    int32 Next = FirstDay;

    // Which VIP a guest is, or INDEX_NONE for anyone else.
    static constexpr int32 Of(int32 Visitor) { return Visitor >= FReception::FirstVip && Visitor < FReception::FirstVip + Count ? Visitor - FReception::FirstVip : INDEX_NONE; }
    static constexpr int32 Visitor(int32 V) { return FReception::FirstVip + V; }
    static const TCHAR* Name(int32 V) { return FReception::Profile(Visitor(V)).Name; }
    // One bit for each room wearing a decor theme. The desk keeps it (FReception::Decor) for the wish.
    static uint8 Decor(const FRoomThemes& Themes)
    {
        uint8 Mask = 0;
        for (int32 I = 0; I < FReception::MaxRooms; ++I)
            if (Themes.In(I) != RoomTheme::None) Mask |= uint8(1 << I);
        return Mask;
    }
    // The VIP waiting at the counter for a room, or INDEX_NONE.
    static int32 Waiting(const FReception& Desk)
    {
        return Desk.Due() == INDEX_NONE && Desk.Vip != INDEX_NONE && Desk.Customer() == Desk.Vip ? Of(Desk.Vip) : INDEX_NONE;
    }
    // A wish about something done during the stay, so any room will do.
    static bool AnyRoom(int32 V)
    {
        const EVipWish W = Card(V).Wish;
        return W == EVipWish::WakeUp || W == EVipWish::Towels || W == EVipWish::Snacks;
    }
    static bool Open(const FReception& Desk, int32 Tier)
    {
        return Desk.Day >= FirstDay && Desk.Rating() >= TierRating(Tier) && Desk.Level() >= TierLevel(Tier);
    }

    // Whether this room at this nightly rate suits the VIP's wish. True for anyone who isn't a VIP.
    static bool Grants(const FReception& Desk, int32 V, int32 Room, int32 Rate)
    {
        if (V < 0 || V >= Count || !Desk.IsOpen(Room)) return true;
        switch (Card(V).Wish)
        {
        // The desk can't go under a room's lowest rate, so that is never held against the owner.
        case EVipWish::Rate: return Rate <= FMath::Max(PrizeRate, Desk.Lowest(Room));
        case EVipWish::Themed: return ((Desk.Decor >> Room) & 1) != 0;
        case EVipWish::Quiet: return !Desk.Noisy(Room);
        case EVipWish::FarRoom: return Room == Desk.Rooms() - 1;
        default: return true;
        }
    }
    // For the clerk: whether the guest at the counter, if a VIP, gets their wish in this room.
    static bool Suits(const FReception& Desk, int32 Room) { return Grants(Desk, Waiting(Desk), Room, Desk.Price(Room)); }

    // Whether the motel can grant this VIP's wish today, with an ordinary walk-in still to come. A regular
    // chooses first, so on their day there must be a second room that would do.
    static bool CanHost(const FReception& Desk, const FVending& Machines, int32 V)
    {
        const int32 Before = Desk.Caller != INDEX_NONE ? 1 : 0;
        if (Desk.Arrivals() < Before + 2) return false;
        if (Card(V).Wish == EVipWish::Snacks && (!Machines.Runs(Machine::Vending) ||
            (Machines.Stock < SnackStock && Desk.Spendable() < FVending::CasePrice))) return false;
        int32 Rooms = 0;
        for (int32 I = 0; I < Desk.Rooms(); ++I) Rooms += Grants(Desk, V, I, Desk.Lowest(I));
        return Rooms > Before;
    }
    // Runs each morning, after the regulars' own. Who comes depends only on the day and what is saved, so
    // loading brings the same visitor. A VIP nobody checked in yesterday tries again, if the motel suits them.
    void Morning(FReception& Desk, const FVending& Machines, TArray<FString>& News)
    {
        if (const int32 Late = Of(Desk.Vip); Late != INDEX_NONE)
        {
            if (CanHost(Desk, Machines, Late))
            {
                News.Add(FString::Printf(TEXT("%s waited overnight in the lot. They say it has character."), Name(Late)));
                return;
            }
            Desk.Vip = INDEX_NONE;
            Next = Desk.Day + 1;
            News.Add(FString::Printf(TEXT("%s couldn't wait and drove on. They'll try again another day."), Name(Late)));
            return;
        }
        if (Desk.Day < Next) return;
        // Whoever has stayed least, starting from a place in the list that the day decides.
        const int32 From = Dice(Desk.Day, Count);
        int32 Best = INDEX_NONE;
        for (int32 J = 0; J < Count; ++J)
        {
            const int32 V = (From + J) % Count;
            if (Memory[V].Seated || Memory[V].Due > Desk.Day || !Open(Desk, Card(V).Tier) || !CanHost(Desk, Machines, V)) continue;
            if (Best == INDEX_NONE || Memory[V].Visits < Memory[Best].Visits) Best = V;
        }
        if (Best == INDEX_NONE) return;
        Desk.Vip = Visitor(Best);
        News.Add(FString(Card(Best).Arrival));
    }
    // Call right after any check-in: notes how a VIP's room sits with their wish. They ask for towels or a
    // wake-up call at the counter, so the call is waiting at once. Returns a few words, or nothing for others.
    FString Seat(FReception& Desk, int32 Room)
    {
        if (!Desk.IsOpen(Room)) return {};
        FStay& Stay = Desk.Stays[Room];
        const int32 V = Of(Stay.Visitor);
        if (V == INDEX_NONE) return {};
        Next = Desk.Day + MinGap + Dice(Desk.Day, GapSpread);
        if (AnyRoom(V))
        {
            Memory[V].Seated = 3;
            if (Stay.Ask != GuestAsk::None) Stay.AskState = EAskState::Waiting;
            return FString::Printf(TEXT("Wants %s"), *Wants(Desk, V));
        }
        const bool Granted = Grants(Desk, V, Room, Stay.Rate);
        Memory[V].Seated = uint8(Granted ? 1 : 2);
        return Granted ? TEXT("Just what they wanted") : TEXT("Not what they asked for");
    }
    // Whether the machine has what the band asked for.
    static bool Stocked(const FVending& Machines) { return Machines.Runs(Machine::Vending) && Machines.Stock >= SnackStock; }
    // Runs as the night closes, after the clerk's last calls and before the machines sell: settles the wishes
    // that are about the stay rather than the room.
    void Dusk(const FReception& Desk, const FVending& Machines)
    {
        for (const FStay& Stay : Desk.Stays)
        {
            const int32 V = Of(Stay.Visitor);
            if (V == INDEX_NONE || Memory[V].Seated != 3) continue;
            const bool Granted = Card(V).Wish == EVipWish::Snacks ? Stocked(Machines) : Stay.AskState == EAskState::Answered;
            Memory[V].Seated = uint8(Granted ? 1 : 2);
        }
    }
    // The tip a VIP in this room will add to their bill, or 0.
    int32 TipDue(const FReception& Desk, int32 Room) const
    {
        const int32 V = Room >= 0 && Room < FReception::MaxRooms ? Of(Desk.Stays[Room].Visitor) : INDEX_NONE;
        return V != INDEX_NONE && Memory[V].Seated == 1 ? Tip(V) : 0;
    }
    // VIP tips in this morning's bills.
    int32 Owed(const FReception& Desk) const
    {
        int32 Sum = 0;
        for (int32 I = 0; I < FReception::MaxRooms; ++I)
            if (Desk.Stays[I].Visitor != INDEX_NONE && Desk.Stays[I].Night < Desk.Day) Sum += TipDue(Desk, I);
        return Sum;
    }
    // Call once, right after a bill is collected. Works on the newest receipt and does nothing unless it is a
    // VIP's. Returns the VIP who left happy, or INDEX_NONE.
    int32 Remember(FReception& Desk, TArray<FString>& News)
    {
        if (Desk.Receipts.IsEmpty()) return INDEX_NONE;
        FReceipt& Bill = Desk.Receipts.Last();
        const int32 V = Of(Bill.Visitor);
        if (V == INDEX_NONE || !Memory[V].Seated) return INDEX_NONE;
        FVipMemory& M = Memory[V];
        const FVipCard& C = Card(V);
        const bool Happy = M.Seated == 1;
        if (Happy)
        {
            Bill.Amount += Tip(V);
            Bill.Tip += Tip(V);
            Desk.Books.Record(Desk.Day, ELedger::RoomPayment, Tip(V));
        }
        // A call nobody answered has already cost its star.
        else if (Bill.Missed == GuestAsk::None)
        {
            Bill.Stars = FMath::Max(1, Bill.Stars - 1);
            Bill.Snubbed = true;
        }
        ++M.Visits;
        M.Kept += Happy;
        M.Seated = 0;
        M.Due = Bill.Night + (Happy ? HappyGap : MissedGap);
        News.Add(FString::Printf(TEXT("%s: \"%s\""), Name(V), Happy ? C.Thanks : C.Grumble));
        return Happy ? V : INDEX_NONE;
    }

    // The wish in a few plain words, to follow "wants".
    static FString Wants(const FReception& Desk, int32 V)
    {
        switch (Card(V).Wish)
        {
        case EVipWish::WakeUp: return TEXT("a wake-up call");
        case EVipWish::Towels: return TEXT("extra towels");
        case EVipWish::Rate: return FString::Printf(TEXT("a room at $%d or less"), PrizeRate);
        case EVipWish::Snacks: return FString::Printf(TEXT("%d or more in the drinks machine"), SnackStock);
        case EVipWish::Themed: return TEXT("a room with a theme");
        case EVipWish::Quiet: return TEXT("a quiet room");
        default: return FString::Printf(TEXT("the farthest room, %d"), 100 + Desk.Rooms());
        }
    }
    // The line under the room list before any room is picked: the wish and what it is worth.
    static FString Pitch(const FReception& Desk, int32 V)
    {
        return FString::Printf(TEXT("VIP: wants %s. $%d tip if they get it."), *Wants(Desk, V), Tip(V));
    }
    const TCHAR* Greeting(int32 V) const { return Memory[V].Visits ? Card(V).Again : FReception::Profile(Visitor(V)).Request; }
    const TCHAR* Checkout(int32 V) const { return Memory[V].Seated == 2 ? Card(V).Sad : Card(V).Glad; }

    // What the desk says about offering this room to the VIP at the counter. Empty when the waiting guest is
    // not a VIP or won't take the room, so the desk's usual advice stands.
    static FString Advice(const FReception& Desk, int32 Room)
    {
        const int32 V = Waiting(Desk);
        if (V == INDEX_NONE || !Desk.IsOpen(Room) || Desk.TooDear(Room)) return {};
        const int32 Over = FMath::Max(0, Desk.Price(Room) - Desk.WillPayIn(Desk.Vip, Room));
        const bool Granted = Grants(Desk, V, Room, Desk.Price(Room));
        const int32 Stars = FMath::Min(4, int32(!Granted) + FReception::PriceStars(Over));
        FString Text = !Granted ? FString::Printf(TEXT("They want %s."), *Wants(Desk, V)) :
            AnyRoom(V) ? FString::Printf(TEXT("Any room, plus %s."), *Wants(Desk, V)) : FString(TEXT("Just what they want. Expect a big tip."));
        if (Over > 0) Text += FString::Printf(TEXT(" $%d over."), Over);
        if (Stars) Text += FString::Printf(TEXT(" Lose %d %s."), Stars, Stars == 1 ? TEXT("star") : TEXT("stars"));
        return Text;
    }
    // The desk's line for a room that still needs cleaning, or empty when no VIP is waiting.
    static FString DirtyAdvice(const FReception& Desk, int32 Room)
    {
        const int32 V = Waiting(Desk);
        if (V == INDEX_NONE || !Desk.IsOpen(Room)) return {};
        return Grants(Desk, V, Room, Desk.Lowest(Room)) ? FString(TEXT("Clean this room first. It would suit them.")) :
            FString::Printf(TEXT("Not ready, and not the one: they want %s."), *Wants(Desk, V));
    }
    // With a VIP still to check in and no ready room that suits their wish, the first dirty one that would,
    // for the housekeeper to start next. INDEX_NONE otherwise.
    static int32 RoomToReady(const FReception& Desk, const FRoomTurnover* Rooms)
    {
        const int32 V = Of(Desk.Vip);
        if (V == INDEX_NONE) return INDEX_NONE;
        int32 Dirty = INDEX_NONE;
        for (int32 I = 0; I < Desk.Rooms(); ++I)
        {
            if (!Grants(Desk, V, I, Desk.Lowest(I))) continue;
            if (Rooms[I].Available()) return INDEX_NONE;
            if (Dirty == INDEX_NONE && Rooms[I].State() == ERoomState::Dirty) Dirty = I;
        }
        return Dirty;
    }
    // Tonight's one wish the desk's own calls don't show: the band is staying and the machine is short.
    FString ToDo(const FReception& Desk, const FVending& Machines) const
    {
        for (const FStay& Stay : Desk.Stays)
        {
            const int32 V = Of(Stay.Visitor);
            if (V != INDEX_NONE && Memory[V].Seated == 3 && Card(V).Wish == EVipWish::Snacks && !Stocked(Machines))
                return FString::Printf(TEXT("%s want %s tonight  /  Or advance to morning"), Name(V), *Wants(Desk, V));
        }
        return {};
    }

    // Saving. TSave is FSaveText (SaveState.h); a template so this header doesn't need that one.
    template <typename TSave>
    void Write(TSave& S, const FReception& Desk) const
    {
        S.Set(TEXT("vip.here"), Of(Desk.Vip));
        S.Set(TEXT("vip.next"), Next);
        for (int32 V = 0; V < Count; ++V)
        {
            S.Set(Key(V, TEXT("visits")), Memory[V].Visits);
            S.Set(Key(V, TEXT("kept")), Memory[V].Kept);
            S.Set(Key(V, TEXT("due")), Memory[V].Due);
            S.Set(Key(V, TEXT("seated")), Memory[V].Seated);
        }
    }
    // Reads what was saved and puts a waiting VIP back at the desk. Desk must already hold the loaded day and
    // stays. A save from before VIPs loads as a motel none of them has visited.
    template <typename TSave>
    void Read(const TSave& S, FReception& Desk, TArray<FString>& News)
    {
        constexpr int32 Big = 1000000;
        *this = FVips{};
        // Never further off than a check-in today could have put it.
        Next = S.Get(TEXT("vip.next"), FirstDay, 0, FMath::Max(FirstDay, Desk.Day + MinGap + GapSpread));
        for (int32 V = 0; V < Count; ++V)
        {
            FVipMemory& M = Memory[V];
            M.Visits = S.Get(Key(V, TEXT("visits")), 0, 0, Big);
            M.Kept = S.Get(Key(V, TEXT("kept")), 0, 0, M.Visits);
            M.Due = S.Get(Key(V, TEXT("due")), 0, 0, Desk.Day + HappyGap);
            // Only a VIP who is in a room has a stay in progress, and only tonight's can still be open.
            for (const FStay& Stay : Desk.Stays)
                if (Stay.Visitor == Visitor(V)) M.Seated = uint8(S.Get(Key(V, TEXT("seated")), 1, 1, Stay.Night == Desk.Day ? 3 : 2));
        }
        Desk.Vip = INDEX_NONE;
        const int32 Here = S.Get(TEXT("vip.here"), INDEX_NONE, INDEX_NONE, Count - 1);
        if (Here == INDEX_NONE || Memory[Here].Seated) return;
        Desk.Vip = Visitor(Here);
        // Say again who is waiting, since the morning's notice is not part of a save.
        News.Add(FString(Card(Here).Arrival));
    }

private:
    static FString Key(int32 V, const TCHAR* Field) { return FString::Printf(TEXT("vip.%d.%s"), V, Field); }
    // A number from 0 to Range - 1 that depends only on the day.
    static int32 Dice(int32 Day, int32 Range) { return int32(((uint32(Day) * 2654435761u + 0x5F3759DFu) >> 16) % uint32(Range)); }
};
