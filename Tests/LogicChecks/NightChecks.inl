// The night auditor and the odd guests who turn up at 3 AM (NightDesk.h). Included after VipChecks.inl and before
// PacingChecks.inl, which has its owners run the night desk too.
#include "Rescue.h"

namespace NightSim
{
    using R = FReception;
    using N = FNightDesk;

    // A motel in the middle of an evening: Room 101 sold, the rest clean, everything in stock.
    struct FEvening
    {
        VipSim::FMotel M;
        N Late;
        int32 Units[3] = {4, 4, 4};
        bool Party = false, PartyNext = false;
        explicit FEvening(bool Auditor, int32 Day = 30, bool Wing = false) : M(100, Day)
        {
            M.Desk.Wing = Wing;
            M.Desk.OnBooks = M.Desk.Worked = uint8(Auditor ? (1 << Crew::Count) - 1 : 0);
            M.Desk.Payroll = M.Desk.WagesDue = R::Wages(M.Desk.OnBooks);
            M.Vips.Next = 100000;
            M.Rooms[0].Occupy();
            M.Desk.Stays[0] = {0, 65, M.Desk.Day, 79};
        }
        FNightView View() { return FNightView{M.Desk, M.Rooms, M.Book, M.Themes, M.Corner, Units, Party, PartyNext}; }
        // Moves to a day whose night somebody comes, or nobody does.
        void Find(bool Comes, bool Hears = true)
        {
            while (Late.Coming(M.Desk, M.Desk.Day, Party, PartyNext) != Comes || N::OneIn(M.Desk, M.Desk.Day, 2, N::HearOdds) != Hears) ++M.Desk.Day;
            M.Desk.Stays[0].Night = M.Desk.Day;
        }
        bool Close() { return M.Desk.EndDay() && Late.Close(View()); }
        // Everyone out, everything cleaned, and one guest in Room 101 again.
        void NextEvening()
        {
            M.Desk.Report = 0;
            while (M.Desk.Due() != INDEX_NONE) M.Desk.Collect(M.Desk.Due(), M.Rooms[M.Desk.Due()]);
            for (FRoomTurnover& Room : M.Rooms) if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
            M.Rooms[0].Occupy();
            M.Desk.Stays[0] = {0, 65, M.Desk.Day, 79};
        }
    };
}

static void NightChecks()
{
    using namespace NightSim;
    Section("The night auditor and the 3 AM guests");
    {
        bool Short = true, Named = true, Hinted = true;
        int32 Longest = 0;
        for (int32 W = 0; W < N::Count; ++W)
        {
            const FNightCaller& C = N::Caller(W);
            Named &= FString(C.Name).Len() > 0 && FString(C.Name).Len() <= 26 && FString(C.Glimpse).Len() <= 52;
            for (const TCHAR* Line : C.Entry) Short &= FString(Line).Len() > 10 && FString(Line).Len() <= 66;
            Hinted &= FString(C.Hint).Len() > 10 && FString(C.Hint).Len() <= 66 && C.Weight > 0 && !(C.Mess & ~Chore::Full) && (C.Need == ENightNeed::Suite) == (C.Which != Suite::None);
            for (int32 J = 0; J < W; ++J) Named &= !(FString(C.Name) == FString(N::Caller(J).Name));
            for (ENightEnd End : {ENightEnd::LetIn, ENightEnd::Slept, ENightEnd::Full, ENightEnd::Kept, ENightEnd::Bare})
                for (int32 Way = 0; Way < 4; ++Way)
                    Longest = FMath::Max(Longest, N::Line(FNightVisit{5, W, End, 5, 40, 13, true, Way != 0, Way > 1}).Len());
        }
        std::printf("        (longest summary line: %d letters)\n", Longest);
        CHECK(Named && Short && Hinted, "Twelve odd guests, each with a name of their own, an entry of two short lines and a hint");
        CHECK(Longest <= 80, "Every way a visit can end fits one line of the day's summary");
        CHECK(N::Caller(N::Count - 1).Need == ENightNeed::Party, "The party's last guest is the last entry, which the rules count on");
    }
    {
        // The clerk keeping the last clean room back.
        FEvening E(true, 2);
        R& D = E.M.Desk;
        FDeskClerk Clerk;
        Clerk.Hire();
        Clerk.Saving = true;
        D.Caller = D.Vip = INDEX_NONE;
        const bool Walkin = D.Customer() != INDEX_NONE && D.Customer() < R::Count;
        CHECK(Walkin && !Clerk.Saves(D, E.M.Rooms), "With two or more clean rooms the clerk keeps nothing back");
        int32 Left = 0;
        for (int32 I = 1; I < D.Rooms(); ++I)
            if (I != 2) { E.M.Rooms[I].Occupy(); D.Stays[I] = {I, 65, D.Day, 79}; }
            else ++Left;
        CHECK(Left == 1 && Clerk.Saves(D, E.M.Rooms), "With one clean room left and a guest staying, it is kept for 3 AM");
        bool Sold = false;
        for (int32 T = 0; T < 60; ++T) Sold |= Clerk.Work(1, D, E.M.Rooms, INDEX_NONE, true).Job == EClerkJob::CheckIn;
        CHECK(!Sold && Clerk.State == EClerkState::Stuck && Clerk.Hold == EClerkHold::Saved && !Clerk.NeedsDecision() && Clerk.Status(D, E.M.Rooms, INDEX_NONE).Contains(TEXT("3 AM")),
            "The clerk says what they are doing and doesn't call the owner over");
        for (int32 I = 0; I < D.Rooms(); ++I) if (I != 2) D.Stays[I].Visitor = INDEX_NONE;
        CHECK(!Clerk.Saves(D, E.M.Rooms), "With nobody staying the room is sold, so a night can always be ended");
        D.Stays[0] = {0, 65, D.Day, 79};
        D.Caller = R::Count;
        CHECK(D.Customer() != R::Count || !Clerk.Saves(D, E.M.Rooms), "A regular is never kept waiting for it");
        Clerk.Saving = false;
        D.Caller = INDEX_NONE;
        CHECK(!Clerk.Saves(D, E.M.Rooms), "Switched off, the clerk sells every clean room");
    }
    {
        // A suite whose visitor is still to come is sold last, whoever is at the counter.
        bool Kept = true, Sells = true;
        for (int32 S = 0; S < Suite::Count; ++S)
            for (int32 Day = 0; Day < 12; ++Day)
            {
                FEvening E(true, 20 + Day, true);
                R& D = E.M.Desk;
                D.Books.Record(1, ELedger::RoomPayment, 60000);
                E.M.Themes.Rooms[3 + S] = RoomTheme::FirstSuite + S;
                D.Caller = D.Vip = INDEX_NONE;
                for (int32 I = 0; I < D.Rooms(); ++I) D.Stays[I].Visitor = INDEX_NONE;
                FDeskClerk Clerk;
                Clerk.Hire();
                Clerk.Saving = true;
                int32 Sold = 0;
                for (int32 T = 0; T < 400; ++T)
                {
                    Clerk.Keep = E.Late.Keeps(D, E.M.Rooms, E.M.Themes);
                    const FClerkTask Task = Clerk.Work(1, D, E.M.Rooms, INDEX_NONE, true, &E.M.Book, &E.M.Themes);
                    if (Task.Job != EClerkJob::CheckIn) continue;
                    // Only when nothing else would do for this guest.
                    if (Task.Room == 3 + S) Kept &= FDeskClerk::BestRoom(D, E.M.Rooms, INDEX_NONE, &E.M.Book, &E.M.Themes, 3 + S) == INDEX_NONE;
                    Sold += FDeskClerk::Do(Task, D, E.M.Rooms, &E.M.Book);
                }
                Sells &= Sold > 0;
                for (int32 W = 0; W < N::Count; ++W) E.Late.Since[W] = 5;
                Kept &= E.Late.Keeps(D, E.M.Rooms, E.M.Themes) == INDEX_NONE;
            }
        CHECK(Kept && Sells, "The clerk sells every other room before a suite whose visitor isn't in the log yet, and once they are, no room in particular");
    }
    {
        // Hiring, pay and going home, like the others.
        R Desk;
        Desk.Books.Record(1, ELedger::RoomPayment, 400);
        CHECK(!N::Offered(Desk) && N::Wage == 25 && FString(Crew::Name(Crew::Auditor)) == "night auditor", "The auditor costs $25 a night and is not offered to an owner alone");
        for (int32 J = 0; J <= Crew::Runner; ++J) Desk.Employ(J);
        CHECK(N::Offered(Desk) && Desk.Employ(Crew::Auditor) && Desk.WagesDue == 165, "With the stock runner on staff they can be hired, and today's wage is kept back");
        FRoomTurnover Rooms[R::MaxRooms];
        Desk.CheckIn(0, Rooms[0]);
        Desk.Books.Cash = R::NightlyCost + 140 + 10;
        CHECK(Desk.EndDay() && Desk.WalkedOut == 1 << Crew::Auditor && !Desk.Employs(Crew::Auditor) && Desk.AuditorBackPay == 15 && !Desk.RunnerBackPay && !Desk.BackPay && !Desk.HandymanBackPay,
            "An auditor the till can't pay in full takes what there is and goes home, owed the rest separately");
        Desk.Collect(0, Rooms[0]);
        Desk.Books.Record(Desk.Day, ELedger::RoomPayment, 500);
        const int32 Cash = Desk.Books.Cash;
        CHECK(Desk.BackPayOf(Crew::Auditor) == 15 && Desk.Employ(Crew::Auditor) && Desk.Books.Cash == Cash - 15 && !Desk.AuditorBackPay, "Hiring them back settles it");
    }
    {
        FEvening E(true);
        E.Find(true);
        const int32 Cash = E.M.Desk.Books.Cash, Night = E.M.Desk.Day, Stars = E.M.Desk.Rating();
        FEvening Again = E;
        CHECK(E.Close() && E.Late.Last.End == ENightEnd::LetIn && E.Late.Last.Night == Night && E.Late.Entries() == 1, "With the auditor on, a late guest gets a clean room and an entry in the log");
        const int32 Room = E.Late.Last.Room;
        CHECK(Room > 0 && E.M.Desk.Stays[Room].Visitor == INDEX_NONE && E.M.Rooms[Room].State() == ERoomState::Dirty && !(E.M.Rooms[Room].Left() & ~Chore::Full) && E.M.Rooms[Room].Left(),
            "They are gone by morning and leave the room to be cleaned");
        CHECK(E.M.Desk.Books.DayTotal(Night, ELedger::NightDesk) == E.Late.Last.Paid && E.Late.Last.Paid == (E.Late.Last.Story ? 20 : 40) &&
            E.M.Desk.Books.Closing(Night) == Cash - R::NightlyCost - R::Wages(E.M.Desk.OnBooks) + E.Late.Last.Paid, "They pay the night rate, or half for a good story, on the day that closed");
        CHECK(E.M.Desk.Rating() == Stars && E.M.Desk.Receipts.Num() == Again.M.Desk.Receipts.Num(), "No review, so never a star lost");
        const FString Said = E.Late.Summary(Night);
        const int32 After = E.M.Desk.Books.Cash;
        CHECK(!Said.IsEmpty() && E.Late.Summary(Night - 1).IsEmpty() && !E.Late.News().IsEmpty() && !E.Late.Close(E.View()) && !E.Late.Close(E.View()) && E.M.Desk.Books.Cash == After && E.Late.Summary(Night) == Said,
            "The summary has one line about it, and settling the night again does nothing");
        Again.M.Desk.Books.Spend(Night, ELedger::Supplies, 40);
        CHECK(Again.Close() && Again.Late.Last.Who == E.Late.Last.Who && Again.Late.Last.Room == Room && Again.Late.Last.Paid == E.Late.Last.Paid,
            "Going back to that evening and spending the money differently brings the same guest");

        FMotelSnapshot Before, Loaded;
        Before.Desk = E.M.Desk;
        for (int32 I = 0; I < R::MaxRooms; ++I) Before.Rooms[I] = E.M.Rooms[I];
        Before.Night = E.Late;
        Before.Desk.AuditorBackPay = 7;
        const FString Text = Before.Write();
        CHECK(Loaded.Read(Text) && Loaded.Night.Summary(Night) == Said && Loaded.Night.Entries() == 1 && Loaded.Desk.Employs(Crew::Auditor) &&
            Loaded.Desk.AuditorBackPay == 7 && Loaded.Desk.Books.Cash == After && Loaded.Rooms[Room].State() == ERoomState::Dirty, "A save keeps the log, the latest visit, the auditor and the money");
        const FNightView Twice{Loaded.Desk, Loaded.Rooms, Loaded.Regulars, Loaded.Themes, Loaded.Vending, E.Units};
        CHECK(!Loaded.Night.Close(Twice) && Loaded.Desk.Books.Cash == After, "Loading that morning never settles its night a second time");
        CHECK(Loaded.Read(TEXT("version=1\nday=60\ncrew=15\nworked=15\nhired=1\n")) && !Loaded.Night.Entries() && Loaded.Night.Settled == 59 && !Loaded.Desk.Employs(Crew::Auditor) &&
            !Loaded.Night.Started(Loaded.Desk), "A motel from before the night desk starts with a blank log and no book on the desk");
        CHECK(Loaded.Read(TEXT("version=1\nday=6\nnight.3.since=900\nnight.4.visits=7\nnight.who=44\nnight.end=1\nnight.last=99\nnight.settled=88\nnight.droveon=-5\n")) && Loaded.Night.Since[3] == 5 &&
            !Loaded.Night.Visits[4] && Loaded.Night.Settled == 5 && !Loaded.Night.DroveOn && Loaded.Night.Last.Who < N::Count, "A damaged log is held to nights that have happened");
    }
    {
        FEvening Quiet(true);
        Quiet.Find(false);
        CHECK(!Quiet.Close() && Quiet.Late.Settled == Quiet.M.Desk.Day - 1 && !Quiet.Late.Entries() && !Quiet.M.Desk.Books.Total(ELedger::NightDesk), "Most nights nobody comes");
        FEvening Early(true, 1);
        bool Calm = true;
        for (int32 Night = 0; Night < N::FirstNight; ++Night) Calm &= !Early.Late.Coming(Early.M.Desk, Night, false, false);
        CHECK(Calm, "Nobody comes on a new motel's first three nights");

        FEvening Sleeps(false);
        Sleeps.Find(true, false);
        const int32 Cash = Sleeps.M.Desk.Books.Cash;
        CHECK(Sleeps.Close() && Sleeps.Late.Last.End == ENightEnd::Slept && Sleeps.Late.DroveOn == 1 && !Sleeps.Late.Entries() && Sleeps.M.Desk.Books.Cash == Cash - R::NightlyCost &&
            Sleeps.M.Rooms[1].Available() && Sleeps.M.Rooms[3].Available() && !Sleeps.Late.Summary(Sleeps.M.Desk.Day - 1).Contains(N::Caller(Sleeps.Late.Last.Who).Name) && Sleeps.Late.News().IsEmpty(),
            "Without an auditor the owner sleeps through it: the summary says what drove on, not who, and no room is touched");
        FEvening Hears(false);
        Hears.Find(true, true);
        CHECK(Hears.Close() && Hears.Late.Last.End == ENightEnd::LetIn && !Hears.Late.Last.Story && Hears.M.Rooms[Hears.Late.Last.Room].Left() == N::SmallMess && Hears.Late.Summary(Hears.M.Desk.Day - 1).Contains("slippers"),
            "Now and then the owner hears the bell, and cleaning alone means only a bed and towels");
        FEvening Unseen(false);
        Unseen.Find(true, true);
        for (int32 I = 1; I < R::FirstRooms; ++I) Unseen.M.Rooms[I].Restore(int32(ERoomState::Dirty), Chore::Full);
        CHECK(!Unseen.Close() && !Unseen.Late.DroveOn, "With no clean room and no auditor nobody ever knows");
        FEvening Full(true);
        Full.Find(true);
        for (int32 I = 1; I < R::FirstRooms; ++I) Full.M.Rooms[I].Restore(int32(ERoomState::Dirty), Chore::Full);
        CHECK(Full.Close() && Full.Late.Last.End == ENightEnd::Full && Full.Late.DroveOn == 1 && !Full.M.Desk.Books.Total(ELedger::NightDesk), "The auditor reports who found no clean room");
        FEvening Bare(true);
        Bare.Find(true);
        Bare.Units[2] = 0;
        CHECK(Bare.Close() && Bare.Late.Last.End == ENightEnd::Bare && Bare.M.Rooms[1].Available(), "A room that couldn't be made ready again is never given away");
        FEvening Unpaid(true);
        Unpaid.Find(true, false);
        Unpaid.M.Desk.Books.Spend(Unpaid.M.Desk.Day, ELedger::Upgrades, Unpaid.M.Desk.Books.Cash - 60);
        CHECK(Unpaid.Close() && Unpaid.Late.Last.End == ENightEnd::Slept && !Unpaid.M.Desk.Employs(Crew::Auditor), "An auditor who went home unpaid isn't there at 3 AM");
    }
    {
        // Rooms somebody due by name wants. Dale: 104. Vern: anywhere new. Dot: any. Lorenzo: the far one. And two at once.
        bool Kept = true, Told = true, Spared = true;
        for (int32 Regular = -1; Regular < FRegulars::Count; ++Regular)
            for (int32 Star = -1; Star < FVips::Count; ++Star)
                for (int32 Open = 0; Open < 1 << 5; ++Open)
                {
                    FEvening E(true, 30, true);
                    E.M.Theme(2);
                    E.M.Book.Memory[FRegulars::Vern].Rooms = 0b001011;
                    E.M.Book.Memory[FRegulars::Vern].Visits = 3;
                    E.Find(true);
                    for (int32 I = 1; I < R::MaxRooms; ++I) if (!((Open >> (I - 1)) & 1)) E.M.Rooms[I].Restore(int32(ERoomState::Dirty), Chore::Full);
                    E.M.Desk.EndDay();
                    if (Regular >= 0) E.M.Desk.Caller = FRegulars::Visitor(Regular);
                    if (Star >= 0) E.M.Desk.Vip = FVips::Visitor(Star);
                    auto Suits = [&](int32 Who, bool Vip)
                    {
                        int32 Good = 0;
                        for (int32 I = 0; I < R::MaxRooms; ++I)
                            Good += E.M.Rooms[I].Available() && (Vip ? FVips::Grants(E.M.Desk, Who, I, E.M.Desk.Lowest(I)) : E.M.Book.Grants(E.M.Desk, Who, I, E.M.Desk.Lowest(I)));
                        return Good;
                    };
                    const int32 Due = int32(Regular >= 0) + int32(Star >= 0), CleanWas = N::Clean(E.View());
                    const int32 RegularWas = Regular >= 0 ? Suits(Regular, false) : 0, StarWas = Star >= 0 ? Suits(Star, true) : 0;
                    const bool Any = E.Late.Close(E.View());
                    const bool In = Any && E.Late.Last.End == ENightEnd::LetIn;
                    // Anyone who takes any room only waits for one to be cleaned.
                    if (In) Kept &= N::Clean(E.View()) > 0 || N::Restocked(E.Units, E.M.Rooms[E.Late.Last.Room].Left());
                    // A wish for some rooms only loses none of them.
                    if (Regular == FRegulars::Dale || Regular == FRegulars::Vern) Kept &= Suits(Regular, false) == RegularWas;
                    if (Star >= 0 && (FVips::Card(Star).Wish == EVipWish::FarRoom || FVips::Card(Star).Wish == EVipWish::Themed || FVips::Card(Star).Wish == EVipWish::Quiet)) Kept &= Suits(Star, true) == StarWas;
                    if (Any && !In && CleanWas) Told &= E.Late.Last.End == ENightEnd::Kept && E.Late.Last.For != INDEX_NONE;
                    if (!Due && CleanWas) Spared &= In;
                }
        CHECK(Kept, "Whoever is due by name keeps every room that grants their wish, and one can always be made ready for them");
        CHECK(Told && Spared, "When that leaves none, the line says whose room it is; with nobody due any clean room will do");
        FEvening Eve(true);
        Eve.PartyNext = true;
        bool None = true;
        for (int32 Night = 4; Night < 200; ++Night) None &= !Eve.Late.Coming(Eve.M.Desk, Night, false, true);
        CHECK(None, "Nobody comes the night before a weekend event, which wants its rooms clean");
        FEvening Party(true);
        Party.Party = true;
        CHECK(Party.Close() && Party.Late.Last.Who == N::Count - 1 && Party.Late.Logged(N::Count - 1), "The night of an event brings its last guest");
    }
    {
        // Who can come: each needs what their hint says, and a suite's fan only ever takes that suite.
        bool Fair = true, Suited = true, Plain = true;
        for (int32 Setup = 0; Setup < 8; ++Setup)
        {
            FEvening E(true, 10, true);
            E.M.Desk.Books.Record(1, ELedger::RoomPayment, 60000);
            if (Setup & 1) { E.M.Corner.Owned |= 1 << Machine::Ice; E.M.Desk.Works |= 1 << SiteWork::Sign; }
            if (Setup & 2) for (int32 S = 0; S < Suite::Count; ++S) E.M.Themes.Rooms[3 + S] = RoomTheme::FirstSuite + S;
            if (Setup & 4) E.M.Desk.Works |= 1 << SiteWork::Donut;
            for (int32 Night = 0; Night < 150; ++Night)
            {
                const int32 Was = E.Late.Last.Who;
                if (E.Close() && E.Late.Last.End == ENightEnd::LetIn)
                {
                    const FNightCaller& C = N::Caller(E.Late.Last.Who);
                    const int32 Here = E.M.Themes.SuiteIn(E.Late.Last.Room);
                    Fair &= E.Late.Last.Who != Was && (C.Need != ENightNeed::Ice || (Setup & 1)) && (C.Need != ENightNeed::Neon || (Setup & 1)) && (C.Need != ENightNeed::Donut || (Setup & 4)) && C.Need != ENightNeed::Party;
                    Suited &= C.Need != ENightNeed::Suite || Here == C.Which;
                    Plain &= C.Need == ENightNeed::Suite || Here == Suite::None;
                }
                E.NextEvening();
            }
            const int32 Want = 5 + (Setup & 1 ? 2 : 0) + (Setup & 2 ? 3 : 0) + (Setup & 4 ? 1 : 0);
            Fair &= E.Late.Entries() == Want;
        }
        CHECK(Fair, "In 150 nights everyone the motel can draw has come, nobody else has, and never the same one twice running");
        CHECK(Suited && Plain, "The cow sleeps in the cowboy suite or not at all, and the others leave the suites free");
    }
    {
        // How long the log takes a grown motel that always keeps a room, with an event every tenth day.
        int32 Sum = 0, Slowest = 0, Paid = 0, Nights = 0, Pay = 0;
        for (int32 Run = 0; Run < 40; ++Run)
        {
            FEvening E(true, 20 + Run, true);
            E.M.Desk.Books.Record(1, ELedger::RoomPayment, 200000 + Run * 7);
            E.M.Corner.Owned |= 1 << Machine::Ice;
            E.M.Desk.Works = 7;
            for (int32 S = 0; S < Suite::Count; ++S) E.M.Themes.Rooms[3 + S] = RoomTheme::FirstSuite + S;
            int32 Took = 0;
            while (!E.Late.Complete() && Took < 600)
            {
                E.Party = Took % 10 == 9;
                E.PartyNext = Took % 10 == 8;
                E.Close();
                E.NextEvening();
                ++Took;
            }
            Sum += Took;
            Slowest = FMath::Max(Slowest, Took);
            Nights += Took;
            Paid += E.M.Desk.Books.Total(ELedger::NightDesk);
            Pay += Took * N::Wage;
        }
        std::printf("        (a grown motel that always keeps a room fills the log in %d nights on average, %d at most; late guests pay %d%% of the auditor's wages)\n", Sum / 40, Slowest, Paid * 100 / Pay);
        CHECK(Slowest < 150 && Sum / 40 >= 30, "The log takes a grown motel at least a month and never a hundred and fifty nights");
        CHECK(Paid < Pay, "Late guests never pay for the auditor, so nobody gets rich at 3 AM");
    }
    {
        // An owner alone with the cheapest room, a case at a time, for two years. The bell never leaves them stuck.
        bool Alive = true;
        int32 Came = 0;
        for (int32 Run = 0; Run < 12; ++Run)
        {
            FEvening E(false, 4 + Run);
            for (int32 I = 1; I < R::FirstRooms; ++I) E.M.Rooms[I].Restore(int32(ERoomState::Dirty), Chore::Full);
            E.M.Desk.Books.Record(1, ELedger::Supplies, -E.M.Desk.Books.Cash);
            E.Units[0] = E.Units[1] = E.Units[2] = 1;
            for (int32 Night = 0; Night < 700 && Alive; ++Night)
            {
                Came += E.Close() && E.Late.Last.End == ENightEnd::LetIn;
                R& D = E.M.Desk;
                D.Report = 0;
                D.Caller = D.Vip = INDEX_NONE;
                while (D.Due() != INDEX_NONE) D.Collect(D.Due(), E.M.Rooms[D.Due()]);
                // Two rooms a day: one to sell and, some days, one to spare.
                for (int32 K = 0, Done = 0; K < R::FirstRooms && Done < 2; ++K)
                {
                    FRoomTurnover& Room = E.M.Rooms[K];
                    if (Room.State() != ERoomState::Dirty) continue;
                    for (int32 P = 0; P < 3; ++P) if (Room.Needs(FSupplyRescue::ChoreOf(P)) && !E.Units[P] && D.Buy(ELedger::Supplies, FSupplier::Price(P))) E.Units[P] += FSupplyStock::Limit;
                    bool Can = true;
                    for (int32 P = 0; P < 3; ++P) Can &= !Room.Needs(FSupplyRescue::ChoreOf(P)) || E.Units[P] > 0;
                    if (!Can) continue;
                    for (int32 P = 0; P < 3; ++P) E.Units[P] -= Room.Needs(FSupplyRescue::ChoreOf(P));
                    CleanAndInspect(Room);
                    ++Done;
                }
                int32 Sold = INDEX_NONE;
                for (int32 I = 0; I < R::FirstRooms && Sold == INDEX_NONE; ++I) if (E.M.Rooms[I].Available()) Sold = I;
                Alive &= Sold != INDEX_NONE && D.Books.Cash >= 0;
                if (!Alive) break;
                E.M.Rooms[Sold].Occupy();
                D.Stays[Sold] = {0, R::MinRate, D.Day, 79};
            }
        }
        CHECK(Alive && Came > 100, "Twelve owners alone, a case of anything at a time, sell a room every night for 700 nights with the bell ringing");
    }
    {
        FSupplier Shop;
        Shop.StaffPage = true;
        bool Turns = !Shop.RunnerPage && !Shop.AuditorPage;
        Shop.NextStaffSheet();
        Turns &= Shop.RunnerPage && !Shop.AuditorPage;
        Shop.NextStaffSheet();
        Turns &= !Shop.RunnerPage && Shop.AuditorPage && Shop.Button({FSupplier::BuyX, FSupplier::UpgradeTop}) == FSupplier::AuditorButton &&
            Shop.Button({FSupplier::BuyX, FSupplier::UpgradeTop + FSupplier::UpgradeStep}) == FSupplier::AuditorHold && Shop.Button({FSupplier::BuyX, FSupplier::UpgradeTop + 2 * FSupplier::UpgradeStep}) == INDEX_NONE && Shop.Button({FSupplier::RunnerTabX, FSupplier::RunnerTabY}) == FSupplier::RunnerTab;
        Shop.NextStaffSheet();
        CHECK(Turns && !Shop.RunnerPage && !Shop.AuditorPage && FSupplier::StaffButtonOf(Crew::Auditor) == FSupplier::AuditorButton, "One button turns the Staff page to the runner's sheet, the auditor's and back");
    }
}
