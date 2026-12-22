#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Machines.h"
#include "Reception.h"
#include "Regulars.h"
#include "Suites.h"
#include "Themes.h"
#include "Vip.h"

// The hours between closing a night and the next morning. On some nights somebody odd turns up at 3 AM wanting a
// room. The night auditor, the fifth rung of the staff ladder, lets them into a clean empty one for a flat night rate.
// Without an auditor the owner sleeps through most of them. Everyone who got in has an entry in the night log, a book
// on the front desk. This header holds only the rules and the words; NightDesk.cpp puts the book and the auditor's
// things on the desk.

// What a late guest needs before they will stop here. Everyone needs a clean room that nobody else is waiting for.
enum class ENightNeed : uint8 { Nothing, Ice, Neon, Donut, Suite, Rating, Party };

struct FNightCaller
{
    // Their name in the log, and what was seen of them when they drove on, which gives nothing away.
    const TCHAR* Name;
    const TCHAR* Glimpse;
    // The entry, two short lines, and the hint while it is blank.
    const TCHAR* Entry[2];
    const TCHAR* Hint;
    ENightNeed Need = ENightNeed::Nothing;
    // Which suite, for ENightNeed::Suite.
    int32 Which = Suite::None;
    // How often they come against the others.
    int32 Weight = 4;
    // What they leave to clean when a housekeeper is on staff.
    uint8 Mess = Chore::Light;
};

// How a night's visit ended: nobody came, they got a room, the owner slept through the bell, there was no clean room,
// the clean ones were being kept for somebody due, or there were no supplies to make one ready again afterwards.
enum class ENightEnd : uint8 { Quiet, LetIn, Slept, Full, Kept, Bare };

struct FNightVisit
{
    int32 Night = 0;
    int32 Who = INDEX_NONE;
    ENightEnd End = ENightEnd::Quiet;
    int32 Room = INDEX_NONE;
    int32 Paid = 0;
    // Whose room it was being kept as, for Kept: a place in the guest table.
    int32 For = INDEX_NONE;
    // Their first time in the log, whether the auditor was on, and whether a good story halved the bill.
    bool Fresh = false;
    bool Auditor = false;
    bool Story = false;
};

// Everything the night looks at. Rooms can be changed: a late guest leaves theirs to be cleaned.
struct FNightView
{
    FReception& Desk;
    FRoomTurnover* Rooms;
    const FRegulars& Book;
    const FRoomThemes& Decor;
    const FVending& Corner;
    // Units of sheets, cleaner and towels anywhere: the bag, the shelf, its cartons and any box waiting or on the way.
    const int32* Units;
    // A weekend event was on the day that is closing, or is on the day that follows, which needs its rooms.
    bool PartyTonight = false;
    bool PartyTomorrow = false;
};

struct FNightDesk
{
    static constexpr int32 Count = 12;

    // ---- Who has to be on staff before the auditor can be hired: the stock runner is the rung below.
    static constexpr int32 After = Crew::Runner;
    static const TCHAR* AfterText() { return TEXT("stock runner"); }
    static bool Offered(const FReception& Desk) { return Desk.Employs(After); }

    // ---- Placeholder tuning.
    static inline const int32& Wage = FReception::WagePay[Crew::Auditor];
    // Nobody comes before this night, so a new owner's first mornings stay simple.
    static constexpr int32 FirstNight = 4;
    // Somebody odd comes one night in every VisitOdds. The auditor always knows by the morning before.
    static inline int32 VisitOdds = 3;
    // What they pay, whatever the room: well under what an evening guest pays.
    static inline int32 NightRate = 40;
    // Without an auditor the owner hears the bell one time in HearOdds.
    static inline int32 HearOdds = 4;
    // The auditor's one quirk (blueprint section 9). Upside: they have a feeling about the coming night. Downside: they
    // love a good story, and one guest in StoryOdds stays for half price because of one.
    static inline int32 StoryOdds = 5;
    // Someone who isn't in the log yet comes this many times as often.
    static constexpr int32 NewFirst = 8;
    // The rival auditor's taste in motels, in tenths of a star.
    static constexpr int32 RivalRating = 47;
    // What a late guest leaves to an owner without a housekeeper. Whoever let them in sees to the rest.
    static constexpr uint8 SmallMess = Chore::Bed | Chore::Towels;

    // The night each of them first got a room, or 0 for a blank, and how many times they have stayed.
    int32 Since[Count] = {};
    int32 Visits[Count] = {};
    // How many odd guests have driven on.
    int32 DroveOn = 0;
    // The last night that was settled, so no night is ever settled twice.
    int32 Settled = 0;
    // The latest visit, whichever way it went.
    FNightVisit Last;
    // On nights the auditor has a feeling about, the clerk keeps the last clean room back until the log is full
    // (FDeskClerk::Saving). Switched on and off on the Staff page.
    bool Hold = true;

    static const FNightCaller& Caller(int32 W)
    {
        using N = ENightNeed;
        static const FNightCaller All[Count] = {
            {TEXT("The Mattress Salesman"), TEXT("someone under a mattress"),
                {TEXT("Slept on top of our bed, on his own sample."), TEXT("Rated ours four springs out of five.")},
                TEXT("Any night with a clean room to spare. Travels heavy.")},
            {TEXT("The Lost Tuba Player"), TEXT("someone carrying a tuba"),
                {TEXT("The rest of the band turned left in 1998."), TEXT("Played one soft low note at dawn, as a thank-you.")},
                TEXT("Any night with a clean room to spare. Listen for brass.")},
            {TEXT("The One-Boot Man"), TEXT("someone hopping"),
                {TEXT("Hopped in. Hopped out. Nobody mentioned the boot."), TEXT("Left behind one very good sock.")},
                TEXT("Any night with a clean room to spare. Check for tracks.")},
            {TEXT("The Sleepwalker"), TEXT("someone in pajamas, asleep"),
                {TEXT("Checked in asleep. Paid in exact change, also asleep."), TEXT("Woke up here and asked where the good motel was.")},
                TEXT("Any night with a clean room to spare. Don't wake them.")},
            {TEXT("The Night Angler"), TEXT("someone in waders"),
                {TEXT("The ice machine turned out to be the nearest water."), TEXT("Caught two bags. Let one go.")},
                TEXT("Drawn to cold water. Needs a working ice machine."), N::Ice, Suite::None, 4, Chore::Full},
            {TEXT("The Moth Professor"), TEXT("someone with a net and a lantern"),
                {TEXT("Followed eleven moths here from the interstate."), TEXT("All twelve of them loved the neon.")},
                TEXT("Drawn to bright lights. Needs the neon sign, lit."), N::Neon},
            {TEXT("The Donut Pilgrim"), TEXT("someone bowing to the donut"),
                {TEXT("Drove nine hours to ask the giant donut one question."), TEXT("Says it answered. Won't say what.")},
                TEXT("On a long journey toward something round and giant."), N::Donut},
            {TEXT("The Cow"), TEXT("something with four legs"),
                {TEXT("Small, brown, polite. Slept standing up in the cowboy suite."), TEXT("Paid in quarters. Nobody asked where it keeps them.")},
                TEXT("Would want the cowboy suite, clean and empty."), N::Suite, Suite::Cowboy, 10, Chore::Full},
            {TEXT("The Man Who Isn't Scared"), TEXT("someone loudly not scared"),
                {TEXT("Took the haunted suite to prove a point."), TEXT("Slept in the bath with every light on. Point proved.")},
                TEXT("Would want the haunted suite, clean and empty."), N::Suite, Suite::Haunted, 10},
            {TEXT("The Raincoat Couple"), TEXT("two tall people in raincoats"),
                {TEXT("It hasn't rained in weeks. Asked if the UFO suite was a showroom."), TEXT("Measured everything. Smiled the whole time.")},
                TEXT("Would want the UFO suite, clean and empty."), N::Suite, Suite::Ufo, 10},
            {TEXT("The Rival Auditor"), TEXT("someone with a calculator"),
                {TEXT("On a night off from the motel up the road."), TEXT("Checked our sums for fun. Wept a little. All correct.")},
                TEXT("Only stops at a motel rated 4.7 or better."), N::Rating, Suite::None, 3},
            {TEXT("The Party's Last Guest"), TEXT("someone with a folding chair"),
                {TEXT("The weekend event ended hours ago. Nobody had said."), TEXT("Returned the folding chair. Kept the badge.")},
                TEXT("Turns up the night a weekend event is held."), N::Party, Suite::None, 4, Chore::Full},
        };
        return All[FMath::Clamp(W, 0, Count - 1)];
    }

    // ----- The log -----
    bool Logged(int32 W) const { return W >= 0 && W < Count && Since[W] > 0; }
    int32 Entries() const
    {
        int32 N = 0;
        for (int32 W = 0; W < Count; ++W) N += Logged(W);
        return N;
    }
    bool Complete() const { return Entries() == Count; }
    // Whether there is a book on the desk yet: from the first odd guest anyone knows of, or the auditor's first day.
    bool Started(const FReception& Desk) const { return Desk.Employs(Crew::Auditor) || DroveOn > 0 || Entries() > 0; }

    // ----- What a night has in store -----
    // The same answer for the same night however often it is asked: it hangs on the day and on what was in the till
    // when that day began, which nothing done during the day can change.
    static uint32 Fate(const FReception& Desk, int32 Night) { return uint32(Night) * 2654435761u ^ uint32(Desk.Books.Opening(Night)) * 40503u; }
    static uint32 Dice(uint32 Tonight, uint32 Salt)
    {
        uint32 H = Tonight ^ (Salt + 1u) * 3266489917u;
        H = (H ^ (H >> 16)) * 0x85EBCA6Bu;
        H = (H ^ (H >> 13)) * 0xC2B2AE35u;
        return H ^ (H >> 16);
    }
    static bool OneIn(const FReception& Desk, int32 Night, uint32 Salt, int32 Odds) { return Dice(Fate(Desk, Night), Salt) % uint32(FMath::Max(1, Odds)) == 0; }
    // Whether somebody odd will come once this night closes. Never the night before a weekend event, which wants its
    // rooms. The night of the first one always brings its last guest.
    bool Coming(const FReception& Desk, int32 Night, bool PartyTonight, bool PartyTomorrow) const
    {
        if (Night < FirstNight || PartyTomorrow) return false;
        return (PartyTonight && !Logged(Count - 1)) || Drops(Desk, Night);
    }
    // Every run of VisitOdds nights has exactly one with a visitor, on a night the dice pick, so there is never a long
    // wait. A run's dice hang on the day it began.
    static bool Drops(const FReception& Desk, int32 Night)
    {
        const int32 Odds = FMath::Max(1, VisitOdds), From = Night / Odds * Odds;
        return Night - From == int32(Dice(Fate(Desk, FMath::Max(1, From)), 1) % uint32(Odds));
    }

    // ----- Rooms -----
    static int32 Clean(const FNightView& V)
    {
        int32 N = 0;
        for (int32 I = 0; I < V.Desk.Rooms(); ++I) N += V.Rooms[I].Available() && V.Desk.Stays[I].Visitor == INDEX_NONE;
        return N;
    }
    // Whether a regular or a VIP who is due this morning wants this room and wouldn't take just any.
    static bool Wanted(const FNightView& V, int32 Room, int32& Whose)
    {
        const FReception& D = V.Desk;
        const int32 R = FRegulars::Of(D.Caller), Star = FVips::Of(D.Vip);
        bool RegularMinds = false, StarMinds = false;
        for (int32 I = 0; I < D.Rooms(); ++I)
        {
            if (R != INDEX_NONE) RegularMinds |= !V.Book.Grants(D, R, I, D.Lowest(I));
            if (Star != INDEX_NONE) StarMinds |= !FVips::Grants(D, Star, I, D.Lowest(I));
        }
        if (RegularMinds && V.Book.Grants(D, R, Room, D.Lowest(Room))) { Whose = D.Caller; return true; }
        if (StarMinds && FVips::Grants(D, Star, Room, D.Lowest(Room))) { Whose = D.Vip; return true; }
        return false;
    }
    // The clean rooms a late guest may have, one bit each. A regular or a VIP who is due and would take any room loses
    // nothing by it: theirs only has to be cleaned first, and Restocked sees that it can be. Whose is who a room is being
    // kept for when that is why there is none.
    static uint8 Spare(const FNightView& V, int32& Whose)
    {
        Whose = INDEX_NONE;
        const FReception& D = V.Desk;
        uint8 Mask = 0;
        for (int32 I = 0; I < D.Rooms(); ++I)
        {
            if (!V.Rooms[I].Available() || D.Stays[I].Visitor != INDEX_NONE) continue;
            if (Wanted(V, I, Whose)) continue;
            Mask |= uint8(1 << I);
        }
        return Mask;
    }
    // The room worth keeping back tonight, or none in particular: a clean, empty suite whose visitor isn't in the log yet,
    // since they take no other room and a clerk would sell a suite first.
    int32 Keeps(const FReception& Desk, const FRoomTurnover* Rooms, const FRoomThemes& Decor) const
    {
        for (int32 W = 0; W < Count; ++W)
        {
            if (Caller(W).Need != ENightNeed::Suite || Logged(W)) continue;
            for (int32 I = 0; I < Desk.Rooms(); ++I)
                if (Decor.SuiteIn(I) == Caller(W).Which && Rooms[I].Available() && Desk.Stays[I].Visitor == INDEX_NONE) return I;
        }
        return INDEX_NONE;
    }
    // What this guest leaves behind. An owner cleaning alone gets the small version.
    static uint8 MessOf(const FReception& Desk, int32 W) { return Desk.Employs(Crew::Housekeeper) ? Caller(W).Mess : SmallMess; }
    // Whether the motel could make the room ready again with what it already has, so a late guest can never use up the
    // last clean room of a motel that has run out.
    static bool Restocked(const int32* Units, uint8 Mess)
    {
        return (!(Mess & Chore::Bed) || Units[0] > 0) && (!(Mess & Chore::Sink) || Units[1] > 0) && (!(Mess & Chore::Towels) || Units[2] > 0);
    }

    // ----- Who comes -----
    // Which of the spare rooms this guest would take, or none. A suite's fans take only that suite. Anyone else leaves
    // the suites alone if they can, then the quiet rooms.
    static int32 RoomFor(const FNightView& V, int32 W, uint8 Rooms)
    {
        const FNightCaller& C = Caller(W);
        int32 Best = INDEX_NONE, Top = 0;
        for (int32 I = 0; I < V.Desk.Rooms(); ++I)
        {
            if (!((Rooms >> I) & 1)) continue;
            const int32 Here = V.Decor.SuiteIn(I);
            if (C.Need == ENightNeed::Suite && Here != C.Which) continue;
            const int32 Score = 1 + (Here == Suite::None ? 4 : 0) + (V.Desk.Noisy(I) ? 2 : 0);
            if (Score > Top) { Best = I; Top = Score; }
        }
        return Best;
    }
    // Whether the motel has what draws them, whatever rooms are free.
    static bool Drawn(const FNightView& V, int32 W)
    {
        switch (Caller(W).Need)
        {
        case ENightNeed::Ice: return V.Corner.Runs(Machine::Ice);
        case ENightNeed::Neon: return V.Desk.HasWork(SiteWork::Sign) && !V.Desk.SignOut;
        case ENightNeed::Donut: return V.Desk.HasWork(SiteWork::Donut);
        case ENightNeed::Rating: return V.Desk.Rating() >= RivalRating;
        case ENightNeed::Party: return V.PartyTonight;
        default: return true;
        }
    }
    // Who comes tonight, given the rooms they could have. Everyone draws as many numbers as they have weight and the
    // highest comes, so letting one more in or out of the draw never changes who wins among the rest.
    int32 Pick(const FNightView& V, int32 Night, uint8 Rooms) const
    {
        // The party's last guest comes on the night they are due and no other.
        if (V.PartyTonight && !Logged(Count - 1)) return Count - 1;
        int32 Best = INDEX_NONE;
        uint32 Top = 0;
        const uint32 Tonight = Fate(V.Desk, Night);
        for (int32 W = 0; W < Count; ++W)
        {
            if (W == Last.Who || !Drawn(V, W)) continue;
            // With no spare room at all it is someone who would have taken any.
            if (Caller(W).Need == ENightNeed::Suite && RoomFor(V, W, Rooms) == INDEX_NONE) continue;
            const int32 Tries = Caller(W).Weight * (Logged(W) ? 1 : NewFirst);
            for (int32 T = 0; T < Tries; ++T)
            {
                const uint32 Roll = Dice(Tonight, uint32(100 + W * 200 + T));
                if (Best == INDEX_NONE || Roll > Top) { Best = W; Top = Roll; }
            }
        }
        return Best;
    }

    // ----- Three in the morning -----
    // Settles the night that has just closed. Call it once the new day has begun and the morning's regulars, VIPs and
    // events are known. A night is settled once: calling it again does nothing. True when somebody came.
    bool Close(const FNightView& V)
    {
        FReception& D = V.Desk;
        const int32 Night = D.Day - 1;
        if (Night <= Settled) return false;
        Settled = Night;
        if (!Coming(D, Night, V.PartyTonight, V.PartyTomorrow)) return false;
        // An auditor the till couldn't pay has gone home before three.
        const bool Auditor = D.Employs(Crew::Auditor);
        int32 Whose = INDEX_NONE;
        const uint8 Rooms = Spare(V, Whose);
        // With nobody at the desk, someone who finds No Vacancy is never heard of.
        if (!Rooms && !Auditor) return false;
        FNightVisit Now;
        Now.Night = Night;
        Now.Auditor = Auditor;
        Now.Who = Pick(V, Night, Rooms);
        if (Now.Who == INDEX_NONE) return false;
        Now.Room = RoomFor(V, Now.Who, Rooms);
        const uint8 Mess = MessOf(D, Now.Who);
        if (!Auditor && !OneIn(D, Night, 2, HearOdds)) Now.End = ENightEnd::Slept;
        else if (Now.Room == INDEX_NONE)
        {
            Now.End = Whose != INDEX_NONE ? ENightEnd::Kept : ENightEnd::Full;
            Now.For = Whose;
        }
        else if (!Restocked(V.Units, Mess)) Now.End = ENightEnd::Bare;
        else if (V.Rooms[Now.Room].Occupy() && V.Rooms[Now.Room].Checkout(Mess)) Now.End = ENightEnd::LetIn;
        if (Now.End != ENightEnd::LetIn)
        {
            Now.Room = INDEX_NONE;
            ++DroveOn;
            Last = Now;
            return true;
        }
        Now.Story = Auditor && OneIn(D, Night, 3, StoryOdds);
        Now.Paid = Now.Story ? NightRate / 2 : NightRate;
        if (Now.Paid > 0) D.Books.Record(Night, ELedger::NightDesk, Now.Paid);
        Now.Fresh = !Logged(Now.Who);
        if (Now.Fresh) Since[Now.Who] = Night;
        ++Visits[Now.Who];
        Last = Now;
        return true;
    }

    // ----- Words -----
    // One line on a visit, for the day's summary and the foot of the log. Empty when nobody came.
    static FString Line(const FNightVisit& N)
    {
        if (N.Who < 0 || N.Who >= Count) return {};
        const FNightCaller& C = Caller(N.Who);
        switch (N.End)
        {
        case ENightEnd::LetIn:
            if (N.Story) return FString::Printf(TEXT("3 AM: %s, Room %d, $%d. Half price for a good story."), C.Name, 101 + N.Room, N.Paid);
            if (!N.Auditor) return FString::Printf(TEXT("3 AM: You let %s into Room %d in your slippers. $%d."), *Lower(C.Name), 101 + N.Room, N.Paid);
            return FString::Printf(TEXT("3 AM: %s took Room %d for $%d.%s"), C.Name, 101 + N.Room, N.Paid, N.Fresh ? TEXT(" New in the log.") : TEXT(""));
        case ENightEnd::Slept: return FString::Printf(TEXT("3 AM: %s rang twice and drove on. You slept."), *Upper(C.Glimpse));
        case ENightEnd::Kept:
            return FString::Printf(TEXT("3 AM: %s drove on. Room kept for %s."), *Upper(C.Glimpse),
                N.For >= 0 && N.For < FReception::Everyone ? FReception::Profile(N.For).Name : TEXT("someone due"));
        case ENightEnd::Full: return FString::Printf(TEXT("3 AM: %s drove on. No clean room to spare."), *Upper(C.Glimpse));
        case ENightEnd::Bare: return FString::Printf(TEXT("3 AM: %s drove on. No supplies to redo a room."), *Upper(C.Glimpse));
        default: return {};
        }
    }
    // The line for a day's summary, or empty when nobody came once that day closed.
    FString Summary(int32 Closed) const { return Last.Night == Closed && Closed > 0 ? Line(Last) : FString(); }
    // The notice about a new entry once the owner steps away from the desk, or empty.
    FString News() const
    {
        if (Last.End != ENightEnd::LetIn || !Last.Fresh) return {};
        return Complete() ? FString(TEXT("The night log is full! There's a gold thermos on the front desk to prove it.")) :
            FString::Printf(TEXT("New in the night log on the desk: %s. %d of %d."), Caller(Last.Who).Name, Entries(), Count);
    }
    // What the auditor says about the coming night, and what the last page before morning says about it.
    static const TCHAR* Feeling() { return TEXT("Your night auditor has a feeling about tonight. Keep a clean room free."); }
    static FString Eve(int32 Staying, bool Ready)
    {
        return FString::Printf(TEXT("%d staying. Someone odd is coming at 3 AM, and %s."), Staying, Ready ? TEXT("a clean room is free") : TEXT("no clean room is free"));
    }
    // What the auditor is up to, or what opens the job, for the Staff page.
    FString Status(const FReception& Desk, bool Expecting) const
    {
        if (!Desk.Employs(Crew::Auditor)) return Offered(Desk) ? FString(TEXT("Not hired")) : FString::Printf(TEXT("Opens once a %s is on staff."), AfterText());
        return Expecting ? TEXT("Home asleep  /  Has a feeling about tonight") : TEXT("Home asleep until you close the night");
    }
    FString Tally() const
    {
        return FString::Printf(TEXT("%d of %d in the log  /  %d %s driven on so far"), Entries(), Count, DroveOn, DroveOn == 1 ? TEXT("has") : TEXT("have"));
    }
    // When they first came and how often, for the log.
    FString When(int32 W) const
    {
        if (!Logged(W)) return TEXT("?");
        return Visits[W] > 1 ? FString::Printf(TEXT("Night %d, %d stays"), Since[W], Visits[W]) : FString::Printf(TEXT("Night %d"), Since[W]);
    }

    // ----- Saving -----
    // TSave is FSaveText (SaveState.h); a template so this header doesn't need that one.
    template <typename TSave>
    void Write(TSave& S) const
    {
        for (int32 W = 0; W < Count; ++W)
        {
            S.Set(FString::Printf(TEXT("night.%d.since"), W), Since[W]);
            S.Set(FString::Printf(TEXT("night.%d.visits"), W), Visits[W]);
        }
        S.Set(TEXT("night.droveon"), DroveOn);
        S.Set(TEXT("night.hold"), Hold);
        S.Set(TEXT("night.settled"), Settled);
        S.Set(TEXT("night.last"), Last.Night);
        S.Set(TEXT("night.who"), Last.Who);
        S.Set(TEXT("night.end"), int32(Last.End));
        S.Set(TEXT("night.room"), Last.Room);
        S.Set(TEXT("night.paid"), Last.Paid);
        S.Set(TEXT("night.for"), Last.For);
        S.Set(TEXT("night.flags"), int32(Last.Fresh) + 2 * int32(Last.Auditor) + 4 * int32(Last.Story));
    }
    // Desk must already be loaded. A motel saved before there was a log starts it blank. A damaged save can lose the
    // latest visit but never gains an entry nobody earned or a night that hasn't happened.
    template <typename TSave>
    void Read(const TSave& S, const FReception& Desk)
    {
        *this = FNightDesk{};
        constexpr int32 Big = 1000000;
        const int32 Before = Desk.Day - 1;
        for (int32 W = 0; W < Count; ++W)
        {
            Since[W] = S.Get(FString::Printf(TEXT("night.%d.since"), W), 0, 0, Before);
            Visits[W] = Since[W] ? S.Get(FString::Printf(TEXT("night.%d.visits"), W), 1, 1, Before) : 0;
        }
        DroveOn = S.Get(TEXT("night.droveon"), 0, 0, Big);
        Hold = S.Get(TEXT("night.hold"), 1) != 0;
        Settled = S.Get(TEXT("night.settled"), Before, 0, Before);
        FNightVisit N;
        N.Night = S.Get(TEXT("night.last"), 0, 0, Before);
        N.Who = S.Get(TEXT("night.who"), INDEX_NONE, INDEX_NONE, Count - 1);
        N.End = ENightEnd(S.Get(TEXT("night.end"), 0, 0, int32(ENightEnd::Bare)));
        N.Room = S.Get(TEXT("night.room"), INDEX_NONE, INDEX_NONE, FReception::MaxRooms - 1);
        N.Paid = S.Get(TEXT("night.paid"), 0, 0, Big);
        N.For = S.Get(TEXT("night.for"), INDEX_NONE, INDEX_NONE, FReception::Everyone - 1);
        const int32 Flags = S.Get(TEXT("night.flags"), 0, 0, 7);
        N.Fresh = (Flags & 1) != 0;
        N.Auditor = (Flags & 2) != 0;
        N.Story = (Flags & 4) != 0;
        if (N.Night > 0 && N.Who != INDEX_NONE && N.End != ENightEnd::Quiet && (N.End != ENightEnd::LetIn || (N.Room != INDEX_NONE && Logged(N.Who)))) Last = N;
    }

private:
    // "someone hopping" at the start of a sentence, and "The Cow" in the middle of one.
    static FString Turned(const TCHAR* Text, bool Up)
    {
        const FString From(Text);
        FString Out;
        for (int32 I = 0; I < From.Len(); ++I)
        {
            const TCHAR C = From[I];
            Out.AppendChar(I ? C : Up && C >= TEXT('a') && C <= TEXT('z') ? TCHAR(C - 32) : !Up && C >= TEXT('A') && C <= TEXT('Z') ? TCHAR(C + 32) : C);
        }
        return Out;
    }
    static FString Upper(const TCHAR* Text) { return Turned(Text, true); }
    static FString Lower(const TCHAR* Text) { return Turned(Text, false); }
};
