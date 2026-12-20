// Cloud logic checks for regulars (Source/LastStopMotel/Regulars.h). Included by LogicChecks.cpp, which
// supplies CHECK, Section and CleanAndInspect. A failure's line number is a line of this file.

namespace RegularSim
{
    struct FMotel
    {
        FReception Desk;
        FRoomTurnover Rooms[4];
        FRegulars Book;
        FVending Corner;
        int32 Seen[FRegulars::Count] = {0, 0, 0};

        void Checkouts()
        {
            while (Desk.Due() != INDEX_NONE)
            {
                const int32 I = Desk.Due();
                if (!Book.Collect(Desk, I, Rooms[I])) break;
            }
            for (FRoomTurnover& Room : Rooms)
                if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
        }
        // Ends the night the way the desk does: machines, bills, then whoever is due in the morning.
        bool Night()
        {
            if (!Corner.CloseNight(Desk)) return false;
            Book.Morning(Desk);
            return true;
        }
        // The room that grants the waiting regular's wish at today's rates, or the first free one.
        int32 BestRoom() const
        {
            const int32 R = FRegulars::Waiting(Desk);
            int32 Free = INDEX_NONE;
            for (int32 I = 0; I < 4; ++I)
            {
                if (!Rooms[I].Available()) continue;
                if (Free == INDEX_NONE) Free = I;
                if (R != INDEX_NONE && Book.Grants(Desk, R, I, Desk.Price(I))) return I;
            }
            return Free;
        }
        // Runs whole days until this regular is at the counter. Other regulars who turn up first are
        // given what they want. Returns false if they never come.
        bool Until(int32 Wanted)
        {
            for (int32 Guard = 0; Guard < 60; ++Guard)
            {
                Checkouts();
                if (FRegulars::Waiting(Desk) == Wanted) return true;
                const int32 Room = BestRoom();
                if (Room == INDEX_NONE || !Book.CheckIn(Desk, Room, Rooms[Room]) || !Night()) return false;
            }
            return false;
        }
        // Checks the waiting guest into a room, ends the night and collects the bill.
        bool Stay(int32 Room)
        {
            return Book.CheckIn(Desk, Room, Rooms[Room]) && Night() && Book.Collect(Desk, Room, Rooms[Room]);
        }
    };
}

static void RegularChecks()
{
    using RegularSim::FMotel;
    using G = FRegulars;
    Section("Regulars");

    bool Table = FReception::Everyone == FReception::Count + G::Count && G::Count == 3;
    for (int32 I = 0; I < FReception::Everyone; ++I)
    {
        const FTraveler& T = FReception::Profile(I);
        Table &= T.Name && *T.Name && T.Request && *T.Request && T.Budget >= FReception::Rate(0);
        // Only regulars have a wish to miss.
        Table &= (G::Of(I) != INDEX_NONE) == (T.Gripe != nullptr);
        Table &= FVending::Habit(I).Wants >= 0 && FVending::Habit(I).MostPrice >= FVending::LowestPrice;
    }
    CHECK(Table && G::Of(0) == INDEX_NONE && G::Of(G::Visitor(G::Dot)) == G::Dot && G::Of(FReception::Everyone) == INDEX_NONE,
        "The guest table has six walk-ins and three regulars, each regular with a wish and a habit at the machines");

    // The first days are the same with or without regulars.
    {
        FMotel With;
        FReception Plain;
        FRoomTurnover Doors[4];
        bool Same = true;
        for (int32 Day = 1; Day < G::FirstDay(0); ++Day)
        {
            With.Checkouts();
            while (Plain.Due() != INDEX_NONE) { const int32 I = Plain.Due(); Plain.Collect(I, Doors[I]); }
            for (FRoomTurnover& Door : Doors) if (Door.State() == ERoomState::Dirty) CleanAndInspect(Door);
            Same &= With.Desk.Caller == INDEX_NONE && FRegulars::Waiting(With.Desk) == INDEX_NONE;
            for (int32 I = 0; I < 4; ++I)
            {
                Same &= With.Desk.Customer() == Plain.Customer();
                Same &= With.Book.CheckIn(With.Desk, I, With.Rooms[I]) == Plain.CheckIn(I, Doors[I]);
            }
            Same &= With.Night() && Plain.EndDay();
        }
        Same &= With.Desk.Receipts.Num() == Plain.Receipts.Num() && With.Desk.Books.Cash == Plain.Books.Cash;
        CHECK(Same && With.Desk.Day == G::FirstDay(0), "Before the first regular's day, the motel runs exactly as it did without them");
        CHECK(With.Desk.Caller == G::Visitor(G::Dale) && With.Book.News.Num() == 1 && With.Book.News[0].Contains("Dale Pruitt"),
            "On day 6 Dale is in the lot and a notice says so");
    }

    // Dale and Room 104.
    {
        FMotel M;
        CHECK(M.Until(G::Dale) && M.Desk.Customer() == G::Visitor(G::Dale) && M.Desk.Day == G::FirstDay(G::Dale),
            "A regular who is back goes to the front of the day's walk-ins");
        const int32 NextWalkIn = M.Desk.Next;
        CHECK(M.Book.Advice(M.Desk, 3).Contains("Dale's room") && M.Book.Advice(M.Desk, 0) == FString("Dale wants Room 104, not this one. Expect to lose 1 star.") &&
            M.Book.DeskAdvice(M.Desk, 0) == M.Book.Advice(M.Desk, 0), "The desk says which room Dale wants before you choose");
        M.Desk.Prices[0] = M.Desk.WillPay(G::Visitor(G::Dale)) + 10;
        CHECK(M.Book.Advice(M.Desk, 0) == FString("Dale wants Room 104, not this one. $10 over. Expect to lose 2 stars."),
            "A missed wish and a high price are counted together in the desk's warning");
        M.Desk.Prices[0] = FReception::Rate(0);
        M.Desk.Prices[3] = M.Desk.WillPay(G::Visitor(G::Dale)) + 5;
        CHECK(M.Book.Advice(M.Desk, 3) == FString("Just what Dale wants. $5 over. Expect to lose 1 star."),
            "The right room at too high a price still says it is the right room");
        M.Desk.Prices[3] = FReception::Rate(3);
        M.Rooms[3].Occupy();
        M.Rooms[3].Checkout(Chore::Full);
        CHECK(M.Book.DirtyAdvice(M.Desk, 3).StartsWith("Clean this room first. Room 104: Dale's room") &&
            M.Book.RoomToReady(M.Desk, M.Rooms) == 3 && FHousekeeper::PickRoom(M.Rooms, 4, INDEX_NONE, FSupplyStock{}, 3) == 3,
            "While Room 104 still needs cleaning the desk says it is the one Dale wants, and the housekeeper does it first");
        M.Rooms[0].Occupy();
        M.Rooms[0].Checkout(Chore::Full);
        FSupplyStock Bare;
        for (int32 I = 0; I < 3; ++I) Bare.Rack[I] = Bare.Cases[I] = 0;
        FHousekeeper Keeper;
        Keeper.Hire();
        Keeper.Prefer = M.Book.RoomToReady(M.Desk, M.Rooms);
        FSupplyStock Full;
        Keeper.Work(1, M.Rooms, 4, Full, INDEX_NONE, 0, true);
        CHECK(FHousekeeper::PickRoom(M.Rooms, 4, INDEX_NONE, FSupplyStock{}, 3) == 3 && Keeper.Room == 3 &&
            FHousekeeper::PickRoom(M.Rooms, 4, INDEX_NONE, Bare, 3) == 3,
            "With Rooms 101 and 104 both dirty, the housekeeper starts Dale's 104, and waits there if supplies run out");
        CHECK(FHousekeeper::PickRoom(M.Rooms, 4, INDEX_NONE, FSupplyStock{}) == 0 && FHousekeeper::PickRoom(M.Rooms, 4, 3, FSupplyStock{}, 3) == 0,
            "Without a regular waiting, or with the owner already in that room, the housekeeper keeps the usual order");
        // The room is hurried from the moment Dale is due, even while last night's bills are still being collected.
        {
            FMotel Busy;
            bool Hurry = Busy.Until(G::Dale);
            Hurry &= Busy.Book.CheckIn(Busy.Desk, 3, Busy.Rooms[3]);
            Busy.Book.Memory[G::Vern].Due = Busy.Desk.Day + 1;
            Busy.Book.Memory[G::Vern].Rooms = 7;
            Hurry &= Busy.Night() && Busy.Desk.Due() == 3 && Busy.Desk.Caller == G::Visitor(G::Vern) && FRegulars::Waiting(Busy.Desk) == INDEX_NONE;
            Hurry &= Busy.Book.RoomToReady(Busy.Desk, Busy.Rooms) == INDEX_NONE;
            Hurry &= Busy.Book.Collect(Busy.Desk, 3, Busy.Rooms[3]) && Busy.Book.RoomToReady(Busy.Desk, Busy.Rooms) == 3;
            CHECK(Hurry, "The room a due regular needs is hurried as soon as it is dirty, and never while its guest is still in it");
        }
        CleanAndInspect(M.Rooms[0]);
        CleanAndInspect(M.Rooms[3]);
        CHECK(M.Book.RoomToReady(M.Desk, M.Rooms) == INDEX_NONE && M.Book.DirtyAdvice(FReception{}, 0) == FString("Finish cleaning and inspect this room first."),
            "Once a room that grants the wish is ready, nothing is hurried, and walk-ins get the usual line");
        CHECK(M.Book.Greeting(G::Dale).Contains("104") && M.Book.Memory[G::Dale].Visits == 0, "On his first visit Dale asks for 104");
        M.Book.News.Reset();
        CHECK(M.Stay(3) && M.Desk.Receipts.Last().Stars == 5 && !M.Desk.Receipts.Last().Snubbed && M.Desk.Receipts.Last().Visitor == G::Visitor(G::Dale),
            "Dale in Room 104 leaves five stars");
        const FRegularMemory& Dale = M.Book.Memory[G::Dale];
        CHECK(Dale.Visits == 1 && Dale.Kept == 1 && Dale.Fond == 1 && !Dale.Snubbed && Dale.Seated == 0 && Dale.Due == G::FirstDay(G::Dale) + G::Gap(1) && M.Desk.Day == G::FirstDay(G::Dale) + 1,
            "He remembers the good stay, grows fonder and plans his next visit");
        CHECK(M.Desk.Next == NextWalkIn && M.Desk.Caller == INDEX_NONE && M.Desk.Goodwill == 0,
            "A regular's stay leaves the walk-in rotation where it was");
        CHECK(M.Book.News.Num() == 1 && M.Book.News[0].StartsWith("Dale Pruitt: \"") && M.Book.News[0].Contains("truck"),
            "He says something on the way out");
        const int32 Back = Dale.Due;
        CHECK(M.Until(G::Dale) && M.Desk.Day == Back && M.Desk.Goodwill == G::FondDollars &&
            M.Desk.WillPay(G::Visitor(G::Dale)) == FReception::Profile(G::Visitor(G::Dale)).Budget + FReception::BudgetShift(M.Desk.Rating()) + G::FondDollars &&
            M.Desk.WillPay(0) == FReception::Profile(0).Budget + FReception::BudgetShift(M.Desk.Rating()),
            "He comes back on the day he planned, hoping to pay $3 more, and nobody else's budget changes");
        CHECK(M.Book.Greeting(G::Dale) == FString("104 again. The truck sleeps better."), "His second hello carries the joke on");
        // This time he gets Room 101.
        const int32 Rating = M.Desk.Rating();
        CHECK(M.Stay(0) && M.Desk.Receipts.Last().Stars == 4 && M.Desk.Receipts.Last().Snubbed &&
            FReception::Reasons(M.Desk.Receipts.Last()) == FString("Wanted Room 104") && M.Desk.Rating() <= Rating,
            "Dale in any other room takes a star off, and the review says he wanted Room 104");
        CHECK(Dale.Visits == 2 && Dale.Kept == 1 && Dale.Fond == 0 && Dale.Snubbed && Dale.Due == Back + G::Gap(0) &&
            M.Book.Greeting(G::Dale).Contains("last time"), "He remembers the missed wish and mentions it next time");
        // Two more nights in 104 pay the joke off.
        M.Book.News.Reset();
        bool Paid = M.Until(G::Dale) && M.Stay(3);
        bool Early = Dale.Kept == G::PayoffVisits - 1;
        for (const FString& Line : M.Book.News) Early &= !Line.Contains("RESERVED");
        M.Book.News.Reset();
        Paid &= M.Until(G::Dale) && M.Stay(3);
        bool Card = false;
        for (const FString& Line : M.Book.News) Card |= Line.Contains("RESERVED FOR DALE");
        CHECK(Paid && Early && Card && Dale.Kept == G::PayoffVisits && !Dale.Snubbed, "His third night in 104 pays the joke off with a notice, once");
        M.Book.News.Reset();
        Paid = M.Until(G::Dale) && M.Stay(3);
        Card = false;
        for (const FString& Line : M.Book.News) Card |= Line.Contains("RESERVED");
        CHECK(Paid && !Card && Dale.Fond == G::MaxFond && Dale.Due == M.Desk.Receipts.Last().Night + G::Gap(G::MaxFond) && FString(M.Book.Mood(G::Dale)) == FString(", OLD FRIEND") && FString(", OLD FRIEND").Len() <= 13 && G::Gap(G::MaxFond) < G::Gap(0) && G::Gap(0) < G::Gap(-1),
            "A fond regular comes back sooner than a sore one, and fondness has a ceiling");
    }

    // A snub on top of an overcharge never takes a review below one star, and sore regulars still come back.
    {
        FMotel M;
        bool Ok = true;
        for (int32 N = 0; N < 5; ++N)
        {
            Ok &= M.Until(G::Dale);
            M.Desk.Prices[0] = FMath::Min(FReception::MaxRate, M.Desk.WillPay(G::Visitor(G::Dale)) + FReception::Stretch) / FReception::RateStep * FReception::RateStep;
            Ok &= !M.Desk.TooDear(0) && M.Stay(0) && M.Desk.Receipts.Last().Stars >= 1 && M.Desk.Receipts.Last().Snubbed;
            M.Desk.Prices[0] = FReception::Rate(0);
        }
        const FRegularMemory& Dale = M.Book.Memory[G::Dale];
        CHECK(Ok && Dale.Visits == 5 && Dale.Kept == 0 && Dale.Fond == G::MinFond && M.Book.Goodwill(G::Dale) == G::MinFond * G::FondDollars,
            "Treated badly five times, a regular still comes back, only less fond and hoping to pay less");
        CHECK(M.Until(G::Dale) && !M.Desk.TooDear(0) && !M.Desk.TooDear(3) && M.Stay(3) && Dale.Fond == G::MinFond + 1,
            "A sore regular still takes a room at its usual rate, and one good stay starts to mend things");
    }

    // Vern and the rooms he hasn't investigated.
    {
        FMotel M;
        const FRegularMemory& Vern = M.Book.Memory[G::Vern];
        bool Fresh = M.Until(G::Vern) && M.Desk.Day >= G::FirstDay(G::Vern);
        for (int32 I = 0; I < 4; ++I) Fresh &= M.Book.Grants(M.Desk, G::Vern, I, M.Desk.Price(I));
        CHECK(Fresh && M.Stay(1) && M.Desk.Receipts.Last().Stars == 5 && Vern.Rooms == 2, "On his first visit any room is new to Vern");
        CHECK(M.Until(G::Vern) && !M.Book.Grants(M.Desk, G::Vern, 1, M.Desk.Price(1)) && M.Book.Grants(M.Desk, G::Vern, 0, M.Desk.Price(0)) &&
            M.Book.Advice(M.Desk, 1).Contains("already investigated") && M.Book.Advice(M.Desk, 0).Contains("hasn't investigated") &&
            M.Book.RoomsLeft(M.Desk) == FString("101, 103, 104") && M.Book.Arrival(G::Vern, M.Desk).Contains("Still to investigate: 101, 103, 104."),
            "Next time the desk shows which rooms he has already investigated");
        CHECK(M.Stay(1) && M.Desk.Receipts.Last().Stars == 4 && FReception::Reasons(M.Desk.Receipts.Last()) == FString("Had already investigated that room") &&
            Vern.Rooms == 2 && Vern.Snubbed, "The same room again costs a star and adds nothing to his notes");
        M.Book.News.Reset();
        bool Rounds = true;
        for (int32 Room : {0, 2}) Rounds &= M.Until(G::Vern) && M.Stay(Room) && M.Desk.Receipts.Last().Stars == 5;
        bool Verdict = false;
        for (const FString& Line : M.Book.News) Verdict |= Line.Contains("MILDLY HAUNTED");
        CHECK(Rounds && !Verdict && Vern.Rooms == 7 && M.Book.Verdicts == 0, "Three rooms in, there is no verdict yet");
        Rounds = M.Until(G::Vern) && M.Stay(3);
        for (const FString& Line : M.Book.News) Verdict |= Line.Contains("MILDLY HAUNTED");
        CHECK(Rounds && Verdict && Vern.Rooms == 0 && M.Book.Verdicts == 1, "After the fourth room Vern gives his verdict and starts over");
        Fresh = M.Until(G::Vern);
        for (int32 I = 0; I < 4; ++I) Fresh &= M.Book.Grants(M.Desk, G::Vern, I, M.Desk.Price(I));
        CHECK(Fresh, "After a verdict every room is worth investigating again");
    }

    // Dot and her price book.
    {
        FMotel M;
        const FRegularMemory& Dot = M.Book.Memory[G::Dot];
        CHECK(M.Until(G::Dot) && M.Book.Grants(M.Desk, G::Dot, 0, 120) && M.Book.Advice(M.Desk, 0).Contains("write this price"),
            "On her first visit Dot has nothing in her book, so any price is fine by it");
        CHECK(M.Stay(1) && Dot.LastRate == FReception::Rate(1) && M.Desk.Receipts.Last().Stars == 5, "She writes down what she paid");
        CHECK(M.Until(G::Dot) && M.Book.Greeting(G::Dot) == FString("My book says $70 last time. Same again?") &&
            M.Book.Grants(M.Desk, G::Dot, 1, 70) && M.Book.Grants(M.Desk, G::Dot, 0, 65) && !M.Book.Grants(M.Desk, G::Dot, 2, 75),
            "Next time the same price or less keeps her happy, and a dollar more does not");
        CHECK(M.Book.Advice(M.Desk, 2) == FString("More than the $70 in Dot's book. Expect to lose 1 star.") &&
            M.Book.Advice(M.Desk, 1).Contains("No more than the $70"), "The desk compares each room's rate with her book");
        CHECK(M.Stay(2) && M.Desk.Receipts.Last().Stars == 4 && FReception::Reasons(M.Desk.Receipts.Last()) == FString("Paid more than the book said") &&
            Dot.LastRate == 75 && Dot.Snubbed, "Charging more costs a star, and the higher price goes in the book");
        CHECK(M.Until(G::Dot) && M.Book.Greeting(G::Dot).Contains("in red: $75") && M.Book.Grants(M.Desk, G::Dot, 2, 75),
            "The new price is what she expects from then on");
        // Wages raise the lowest rate the desk allows. Dot doesn't hold that against the owner.
        FMotel Staffed;
        bool Floor = Staffed.Until(G::Dot) && Staffed.Stay(0) && Staffed.Book.Memory[G::Dot].LastRate == 65 && Staffed.Until(G::Dot);
        Floor &= Staffed.Desk.Employ(Crew::Housekeeper);
        Floor &= Staffed.Desk.Lowest(0) > 65 && Staffed.Desk.Price(0) == Staffed.Desk.Lowest(0) &&
            Staffed.Book.Grants(Staffed.Desk, G::Dot, 0, Staffed.Desk.Price(0)) && !Staffed.Book.Grants(Staffed.Desk, G::Dot, 0, Staffed.Desk.Price(0) + 5) &&
            Staffed.Book.Advice(Staffed.Desk, 0) == FString("The lowest this room can go. Dot won't hold it against you.");
        Floor &= Staffed.Stay(0) && !Staffed.Desk.Receipts.Last().Snubbed && Staffed.Book.Memory[G::Dot].LastRate == Staffed.Desk.Receipts.Last().Amount;
        CHECK(Floor, "A room at the lowest rate the desk allows always satisfies her, the desk says so, and the book takes the new price");
    }

    // The wish is judged at check-in, so later changes at the desk don't rewrite it.
    {
        FMotel M;
        bool Ok = M.Until(G::Dot) && M.Stay(0) && M.Until(G::Dot);
        Ok &= M.Book.CheckIn(M.Desk, 0, M.Rooms[0]) && M.Book.Memory[G::Dot].Seated == 1;
        M.Desk.Prices[0] = 100;
        Ok &= M.Night() && M.Book.Collect(M.Desk, 0, M.Rooms[0]) && !M.Desk.Receipts.Last().Snubbed && M.Book.Memory[G::Dot].LastRate == 65;
        CHECK(Ok, "Raising a rate after a regular checked in doesn't change what they agreed to or how they remember it");
    }

    // The desk collects bills through room themes, then lets the regular remember the stay.
    {
        FMotel M;
        FRoomThemes Themes;
        bool Ok = M.Until(G::Dale) && M.Book.CheckIn(M.Desk, 0, M.Rooms[0]) && M.Night();
        const int32 Cash = M.Desk.Books.Cash;
        Ok &= Themes.Collect(M.Desk, 0, M.Rooms[0]) && !M.Desk.Receipts.Last().Snubbed;
        M.Book.Remember(M.Desk);
        Ok &= M.Desk.Receipts.Last().Snubbed && M.Desk.Receipts.Last().Stars == 4 && M.Book.Memory[G::Dale].Visits == 1 &&
            M.Desk.Books.Cash == Cash + M.Desk.Receipts.Last().Amount;
        const int32 News = M.Book.News.Num();
        M.Book.Remember(M.Desk);
        Ok &= M.Book.Memory[G::Dale].Visits == 1 && M.Desk.Receipts.Last().Stars == 4 && M.Book.News.Num() == News;
        for (int32 R = 0; R < G::Count; ++R) Ok &= FRoomThemes::Favourite(G::Visitor(R)) == RoomTheme::None;
        CHECK(Ok, "A bill collected through room themes is remembered once, and regulars have no favourite theme to muddle their wish");
    }

    // With the morning road report: the regular still comes first and both adjustments reach the budget.
    {
        bool First = true, Budget = true, After = true;
        int32 PayDays = 0, CrowdDays = 0;
        for (int32 Day = 1; Day <= 60; ++Day)
        {
            FReception Desk;
            Desk.Day = Day;
            PayDays += Desk.Road().Pay != 0;
            CrowdDays += Desk.Favored(Desk.Next) != Desk.Next;
            Desk.Caller = G::Visitor(G::Dale);
            Desk.Goodwill = 2 * G::FondDollars;
            First &= Desk.Customer() == Desk.Caller;
            Budget &= Desk.WillPay(Desk.Caller) == FReception::Profile(Desk.Caller).Budget + FReception::BudgetShift(Desk.Rating()) + Desk.Road().Pay + 2 * G::FondDollars &&
                Desk.WillPay(0) == FReception::Profile(0).Budget + FReception::BudgetShift(Desk.Rating()) + Desk.Road().Pay;
            const int32 Next = Desk.Next;
            FRoomTurnover Door;
            After &= Desk.CheckIn(3, Door) && Desk.Stays[3].Visitor == G::Visitor(G::Dale) && Desk.Next == Next && Desk.Caller == INDEX_NONE &&
                (Desk.Customer() == INDEX_NONE || Desk.Customer() == Desk.Favored(Next));
        }
        CHECK(PayDays > 0 && CrowdDays > 0 && First && Budget && After,
            "On any road report day a regular comes before the guest the news sends, hopes to pay with both the news and their fondness counted, and leaves the walk-in order alone");
    }

    // On a quiet-guests day, a regular in a quiet room leaves one fewer for the quiet guests the news sends.
    {
        int32 QuietDay = 0;
        for (int32 Day = 1; Day <= 200 && !QuietDay; ++Day)
            if (FRoadReport::For(Day).Crowd == ERoadCrowd::Quiet) QuietDay = Day;
        FReception Desk;
        FRoomTurnover Doors[4];
        Desk.Day = QuietDay;
        Desk.Caller = G::Visitor(G::Dale);
        bool Ok = QuietDay > 0 && Desk.CheckIn(3, Doors[3]) && Desk.Arrivals() >= 3;
        // One quiet room (103) is left, so one quiet guest comes, and after that nobody who needs quiet.
        Ok &= Desk.Customer() != INDEX_NONE && FReception::Profile(Desk.Customer()).Quiet && Desk.CheckIn(2, Doors[2]);
        Ok &= Desk.Customer() != INDEX_NONE && !FReception::Profile(Desk.Customer()).Quiet && Desk.CheckIn(0, Doors[0]) &&
            !FReception::Profile(Desk.Stays[0].Visitor).Quiet;
        CHECK(Ok, "With Dale in Room 104 on a quiet-guests day, only one quiet guest is sent, so nobody is left without a quiet room");
    }

    // On an ordinary day too: with Dale in Room 104 and a quiet guest in 103, the next quiet walk-in waits
    // for another day and a guest who doesn't mind the office comes instead.
    {
        int32 PlainDay = 0;
        for (int32 Day = 6; Day <= 200 && !PlainDay; ++Day)
            if (FRoadReport::For(Day).Ordinary()) PlainDay = Day;
        FReception Desk;
        FRoomTurnover Doors[4];
        Desk.Day = PlainDay;
        Desk.Caller = G::Visitor(G::Dale);
        Desk.Next = 1;
        bool Ok = PlainDay > 0 && Desk.Arrivals() == 4 && Desk.CheckIn(3, Doors[3]);
        // Ben wants quiet and takes Room 103, the last quiet room. Maya doesn't mind Room 101.
        Ok &= Desk.Customer() == 1 && FReception::Profile(1).Quiet && Desk.CheckIn(2, Doors[2]);
        Ok &= Desk.Customer() == 2 && !FReception::Profile(2).Quiet && Desk.CheckIn(0, Doors[0]);
        // Cal, who wants quiet, is next in the usual order, but no quiet room is left.
        const int32 Skipped = Desk.Next;
        Ok &= Skipped == 3 && FReception::Profile(Skipped).Quiet;
        const int32 Instead = Desk.Customer();
        Ok &= Instead != INDEX_NONE && Instead != Skipped && !FReception::Profile(Instead).Quiet && Desk.Advice(1) == FString("This room matches the request.");
        // Cal keeps his place and is first in line once a quiet room is free again.
        Ok = Ok && Desk.CheckIn(1, Doors[1]) && Desk.Next == Skipped && Desk.EndDay();
        while (Desk.Due() != INDEX_NONE)
        {
            const int32 I = Desk.Due();
            if (!Desk.Collect(I, Doors[I])) break;
        }
        Ok &= Desk.Receipts.Num() == 4;
        bool Stars = true;
        for (const FReceipt& Bill : Desk.Receipts) Stars &= !Bill.Noisy;
        // The next ordinary morning (the news may send someone else first on other days).
        while (!Desk.Road().Ordinary()) ++Desk.Day;
        Ok &= Stars && Desk.Next == Skipped && Desk.Customer() == Skipped;
        CHECK(Ok, "With the quiet rooms taken on an ordinary day, a quiet walk-in waits for another day, an easygoing guest comes instead, and nobody loses a star to noise");

        // With a quiet room free, or blackout curtains by the office, the usual order is untouched.
        FReception Free;
        Free.Day = PlainDay;
        Free.Next = 3;
        FRoomTurnover Door;
        bool Usual = Free.Customer() == 3 && Free.CheckIn(3, Door) && Free.Stays[3].Visitor == 3;
        FReception Curtains = Desk;
        Usual &= Curtains.Customer() == Skipped;
        for (int32 I = 0; I < 4; ++I) Curtains.Stays[I] = FStay{};
        Curtains.Stays[2].Visitor = 0;
        Curtains.Stays[3].Visitor = G::Visitor(G::Dale);
        Curtains.Stays[2].Night = Curtains.Stays[3].Night = Curtains.Day;
        Usual &= Curtains.Customer() != Skipped;
        Curtains.Refurbished = 1;
        Usual &= Curtains.Customer() == Skipped;
        // (June in 103 was the owner's choice, but with Dale in 104 the quiet guest was spared all the same.)
        // Quiet rooms the owner gave to easygoing walk-ins are the owner's lookout: the quiet guest still comes.
        Curtains.Refurbished = 0;
        Curtains.Stays[3].Visitor = 2;
        Usual &= Curtains.Customer() == Skipped && Curtains.Advice(1).Contains("hears the office");
        CHECK(Usual, "A quiet walk-in keeps their turn when a quiet room is free, a room by the office has curtains, or no regular took the quiet room");
    }

    // One regular a day, never one who is still in a room.
    {
        FMotel M;
        for (int32 R = 0; R < G::Count; ++R) M.Book.Memory[R].Due = 2;
        bool Ok = M.Book.CheckIn(M.Desk, 0, M.Rooms[0]) && M.Night() && M.Desk.Caller == G::Visitor(G::Dale);
        M.Checkouts();
        Ok &= M.Book.CheckIn(M.Desk, 3, M.Rooms[3]) && M.Desk.Customer() == M.Desk.Next && M.Desk.Customer() < FReception::Count && M.Desk.Walkins == 1;
        Ok &= M.Night() && M.Desk.Caller == G::Visitor(G::Vern) && M.Book.Memory[G::Dale].Seated == 1;
        CHECK(Ok, "When several regulars are due, one comes each day, and a regular still in a room is not called again");
        M.Checkouts();
        Ok = M.Desk.Customer() == G::Visitor(G::Vern);
        // A poor rating means one walk-in a day: the regular is that one.
        FReception Poor = M.Desk;
        for (int32 N = 0; N < FReception::ReviewWindow; ++N) Poor.Receipts.Add({0, 0, 65, 1, 1});
        Ok &= Poor.Arrivals() == 1 && Poor.Customer() == G::Visitor(G::Vern) && !Poor.TooDear(0);
        FRoomTurnover Door;
        Ok &= Poor.CheckIn(0, Door) && Poor.Customer() == INDEX_NONE;
        CHECK(Ok, "A regular counts as one of the day's walk-ins, and takes a room even at a badly rated motel");
    }

    // Saving and loading.
    {
        FMotel M;
        bool Ok = M.Until(G::Dale) && M.Stay(0) && M.Until(G::Vern) && M.Stay(2) && M.Until(G::Dot) && M.Stay(1) && M.Until(G::Dale);
        Ok &= M.Book.CheckIn(M.Desk, 1, M.Rooms[1]);
        M.Book.Memory[G::Vern].Due = M.Desk.Day + 1;
        Ok &= M.Night() && M.Desk.Caller == G::Visitor(G::Vern);
        FMotelSnapshot Snap, Loaded;
        Snap.Desk = M.Desk;
        for (int32 I = 0; I < 4; ++I) Snap.Rooms[I] = M.Rooms[I];
        Snap.Regulars = M.Book;
        Ok &= Loaded.Read(Snap.Write());
        bool Same = Loaded.Desk.Caller == M.Desk.Caller && Loaded.Desk.Goodwill == M.Desk.Goodwill && Loaded.Regulars.Verdicts == M.Book.Verdicts &&
            Loaded.Desk.Stays[1].Visitor == G::Visitor(G::Dale) && Loaded.Regulars.News.Num() == 1 && Loaded.Regulars.News[0] == M.Book.Arrival(G::Vern, M.Desk);
        for (int32 R = 0; R < G::Count; ++R)
        {
            const FRegularMemory& A = M.Book.Memory[R];
            const FRegularMemory& B = Loaded.Regulars.Memory[R];
            Same &= A.Visits == B.Visits && A.Kept == B.Kept && A.Fond == B.Fond && A.Due == B.Due && A.LastRate == B.LastRate &&
                A.Rooms == B.Rooms && A.Seated == B.Seated && A.Snubbed == B.Snubbed;
        }
        bool Reviews = Loaded.Desk.Receipts.Num() == M.Desk.Receipts.Num();
        for (int32 I = 0; Reviews && I < M.Desk.Receipts.Num(); ++I)
            Reviews &= Loaded.Desk.Receipts[I].Visitor == M.Desk.Receipts[I].Visitor && Loaded.Desk.Receipts[I].Snubbed == M.Desk.Receipts[I].Snubbed &&
                FReception::Reasons(Loaded.Desk.Receipts[I]) == FReception::Reasons(M.Desk.Receipts[I]);
        CHECK(Ok && Same && M.Book.Memory[G::Dale].Snubbed && M.Book.Memory[G::Dale].Seated == 2 && Loaded.Regulars.Memory[G::Dale].Seated == 2 && M.Book.Memory[G::Dot].LastRate == 70,
            "A save keeps what each regular remembers, who is waiting at the desk (with their notice) and a missed wish still in progress");
        CHECK(Reviews && Loaded.Write() == Snap.Write(), "Regulars' reviews keep their reasons, and saving a loaded game writes the same save");

        // A save from before regulars existed.
        FSaveText Old = FSaveText::Parse(Snap.Write());
        FSaveText Trimmed;
        for (int32 I = 0; I < Old.Keys.Num(); ++I)
            if (!Old.Keys[I].StartsWith("regular.")) Trimmed.Set(Old.Keys[I], Old.Values[I]);
        FMotelSnapshot Before;
        bool Defaults = Before.Read(Trimmed.ToText()) && Before.Desk.Caller == INDEX_NONE && Before.Desk.Goodwill == 0;
        for (int32 R = 0; R < G::Count; ++R)
            Defaults &= Before.Regulars.Memory[R].Visits == 0 && Before.Regulars.Memory[R].Due == G::FirstDay(R) && Before.Regulars.Memory[R].Fond == 0;
        // Dale is in a room in this save, so his stay counts as a granted wish rather than a mystery.
        Defaults &= Before.Regulars.Memory[G::Dale].Seated == 1 && Before.Regulars.News.IsEmpty();
        // A real save from before regulars: day 3, walk-ins only.
        FMotel Young;
        for (int32 Day = 1; Day < 3; ++Day)
        {
            Young.Checkouts();
            Defaults &= Young.Book.CheckIn(Young.Desk, 0, Young.Rooms[0]) && Young.Night();
        }
        FMotelSnapshot Early, Carried;
        Early.Desk = Young.Desk;
        for (int32 I = 0; I < 4; ++I) Early.Rooms[I] = Young.Rooms[I];
        const FSaveText Whole = FSaveText::Parse(Early.Write());
        FSaveText Plain;
        for (int32 I = 0; I < Whole.Keys.Num(); ++I)
            if (!Whole.Keys[I].StartsWith("regular.") && !Whole.Keys[I].Contains(".snubbed")) Plain.Set(Whole.Keys[I], Whole.Values[I]);
        Defaults &= Carried.Read(Plain.ToText()) && Carried.Desk.Day == 3 && Carried.Desk.Caller == INDEX_NONE && Carried.Regulars.News.IsEmpty() &&
            Carried.Regulars.Memory[G::Dale].Due == G::FirstDay(G::Dale) && Carried.Regulars.Memory[G::Dale].Seated == 0;
        CHECK(Defaults, "A save without regulars loads as a motel they haven't visited yet");

        // A damaged save.
        FSaveText Bad = FSaveText::Parse(Snap.Write());
        Bad.Set("regular.caller", G::Visitor(G::Dale));
        Bad.Set("regular.1.seated", 2);
        Bad.Set("regular.1.rooms", 15);
        Bad.Set("regular.1.fond", 99);
        Bad.Set("regular.2.kept", 50);
        Bad.Set("regular.2.due", -4);
        Bad.Set("regular.0.lastrate", 300);
        Bad.Set("receipt.0.snubbed", 1);
        Bad.Set("receipt.0.visitor", 2);
        FMotelSnapshot Fixed;
        const bool Read = Fixed.Read(Bad.ToText());
        CHECK(Read && Fixed.Desk.Caller == INDEX_NONE && Fixed.Regulars.Memory[G::Vern].Seated == 0 && Fixed.Regulars.Memory[G::Vern].Rooms < 15 &&
            Fixed.Regulars.Memory[G::Vern].Fond == G::MaxFond && Fixed.Regulars.Memory[G::Dot].Kept <= Fixed.Regulars.Memory[G::Dot].Visits &&
            Fixed.Regulars.Memory[G::Dot].Due >= 1 && Fixed.Regulars.Memory[G::Dale].LastRate == 0 && !Fixed.Desk.Receipts[0].Snubbed,
            "A damaged save can't put a regular in two places, break their memory or blame a walk-in for a regular's wish");
        Bad.Set("regular.caller", 3);
        CHECK(Fixed.Read(Bad.ToText()) && Fixed.Desk.Caller == INDEX_NONE, "A damaged save can't send a walk-in to the front as a regular");
    }

    // A long run with the machines on: sometimes the wish is granted, sometimes not.
    {
        FMotel M;
        M.Desk.Books.Record(1, ELedger::RoomPayment, 400);
        M.Corner.Buy(Machine::Ice, M.Desk);
        M.Corner.Buy(Machine::Vending, M.Desk);
        M.Corner.Stock = FVending::Capacity;
        bool Honest = true, OnePlace = true, Bounded = true, Ends = true, Fair = true;
        int32 Visits[G::Count] = {0, 0, 0}, Snubs = 0, RegularsInADay = 0;
        for (int32 Day = 1; Day <= 200 && Ends; ++Day)
        {
            const int32 Before = M.Desk.Receipts.Num();
            M.Checkouts();
            for (int32 I = Before; I < M.Desk.Receipts.Num(); ++I)
            {
                const FReceipt& Bill = M.Desk.Receipts[I];
                const int32 R = G::Of(Bill.Visitor);
                if (R != INDEX_NONE) { ++Visits[R]; Snubs += Bill.Snubbed; }
                // Only regulars can be snubbed.
                Fair &= R != INDEX_NONE || !Bill.Snubbed;
                Fair &= Bill.Stars >= 1 && Bill.Stars <= 5;
            }
            int32 Today = 0;
            for (int32 N = 0; N < 4; ++N)
            {
                const int32 Waiting = FRegulars::Waiting(M.Desk);
                Today += Waiting != INDEX_NONE;
                // Rates drift up and down, and now and then a room gets refurbished or staff come and go.
                if (Day % 7 == 0) M.Desk.SetRate(Day % 4, Day % 2 ? 2 : -1);
                if (Day == 30) M.Desk.Employ(Crew::Housekeeper);
                if (Day == 90) M.Desk.Dismiss(Crew::Housekeeper);
                if (Day == 50 || Day == 120) M.Desk.Refurbish(Day == 50 ? 1 : 3);
                // Every third day the owner is careless and takes the first free room.
                int32 Room = M.BestRoom();
                if (Day % 3 == 0)
                    for (int32 I = 0; I < 4; ++I)
                        if (M.Rooms[I].Available()) { Room = I; break; }
                if (Room == INDEX_NONE || M.Desk.Customer() == INDEX_NONE) break;
                // A waiting regular can always be given their wish: some free room grants it once its rate
                // is taken down to the lowest the desk allows.
                if (Waiting != INDEX_NONE)
                {
                    int32 Grantable = INDEX_NONE;
                    for (int32 I = 0; I < 4 && Grantable == INDEX_NONE; ++I)
                        if (M.Rooms[I].Available() && M.Book.Grants(M.Desk, Waiting, I, M.Desk.Lowest(I))) Grantable = I;
                    Fair &= Grantable != INDEX_NONE;
                    // A careful owner does exactly that when no room grants the wish as priced.
                    if (Day % 3 != 0 && Grantable != INDEX_NONE && !M.Book.Grants(M.Desk, Waiting, Room, M.Desk.Price(Room)))
                    {
                        Room = Grantable;
                        M.Desk.Prices[Room] = FReception::MinRate;
                    }
                }
                // Nobody is turned away over price in this run.
                if (M.Desk.TooDear(Room)) M.Desk.Prices[Room] = FReception::MinRate;
                const bool In = M.Book.CheckIn(M.Desk, Room, M.Rooms[Room]);
                Fair &= In;
                if (In && Waiting != INDEX_NONE && Day % 3 != 0) Fair &= M.Book.Memory[Waiting].Seated == 1;
            }
            RegularsInADay = FMath::Max(RegularsInADay, Today);
            if (M.Corner.Stock < 6) M.Corner.Stock = FVending::Capacity;
            Ends &= M.Night();
            Honest &= M.Desk.Books.Cash >= 0 && M.Desk.Books.Closing(M.Desk.Day) == M.Desk.Books.Cash;
            for (int32 R = 0; R < G::Count; ++R)
            {
                int32 Places = M.Desk.Caller == G::Visitor(R);
                for (const FStay& S : M.Desk.Stays) Places += S.Visitor == G::Visitor(R);
                OnePlace &= Places <= 1;
                const FRegularMemory& Mem = M.Book.Memory[R];
                Bounded &= Mem.Fond >= G::MinFond && Mem.Fond <= G::MaxFond && Mem.Kept <= Mem.Visits && Mem.Rooms < 15 &&
                    (Mem.Seated != 0) == G::InHouse(M.Desk, R);
            }
            Bounded &= M.Book.News.Num() < 1000;
        }
        CHECK(Ends && M.Desk.Day == 201, "With regulars, every night can still end");
        CHECK(Visits[0] >= 20 && Visits[1] >= 20 && Visits[2] >= 20 && Visits[0] + Visits[1] + Visits[2] <= 120 && Snubs > 10 && M.Book.Verdicts >= 2,
            "Over 200 days each regular visits dozens of times, with a regular at the desk on no more than three days in five, and Vern reaches more than one verdict");
        CHECK(RegularsInADay == 1, "No day brings more than one regular");
        CHECK(Honest && OnePlace && Bounded && Fair,
            "Cash stays honest, nobody is in two places, memories stay in range and a wish can always be granted");
    }

    // Lines fit where the game shows them.
    {
        bool Fits = true;
        FRegulars Lines;
        auto Card = [&](const FString& Text) { Fits &= Text.Len() > 0 && Text.Len() <= 46; };
        auto Notice = [&](const FString& Text) { Fits &= Text.Len() > 0 && Text.Len() <= 82; };
        for (int32 R = 0; R < G::Count; ++R)
        {
            Card(FReception::Profile(G::Visitor(R)).Request);
            Card(Lines.Checkout(R));
            Lines.Memory[R].Seated = 2;
            Card(Lines.Checkout(R));
            Lines.Memory[R].Seated = 0;
            for (int32 Visits = 0; Visits <= 3; ++Visits)
                for (int32 Snubbed = 0; Snubbed <= 1; ++Snubbed)
                {
                    Lines.Memory[R].Visits = Visits;
                    Lines.Memory[R].Snubbed = Visits > 0 && Snubbed;
                    Lines.Memory[R].LastRate = Visits && R == G::Dot ? 130 : 0;
                    Card(Lines.Greeting(R));
                    Lines.Memory[G::Vern].Rooms = uint8(Visits ? 1 : 0);
                    // The longest list of rooms Vern can have left is with the wing open.
                    FReception SixRooms;
                    SixRooms.Wing = true;
                    Notice(Lines.Arrival(R, SixRooms));
                    Notice(FString::Printf("%s: \"%s\"", FReception::Profile(G::Visitor(R)).Name, G::Parting(R, Snubbed != 0, Visits + 1)));
                }
            for (Lines.Verdicts = 1; Lines.Verdicts <= 2; ++Lines.Verdicts) Notice(Lines.PayoffLine(R));
        }
        // The desk's line under the room list, for every regular, room and a few rates.
        FMotel Desk;
        Desk.Book.Memory[G::Vern].Rooms = 5;
        Desk.Book.Memory[G::Dot].LastRate = 70;
        for (int32 R = 0; R < G::Count; ++R)
        {
            Desk.Desk.Caller = G::Visitor(R);
            for (int32 Room = 0; Room < 4; ++Room)
                for (int32 Rate : {65, 75, 100})
                {
                    Desk.Desk.Prices[Room] = Rate;
                    Fits &= Desk.Book.DeskAdvice(Desk.Desk, Room).Len() <= 78 && Desk.Book.DirtyAdvice(Desk.Desk, Room).Len() <= 78 &&
                        !Desk.Book.DeskAdvice(Desk.Desk, Room).IsEmpty();
                }
        }
        CHECK(Fits && Lines.Greeting(INDEX_NONE).IsEmpty(), "Every hello and goodbye fits the guest card, every notice fits the screen and desk lines fit under the room list");

        // Notices take turns and come back if they are cut short.
        FRegulars Queue;
        Queue.News.Add("first");
        Queue.News.Add("second");
        bool Turns = Queue.NextNews("busy", 10, 12, true).IsEmpty() && Queue.NextNews("busy", 10, 9, false).IsEmpty() && Queue.News.Num() == 2;
        Turns &= Queue.NextNews("busy", 13, 12, true) == FString("first") && Queue.NextNews("first", 14, 19, true).IsEmpty() && Queue.News.Num() == 1;
        // A delivery notice replaces it after one second: it goes back to the front and shows again later.
        Turns &= Queue.NextNews("Delivery arrived", 14.5, 18.5, true).IsEmpty() && Queue.News.Num() == 2 && Queue.News[0] == FString("first");
        Turns &= Queue.NextNews("Delivery arrived", 19, 18.5, true) == FString("first");
        // Starting a chore hides the notice: it waits for the close-up to end.
        Turns &= Queue.NextNews("first", 20, 0, false).IsEmpty() && Queue.News.Num() == 2 && Queue.NextNews("first", 30, 0, false).IsEmpty();
        Turns &= Queue.NextNews("first", 31, 0, true) == FString("first") && Queue.NextNews("first", 36.9, 37, true).IsEmpty() && Queue.News.Num() == 1;
        Turns &= Queue.NextNews("first", 37.1, 37, true) == FString("second") && Queue.NextNews("second", 44, 43.1, true).IsEmpty() && Queue.News.IsEmpty();
        CHECK(Turns, "A regular's notice waits its turn, comes back if a chore or another notice cuts it short, and is shown once in full");
    }
}
