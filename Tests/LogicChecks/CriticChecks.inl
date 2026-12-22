// Cloud logic checks for undercover critics (Source/LastStopMotel/Critics.h). Included by LogicChecks.cpp, which
// supplies CHECK, Section and CleanAndInspect. A failure's line number is a line of this file.

namespace CriticSim
{
    // A whole motel run the way the desk runs it, with an owner who is careful, careless, or in between.
    struct FMotel
    {
        FReception Desk;
        FRoomTurnover Rooms[FReception::MaxRooms];
        FRegulars Book;
        FVending Corner;
        FRepairs Fix;
        FRoomThemes Decor;
        FCritics Critics;
        // Whether the owner mends things, keeps the drinks machine filled, answers calls and keeps to budgets.
        bool Mends = true, Fills = true, Answers = true, Fair = true;
        // Days a critic was checked in, and what went wrong if anything did.
        TArray<int32> Days;
        int32 Reveals = 0;
        bool OnlyWalkIns = true, NeverNegative = true, AlwaysSells = true;

        void Audit() { NeverNegative &= Desk.Books.Cash >= 0; }
        void Checkouts()
        {
            while (Desk.Due() != INDEX_NONE)
            {
                const int32 I = Desk.Due();
                if (!Decor.Collect(Desk, I, Rooms[I])) { AlwaysSells = false; return; }
                Book.Remember(Desk);
                if (!Critics.Review(Desk, I).IsEmpty()) ++Reveals;
                Audit();
            }
        }
        void Chores()
        {
            for (int32 I = 0; I < Desk.Rooms(); ++I)
                if (Rooms[I].State() == ERoomState::Dirty && Desk.Buy(ELedger::Supplies, FReception::RoomSupplies)) CleanAndInspect(Rooms[I]);
            for (int32 T = 0; T < Fault::Count && Mends; ++T)
            {
                const int32 Tap = FRepairs::TapRoom(T);
                if (Tap != INDEX_NONE && Rooms[Tap].State() == ERoomState::Occupied) continue;
                for (int32 Go = 0; Go < FRepairs::Steps; ++Go) Fix.Fix(T, Desk, Corner);
            }
            if (Fills && Corner.CanLoad() && Desk.Buy(ELedger::Supplies, FVending::CasePrice)) Corner.Load();
            Audit();
        }
        bool CheckIn(int32 Room)
        {
            const int32 Who = Desk.Customer();
            const bool Critic = Critics.Waiting(Desk);
            if (!Book.CheckIn(Desk, Room, Rooms[Room])) return false;
            Critics.Seat(Desk, Room, Fix);
            if (Critic)
            {
                Days.Add(Desk.Day);
                OnlyWalkIns &= Who >= 0 && Who < FReception::Count && Critics.Room == Room;
            }
            return true;
        }
        // Gives each waiting guest the room that costs the fewest stars, taking the rate down for them when Fair.
        void Sell()
        {
            for (int32 Guard = 0; Guard < FReception::MaxRooms && Desk.Customer() != INDEX_NONE; ++Guard)
            {
                int32 Best = INDEX_NONE, Score = 1000;
                const int32 R = FRegulars::Waiting(Desk), Who = Desk.Customer();
                const bool Quiet = FReception::Profile(Who).Quiet;
                for (int32 I = 0; I < Desk.Rooms(); ++I)
                {
                    if (!Rooms[I].Available()) continue;
                    const int32 Bad = (Quiet && Desk.Noisy(I) ? 4 : 0) + (!Book.Grants(Desk, R, I, Desk.Lowest(I)) ? 4 : 0) + (!Quiet && !Desk.Noisy(I));
                    if (Bad < Score) { Best = I; Score = Bad; }
                }
                if (Best == INDEX_NONE) break;
                while (Fair && Desk.Price(Best) > Desk.WillPay(Who) && Desk.SetRate(Best, -1)) {}
                while (Fair && !Book.Grants(Desk, R, Best, Desk.Price(Best)) && Desk.SetRate(Best, -1)) {}
                while (!Fair && Desk.Price(Best) < Desk.WillPay(Who) + 10 && Desk.SetRate(Best, 1)) {}
                while (Desk.TooDear(Best) && Desk.SetRate(Best, -1)) {}
                if (!CheckIn(Best)) { AlwaysSells = false; break; }
                while (Fair && Desk.Prices[Best] < FReception::Rate(Best) && Desk.SetRate(Best, 1)) {}
            }
        }
        void Calls()
        {
            for (int32 I = 0; I < Desk.Rooms(); ++I)
                if (Desk.Raise(I) && Answers) Desk.Answer(I, Desk.Stays[I].Ask);
        }
        // Ends the night in the desk's own order.
        bool Night()
        {
            Critics.Dusk(Desk, Fix, Corner);
            Fix.PayDrips(Desk);
            if (!Corner.CloseNight(Desk)) return false;
            Fix.Night(Desk, Corner);
            Book.Morning(Desk);
            Critics.Morning(Desk);
            Audit();
            return true;
        }
        bool Day()
        {
            Checkouts();
            Chores();
            Sell();
            Calls();
            if (!Desk.Staying()) { AlwaysSells = false; return false; }
            return Night();
        }
        FMotelSnapshot Snapshot() const
        {
            FMotelSnapshot S;
            S.Desk = Desk;
            for (int32 I = 0; I < FReception::MaxRooms; ++I) S.Rooms[I] = Rooms[I];
            S.Vending = Corner;
            S.Repairs = Fix;
            S.Regulars = Book;
            S.Critics = Critics;
            return S;
        }
        void Load(const FMotelSnapshot& S)
        {
            Desk = S.Desk;
            for (int32 I = 0; I < FReception::MaxRooms; ++I) Rooms[I] = S.Rooms[I];
            Corner = S.Vending;
            Fix = S.Repairs;
            Book = S.Regulars;
            Critics = S.Critics;
        }
    };

    // A level 2 motel on a quiet road day with every review at Stars, a critic due first at the desk and money in the till.
    static FMotel Doing(int32 Stars = 5, int32 Cash = 500)
    {
        FMotel M;
        for (int32 I = 0; I < 40; ++I) M.Desk.Receipts.Add({0, 0, 70, 1, Stars});
        M.Desk.Day = 20;
        while (!M.Desk.Road().Ordinary()) ++M.Desk.Day;
        for (int32 R = 0; R < FRegulars::Count; ++R) M.Book.Memory[R].Due = 1000;
        M.Desk.Books.Record(1, ELedger::RoomPayment, Cash - M.Desk.Books.Cash);
        M.Corner.Owned = 3;
        M.Corner.Stock = 12;
        M.Critics.Pick = 0;
        return M;
    }
    // Runs the critic's stay with the guest who isn't fussy about noise in Room 102, and returns their review.
    static FReceipt Visit(FMotel& M, int32 Room = 1)
    {
        while (M.Desk.Price(Room) > M.Desk.WillPay(M.Desk.Customer()) && M.Desk.SetRate(Room, -1)) {}
        M.CheckIn(Room);
        M.Calls();
        M.Night();
        M.Checkouts();
        return M.Desk.Receipts.Last();
    }
    static bool Same(const FMotel& A, const FMotel& B)
    {
        return A.Critics.Next == B.Critics.Next && A.Critics.Pick == B.Critics.Pick && A.Critics.Served == B.Critics.Served &&
            A.Critics.Room == B.Critics.Room && A.Critics.Notes == B.Critics.Notes && A.Critics.Old == B.Critics.Old;
    }
}

static void CriticArrivalChecks()
{
    using namespace CriticSim;
    Section("Undercover critics: who and when");
    {
        FReception New;
        New.Day = 30;
        CHECK(New.Rating() == 40 && !FCritics::Ready(New), "A motel with no reviews has 4.0 stars but no critic bothers with it");
        FMotel M = Doing();
        FReception Early = M.Desk, Poor = Doing(4).Desk;
        Early.Day = FCritics::FirstDay - 1;
        CHECK(FCritics::Ready(M.Desk) && !FCritics::Ready(Early) && Poor.Level() >= 2 && !FCritics::Ready(Poor),
            "A critic needs day 10, level 2 and 4.2 stars, all three");
    }
    {
        FMotel M;
        for (int32 D = 0; D < 9; ++D) M.Day();
        CHECK(M.Desk.Day == 10 && M.Days.IsEmpty() && FCritics::LastVisit(M.Desk) == INDEX_NONE, "Nobody undercover comes in the first nine days, however good they are");
        for (int32 D = 0; D < 400; ++D) M.Day();
        int32 Short = 1000, Long = 0, Gaps[4] = {0, 0, 0, 0};
        for (int32 I = 1; I < M.Days.Num(); ++I)
        {
            Short = FMath::Min(Short, M.Days[I] - M.Days[I - 1]);
            Long = FMath::Max(Long, M.Days[I] - M.Days[I - 1]);
            ++Gaps[FMath::Clamp(M.Days[I] - M.Days[I - 1] - 7, 0, 3)];
        }
        std::printf("        %d critics in 400 days, %d to %d days apart (7: %d, 8: %d, 9: %d, 10 or more: %d)\n", M.Days.Num(), Short, Long, Gaps[0], Gaps[1], Gaps[2], Gaps[3]);
        CHECK(Gaps[0] > 4 && Gaps[1] > 4 && Gaps[2] > 4 && Gaps[3] > 4, "Every gap from 7 to 10 days really happens, so the day can't be guessed");
        CHECK(M.Days.Num() >= 40 && M.Days.Num() <= 58 && Short >= 7 && Long <= 11, "A well-run motel gets a critic about every 7 to 10 days");
        CHECK(M.OnlyWalkIns, "The critic is always an ordinary walk-in, never a regular");
        CHECK(M.Reveals == M.Days.Num() || M.Reveals == M.Days.Num() - 1, "Every critic is unmasked at checkout, once");
        CHECK(M.AlwaysSells && M.NeverNegative, "Four hundred days run without a stuck desk or an empty till going below zero");
    }
    {
        // The same days with and without critics bring the same guests.
        FMotel With, Without;
        With.Fair = Without.Fair = true;
        bool SameGuests = true;
        for (int32 D = 0; D < 60; ++D)
        {
            With.Day();
            Without.Critics.Next = 100000;
            Without.Day();
            for (int32 I = 0; I < FReception::MaxRooms; ++I) SameGuests &= With.Desk.Stays[I].Visitor == Without.Desk.Stays[I].Visitor;
        }
        CHECK(With.Days.Num() > 3 && Without.Days.IsEmpty() && SameGuests, "A critic never replaces a guest or changes who comes");
    }
    {
        FMotel M = Doing();
        M.Critics.Pick = 1;
        M.Desk.Caller = FRegulars::Visitor(FRegulars::Vern);
        const bool Regular = M.Critics.Waiting(M.Desk);
        M.CheckIn(0);
        const bool First = M.Critics.Waiting(M.Desk);
        M.CheckIn(1);
        CHECK(!Regular && !First && M.Critics.Waiting(M.Desk) && M.Critics.Room == INDEX_NONE, "A regular doesn't count toward which walk-in is the critic");
        M.CheckIn(2);
        CHECK(M.Critics.Room == 2 && M.Critics.Pick == INDEX_NONE && M.Critics.Next >= M.Desk.Day + 7 && M.Critics.Next <= M.Desk.Day + 10,
            "Once checked in, the next critic is 7 to 10 days off");
    }
    {
        FMotel M = Doing();
        M.Critics.Pick = 3;
        M.CheckIn(1);
        M.Night();
        CHECK(M.Critics.Room == INDEX_NONE && M.Critics.Pick != INDEX_NONE, "A critic nobody checked in tries again the next day");
    }
    {
        FMotel M = Doing();
        const FString Tell = M.Critics.Carrying(M.Desk);
        M.Critics.Pick = INDEX_NONE;
        const FString Plain = M.Critics.Carrying(M.Desk);
        FReception New;
        M.Desk.Caller = FRegulars::Visitor(FRegulars::Dot);
        CHECK(!Tell.IsEmpty() && !Plain.IsEmpty() && Tell != Plain && M.Critics.Carrying(M.Desk).IsEmpty() && M.Critics.Carrying(New).IsEmpty(),
            "Every walk-in's card says what they carry, a critic's gives them away, and a new motel or a regular shows nothing");
        TArray<FString> Told, Others;
        bool Fits = true;
        M.Desk.Caller = INDEX_NONE;
        for (int32 D = 0; D < 200; ++D)
        {
            M.Desk.Day = 20 + D;
            M.Critics.Pick = 0;
            Told.Add(M.Critics.Carrying(M.Desk));
            M.Critics.Pick = INDEX_NONE;
            Others.Add(M.Critics.Carrying(M.Desk));
            Fits &= Told.Last().Len() <= 45 && Others.Last().Len() <= 45;
        }
        bool Apart = true;
        for (const FString& T : Told) Apart &= !Others.Contains(T);
        CHECK(Apart && Fits, "The tell is fair: nothing a critic carries is ever carried by anyone else, and it fits the card");
    }
}

static void CriticJudgeChecks()
{
    using namespace CriticSim;
    Section("Undercover critics: what they judge");
    {
        FMotel M = Doing();
        const FReceipt Bill = Visit(M);
        CHECK(Bill.Critic == CriticNote::Seen && Bill.Stars == 5 && FReception::Glowing(Bill) && FReception::Reasons(Bill).IsEmpty(), "A stay with nothing wrong gets five stars");
    }
    {
        FMotel M = Doing();
        M.Answers = false;
        const FReceipt Bill = Visit(M);
        CHECK(Bill.Critic && Bill.Missed != GuestAsk::None && Bill.Stars == 4 && !FReception::Glowing(Bill), "An unanswered call costs a critic's star like anyone's");
        FMotel Loud = Doing();
        while (!FReception::Profile(Loud.Desk.Customer()).Quiet) ++Loud.Desk.Next;
        const FReceipt Noise = Visit(Loud);
        CHECK(Noise.Critic && Noise.Noisy && Noise.Stars == 4, "A critic who wants quiet minds the office");
        FMotel Dear = Doing();
        while (Dear.Desk.Price(1) <= Dear.Desk.WillPay(Dear.Desk.Customer())) Dear.Desk.SetRate(1, 1);
        Dear.CheckIn(1);
        Dear.Calls();
        Dear.Night();
        Dear.Checkouts();
        // Every room refurbished, so even the cheapest is over this guest's budget.
        FMotel Fancy = Doing();
        Fancy.Desk.Refurbished = 15;
        Fancy.Desk.OnBooks = Fancy.Desk.Worked = 1;
        while (FReception::Profile(Fancy.Desk.Customer()).Budget != 70) ++Fancy.Desk.Next;
        for (int32 I = 0; I < Fancy.Desk.Receipts.Num(); ++I) Fancy.Desk.Receipts[I].Stars = 4;
        const int32 Short = Fancy.Desk.Lowest(1) - Fancy.Desk.WillPay(Fancy.Desk.Customer());
        const FReceipt Lowest = Visit(Fancy);
        CHECK(Short > 0 && Lowest.Critic == CriticNote::Seen && !Lowest.Over && Lowest.Stars == 5, "A rate the owner couldn't have set any lower is never held against them");
        CHECK(Dear.Desk.Receipts.Last().Over > 0 && Dear.Desk.Receipts.Last().Stars == 4, "A critic minds a rate over their budget");
    }
    {
        FMotel M = Doing();
        M.Fix.Break(Fault::Sign, M.Desk, M.Corner);
        const FReceipt Sign = Visit(M);
        FMotel Two = Doing();
        Two.Fix.Break(Fault::DrinksMachine, Two.Desk, Two.Corner);
        Two.Fix.Break(Fault::IceMachine, Two.Desk, Two.Corner);
        Two.Corner.Stock = 0;
        const FReceipt Both = Visit(Two);
        CHECK(Sign.Critic == (CriticNote::Seen | CriticNote::Sign) && Sign.Stars == 4 && FReception::Reasons(Sign) == FString("Flickering sign"),
            "A sign left flickering costs one star, and the review says so");
        CHECK(Both.Critic == (CriticNote::Seen | CriticNote::Drinks | CriticNote::Ice) && Both.Stars == 4,
            "Two broken things still cost one star, and a broken machine isn't also called empty");
    }
    {
        FMotel M = Doing();
        M.Corner.Stock = 0;
        const FReceipt Dry = Visit(M);
        FMotel None = Doing();
        None.Corner.Owned = 0;
        None.Corner.Stock = 0;
        const FReceipt Bare = Visit(None);
        CHECK(Dry.Critic == (CriticNote::Seen | CriticNote::Empty) && Dry.Stars == 4 && Bare.Critic == CriticNote::Seen && Bare.Stars == 5,
            "An empty drinks machine costs one star, and a motel that never bought one loses nothing");
    }
    {
        // The till holds tonight's power and water and a few dollars more.
        FMotel M = Doing(5, FReception::NightlyCost + 9);
        M.Fix.Break(Fault::Sign, M.Desk, M.Corner);
        M.Corner.Stock = 0;
        const FReceipt Broke = Visit(M);
        FMotel Half = Doing(5, FReception::NightlyCost + 16);
        Half.Fix.Break(Fault::Sign, Half.Desk, Half.Corner);
        Half.Corner.Stock = 0;
        const FReceipt One = Visit(Half);
        CHECK(Broke.Critic == CriticNote::Seen && Broke.Stars == 5, "Nothing the till couldn't pay for is marked down");
        CHECK(One.Critic == (CriticNote::Seen | CriticNote::Sign), "With cash for only one fix, only one is marked down");
        FMotel Paid = Doing(5, FReception::NightlyCost + 15);
        Paid.Fix.Break(Fault::Sign, Paid.Desk, Paid.Corner);
        Paid.Desk.Books.Cash += FReception::SupplyReserve;
        Paid.Fix.Fix(Fault::Sign, Paid.Desk, Paid.Corner);
        Paid.Desk.Books.Cash -= FReception::SupplyReserve;
        CHECK(Paid.Desk.Spendable() == 0 && (Visit(Paid).Critic & CriticNote::Sign), "Parts already paid for only needed the owner's time");
    }
    {
        FMotel M = Doing();
        M.Fix.Break(FRepairs::TapOf(1), M.Desk, M.Corner);
        const FReceipt Fresh = Visit(M);
        FMotel Late = Doing();
        Late.Fix.Break(FRepairs::TapOf(1), Late.Desk, Late.Corner);
        Late.Critics.Pick = INDEX_NONE;
        Late.CheckIn(0);
        Late.Night();
        Late.Checkouts();
        Late.Critics.Pick = 0;
        const FReceipt Dripped = Visit(Late);
        FMotel Next = Doing();
        Next.Fix.Break(FRepairs::TapOf(2), Next.Desk, Next.Corner);
        Next.Critics.Old = Next.Fix.Broken;
        CHECK(Fresh.Critic == CriticNote::Seen && Dripped.Critic == (CriticNote::Seen | CriticNote::Tap) && Dripped.Stars == 4,
            "A tap that began to drip this morning is forgiven; one that dripped all yesterday is not");
        CHECK(Visit(Next).Critic == CriticNote::Seen, "A tap in somebody else's room is not the critic's business");
    }
    {
        FMotel M = Doing();
        M.CheckIn(1);
        M.Calls();
        M.Night();
        M.Fix.Break(Fault::IceMachine, M.Desk, M.Corner);
        M.Corner.Stock = 0;
        M.Checkouts();
        CHECK(M.Desk.Receipts.Last().Critic == CriticNote::Seen, "What breaks or runs out after the owner has gone to bed is never marked down");
    }
    {
        FMotel M = Doing();
        while (!FReception::Profile(M.Desk.Customer()).Quiet) ++M.Desk.Next;
        M.Decor.Rooms[1] = FRoomThemes::Favourite(M.Desk.Customer());
        const FReceipt Bill = Visit(M);
        CHECK(Bill.Critic && !Bill.Noisy && Bill.Stars == 5, "A critic who loves the room's theme forgives the office too");
    }
}

static void CriticRatingChecks()
{
    using namespace CriticSim;
    using R = FReception;
    Section("Undercover critics: the rating");
    auto Of = [](std::initializer_list<int32> Ordinary, int32 CriticStars, std::initializer_list<int32> After)
    {
        R Desk;
        for (int32 S : Ordinary) Desk.Receipts.Add({0, 0, 70, 1, S});
        FReceipt Bill{0, 0, 70, 1, CriticStars};
        Bill.Critic = CriticNote::Seen;
        Desk.Receipts.Add(Bill);
        for (int32 S : After) Desk.Receipts.Add({0, 0, 70, 1, S});
        return Desk.Rating();
    };
    CHECK(Of({5, 5, 5, 5, 5, 5, 5, 5}, 1, {}) == 40 && Of({5, 5, 5, 5, 5, 5, 5, 5}, 3, {}) == 45, "The worst critic takes exactly one star off a 5.0 motel, and a three-star one half a star");
    CHECK(Of({5, 5, 5, 5, 5, 5, 5, 5}, 5, {}) == 50, "A five-star critic leaves a 5.0 motel at 5.0");
    CHECK(Of({5, 5, 5, 5, 5, 5, 4, 5}, 5, {}) == 49 && Of({5, 5, 4, 5, 5, 5, 5, 5}, 5, {}) == 49 && Of({5, 4, 5, 5, 5, 5, 5, 5}, 5, {}) == 50,
        "A great critic pushes two older reviews out, so they can lift a motel to 5.0 sooner");
    CHECK(Of({}, 1, {5, 5, 5, 5, 5, 5, 5}) < 50 && Of({}, 1, {5, 5, 5, 5, 5, 5, 5, 5}) == 50, "Eight good reviews clear a bad critic, the same as any bad review");
    CHECK(Of({}, 5, {}) == 43 && Of({}, 1, {}) == 33, "In a new motel a critic fills two of the borrowed places");
    {
        bool Bounded = true;
        for (int32 Stars = 1; Stars <= 5; ++Stars)
            for (int32 Seed = 0; Seed < 3000; ++Seed)
            {
                R Desk;
                uint32 X = uint32(Seed) * 2654435761u + 1;
                for (int32 I = 0; I < 12; ++I) { X = X * 1664525u + 1013904223u; Desk.Receipts.Add({0, 0, 70, 1, 1 + int32((X >> 16) % 5)}); }
                const int32 Was = Desk.Rating();
                FReceipt Bill{0, 0, 70, 1, Stars};
                Bill.Critic = CriticNote::Seen;
                Desk.Receipts.Add(Bill);
                Bounded &= Desk.Rating() >= Was - 10 && Desk.Rating() <= 50 && Desk.Rating() >= 10;
            }
        CHECK(Bounded, "No critic ever takes more than one star off any motel");
    }
    {
        R Desk;
        for (int32 I = 0; I < 11; ++I) Desk.Receipts.Add({0, 0, 70, 1, 5});
        FReceipt Bill{0, 0, 70, 1, 5};
        Bill.Critic = CriticNote::Seen;
        Desk.Receipts.Add(Bill);
        CHECK(Desk.LifetimeStars() == 60, "Toward the motel's level a critic counts once, like anyone");
    }
    {
        FMotel M = Doing();
        const int32 Night = M.Desk.Day;
        const FReceipt Good = Visit(M);
        const int32 Unprinted = M.Desk.Buzz();
        TArray<int32> Paid;
        bool OnCard = true;
        for (int32 D = Night + 2; D <= Night + 6; ++D)
        {
            M.Desk.Day = D;
            Paid.Add(M.Desk.Buzz());
            FReception Quiet = M.Desk;
            Quiet.Receipts.Last().Critic = 0;
            // Compared on a day whose news leaves budgets alone.
            if (!M.Desk.Road().Pay) OnCard &= M.Desk.WillPay(0) - Quiet.WillPay(0) == Paid.Last();
        }
        CHECK(R::Glowing(Good) && !Unprinted && Paid[0] == R::ColumnPay && Paid[1] == R::ColumnPay && Paid[2] == R::ColumnPay && !Paid[3] && !Paid[4] && OnCard,
            "A glowing column adds $10 to budgets for three days from the morning it is printed");
        CHECK(FCritics::Column(M.Desk, Night + 1) == FCritics::LastVisit(M.Desk) && FCritics::Column(M.Desk, Night) == INDEX_NONE &&
            FCritics::Column(M.Desk, Night + 2) == INDEX_NONE && FCritics::Column(M.Desk, 0) == INDEX_NONE,
            "The column is printed once, with the summary of the day the critic checked out");
        FReceipt Back = Good;
        Back.Critic |= CriticNote::Sign;
        CHECK(!R::Glowing(Back), "A star given back later doesn't turn a complaint into a glowing column");
    }
    {
        bool Fits = true, Rows = true;
        for (int32 Mask = 0; Mask < 64; ++Mask)
            for (int32 Stars = 1; Stars <= 5; ++Stars)
                for (int32 Night = 10; Night < 14; ++Night)
                {
                    FReceipt Bill{0, 0, 70, Night, Stars};
                    Bill.Critic = uint8(CriticNote::Seen);
                    // At most two things are ever broken at once.
                    if (Mask & 1) Bill.Critic |= CriticNote::Drinks | CriticNote::Ice;
                    if (Mask & 2) Bill.Critic |= CriticNote::Empty;
                    Bill.Noisy = Mask & 4;
                    Bill.Over = Mask & 8 ? 20 : 0;
                    Bill.Missed = Mask & 16 ? GuestAsk::WakeUp : GuestAsk::None;
                    const TArray<FString> Said = FCritics::Complaints(Bill);
                    Rows &= Said.Num() >= 1 && Said.Num() <= 3;
                    for (const FString& Line : Said) Fits &= Line.Len() <= 50;
                    Fits &= FString(FCritics::Headline(Bill)).Len() <= 38 && FString(FCritics::Verdict(Bill)).Len() <= 54 && FCritics::Effect(Bill).Len() <= 66;
                }
        CHECK(Fits && Rows, "Every headline, verdict and list of complaints fits its place on the page");
    }
}

static void CriticSaveChecks()
{
    using namespace CriticSim;
    Section("Undercover critics: saves and long runs");
    {
        // Save and load at every stage of every day for a while, beside a motel that never does.
        FMotel A, B;
        A.Mends = B.Mends = false;
        bool Same = true, Read = true;
        auto Reload = [&]
        {
            FMotelSnapshot S;
            Read &= S.Read(B.Snapshot().Write());
            B.Load(S);
            Same &= CriticSim::Same(A, B) && A.Desk.Rating() == B.Desk.Rating() && A.Desk.Buzz() == B.Desk.Buzz();
        };
        for (int32 D = 0; D < 60; ++D)
        {
            for (FMotel* M : {&A, &B}) { M->Checkouts(); M->Chores(); }
            Reload();
            for (FMotel* M : {&A, &B}) { M->Sell(); M->Calls(); }
            Reload();
            for (FMotel* M : {&A, &B}) M->Night();
            Reload();
        }
        bool Reviews = A.Desk.Receipts.Num() == B.Desk.Receipts.Num();
        for (int32 I = 0; Reviews && I < A.Desk.Receipts.Num(); ++I)
            Reviews &= A.Desk.Receipts[I].Critic == B.Desk.Receipts[I].Critic && A.Desk.Receipts[I].Stars == B.Desk.Receipts[I].Stars;
        CHECK(Read && Same && Reviews && A.Days.Num() >= 3, "Saving and loading at any point brings the same critic and the same review");
    }
    {
        FMotelSnapshot Old;
        CHECK(Old.Read("version=1\nday=40\n") && Old.Critics.Next == FCritics::FirstDay && Old.Critics.Pick == INDEX_NONE && Old.Critics.Room == INDEX_NONE,
            "A save from before critics loads as a motel none has visited");
        FMotelSnapshot Bad;
        CHECK(Bad.Read("version=1\nday=12\nreceipts=2\nreceipt.0.visitor=9\nreceipt.0.critic=9\nreceipt.1.visitor=0\nreceipt.1.critic=8\n"
            "critic.next=900000\ncritic.room=5\ncritic.pick=77\ncritic.served=-4\ncritic.notes=999\ncritic.old=99999\n") &&
            !Bad.Desk.Receipts[0].Critic && !Bad.Desk.Receipts[1].Critic && Bad.Critics.Next <= 22 && Bad.Critics.Room == INDEX_NONE && !Bad.Critics.Notes &&
            Bad.Critics.Served == 0 && Bad.Critics.Pick < FReception::MaxRooms,
            "A damaged save can't make a regular a critic, seat one in an empty room or put them off for years");
    }
    {
        FMotel Careful;
        int32 Low = 50, Fives = 0;
        // Opens the wing as soon as it is earned, so critics stay in all six rooms.
        for (int32 D = 0; D < 200; ++D)
        {
            Careful.Day();
            Careful.Desk.OpenWing(Careful.Rooms);
            if (Careful.Desk.Level() < 4) continue;
            Low = FMath::Min(Low, Careful.Desk.Rating());
            Fives += Careful.Desk.Rating() == 50;
        }
        int32 Glowing = 0, Seen = 0;
        for (const FReceipt& Bill : Careful.Desk.Receipts) { Seen += Bill.Critic != 0; Glowing += FReception::Glowing(Bill); }
        std::printf("        careful owner: %d critics, %d glowing, 5.0 on %d mornings, lowest %d.%d\n", Seen, Glowing, Fives, Low / 10, Low % 10);
        CHECK(Seen > 15 && Glowing == Seen && Fives > 0, "A careful owner gets only glowing columns and still reaches 5.0");
        CHECK(Careful.Desk.Wing && Careful.AlwaysSells && Careful.NeverNegative, "The careful motel opens its wing, and never sticks or runs out of money");
    }
    {
        FMotel Lazy;
        Lazy.Corner.Owned = 3;
        Lazy.Mends = Lazy.Fills = false;
        int32 Worst = 50, Fives = 0, Drops = 0, Last = 40;
        for (int32 D = 0; D < 400; ++D)
        {
            Lazy.Day();
            const int32 Rated = Lazy.Desk.Rating();
            Worst = FMath::Min(Worst, Rated);
            Fives += Rated == 50;
            Drops += Rated < Last;
            Last = Rated;
        }
        int32 Marked = 0, Seen = 0;
        for (const FReceipt& Bill : Lazy.Desk.Receipts) { Seen += Bill.Critic != 0; Marked += Bill.Critic > CriticNote::Seen; }
        std::printf("        never mends or fills: %d critics, %d marked down, lowest %d.%d, 5.0 on %d mornings, till $%d\n", Seen, Marked, Worst / 10, Worst % 10, Fives, Lazy.Desk.Books.Cash);
        CHECK(Seen > 20 && Marked * 2 > Seen && Drops > 10, "An owner who never mends anything keeps losing ground to critics");
        CHECK(Worst >= 40 && Fives > 0 && Lazy.AlwaysSells && Lazy.NeverNegative, "Even then the motel recovers every time and stays in business");
    }
    {
        FMotel Rough;
        Rough.Mends = Rough.Fills = Rough.Answers = Rough.Fair = false;
        for (int32 D = 0; D < 300; ++D) Rough.Day();
        std::printf("        careless owner: %d critics in 300 days, rated %d.%d\n", Rough.Days.Num(), Rough.Desk.Rating() / 10, Rough.Desk.Rating() % 10);
        CHECK(Rough.AlwaysSells && Rough.NeverNegative && Rough.Days.Num() <= 3 && Rough.Desk.Day == 301, "A careless motel rarely reaches 4.2, so critics leave it alone and it carries on");
        // It mends its ways.
        Rough.Mends = Rough.Fills = Rough.Answers = Rough.Fair = true;
        bool Five = false;
        for (int32 D = 0; D < 30; ++D) { Rough.Day(); Five |= Rough.Desk.Rating() == 50; }
        CHECK(Five, "And it can still climb to 5.0 once it mends its ways");
    }
}
