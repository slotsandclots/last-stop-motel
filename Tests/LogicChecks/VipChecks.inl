// Cloud logic checks for VIP guests (Source/LastStopMotel/Vip.h). Included by LogicChecks.cpp, which
// supplies CHECK, Section and CleanAndInspect. A failure's line number is a line of this file.

namespace VipSim
{
    using V = FVips;
    constexpr int32 Rusty = 0, Marge = 1, Buck = 2, Saints = 3, Pip = 4, Ghost = 5, Lorenzo = 6;

    // A well-known motel: a few hundred five-star reviews, some cash and the drinks machine.
    struct FMotel
    {
        FReception Desk;
        FRoomTurnover Rooms[FReception::MaxRooms];
        FRegulars Book;
        FVips Vips;
        FVending Corner;
        FRoomThemes Themes;

        explicit FMotel(int32 Reviews = 100, int32 Day = 30, int32 Stars = 5)
        {
            for (int32 I = 0; I < Reviews; ++I) Desk.Receipts.Add({0, 0, 65, 1, Stars});
            Desk.Day = Day;
            while (!Desk.Road().Ordinary()) ++Desk.Day;
            Desk.Books.Record(1, ELedger::RoomPayment, 1000);
            Corner.Buy(Machine::Vending, Desk);
            Corner.Stock = FVending::Capacity;
            // Regulars stay away unless a check brings one.
            for (FRegularMemory& M : Book.Memory) M.Due = 100000;
            Vips.Next = 0;
        }
        void Theme(int32 Room)
        {
            Themes.Rooms[Room] = RoomTheme::Flamingo;
            Desk.Decor = FVips::Decor(Themes);
        }
        // Puts one VIP in the lot, whoever the dice would have picked.
        void Bring(int32 Who) { Desk.Vip = V::Visitor(Who); }
        bool CheckIn(int32 Room)
        {
            if (!Book.CheckIn(Desk, Room, Rooms[Room])) return false;
            Vips.Seat(Desk, Room);
            return true;
        }
        bool Collect(int32 Room)
        {
            if (!Themes.Collect(Desk, Room, Rooms[Room])) return false;
            Book.Remember(Desk);
            Vips.Remember(Desk, Book.News);
            return true;
        }
        void Checkouts()
        {
            while (Desk.Due() != INDEX_NONE && Collect(Desk.Due())) {}
            for (FRoomTurnover& Room : Rooms)
                if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
        }
        // Ends the night in the same order as the desk (Reception.cpp).
        bool Night()
        {
            Vips.Dusk(Desk, Corner);
            if (!Corner.CloseNight(Desk)) return false;
            Desk.Report = 0;
            Book.Morning(Desk);
            Vips.Morning(Desk, Corner, Book.News);
            return true;
        }
        FMotelSnapshot Snapshot() const
        {
            FMotelSnapshot S;
            S.Desk = Desk;
            for (int32 I = 0; I < FReception::MaxRooms; ++I) S.Rooms[I] = Rooms[I];
            S.Regulars = Book;
            S.Vips = Vips;
            // Happy VIPs left their photos on the wall (HallOfFame.h).
            for (int32 I = 0; I < V::Count; ++I)
                if (Vips.Memory[I].Kept) S.Hall.Signed[I] = FMath::Clamp(Vips.Memory[I].Due - V::HappyGap + 1, 1, Desk.Day);
            S.Vending = Corner;
            S.Themes = Themes;
            return S;
        }
    };
    // One VIP's whole stay in a room, with their call answered or not. The receipt is the newest.
    static bool Stay(FMotel& M, int32 Who, int32 Room, bool Answer)
    {
        M.Bring(Who);
        if (FVips::Waiting(M.Desk) != Who || !M.CheckIn(Room)) return false;
        if (Answer) M.Desk.Answer(Room, M.Desk.Stays[Room].Ask);
        return M.Night() && M.Collect(Room);
    }
}

static void VipChecks()
{
    using namespace VipSim;
    using R = FReception;
    Section("VIP guests");

    // The cast.
    {
        bool Cast = V::Count == 7 && R::Everyone == R::FirstVip + V::Count, Fits = true;
        bool Tier[V::Tiers] = {false, false, false};
        int32 LastTip = 0, Best = 0;
        FMotel M;
        auto Card = [&](const FString& Text) { if (Text.IsEmpty() || Text.Len() > 46) { Fits = false; std::printf("too long: %s\n", *Text); } };
        auto Notice = [&](const FString& Text) { if (Text.IsEmpty() || Text.Len() > 82) { Fits = false; std::printf("too long: %s\n", *Text); } };
        for (int32 I = 0; I < V::Count; ++I)
        {
            const FVipCard& C = V::Card(I);
            const FTraveler& T = R::Profile(V::Visitor(I));
            Cast &= V::Of(V::Visitor(I)) == I && FRegulars::Of(V::Visitor(I)) == INDEX_NONE && !T.Quiet && T.Budget >= R::Rate(0) && T.Budget <= R::MaxRate;
            // The ones who call the desk say what went wrong through the call; the rest need a reason of their own.
            Cast &= (T.Ask == GuestAsk::None) == (T.Gripe != nullptr);
            Cast &= C.Tip >= 25 && C.Tip <= V::BestTip && (C.Tier == 0 || C.Tip > 30) && C.Tier >= 0 && C.Tier < V::Tiers;
            Tier[C.Tier] = true;
            Best = FMath::Max(Best, C.Tip);
            LastTip = C.Tip;
            for (const TCHAR* Text : {T.Request, C.Again, C.Glad, C.Sad}) Card(Text);
            Notice(C.Arrival);
            Notice(FString::Printf("%s waited overnight in the lot. They say it has character.", V::Name(I)));
            for (const TCHAR* Text : {C.Thanks, C.Grumble}) Notice(FString::Printf("%s: \"%s\"", V::Name(I), Text));
            M.Bring(I);
            Fits &= V::Pitch(M.Desk, I).Len() <= 78;
            for (int32 Rate : {65, 75, 115})
                for (int32 Room = 0; Room < 4; ++Room)
                {
                    M.Desk.Prices[Room] = Rate;
                    Fits &= V::Advice(M.Desk, Room).Len() <= 78 && V::DirtyAdvice(M.Desk, Room).Len() <= 78 && !V::DirtyAdvice(M.Desk, Room).IsEmpty();
                }
        }
        CHECK(Cast && Tier[0] && Tier[1] && Tier[2] && LastTip == Best && Best == V::BestTip, "There are seven VIPs in three tiers, and the most famous tips the most");
        CHECK(Fits, "Every VIP line fits the guest card, the notice or the line under the room list");
        CHECK(V::Of(0) == INDEX_NONE && V::Of(FRegulars::Visitor(0)) == INDEX_NONE && V::Of(R::Everyone) == INDEX_NONE && V::Of(INDEX_NONE) == INDEX_NONE,
            "Walk-ins and regulars are never mistaken for VIPs");
    }

    // Who comes, and when.
    {
        FReception New;
        New.Day = 40;
        CHECK(New.Rating() == 40 && !V::Open(New, 0) && !V::Open(New, 1), "A motel with no reviews has 4.0 stars but no fame, so no VIP comes");
        const FMotel Early(12), Mid(40), Top(100), Poor(100, 30, 2);
        FMotel Young(100, 4);
        CHECK(V::Open(Early.Desk, 0) && !V::Open(Early.Desk, 1) && V::Open(Mid.Desk, 1) && !V::Open(Mid.Desk, 2) && V::Open(Top.Desk, 2) && !V::Open(Poor.Desk, 0) &&
            !V::Open(Young.Desk, 0), "Each tier waits for its motel level and star rating, and nobody famous comes before day 7");
        FMotel M;
        M.Vips.Morning(M.Desk, M.Corner, M.Book.News);
        const int32 First = V::Of(M.Desk.Vip);
        CHECK(First != INDEX_NONE && V::Waiting(M.Desk) == First && M.Book.News.Num() == 1 && M.Book.News[0] == FString(V::Card(First).Arrival),
            "With no regular due, a VIP is the first at the counter and a notice says who");
        FMotel Day;
        Day.Desk.Caller = FRegulars::Visitor(FRegulars::Dale);
        Day.Vips.Morning(Day.Desk, Day.Corner, Day.Book.News);
        const int32 Next = Day.Desk.Next;
        bool Order = Day.Desk.Vip != INDEX_NONE && Day.Desk.Customer() == FRegulars::Visitor(FRegulars::Dale) && Day.CheckIn(3) &&
            V::Waiting(Day.Desk) != INDEX_NONE && Day.CheckIn(2) && Day.Desk.Vip == INDEX_NONE && Day.Desk.Next == Next && Day.Desk.Customer() < R::Count;
        CHECK(Order, "A regular keeps the first place, the VIP takes the second and the walk-in order is untouched");

        // Never a day without an ordinary walk-in.
        FMotel Slow(100, 30, 3);
        for (int32 I = 0; I < 8; ++I) Slow.Desk.Receipts.Add({0, 0, 65, 1, 2});
        const bool One = Slow.Desk.Arrivals() == 1 && !V::CanHost(Slow.Desk, Slow.Corner, Marge);
        FMotel Drop;
        Drop.Bring(Marge);
        const bool Before = V::Waiting(Drop.Desk) == Marge;
        for (int32 I = 0; I < 8; ++I) Drop.Desk.Receipts.Add({0, 0, 65, 1, 1});
        const bool After = Drop.Desk.Arrivals() == 1 && Drop.Desk.Customer() < R::Count && Drop.Desk.Customer() != INDEX_NONE;
        CHECK(One && Before && After, "A VIP never takes a slow day's only walk-in, even if the morning's reviews make the day a slow one");
        Drop.CheckIn(0);
        Drop.Night();
        CHECK(Drop.Desk.Vip == INDEX_NONE && Drop.Vips.Memory[Marge].Visits == 0 && Drop.Vips.Next > Drop.Desk.Day - 1, "A VIP the motel can't host drives on and may come another day");
    }

    // Only wishes that can be granted.
    {
        FMotel M;
        CHECK(!V::CanHost(M.Desk, M.Corner, Pip) && V::CanHost(M.Desk, M.Corner, Lorenzo) && V::CanHost(M.Desk, M.Corner, Saints), "The vlogger only comes once a room has a theme");
        M.Theme(1);
        const bool Themed = V::CanHost(M.Desk, M.Corner, Pip);
        M.Desk.Caller = FRegulars::Visitor(FRegulars::Dale);
        const bool Clash = !V::CanHost(M.Desk, M.Corner, Lorenzo) && !V::CanHost(M.Desk, M.Corner, Pip) && V::CanHost(M.Desk, M.Corner, Ghost);
        M.Theme(2);
        CHECK(Themed && Clash && V::CanHost(M.Desk, M.Corner, Pip), "On a regular's day a VIP only comes if a second room would suit them, so the two never want the same bed");
        FMotel Bare;
        Bare.Corner.Down = 1 << Machine::Vending;
        const bool Broken = !V::CanHost(Bare.Desk, Bare.Corner, Saints);
        Bare.Corner = FVending{};
        CHECK(Broken && !V::CanHost(Bare.Desk, Bare.Corner, Saints), "The band only comes when there is a working drinks machine");
    }

    // Each wish, granted and missed.
    {
        struct FCase { int32 Who, Good, Bad; const char* Why; };
        for (const FCase& C : {FCase{Marge, 0, 3, "The pie champion wants $70 or less"}, FCase{Pip, 1, 2, "The vlogger wants a themed room"},
            FCase{Ghost, 2, 0, "The ghost crew wants a quiet room"}, FCase{Lorenzo, 3, 1, "The film star wants the far room"}})
        {
            FMotel Good, Bad;
            for (FMotel* M : {&Good, &Bad}) M->Theme(1);
            Good.Bring(C.Who);
            const bool Told = V::Advice(Good.Desk, C.Good).Contains("Just what") && V::Advice(Good.Desk, C.Bad).Contains("Lose 1 star");
            const int32 Cash = Good.Desk.Books.Cash;
            const bool A = Stay(Good, C.Who, C.Good, false), B = Stay(Bad, C.Who, C.Bad, false);
            const FReceipt& Yes = Good.Desk.Receipts.Last();
            const FReceipt& No = Bad.Desk.Receipts.Last();
            const bool Paid = Yes.Stars == 5 && Yes.Tip == V::Card(C.Who).Tip && Yes.Amount == Good.Desk.Price(C.Good) + Yes.Tip &&
                Good.Desk.Books.Cash - Cash == Yes.Amount - R::NightlyCost + Good.Corner.Last.Takings;
            CHECK(A && B && Told && Paid && No.Stars == 4 && No.Tip == 0 && R::Reasons(No) == FString(R::Profile(No.Visitor).Gripe) &&
                Good.Vips.Memory[C.Who].Kept == 1 && Bad.Vips.Memory[C.Who].Kept == 0 && Bad.Vips.Memory[C.Who].Visits == 1, C.Why);
        }
        for (int32 Who : {Rusty, Buck})
        {
            FMotel Good, Bad;
            const bool A = Stay(Good, Who, 0, true), B = Stay(Bad, Who, 0, false);
            const FReceipt& Yes = Good.Desk.Receipts.Last();
            const FReceipt& No = Bad.Desk.Receipts.Last();
            CHECK(A && B && Yes.Stars == 5 && Yes.Tip == V::Card(Who).Tip + R::ThankYouTip && No.Stars == 4 && No.Tip == 0 && R::Reasons(No).Contains("Never got") && !No.Snubbed,
                Who == Rusty ? "The DJ's wake-up call: booked, a big tip; forgotten, one star and no more" : "The mascot's towels: handed over, a big tip; forgotten, one star and no more");
        }
        FMotel Full, Empty;
        Empty.Corner.Stock = V::SnackStock - 1;
        Empty.Bring(Saints);
        const bool Seated = Empty.CheckIn(0) && Empty.Vips.ToDo(Empty.Desk, Empty.Corner).Contains("The Gravel Saints want 6 or more") && Empty.Night() && Empty.Collect(0);
        CHECK(Stay(Full, Saints, 0, false) && Full.Desk.Receipts.Last().Tip == V::Card(Saints).Tip && Full.Vips.ToDo(Full.Desk, Full.Corner).IsEmpty() && Seated &&
            Empty.Desk.Receipts.Last().Stars == 4 && R::Reasons(Empty.Desk.Receipts.Last()) == FString("The drinks machine was short"),
            "The band checks the drinks machine as the night closes: six or more is a big tip, fewer is one star");
        FMotel Tight;
        Tight.Desk.Employ(Crew::Housekeeper);
        for (int32 I = 0; I < 4; ++I) { Tight.Desk.Refurbish(I); Tight.Desk.Prices[I] = R::MinRate; }
        CHECK(Tight.Desk.Lowest(0) > V::PrizeRate && V::Grants(Tight.Desk, Marge, 0, Tight.Desk.Lowest(0)), "A room at the lowest rate the desk allows is always fine by the pie champion");
        FMotel Wing;
        Wing.Desk.Wing = true;
        CHECK(!V::Grants(Wing.Desk, Lorenzo, 3, 80) && V::Grants(Wing.Desk, Lorenzo, 5, 80) && V::Wants(Wing.Desk, Lorenzo).Contains("106"), "With the wing open the farthest room is 106");
    }

    // The clerk and the housekeeper.
    {
        FMotel M;
        FDeskClerk Clerk;
        Clerk.Hire();
        M.Bring(Lorenzo);
        M.Rooms[3].Occupy();
        M.Rooms[3].Checkout(Chore::Bed);
        const bool Held = FDeskClerk::BestRoom(M.Desk, M.Rooms, INDEX_NONE, &M.Book) == INDEX_NONE && RunClerk(Clerk, M.Desk, M.Rooms, 60, INDEX_NONE, true, &M.Book) == 0 &&
            Clerk.Hold == EClerkHold::Wish && Clerk.Status(M.Desk, M.Rooms, INDEX_NONE, &M.Book) == FString("Lorenzo Dashwell: the farthest room, 104");
        const bool Keeper = V::RoomToReady(M.Desk, M.Rooms) == 3;
        CleanAndInspect(M.Rooms[3]);
        CHECK(Held && Keeper && V::RoomToReady(M.Desk, M.Rooms) == INDEX_NONE && FDeskClerk::BestRoom(M.Desk, M.Rooms, INDEX_NONE, &M.Book) == 3,
            "The clerk holds a VIP until the right room is ready, and the housekeeper does that room first");
        FMotel Dear;
        Dear.Bring(Marge);
        for (int32 I = 0; I < 4; ++I) Dear.Desk.Prices[I] = 80;
        const int32 Pick = FDeskClerk::BestRoom(Dear.Desk, Dear.Rooms, INDEX_NONE, &Dear.Book);
        CHECK(Pick != INDEX_NONE && FVips::Grants(Dear.Desk, Marge, Pick, FDeskClerk::Asks(Dear.Desk, Pick, &Dear.Book)) && !FVips::Grants(Dear.Desk, Marge, Pick, Dear.Desk.Price(Pick)),
            "When every rate on the board is over the pie champion's limit, the clerk still asks no more than it");
    }

    // Saving.
    {
        FMotel M;
        M.Theme(1);
        bool Ok = Stay(M, Pip, 1, false) && Stay(M, Marge, 3, false);
        M.Bring(Buck);
        Ok &= M.CheckIn(2);
        M.Bring(Lorenzo);
        FMotelSnapshot Loaded;
        const FString Text = M.Snapshot().Write();
        Ok &= Loaded.Read(Text);
        bool Same = Loaded.Vips.Next == M.Vips.Next && Loaded.Desk.Vip == M.Desk.Vip && Loaded.Desk.Decor == 2 && Loaded.Write() == Text &&
            Loaded.Regulars.News.Num() == 1 && Loaded.Desk.Asking(2, GuestAsk::Towels) && Loaded.Vips.Memory[Buck].Seated == 3 && Loaded.Desk.Books.Cash == M.Desk.Books.Cash;
        const int32 PipBill = M.Desk.Receipts.Num() - 2;
        Same &= Loaded.Desk.Receipts[PipBill].Tip == V::Card(Pip).Tip && Loaded.Desk.Receipts[PipBill + 1].Snubbed;
        CHECK(Ok && Same, "A save keeps who has stayed, who is waiting, a wish in progress, the big tips and the reasons");
        const FSaveText Whole = FSaveText::Parse(Text);
        FSaveText Old;
        for (int32 I = 0; I < Whole.Keys.Num(); ++I)
            if (!Whole.Keys[I].StartsWith("vip.")) Old.Set(Whole.Keys[I], Whole.Values[I]);
        FMotelSnapshot Before;
        CHECK(Before.Read(Old.ToText()) && Before.Desk.Vip == INDEX_NONE && Before.Vips.Memory[Pip].Visits == 0 && Before.Vips.Next == V::FirstDay && Before.Regulars.News.IsEmpty(),
            "A save from before VIPs loads as a motel none of them has visited");
        FSaveText Bad = Whole;
        Bad.Set("vip.here", Buck);
        Bad.Set("vip.next", 99999);
        Bad.Set("vip.4.due", 99999);
        Bad.Set("vip.1.kept", 50);
        Bad.Set("vip.0.seated", 1);
        FMotelSnapshot Fixed;
        CHECK(Fixed.Read(Bad.ToText()) && Fixed.Desk.Vip == INDEX_NONE && Fixed.Vips.Next <= Fixed.Desk.Day + 6 && Fixed.Vips.Memory[Pip].Due <= Fixed.Desk.Day + V::HappyGap &&
            Fixed.Vips.Memory[Marge].Kept <= Fixed.Vips.Memory[Marge].Visits && Fixed.Vips.Memory[Rusty].Seated == 0, "A damaged save can't put a VIP in two places or keep them away for good");
    }

    // Long runs from day 1, with a careful owner and a careless one. On some days the motel is saved and
    // loaded before the night, and the loaded one must see the same visitors next morning.
    for (int32 Careless = 0; Careless < 2; ++Careless)
    {
        FMotel M(0, 1);
        M.Desk = FReception{};
        M.Corner = FVending{};
        M.Book = FRegulars{};
        M.Vips = FVips{};
        bool Runs = true, Honest = true, Ordinary = true, SameVisitor = true, OneStar = true, Fair = true;
        int32 Guests = 0, FirstDay = 0, LastDay = 0;
        for (int32 Day = 1; Day <= 200 && Runs; ++Day)
        {
            const int32 Seen = M.Desk.Receipts.Num();
            M.Checkouts();
            for (int32 I = Seen; I < M.Desk.Receipts.Num(); ++I)
                if (V::Of(M.Desk.Receipts[I].Visitor) != INDEX_NONE) OneStar &= M.Desk.Receipts[I].Stars >= (Careless ? 2 : 5);
            if (!M.Corner.Has(Machine::Vending) && M.Desk.Spendable() > 250) M.Corner.Buy(Machine::Vending, M.Desk);
            if (M.Corner.CanLoad() && M.Desk.Buy(ELedger::Supplies, FVending::CasePrice)) M.Corner.Load();
            if (!M.Desk.Decor && M.Desk.Spendable() > 300 && M.Themes.Buy(1, RoomTheme::Flamingo, M.Desk) == EThemeSale::Done) M.Desk.Decor = FVips::Decor(M.Themes);
            if (Day == 60) M.Desk.OpenWing(M.Rooms);
            for (FRoomTurnover& Room : M.Rooms) if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
            int32 Plain = 0;
            for (int32 Guard = 0; Guard < 6 && M.Desk.Customer() != INDEX_NONE; ++Guard)
            {
                const int32 Vip = V::Waiting(M.Desk), Regular = FRegulars::Waiting(M.Desk);
                int32 Room = INDEX_NONE;
                for (int32 I = M.Desk.Rooms() - 1; I >= 0; --I)
                {
                    if (!M.Rooms[I].Available()) continue;
                    const int32 Low = M.Desk.Lowest(I);
                    if (Room == INDEX_NONE || (!Careless && V::Grants(M.Desk, Vip, I, Low) && M.Book.Grants(M.Desk, Regular, I, Low))) Room = I;
                }
                if (Room == INDEX_NONE) break;
                if (!Careless)
                {
                    M.Desk.Prices[Room] = R::MinRate;
                    // Whatever else has happened today, a waiting VIP's wish can be granted.
                    Fair &= V::Grants(M.Desk, Vip, Room, M.Desk.Price(Room));
                }
                else if (M.Desk.TooDear(Room)) M.Desk.Prices[Room] = R::MinRate;
                Plain += Vip == INDEX_NONE && Regular == INDEX_NONE;
                if (Vip != INDEX_NONE)
                {
                    ++Guests;
                    if (!FirstDay) FirstDay = Day;
                    LastDay = Day;
                }
                Fair &= M.CheckIn(Room);
                if (!Careless) M.Desk.Answer(Room, M.Desk.Stays[Room].Ask);
            }
            Ordinary &= Plain >= 1;
            // Reading a long save is slow here, so only some days are saved and loaded.
            const bool Load = Day <= 100 && Day % 6 == 0;
            FMotelSnapshot Copy;
            if (Load) SameVisitor &= Copy.Read(M.Snapshot().Write());
            Runs &= M.Night();
            Honest &= M.Desk.Books.Cash >= 0 && M.Desk.Books.Closing(M.Desk.Day) == M.Desk.Books.Cash;
            if (!Load) continue;
            Copy.Vips.Dusk(Copy.Desk, Copy.Vending);
            Copy.Vending.CloseNight(Copy.Desk);
            Copy.Regulars.Morning(Copy.Desk);
            Copy.Vips.Morning(Copy.Desk, Copy.Vending, Copy.Regulars.News);
            SameVisitor &= Copy.Desk.Vip == M.Desk.Vip && Copy.Desk.Caller == M.Desk.Caller;
        }
        int32 Met = 0;
        for (const FVipMemory& Mem : M.Vips.Memory) Met += Mem.Visits > 0;
        std::printf("        (%s owner: %d VIP stays, days %d to %d, %d of 7 met, rating %d)\n", Careless ? "careless" : "careful", Guests, FirstDay, LastDay, Met, M.Desk.Rating());
        CHECK(Runs && M.Desk.Day == 201 && Honest && Ordinary && SameVisitor && Fair && OneStar,
            Careless ? "Two hundred careless days: every night ends, cash is honest and each day has an ordinary walk-in"
                : "Two hundred careful days: every VIP's wish could be granted, and loading a save brings the same visitor");
        if (!Careless) CHECK(Met == V::Count && FirstDay >= V::FirstDay && Guests >= 15 && Guests <= 60, "A careful owner meets all seven VIPs, one every few days at most");
    }
}
