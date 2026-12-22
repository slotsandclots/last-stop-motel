// Cloud checks for the five-star ending (Source/LastStopMotel/Fame.h and its save key in SaveState.h).
// Included by LogicChecks.cpp, which provides CHECK, Section and CleanAndInspect.
// A failing check here is reported with this file's line number.
#pragma once
#include "Fame.h"

// A desk on Day whose reviews gave these stars, oldest first, after Before older five-star reviews
// (enough of them by default for the motel level that fame needs).
static FReception FameDesk(int32 Day, std::initializer_list<int32> Stars, int32 Before = 90)
{
    FReception Desk;
    Desk.Day = Day;
    for (int32 I = 0; I < Before; ++I) Desk.Receipts.Add({2, 0, 70, 1, 5});
    for (int32 S : Stars) Desk.Receipts.Add({2, 0, 70, 1, S});
    return Desk;
}

// Everything on the road to five stars that isn't in the reviews, already done. The level is still the desk's own.
static FRoadToFive FameRoad(const FReception& Desk)
{
    FRoadToFive Road;
    Road.Level = Desk.Level();
    Road.Rating = Desk.Rating();
    Road.StarsToGo = FMath::Max(0, FMotelGrowth::StarsFor(FRoadToFive::GateLevel) - Desk.LifetimeStars());
    Road.Wing = Road.Donut = true;
    Road.Suites = FRoadToFive::NeedSuites;
    Road.Photos = FRoadToFive::NeedPhotos;
    Road.Golden = FRoadToFive::NeedStars;
    Road.Events = FRoadToFive::NeedEvents;
    Road.Pool = FRoadToFive::NeedPool;
    return Road;
}

// Puts a guest in a room overnight, ready to check out on the desk's day, at the given rate.
static void FameGuest(FReception& Desk, FRoomTurnover* Rooms, int32 Room, int32 Visitor, int32 Rate)
{
    Rooms[Room].Restore(int32(ERoomState::Occupied), 0);
    Desk.Stays[Room] = {Visitor, Rate, Desk.Day - 1, FReception::Profile(Visitor).Budget};
}

// Runs the motel for up to Days days, selling every walk-in a room at the lowest rate (a quiet guest only
// gets a quiet room) and answering nothing, so no call is ever left waiting. With Overcharge set, the
// day's first guest pays $5 over what they hoped. Fame is checked after every bill, as the game does.
// Returns how many times it fired, and the day of the first.
struct FFameRun
{
    int32 Fired = 0;
    int32 FirstDay = 0;
    // The first morning whose last bill left the rating at 5.0, found without FFame.
    int32 FirstFive = 0;
    bool Ended = true;
    bool NeverNegative = true;
    bool NeverMidMorning = true;
};
static FFameRun FameRun(FReception& Desk, FFame& Fame, FToolkit& Kit, int32 Days, bool Overcharge, int32 StopAfterFire = 0)
{
    FFameRun Run;
    FRoomTurnover Rooms[FReception::MaxRooms];
    for (int32 I = 0; I < FReception::MaxRooms; ++I) Desk.Prices[I] = FReception::MinRate;
    for (int32 Day = 1; Day <= Days; ++Day)
    {
        while (Desk.Due() != INDEX_NONE)
        {
            const int32 I = Desk.Due();
            if (!Desk.Collect(I, Rooms[I])) { Run.Ended = false; return Run; }
            const bool MorningDone = Desk.Due() == INDEX_NONE;
            const bool Five = FFame::Reached(Desk, FameRoad(Desk));
            if (Fame.Check(Desk, FameRoad(Desk)))
            {
                ++Run.Fired;
                if (!Run.FirstDay) Run.FirstDay = Desk.Day;
                Run.NeverMidMorning &= MorningDone;
            }
            if (MorningDone && Five && !Run.FirstFive) Run.FirstFive = Desk.Day;
        }
        if (StopAfterFire && Run.Fired && Day > Run.FirstDay + StopAfterFire) return Run;
        for (FRoomTurnover& Room : Rooms)
            if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
        bool First = true;
        while (Desk.Customer() != INDEX_NONE)
        {
            const bool Quiet = FReception::Profile(Desk.Customer()).Quiet;
            int32 Pick = INDEX_NONE;
            for (int32 I = Desk.Rooms() - 1; I >= 0 && Pick == INDEX_NONE; --I)
                if (Rooms[I].Available() && (!Quiet || !Desk.Noisy(I))) Pick = I;
            if (Pick == INDEX_NONE) break;
            if (Overcharge && First) Desk.Prices[Pick] = FReception::MinRate + 5 * ((Desk.WillPay(Desk.Customer()) - FReception::MinRate) / 5 + 1);
            if (!Desk.CheckIn(Pick, Rooms[Pick])) break;
            Desk.Prices[Pick] = FReception::MinRate;
            First = false;
        }
        for (int32 U = 0; U < FToolkit::Count; ++U) Kit.Buy(U, Desk);
        if (Desk.Spendable() >= 20) Desk.Buy(ELedger::Supplies, 20);
        Run.NeverNegative &= Desk.Books.Cash >= 0;
        if (!Desk.Staying() || !Desk.EndDay()) { Run.Ended = false; return Run; }
        Run.NeverNegative &= Desk.Books.Cash >= 0;
    }
    return Run;
}

static void FameChecks()
{
    using R = FReception;
    Section("Five-star ending");
    {
        // The rating is the average of the last 8 reviews, rounded to a tenth: 5.0 needs all eight at five.
        FReception Seven = FameDesk(9, {5, 5, 5, 5, 5, 5, 5}, 0);
        FReception Almost = FameDesk(9, {4, 5, 5, 5, 5, 5, 5, 5});
        FReception All = FameDesk(9, {5, 5, 5, 5, 5, 5, 5, 5});
        FReception Old = FameDesk(9, {1, 2, 5, 5, 5, 5, 5, 5, 5, 5});
        CHECK(Seven.Rating() == 49 && !FFame::Reached(Seven, FameRoad(Seven)), "Seven five-star reviews are not enough: the missing eighth counts as the old 4.0");
        CHECK(Almost.Rating() == 49 && !FFame::Reached(Almost, FameRoad(Almost)), "One four-star review among the last eight keeps the rating at 4.9");
        CHECK(All.Rating() == FFame::Goal && FFame::Reached(All, FameRoad(All)), "Eight five-star reviews in a row are 5.0 stars");
        CHECK(Old.Rating() == FFame::Goal && FFame::Reached(Old, FameRoad(Old)), "Older reviews past the last eight don't count against it");
        // The gate: eight five-star reviews in the first week aren't fame yet.
        FReception Early = FameDesk(3, {5, 5, 5, 5, 5, 5, 5, 5}, 0);
        FFame Soon;
        CHECK(Early.Rating() == FFame::Goal && Early.Level() < FRoadToFive::GateLevel && !Soon.Check(Early, FameRoad(Early)) && !Soon.Famous(),
            "5.0 stars below motel level 4 doesn't make the motel famous yet");
        CHECK(FameRoad(Early).Line(RoadStep::Level) == FString(TEXT("Motel level 4  /  410 more review stars")), "The road says how far off the level is");
        FFame Fame;
        CHECK(!Fame.Famous() && !Fame.Check(Almost, FameRoad(Almost)) && !Fame.Famous(), "4.9 stars doesn't make the motel famous");
        CHECK(Fame.Check(All, FameRoad(All)) && Fame.Famous() && Fame.Day == 9, "5.0 stars makes the motel famous, on that day");
        All.Day = 10;
        All.Receipts.Add({2, 0, 70, 9, 5});
        CHECK(!Fame.Check(All, FameRoad(All)) && Fame.Day == 9, "It fires only once: the next five-star morning doesn't celebrate again");
        All.Receipts.Add({2, 0, 70, 9, 3});
        All.Receipts.Add({2, 0, 70, 9, 5});
        CHECK(!Fame.Check(All, FameRoad(All)) && Fame.Famous() && Fame.Day == 9, "A famous motel stays famous after a bad review");
    }
    {
        // Two bills due in one morning. The first lifts the rating to 5.0, the second takes it back down:
        // the motel isn't famous, because it waits for the morning's last review.
        FReception Desk = FameDesk(12, {4, 5, 5, 5, 5, 5, 5, 5});
        FRoomTurnover Rooms[R::MaxRooms];
        FameGuest(Desk, Rooms, 2, 2, R::Profile(2).Budget);
        FameGuest(Desk, Rooms, 3, 4, R::Profile(4).Budget + 5);
        FFame Fame;
        const bool First = Desk.Collect(2, Rooms[2]);
        CHECK(First && Desk.Rating() == FFame::Goal && Desk.Due() == 3 && !Fame.Check(Desk, FameRoad(Desk)),
            "A rating that reaches 5.0 with a bill still due doesn't fire yet");
        const bool Second = Desk.Collect(3, Rooms[3]);
        CHECK(Second && Desk.Receipts.Last().Stars == 4 && Desk.Rating() == 49 && !Fame.Check(Desk, FameRoad(Desk)) && !Fame.Famous(),
            "If the morning's last review takes it back to 4.9, the motel isn't famous");
        FReception Good = FameDesk(12, {4, 5, 5, 5, 5, 5, 5, 5});
        FRoomTurnover Clean[R::MaxRooms];
        FameGuest(Good, Clean, 2, 2, R::Profile(2).Budget);
        FameGuest(Good, Clean, 3, 4, R::Profile(4).Budget);
        Good.Collect(2, Clean[2]);
        const bool Early = Fame.Check(Good, FameRoad(Good));
        Good.Collect(3, Clean[3]);
        CHECK(!Early && Good.Rating() == FFame::Goal && Fame.Check(Good, FameRoad(Good)) && Fame.Day == 12,
            "When the morning's last review keeps it at 5.0, it fires once that bill is in");
    }
    {
        // Saving: the day is kept, old saves start not famous, and a famous save never celebrates again.
        FMotelSnapshot Snap;
        Snap.Desk = FameDesk(14, {5, 5, 5, 5, 5, 5, 5, 5});
        Snap.Fame.Day = 11;
        FMotelSnapshot Back;
        CHECK(Back.Read(Snap.Write()) && Back.Fame.Famous() && Back.Fame.Day == 11, "The day the motel became famous comes back from the save");
        CHECK(!Back.Fame.Check(Back.Desk, FameRoad(Back.Desk)) && Back.Fame.Day == 11, "Loading an already famous save at 5.0 doesn't celebrate again");
        FMotelSnapshot Fresh;
        Fresh.Desk = FameDesk(14, {5, 5, 5, 5, 5, 5, 5, 5});
        FMotelSnapshot FreshBack;
        CHECK(FreshBack.Read(Fresh.Write()) && !FreshBack.Fame.Famous() && FreshBack.Fame.Check(FreshBack.Desk, FameRoad(FreshBack.Desk)) && FreshBack.Fame.Day == 14,
            "A save from before the ending, already at 5.0, celebrates once its morning's bills are in");
        FMotelSnapshot Odd;
        CHECK(Odd.Read(TEXT("version=1\nday=6\nfame.day=4\n")) && !Odd.Fame.Famous(), "A save without eight reviews can't be famous");
        CHECK(Odd.Read(TEXT("version=1\nday=6\nfame.day=-3\n")) && !Odd.Fame.Famous(), "A broken fame day reads as not famous");
        FMotelSnapshot Later = Snap;
        Later.Fame.Day = 99;
        FMotelSnapshot LaterBack;
        CHECK(LaterBack.Read(Later.Write()) && LaterBack.Fame.Day == 14, "A fame day after the save's own day is read as that day");
    }
    {
        // A long run of five-star stays: the ending fires exactly once, on the first morning that finished at 5.0.
        FReception Desk;
        FFame Fame;
        FToolkit Kit;
        const FFameRun Run = FameRun(Desk, Fame, Kit, 80, false);
        CHECK(Run.Ended && Run.NeverNegative, "A run of five-star stays never stalls and cash never goes negative");
        CHECK(Run.Fired == 1 && Run.FirstDay == Run.FirstFive && Fame.Day == Run.FirstDay, "Over 80 five-star days the ending fires exactly once, on the first 5.0 morning");
        CHECK(Run.NeverMidMorning, "It fires only once the morning's last bill is in");
        std::printf("        (with every stay at five stars, the motel is famous on day %d)\n", Run.FirstDay);
        // One guest a day $5 over their budget keeps a four-star review in every window of eight.
        FReception Pricey;
        FFame Never;
        FToolkit Tools;
        const FFameRun Short = FameRun(Pricey, Never, Tools, 80, true);
        CHECK(Short.Ended && Short.Fired == 0 && !Never.Famous() && Pricey.Rating() < FFame::Goal,
            "A motel that overcharges one guest a day never reaches five stars, and never celebrates");
    }
    {
        // The story on the card comes from the ledger and the motel's records.
        FReception Desk;
        FFame Fame;
        FToolkit Kit;
        FameRun(Desk, Fame, Kit, 80, false, 3);
        FRegulars Book;
        Book.Memory[FRegulars::Dale].Visits = 2;
        Book.Memory[FRegulars::Dale].Fond = FRegulars::MaxFond;
        Book.Memory[FRegulars::Dot].Visits = 1;
        Book.Memory[FRegulars::Dot].Fond = -1;
        FLostAndFound Finds;
        Finds.Finds.Add({6, 0, INDEX_NONE, INDEX_NONE, EFindSpot::Pillow, EFindState::Hidden, 0, 1, 0});
        Finds.Finds.Add({0, 1, 0, INDEX_NONE, EFindSpot::Bin, EFindState::Displayed, 3, 2, 5});
        Finds.Finds.Add({1, 2, 1, INDEX_NONE, EFindSpot::Television, EFindState::Sold, 3, 2, 5});
        FRoomThemes Decor;
        Decor.Rooms[0] = RoomTheme::Fishing;
        FVending Corner;
        Corner.Owned = 1;
        Desk.Refurbished = 0b0101;
        FGoldStars Gold;
        Gold.Rooms = 0b0100;
        const FFameStory Run = FFame::Story(Desk, Book, Finds, Kit, Decor, Corner, Gold);
        int32 In = 0, Out = 0, Other = 0, Fives = 0;
        for (const FLedgerEntry& E : Desk.Books.Entries)
        {
            if (E.Kind == ELedger::RoomPayment || E.Kind == ELedger::Machines || E.Kind == ELedger::LostAndFound) In += E.Amount;
            else if (E.Kind == ELedger::Upgrades) Out -= E.Amount;
            else Other += E.Amount;
        }
        for (const FReceipt& Bill : Desk.Receipts) Fives += Bill.Stars == 5;
        CHECK(Fame.Famous() && Run.Day == Desk.Day && Run.Guests == Desk.Receipts.Num() && Run.FiveStars == Fives && Run.Guests > 0,
            "The story's day, guests and five-star reviews match the desk's reviews");
        CHECK(Run.Earned == In && Run.Spent == Out && Run.Spent > 0 && Run.Cash == Desk.Books.Cash &&
            FLedger::StartingCash + Run.Earned - Run.Spent + Other == Run.Cash, "The story's money matches the ledger, and adds up to the cash in the till");
        CHECK(Run.Level == Desk.Level() && Run.Bought == FToolkit::Count + 2 + 1 + 1 + 1, "The story counts the level and every purchase still standing");
        CHECK(Run.Found == 2 && Run.Displayed == 1, "The story counts things that turned up and the ones on display");
        const TArray<FString> Lines = FFame::Lines(Run);
        bool Fits = Lines.Num() == 6, Regulars = false;
        for (const FString& Line : Lines)
        {
            Fits &= Line.Len() > 0 && Line.Len() <= 72;
            Regulars |= Line == FString(TEXT("Dale is an old friend, Dot is a bit sore."));
        }
        CHECK(Fits && Regulars, "The card's story lines fit, and say how each regular who has stayed feels");
        CHECK(Lines[0].Contains(FString::Printf(TEXT("%d guests"), Run.Guests)) && Lines[1].Contains(FString::Printf(TEXT("$%d"), Run.Earned)) &&
            Lines[2].Contains(FString::Printf(TEXT("$%d"), Run.Spent)), "The card prints the story's own numbers");
        FFameStory Quiet;
        Quiet.Day = 3;
        for (int32& F : Quiet.Fond) F = FFame::NotYet;
        const TArray<FString> Plain = FFame::Lines(Quiet);
        CHECK(Plain[4].Contains(TEXT("haven't found")) && Plain[5].Contains(TEXT("Nothing left behind")), "A short run's story says so instead of listing nobody");
        bool Closing = true;
        for (int32 Day = 1; Day <= 8; ++Day) Closing &= FString(FFame::Closing(Day)).Len() > 0 && FString(FFame::Closing(Day)).Len() <= 72;
        CHECK(Closing && FString(FFame::Closing(5)) == FString(FFame::Closing(1)), "The closing line fits and is the same for the same day");
    }
    {
        // The road to five stars on the Tab panel.
        FReception New;
        CHECK(FFame::RoadLine(New) == FString(TEXT("Rated 4.0  /  0 of 0 reviews so far gave five stars")) &&
            FFame::HoldLine(New) == FString(TEXT("The old 4.0 counts until 8 reviews are in: 8 to go")), "A new motel's road starts at 4.0 with eight reviews to go");
        FReception Desk = FameDesk(9, {5, 5, 5, 5, 5, 5, 5, 5});
        auto Bill = [&](int32 Stars, bool Noisy, int32 Over, uint8 Missed, bool Snubbed)
        {
            FReceipt R{2, 0, 70, 8, Stars};
            R.Noisy = Noisy;
            R.Over = Over;
            R.Missed = Missed;
            R.Snubbed = Snubbed;
            Desk.Receipts.Add(R);
        };
        Bill(4, false, 5, GuestAsk::None, false);
        Bill(3, true, 5, GuestAsk::None, false);
        Bill(4, true, 0, GuestAsk::None, false);
        Bill(4, true, 0, GuestAsk::None, false);
        Bill(4, false, 0, GuestAsk::Towels, false);
        CHECK(FFame::FiveStarRun(Desk) == 3 && FFame::Worst(Desk) == StarLoss::Noise &&
            FFame::RoadLine(Desk) == FString(TEXT("Rated 4.3  /  3 of the last 8 reviews gave five stars")) &&
            FFame::HoldLine(Desk) == FString(TEXT("Costing stars: quiet guests by the office (3 of 8)")),
            "The road counts five-star reviews in the last eight and names the most common reason for lost stars");
        Bill(4, false, 3, GuestAsk::None, false);
        CHECK(FFame::Worst(Desk) == StarLoss::Price, "A tie goes to the price, the first reason a guest gives");
        FReception Wish = FameDesk(9, {5, 5, 5, 5, 5, 5, 5});
        FReceipt Snub{R::Count, 3, 85, 8, 4};
        Snub.Snubbed = true;
        Wish.Receipts.Add(Snub);
        CHECK(FFame::Worst(Wish) == StarLoss::Wish && FFame::HoldLine(Wish).Contains(TEXT("wishes")), "A missed regular's wish is named as a reason");
        FReception Old = FameDesk(9, {1, 1, 5, 5, 5, 5, 5, 5, 5, 5});
        Old.Receipts[0].Over = 30;
        CHECK(FFame::Worst(Old) == INDEX_NONE && FFame::HoldLine(Old) == FString(TEXT("Nothing is costing stars. Keep every guest happy.")),
            "Reviews older than the last eight are not named");
        FReception Mended = FameDesk(9, {5, 5, 5, 5, 5, 5, 5, 5});
        Mended.Receipts.Last().Noisy = true;
        CHECK(FFame::Worst(Mended) == INDEX_NONE, "A review whose star was given back isn't named as costing one");
        // Every line fits the Tab panel, whatever the reviews say.
        bool Fits = true;
        for (int32 N = 0; N <= 12; ++N)
            for (int32 Why = 0; Why < 5; ++Why)
            {
                FReception Any;
                for (int32 I = 0; I < N; ++I)
                {
                    FReceipt R{2, 0, 70, 1, Why == 4 ? 5 : 2};
                    R.Over = Why == 0 ? 25 : 0;
                    R.Noisy = Why == 1;
                    R.Missed = Why == 2 ? GuestAsk::WakeUp : GuestAsk::None;
                    R.Snubbed = Why == 3;
                    Any.Receipts.Add(R);
                }
                Fits &= FFame::RoadLine(Any).Len() <= 56 && FFame::HoldLine(Any).Len() <= 56;
            }
        CHECK(Fits, "The road to five stars always fits its two lines on the Tab panel");
    }
    {
        FReception Desk = FameDesk(40, {5, 5, 5, 5, 5, 5, 5, 5});
        FFame Fame, Back, Old;
        Fame.Day = Desk.Day;
        Fame.Unread = true;
        FSaveText Open, Closed, Before;
        Fame.Save(Open);
        Back.Load(Open, Desk);
        Fame.Unread = false;
        Fame.Save(Closed);
        FFame Read;
        Read.Load(Closed, Desk);
        Before.Set(TEXT("fame.unread"), 1);
        Old.Load(Before, Desk);
        CHECK(Back.Famous() && Back.Unread && Read.Famous() && !Read.Unread && !Old.Unread,
            "A card that was never closed comes back on loading, a closed one doesn't, and only a famous motel has one");
    }
    {
        // With the other late-game features: a critic fills two places, and souvenirs count as money taken.
        FReception Desk = FameDesk(40, {5, 5, 5, 5, 5, 5, 5, 5});
        FReceipt Column{2, 0, 70, 40, 4};
        Column.Critic = CriticNote::Seen | CriticNote::Empty;
        Desk.Receipts.Add(Column);
        CHECK(FFame::FiveStarRun(Desk) == 6 && FFame::Worst(Desk) == StarLoss::Care && FFame::HoldLine(Desk).Contains(TEXT("broken or empty (2 of 8)")),
            "The road counts a critic's review twice, as the rating does, and names what they marked down");
        const FFameStory Plain = FFame::Story(Desk, FRegulars(), FLostAndFound(), FToolkit(), FRoomThemes(), FVending(), FGoldStars());
        Desk.Books.Record(40, ELedger::Souvenirs, 25);
        const FFameStory Sold = FFame::Story(Desk, FRegulars(), FLostAndFound(), FToolkit(), FRoomThemes(), FVending(), FGoldStars());
        CHECK(Sold.Earned == Plain.Earned + 25, "The five-star card counts the donut's souvenirs");
    }
}
