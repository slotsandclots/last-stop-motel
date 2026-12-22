#pragma once
#include "CoreMinimal.h"
#include "Reception.h"
#include "Regulars.h"
#include "Finds.h"
#include "Upgrades.h"
#include "Machines.h"
#include "Themes.h"
#include "GoldStars.h"
#include "RoadToFive.h"

// The five-star ending (blueprint section 6, "Long-term goal: one famous motel"). The motel rating is the
// average of the last 8 reviews (FReception::Rating), so it reads 5.0 only when all eight gave five stars.
// A careful owner can do that within the first week, so a famous motel also has everything on the road to five
// stars (RoadToFive.h): the top level, the wing, the donut, suites, photos, events and a gold star on every room.
// The first time it has all of it at 5.0, with the morning's bills all in, the motel is famous: fireworks over the
// sign and the lot, the sign's bulbs chase, a FIVE STARS banner goes up over the lobby door and a card tells the
// story of the run. The owner keeps running the motel afterwards and the banner stays up as a trophy.
// It happens once per save. This header holds the rule, the run's story and the lines about the
// rating for the Tab panel; Fame.cpp shows them. Every number here is placeholder tuning.

// Why a review lost stars, for the road to five stars. The order breaks ties.
namespace StarLoss
{
    constexpr int32 Price = 0, Noise = 1, Call = 2, Wish = 3, Care = 4, Count = 5;
}

// The run so far, read from the save's own records on the day the motel became famous.
struct FFameStory
{
    // The day it happened, which is also how many days the motel has been open.
    int32 Day = 0;
    // Guests who checked out (one review each), and how many of those reviews gave five stars.
    int32 Guests = 0;
    int32 FiveStars = 0;
    // From the ledger: everything guests and passers-by paid (rooms with tips, the machines, the lost and
    // found, donut souvenirs, events after what they cost up front), and everything spent on the place (tools, rooms, themes, machines, the wing, works and repair parts).
    int32 Earned = 0;
    int32 Spent = 0;
    int32 Cash = 0;
    int32 Level = 1;
    // One-time purchases standing in the motel now: tools, refurbished rooms, themed rooms, machines, the
    // wing, building works, gold stars and the pool's stages.
    int32 Bought = 0;
    // Things guests left behind that turned up, and how many of the 12 are in the display case.
    int32 Found = 0;
    int32 Displayed = 0;
    // How each regular feels, or a value below MinFond for one who has not stayed yet.
    int32 Fond[FRegulars::Count] = {};
};

struct FFame
{
    // The rating that makes the motel famous, in tenths of a star.
    static inline int32 Goal = 50;
    // Seconds the fireworks and the chasing bulbs keep going after the owner closes the card.
    static constexpr float AfterSeconds = 30.f;
    static constexpr int32 NotYet = FRegulars::MinFond - 1;

    // The day the motel became famous, or 0 while it is still on its way.
    int32 Day = 0;
    // The card hasn't been read and closed yet. Saved, so quitting before reading it doesn't lose the story.
    bool Unread = false;
    // How many weekend events have gone well here (Events.h).
    int32 Hosted = 0;
    bool Famous() const { return Day > 0; }

    // The rating's half of it: a full window of reviews, every one of them at five stars.
    static bool Rated(const FReception& Desk) { return Desk.Receipts.Num() >= FReception::ReviewWindow && Desk.Rating() >= Goal; }
    // Five stars, and everything on the road there.
    static bool Reached(const FReception& Desk, const FRoadToFive& Road) { return Rated(Desk) && Road.All(); }
    // Call once when an event has been judged. One that went fine or better counts for good.
    void Host(const FMotelEventResult& Event)
    {
        Hosted += Event.Grade >= FRoadToFive::GoodGrade;
    }
    // Called after each bill, and after anything on the road is bought. Fires once, when the last bill of the
    // morning is in and the rating is 5.0, so a rating that touches 5.0 halfway through the morning and drops again
    // with the next review doesn't count. Returns true only the once; the day is kept in the save.
    bool Check(const FReception& Desk, const FRoadToFive& Road)
    {
        if (Famous() || Desk.Due() != INDEX_NONE || !Reached(Desk, Road)) return false;
        Day = Desk.Day;
        return true;
    }

    // The story of the run, from the desk's ledger and reviews and what the motel holds now.
    static FFameStory Story(const FReception& Desk, const FRegulars& Regulars, const FLostAndFound& Finds,
        const FToolkit& Tools, const FRoomThemes& Themes, const FVending& Machines, const FGoldStars& Gold, int32 PoolStages = 0)
    {
        FFameStory Out;
        Out.Day = Desk.Day;
        Out.Guests = Desk.Receipts.Num();
        for (const FReceipt& Bill : Desk.Receipts) Out.FiveStars += Bill.Stars >= 5;
        const FLedger& Books = Desk.Books;
        Out.Earned = Books.Total(ELedger::RoomPayment) + Books.Total(ELedger::Machines) + Books.Total(ELedger::LostAndFound) + Books.Total(ELedger::Souvenirs) + Books.Total(ELedger::Events) +
            Books.Total(ELedger::NightDesk);
        Out.Spent = -Books.Total(ELedger::Upgrades);
        Out.Cash = Books.Cash;
        Out.Level = Desk.Level();
        auto Bits = [](uint32 Mask) { int32 N = 0; for (; Mask; Mask >>= 1) N += int32(Mask & 1u); return N; };
        Out.Bought = Bits(Tools.Owned) + Bits(Desk.Refurbished) + Themes.Themed() + Bits(Machines.Owned) + int32(Desk.Wing) + Bits(Desk.Works) + Gold.Count() + PoolStages;
        for (const FFind& Find : Finds.Finds) Out.Found += Find.State != EFindState::Hidden;
        Out.Displayed = Finds.Collected();
        for (int32 R = 0; R < FRegulars::Count; ++R)
            Out.Fond[R] = Regulars.Memory[R].Visits > 0 ? Regulars.Memory[R].Fond : NotYet;
        return Out;
    }

    static const TCHAR* FondWord(int32 Fond)
    {
        return Fond >= FRegulars::MaxFond ? TEXT("an old friend") : Fond > 0 ? TEXT("fond of the place") :
            Fond < 0 ? TEXT("a bit sore") : TEXT("on good terms");
    }

    // The card's lines, top to bottom, each short enough for one line of the card.
    static TArray<FString> Lines(const FFameStory& Run)
    {
        TArray<FString> Out;
        Out.Add(FString::Printf(TEXT("%d days open. %d guests checked out, %d of them gave five stars."), Run.Day, Run.Guests, Run.FiveStars));
        Out.Add(FString::Printf(TEXT("$%d taken from guests and passers-by."), Run.Earned));
        Out.Add(FString::Printf(TEXT("$%d spent fixing the place up: %d %s still standing."), Run.Spent, Run.Bought,
            Run.Bought == 1 ? TEXT("purchase") : TEXT("purchases")));
        Out.Add(FString::Printf(TEXT("Level %d, %s. $%d in the till."), Run.Level, FMotelGrowth::Title(Run.Level), Run.Cash));
        // Regulars who have stayed, and how they feel about the place.
        FString Regulars;
        for (int32 R = 0; R < FRegulars::Count; ++R)
        {
            if (Run.Fond[R] < FRegulars::MinFond) continue;
            Regulars += FString::Printf(TEXT("%s%s is %s"), Regulars.IsEmpty() ? TEXT("") : TEXT(", "), FRegulars::FirstName(R), FondWord(Run.Fond[R]));
        }
        Out.Add(Regulars.IsEmpty() ? FString(TEXT("The regulars haven't found the place yet. They will now.")) : Regulars + TEXT("."));
        Out.Add(Run.Found ? FString::Printf(TEXT("%d %s turned up in the rooms. %d of %d are in the display case."), Run.Found,
            Run.Found == 1 ? TEXT("lost thing") : TEXT("lost things"), Run.Displayed, FLostAndFound::Items) :
            FString(TEXT("Nothing left behind has turned up yet. Check under the pillows.")));
        return Out;
    }

    // The last line of the card, in the motel's voice. Chosen by the day, so a save tells it the same way.
    static const TCHAR* Closing(int32 OnDay)
    {
        static const TCHAR* Lines[] = {
            TEXT("Out on the highway, a trucker is telling a stranger about the towels."),
            TEXT("The sign still says VACANCY. It may need to say it a little smaller."),
            TEXT("A road atlas somewhere just got a tiny gold star in the margin."),
            TEXT("The ice machine hums like it knew all along."),
        };
        constexpr int32 Count = int32(UE_ARRAY_COUNT(Lines));
        return Lines[((OnDay % Count) + Count) % Count];
    }

    // The road to five stars, for the Tab panel. The last reviews that count toward the rating, in the same
    // eight places FReception::Rating uses: a critic's review fills two of them.
    static int32 Places(const FReceipt& Bill, int32 Used)
    {
        return FMath::Min(Bill.Critic ? FReception::CriticWeight : 1, FReception::ReviewWindow - Used);
    }
    static int32 Window(const FReception& Desk)
    {
        int32 Used = 0;
        for (int32 I = Desk.Receipts.Num() - 1; I >= 0 && Used < FReception::ReviewWindow; --I) Used += Places(Desk.Receipts[I], Used);
        return Used;
    }
    static int32 FiveStarRun(const FReception& Desk)
    {
        int32 N = 0, Used = 0;
        for (int32 I = Desk.Receipts.Num() - 1; I >= 0 && Used < FReception::ReviewWindow; --I)
        {
            const int32 Each = Places(Desk.Receipts[I], Used);
            N += Desk.Receipts[I].Stars >= 5 ? Each : 0;
            Used += Each;
        }
        return N;
    }
    // How many of the last reviews lost stars for each reason.
    static void Losses(const FReception& Desk, int32 (&Reviews)[StarLoss::Count])
    {
        for (int32& N : Reviews) N = 0;
        int32 Used = 0;
        for (int32 I = Desk.Receipts.Num() - 1; I >= 0 && Used < FReception::ReviewWindow; --I)
        {
            const FReceipt& Bill = Desk.Receipts[I];
            const int32 Each = Places(Bill, Used);
            Used += Each;
            // A star given back for a returned find can leave a reason on a review that lost nothing.
            if (Bill.Stars >= 5) continue;
            Reviews[StarLoss::Price] += Bill.Over > 0 ? Each : 0;
            Reviews[StarLoss::Noise] += Bill.Noisy ? Each : 0;
            Reviews[StarLoss::Call] += Bill.Missed != GuestAsk::None ? Each : 0;
            Reviews[StarLoss::Wish] += Bill.Snubbed ? Each : 0;
            // Only a critic marks down what was left broken or empty (Critics.h).
            Reviews[StarLoss::Care] += (Bill.Critic & ~CriticNote::Seen) ? Each : 0;
        }
    }
    // The reason that cost stars in the most of the last reviews, or INDEX_NONE when none did.
    static int32 Worst(const FReception& Desk)
    {
        int32 Reviews[StarLoss::Count];
        Losses(Desk, Reviews);
        int32 Best = INDEX_NONE;
        for (int32 Why = 0; Why < StarLoss::Count; ++Why)
            if (Reviews[Why] > 0 && (Best == INDEX_NONE || Reviews[Why] > Reviews[Best])) Best = Why;
        return Best;
    }
    // First line: where the climb stands.
    static FString RoadLine(const FReception& Desk)
    {
        const int32 Rated = Desk.Rating(), Run = FiveStarRun(Desk);
        if (Window(Desk) < FReception::ReviewWindow)
            return FString::Printf(TEXT("Rated %d.%d  /  %d of %d reviews so far gave five stars"), Rated / 10, Rated % 10, Run, Window(Desk));
        return FString::Printf(TEXT("Rated %d.%d  /  %d of the last %d reviews gave five stars"), Rated / 10, Rated % 10, Run, FReception::ReviewWindow);
    }
    // Second line: what is holding the rating back, and what to do about it.
    static FString HoldLine(const FReception& Desk)
    {
        int32 Reviews[StarLoss::Count];
        Losses(Desk, Reviews);
        const int32 Why = Worst(Desk), Of = Window(Desk);
        if (Why == StarLoss::Price) return FString::Printf(TEXT("Costing stars: rates over budget (%d of %d)"), Reviews[Why], Of);
        if (Why == StarLoss::Noise) return FString::Printf(TEXT("Costing stars: quiet guests by the office (%d of %d)"), Reviews[Why], Of);
        if (Why == StarLoss::Call) return FString::Printf(TEXT("Costing stars: unanswered calls (%d of %d)"), Reviews[Why], Of);
        if (Why == StarLoss::Wish) return FString::Printf(TEXT("Costing stars: special wishes missed (%d of %d)"), Reviews[Why], Of);
        if (Why == StarLoss::Care) return FString::Printf(TEXT("Costing stars: things left broken or empty (%d of %d)"), Reviews[Why], Of);
        if (Of < FReception::ReviewWindow)
            return FString::Printf(TEXT("The old %d.0 counts until %d reviews are in: %d to go"), FReception::StartingStars, FReception::ReviewWindow,
                FReception::ReviewWindow - Of);
        return TEXT("Nothing is costing stars. Keep every guest happy.");
    }

    // Saving. TSave is FSaveText (SaveState.h); a template so this header doesn't need that one.
    template <typename TSave> void Save(TSave& S) const
    {
        S.Set(TEXT("fame.day"), Day);
        S.Set(TEXT("fame.unread"), Unread);
        S.Set(TEXT("fame.hosted"), Hosted);
    }
    // A day after the save's own day can't have happened yet, and a motel can only be famous if its saved
    // reviews ever filled a window. Anything else reads as not famous yet. What the road asks for now is never
    // looked at: a motel that became famous before there was one stays famous.
    template <typename TSave> void Load(const TSave& S, const FReception& Desk)
    {
        Day = S.Get(TEXT("fame.day"), 0, 0, Desk.Day);
        if (Desk.Receipts.Num() < FReception::ReviewWindow) Day = 0;
        Unread = Famous() && S.Get(TEXT("fame.unread"), 0, 0, 1) != 0;
        // A save from before this was counted only says how many of each kind were held, so all of them are taken to
        // have gone well.
        constexpr int32 Big = 100000;
        int32 Held = 0;
        for (int32 K = 0; K < FMotelEvents::Count; ++K) Held += S.Get(FString::Printf(TEXT("event.%d.held"), K), 0, 0, Big);
        Hosted = S.Get(TEXT("fame.hosted"), Held, 0, FMotelEvents::Count * Big);
    }
};
