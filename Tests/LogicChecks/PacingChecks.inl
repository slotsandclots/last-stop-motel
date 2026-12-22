// The pace of the whole economy: what there is to save for, from day 1 to the five-star ending and after it.
// Included after VipChecks.inl, whose VipSim it uses. Three made-up owners play the game's own rules, night by night in the
// desk's order (Reception.cpp), and everything they buy is written down. They are not real players: they never
// tire, wander off or forget to save, and a day is a day however long it takes. The checks below keep the shape
// of the climb, with room for later tuning, and never the exact day of anything.

namespace PacingSim
{
    using R = FReception;

    // How one kind of owner runs the place. "One in N" numbers are 0 for never.
    struct FHabits
    {
        const char* Name;
        // Rates: asked under what the guest hopes to pay, and one guest in Greedy is asked this much over it.
        int32 Under;
        int32 Greedy;
        int32 Over;
        // One call in MissCalls goes unanswered, and one wish or quiet guest in MissWishes gets the wrong room.
        int32 MissCalls;
        int32 MissWishes;
        // Rooms they get round to cleaning in a day by themselves. A housekeeper does the rest.
        int32 Cleans;
        // Days something broken waits.
        int32 MendAfter;
        // 0 says no to every weekend event, 1 says yes and does nothing for it, 2 does the whole list.
        int32 Events;
        // Dollars kept in hand on top of what the game holds back.
        int32 Cushion;
        // How many of the crew they hire, and from which day.
        int32 Crew;
        int32 HiresFrom;
        // How breakfast comes out once there is a counter: one of Fed's, or none for an owner who never makes it.
        uint8 Cooks;
    };
    inline constexpr FHabits Careful = {"careful", 0, 0, 0, 0, 0, 6, 0, 2, 0, 1, 5, Fed::Golden};
    inline constexpr FHabits Average = {"average", 5, 6, 8, 6, 6, 4, 1, 2, 40, 2, 6, Fed::Soft};
    inline constexpr FHabits Sloppy = {"sloppy", 0, 2, 12, 2, 3, 3, 3, 1, 0, 2, 8, Fed::None};

    // What an owner buys first when several things are within reach. Each is only an order of the same list.
    // Nothing never buys anything at all.
    enum class ETaste : uint8 { Cheapest, SuitesOnly, BigFirst, Nothing };

    // Everything money can buy once, in one list. Wages, stock and repairs are not goals.
    enum EGoal : int32 { Cloth, Cart, Express, Ice, Drinks, Refurb1, Refurb2, Refurb3, Refurb4, Kit1, Kit2, Lot, Wing, Neon, Donut, Cowboy, Haunted, Ufo, Gold1, Gold2, Gold3, Gold4, Gold5, Gold6, Pool1, Pool2, Pool3, Pool4, Counter, HelpYourself, Goals };
    struct FDayLine
    {
        int32 Day = 0, Cash = 0, Level = 0, Stars = 0, Takings = 0;
        // Things bought today, how many of them cost $1,000 or more, and what they cost together.
        int32 Bought = 0, Grand = 0, Spent = 0;
        // After shopping: how many days of takings away the nearest thing the motel has earned is, or -1 when
        // everything earned is bought.
        int32 DaysAway = 0;
    };

    struct FRun
    {
        FHabits H;
        ETaste Taste;
        VipSim::FMotel M;
        FToolkit Tools;
        FRepairs Faults;
        FCritics Critics;
        FMotelEvents Events;
        FLostAndFound Finds;
        FHallOfFame Hall;
        FFame Fame;
        FGoldStars Gold;
        FSwimPool Pool;
        FBreakfast Kitchen;
        FNightDesk Late;
        // Hires all the way up to the night auditor, and keeps a clean room free on the nights they have a feeling about.
        bool NightOwl = false;
        int32 Keep = INDEX_NONE;
        TArray<FString> News;
        std::vector<FDayLine> Days;
        int32 BoughtOn[Goals] = {};
        int32 Broken[Fault::Count] = {};
        int32 Calls = 0, Wishes = 0, Seated = 0;
        int32 EventsHeld = 0, EventsNet = 0;
        // Stars a swim gave back, and mornings the pool was closed.
        int32 Saved = 0, Green = 0;
        int32 Breakfasts = 0;
        // The day each line of the road to five stars got its tick, and the first day with all of them.
        int32 TickedOn[RoadStep::Count] = {};
        int32 RoadDone = 0;
        bool Sound = true;

        // Luck moves which guests an owner slips up with, what breaks and what gets left behind.
        FRun(const FHabits& Habits, ETaste Likes = ETaste::Cheapest, int32 Luck = 0) : H(Habits), Taste(Likes), M(0, 1, 5)
        {
            Calls = Luck;
            Wishes = Luck * 2;
            Seated = Luck * 3;
            Finds.Seed += uint32(Luck) * 7919u;
            Faults.Seed += uint32(Luck) * 104729u;
            M.Desk = R{};
            M.Corner = FVending{};
            M.Book = FRegulars{};
            M.Vips = FVips{};
            // As a new game starts: 103 ready, 104 taken, the other two dirty.
            M.Rooms[0].Restore(int32(ERoomState::Dirty), Chore::Full);
            M.Rooms[1].Restore(int32(ERoomState::Dirty), Chore::Full);
        }
        // With the whole road done and only the 5.0 missing, which the game says in so many words, most owners mind every
        // guest until they have it. An owner who is Careless doesn't, and may wait weeks for eight good reviews in a row.
        bool Careless = false;
        bool Minding() const { return RoadDone && !Fame.Famous() && !Careless; }
        bool Slip(int32& Count, int32 OneIn) const { return OneIn && ++Count % OneIn == 0 && !Minding(); }

        int32 PriceOf(int32 G) const
        {
            if (G >= Counter) return G == Counter ? FBreakfast::Price : FBreakfast::SignPrice;
            if (G <= Express) return FToolkit::Price(G);
            if (G <= Drinks) return FVending::Price(G == Ice ? Machine::Ice : Machine::Vending);
            if (G <= Refurb4) return R::RefurbPrice;
            if (G <= Kit2) return FRoomThemes::Kit(G - Kit1 + 1).Price;
            if (G == Wing) return MotelPlan::WingPrice;
            if (G < Cowboy) return FSiteWorks::Plan(WorkOf(G)).Price;
            if (G >= Pool1) return FSwimPool::Plan(G - Pool1).Price;
            if (G >= Gold1) return FGoldStars::FirstPrice + FGoldStars::PriceStep * (G - Gold1);
            return FSuites::Plan(G - Cowboy).Price;
        }
        static int32 WorkOf(int32 G) { return G == Lot ? SiteWork::Lot : G == Neon ? SiteWork::Sign : SiteWork::Donut; }
        // Whether the level and the rating are there, whatever the cash.
        bool IsEarned(int32 G) const
        {
            const R& D = M.Desk;
            if (G == Counter) return D.Level() >= FBreakfast::GateLevel;
            if (G == HelpYourself) return Kitchen.Owned && Kitchen.Made >= FBreakfast::SignAfter;
            if (G < Lot) return true;
            if (G == Wing) return D.WingEarned();
            if (G < Cowboy) return D.WorkEarned(WorkOf(G)) && M.Corner.WorkReady(WorkOf(G));
            if (G >= Pool1) return G - Pool1 == Pool.Built && !Pool.Working() && D.Level() >= FSwimPool::Plan(G - Pool1).Level && D.Rating() >= FSwimPool::Plan(G - Pool1).Rating;
            // Only the next star is ever for sale, for whichever room is ready for it.
            if (G >= Gold1) return G - Gold1 == Gold.Count() && D.Level() >= FGoldStars::GateLevel && StarRoom() != INDEX_NONE;
            return D.Level() >= FSuites::Plan(G - Cowboy).Level && D.Rating() >= FSuites::Plan(G - Cowboy).Rating;
        }
        bool Wants(int32 G) const { return Taste != ETaste::Nothing && (Taste != ETaste::SuitesOnly || G < Lot || G >= Cowboy); }
        // What is still to buy and earned, cheapest first or dearest first.
        std::vector<int32> Wanted() const
        {
            std::vector<int32> List;
            for (int32 G = 0; G < Goals; ++G) if (!BoughtOn[G] && Wants(G) && IsEarned(G)) List.push_back(G);
            std::stable_sort(List.begin(), List.end(), [&](int32 A, int32 B) { return Taste == ETaste::BigFirst ? PriceOf(A) > PriceOf(B) : PriceOf(A) < PriceOf(B); });
            return List;
        }
        // The money for a goal right now, by the game's own rule for that kind of purchase, less the owner's cushion.
        int32 MoneyFor(int32 G) const { return FMath::Max(0, M.Desk.ProjectBudget() - H.Cushion); }
        // A plain room for a kit from the near end, or for a suite from the far end.
        int32 EmptyRoom(bool Far) const
        {
            for (int32 K = 0; K < M.Desk.Rooms(); ++K)
            {
                const int32 I = Far ? M.Desk.Rooms() - 1 - K : K;
                if (M.Desk.Stays[I].Visitor == INDEX_NONE && M.Themes.SuiteIn(I) == Suite::None && (Far || M.Themes.In(I) == RoomTheme::None)) return I;
            }
            return INDEX_NONE;
        }
        // The first room that could have a gold star, guest or not.
        int32 StarRoom() const
        {
            for (int32 I = 0; I < M.Desk.Rooms(); ++I)
                if (!Gold.In(I) && (I >= R::FirstRooms || M.Desk.IsRefurbished(I))) return I;
            return INDEX_NONE;
        }
        FRoadToFive Road() const { return FRoadToFive::Of(M.Desk, M.Themes, Gold, Fame.Hosted, Pool); }
        bool Buy(int32 G)
        {
            R& D = M.Desk;
            if (PriceOf(G) > MoneyFor(G)) return false;
            const int32 Cash = D.Books.Cash, Kept = Cash - D.Spendable();
            bool Paid = false;
            if (G >= Counter) Paid = (G == Counter ? Kitchen.Buy(D) : Kitchen.BuySign(D)) == EBreakfastSale::Done;
            else if (G <= Express) Paid = Tools.Buy(G, D);
            else if (G <= Drinks) Paid = M.Corner.Buy(G == Ice ? Machine::Ice : Machine::Vending, D);
            else if (G <= Refurb4) Paid = D.Refurbish(G - Refurb1);
            else if (G <= Kit2) { const int32 I = EmptyRoom(false); Paid = I != INDEX_NONE && M.Themes.Buy(I, G - Kit1 + 1, D) == EThemeSale::Done; }
            else if (G == Wing) Paid = D.OpenWing(M.Rooms);
            else if (G < Cowboy) Paid = M.Corner.BuyWork(WorkOf(G), D);
            else if (G >= Pool1) Paid = Pool.Buy(D) == EPoolSale::Done;
            else if (G >= Gold1) Paid = Gold.Buy(StarRoom(), D) == EGoldSale::Done;
            else { const int32 I = EmptyRoom(true); Paid = I != INDEX_NONE && M.Themes.BuySuite(I, G - Cowboy, D) == ESuiteSale::Done; }
            if (!Paid) return false;
            D.Decor = FVips::Decor(M.Themes);
            // No purchase ever touches what is kept back for the night, or charges anything but its price.
            Sound &= D.Books.Cash == Cash - PriceOf(G) && D.Books.Cash >= Kept;
            BoughtOn[G] = D.Day;
            return true;
        }
        void Shop(FDayLine& Line)
        {
            R& D = M.Desk;
            for (int32 J = 0; J < H.Crew && D.Day >= H.HiresFrom + J * 3; ++J)
                if (!D.Employs(J) && D.Spendable() >= R::WageOf(J) + 48) D.Employ(J);
            for (int32 G : Wanted())
            {
                // An owner saving for something dear walks past the small things only when they mean to.
                if (!Buy(G)) { if (Taste == ETaste::BigFirst && PriceOf(G) <= 5 * Usual()) break; continue; }
                ++Line.Bought;
                Line.Grand += PriceOf(G) >= 1000;
                Line.Spent += PriceOf(G);
            }
            const std::vector<int32> Left = Wanted();
            int32 Least = 100000;
            for (int32 G : Left) Least = FMath::Min(Least, FMath::Max(0, PriceOf(G) - MoneyFor(G)));
            Line.DaysAway = Left.empty() ? -1 : (Least + Usual() - 1) / Usual();
        }
        // What a day usually puts in the till before anything is bought, from the last five.
        int32 Usual() const
        {
            int32 Sum = 0, N = 0;
            for (int32 I = int32(Days.size()) - 1; I >= 0 && N < 5; --I, ++N) Sum += Days[I].Takings;
            return N ? FMath::Max(40, Sum / N) : 150;
        }
        int32 Rate(int32 Guest, int32 Room)
        {
            const R& D = M.Desk;
            const int32 Bonus = D.IsRefurbished(Room) ? R::RefurbBonus : 0;
            const bool Greedy = Slip(Seated, H.Greedy);
            int32 Ask = (D.WillPayIn(Guest, Room) - Bonus + (Greedy ? H.Over : -H.Under)) / 5 * 5;
            Ask = FMath::Clamp(Ask, D.Floor(), D.TopRate(Room));
            const int32 Reg = FRegulars::Waiting(D), Vip = FVips::Waiting(D);
            if (!Greedy)
                while (Ask > D.Floor() && ((Reg != INDEX_NONE && FRegulars::Wish(Reg) == EWish::SamePrice && !M.Book.Grants(D, Reg, Room, Ask + Bonus)) ||
                    (Vip != INDEX_NONE && FVips::Card(Vip).Wish == EVipWish::Rate && !FVips::Grants(D, Vip, Room, Ask + Bonus)))) Ask -= 5;
            return Ask;
        }
        bool Seat()
        {
            R& D = M.Desk;
            const int32 Guest = D.Customer(), Reg = FRegulars::Waiting(D), Vip = FVips::Waiting(D);
            if (Guest == INDEX_NONE) return false;
            const bool Fussy = Reg != INDEX_NONE || Vip != INDEX_NONE || R::Profile(Guest).Quiet;
            const bool Wrong = Fussy && Slip(Wishes, H.MissWishes);
            int32 Best = INDEX_NONE, Top = -100000;
            for (int32 I = 0; I < D.Rooms(); ++I)
            {
                if (!M.Rooms[I].Available() || D.Stays[I].Visitor != INDEX_NONE) continue;
                const bool Suits = (Reg == INDEX_NONE || M.Book.Grants(D, Reg, I, D.Lowest(I))) && FVips::Grants(D, Vip, I, D.Lowest(I)) && !(R::Profile(Guest).Quiet && D.Noisy(I));
                // As the clerk does, the room worth keeping for 3 AM goes last.
                const int32 Score = (Suits != Wrong ? 1000 : 0) - (I == Keep ? 500 : 0) + (M.Themes.Loves(Guest, I) ? 200 : 0) + D.ExtraIn(I) - (D.Noisy(I) ? 0 : 5);
                if (Score > Top) { Best = I; Top = Score; }
            }
            if (Best == INDEX_NONE) return false;
            D.Prices[Best] = Rate(Guest, Best);
            if (D.TooDear(Best)) D.Prices[Best] = D.Floor();
            if (!M.CheckIn(Best)) return false;
            Pool.Swim(Best, D);
            Critics.Seat(D, Best, Faults);
            const uint8 Ask = D.Stays[Best].Ask;
            if (Ask != GuestAsk::None)
            {
                D.Stays[Best].AskState = EAskState::Waiting;
                if (!Slip(Calls, H.MissCalls) || (Ask == GuestAsk::WakeUp && D.Employs(Crew::Clerk))) D.Answer(Best, Ask);
            }
            return true;
        }
        void Note()
        {
            const FRoadToFive Now = Road();
            for (int32 I = 0; I < RoadStep::Count; ++I) if (!TickedOn[I] && Now.Met(I)) TickedOn[I] = M.Desk.Day;
            if (!RoadDone && Now.All()) RoadDone = M.Desk.Day;
        }
        void Day()
        {
            R& D = M.Desk;
            FDayLine Line;
            Line.Day = D.Day;
            const int32 Before = D.Books.Entries.Num();
            if (H.Cooks && Kitchen.Serve(D, H.Cooks)) ++Breakfasts;
            while (D.Due() != INDEX_NONE)
            {
                const int32 I = D.Due();
                if (!M.Themes.Collect(D, I, M.Rooms[I])) { Sound = false; return; }
                Gold.Forgive(D);
                Saved += Pool.Thank(D);
                Kitchen.Thank(D);
                Critics.Review(D, I);
                M.Book.Remember(D);
                Hall.Hang(M.Vips.Remember(D, News), D.Day, D);
                Finds.Leave(I, D.Receipts.Last().Visitor, D.Receipts.Num() - 1, D.Day, M.Rooms[I].Left());
                Fame.Check(D, Road());
                Note();
            }
            News.Reset();
            M.Book.News.Reset();
            if (H.MendAfter < 3) for (int32 S = 0; S < Suite::Count; ++S) M.Themes.Settle(S);
            // Keep one of each find, sell the rest.
            for (int32 I = 0; I < Finds.Finds.Num(); ++I)
                if (Finds.Finds[I].State == EFindState::Unclaimed && !Finds.Display(I, D.Day)) Finds.Sell(I, D);
            for (int32 I = 0; I < FMotelEvents::Spots && H.Events == 2; ++I) Events.ClearHeap(I, D);
            // Leaves wait as long as anything broken does.
            if (Pool.Dirty() && Pool.Nights >= FSwimPool::ClearNights + H.MendAfter) for (int32 I = 0; I < FPoolPlace::Spots; ++I) Pool.Skim(I);
            Green += Pool.HasWater() && !Pool.Open();
            // The day's cleaning comes out of the till before any treats, whoever does it.
            const int32 Hands = D.Employs(Crew::Housekeeper) ? D.Rooms() : H.Cleans;
            int32 Cleaned = 0;
            for (int32 K = 0; K < D.Rooms() && Cleaned < Hands; ++K)
            {
                const int32 I = D.Rooms() - 1 - K;
                if (M.Rooms[I].State() != ERoomState::Dirty || !D.Buy(ELedger::Supplies, R::RoomSupplies)) continue;
                CleanAndInspect(M.Rooms[I]);
                Finds.Discover(I, 0);
                ++Cleaned;
            }
            for (int32 T = 0; T < Fault::Count; ++T)
            {
                Broken[T] = Faults.IsBroken(T) ? Broken[T] + 1 : 0;
                if (Broken[T] > H.MendAfter && !(FRepairs::IsTap(T) && D.Stays[FRepairs::TapRoom(T)].Visitor != INDEX_NONE))
                    for (int32 Go = 0; Go < FRepairs::Steps; ++Go) Faults.Fix(T, D, M.Corner);
            }
            if (Events.Offered())
            {
                const int32 Cash = D.Books.Cash;
                if (!H.Events) Events.Decline(D);
                else if (Events.Accept(D)) EventsNet += D.Books.Cash - Cash;
            }
            for (int32 I = 0; I < FMotelEvents::Spots && H.Events == 2; ++I) Events.SetUp(I);
            Shop(Line);
            Fame.Check(D, Road());
            Note();
            while (M.Corner.CanLoad() && FVending::OrderCase(D)) M.Corner.Load();
            if (M.Corner.Has(Machine::Vending)) M.Corner.ItemPrice = 3;
            const int32 Units[3] = {4, 4, 4};
            FNightView ThreeAm{D, M.Rooms, M.Book, M.Themes, M.Corner, Units, Events.Today(D), Events.Booked() && Events.Date == D.Day + 1};
            const bool Hold = NightOwl && !Late.Complete() && D.Employs(Crew::Auditor) && Late.Coming(D, D.Day, ThreeAm.PartyTonight, ThreeAm.PartyTomorrow);
            Keep = Hold ? Late.Keeps(D, M.Rooms, M.Themes) : INDEX_NONE;
            while ((!Hold || !D.Staying() || FNightDesk::Clean(ThreeAm) > 1) && Seat()) {}
            // Never stuck: somebody is staying every night, so every night can end.
            if (!D.Staying()) { Sound = false; return; }
            FSupplyStock Shelf;
            if (H.Events != 2) Shelf = FSupplyStock{{1, 1, 1}, {0, 0, 0}};
            Critics.Dusk(D, Faults, M.Corner);
            for (int32 I = 0; I < D.Rooms() && D.Employs(Crew::Clerk); ++I) D.Answer(I, GuestAsk::WakeUp);
            M.Vips.Dusk(D, M.Corner);
            Faults.PayDrips(D);
            if (Events.Dusk(D, M.Rooms, M.Corner, Faults, Shelf)) { ++EventsHeld; EventsNet += Events.Last.Total(); Fame.Host(Events.Last); }
            if (!M.Corner.CloseNight(D)) { Sound = false; return; }
            D.Report = 0;
            Faults.Night(D, M.Corner);
            Finds.Night(D, D.Day - 1);
            Critics.Morning(D);
            M.Book.Morning(D);
            M.Vips.Morning(D, M.Corner, M.Book.News);
            Events.Morning(D, M.Corner, M.Book.News);
            Pool.Morning(D, D.Employs(Crew::Handyman) && !Faults.Count(), M.Book.News);
            ThreeAm.PartyTomorrow = Events.Today(D);
            Late.Close(ThreeAm);
            for (int32 I = Before; I < D.Books.Entries.Num(); ++I) Line.Takings += D.Books.Entries[I].Amount;
            Line.Takings += Line.Spent;
            Line.Cash = D.Books.Cash;
            Line.Level = D.Level();
            Line.Stars = D.Rating();
            Sound &= D.Books.Cash >= 0;
            Days.push_back(Line);
        }
        FRun& Play(int32 Until) { while (Sound && M.Desk.Day <= Until) Day(); return *this; }

        // ----- What a run looked like, from day From to day To -----
        int32 LastBuy() const { int32 On = 0; for (int32 G = 0; G < Goals; ++G) On = FMath::Max(On, BoughtOn[G]); return On; }
        int32 LongestWait(int32 To) const
        {
            int32 Last = 1, Most = 0;
            for (const FDayLine& L : Days) if (L.Day <= To && (L.Bought || L.Day == To)) { Most = FMath::Max(Most, L.Day - Last); Last = L.Day; }
            return Most;
        }
        int32 MostGrandInADay() const { int32 Most = 0; for (const FDayLine& L : Days) Most = FMath::Max(Most, L.Grand); return Most; }
        // The most days of takings the nearest earned thing was ever away.
        int32 Farthest() const { int32 Most = 0; for (const FDayLine& L : Days) Most = FMath::Max(Most, L.DaysAway); return Most; }
        // The longest run of days with nothing earned to save for.
        int32 LongestIdle(int32 To) const
        {
            int32 Now = 0, Most = 0;
            for (const FDayLine& L : Days) { if (L.Day > To) break; Now = L.DaysAway < 0 ? Now + 1 : 0; Most = FMath::Max(Most, Now); }
            return Most;
        }
        // What was in the till on an ordinary night until the road was done.
        int32 UsualCash() const
        {
            int64 Sum = 0;
            int32 N = 0;
            for (const FDayLine& L : Days) { if (RoadDone && L.Day >= RoadDone) break; Sum += L.Cash; ++N; }
            return N ? int32(Sum / N) : 0;
        }
        void Print() const
        {
            std::printf("        (%s: lot %d, wing %d, neon %d, donut %d, cowboy %d, haunted %d, UFO %d, five stars %d; longest wait between purchases %d days, longest with nothing to save for %d)\n", H.Name,
                BoughtOn[Lot], BoughtOn[Wing], BoughtOn[Neon], BoughtOn[Donut], BoughtOn[Cowboy], BoughtOn[Haunted], BoughtOn[Ufo], Fame.Day, LongestWait(LastBuy()), LongestIdle(LastBuy() - 1));
            std::printf("            breakfast: counter %d, sign %d, made by hand %d times\n", BoughtOn[Counter], BoughtOn[HelpYourself], Breakfasts);
            std::printf("            the road: level %d, wing %d, donut %d, suites %d, photos %d, events %d, gold stars %d, pool %d (bought %d, %d, %d, %d; %d stars given back, green on %d mornings); $%d in the till at the end\n", TickedOn[RoadStep::Level], TickedOn[RoadStep::Wing],
                TickedOn[RoadStep::Donut], TickedOn[RoadStep::Suites], TickedOn[RoadStep::Photos], TickedOn[RoadStep::Events], TickedOn[RoadStep::Stars], TickedOn[RoadStep::Pool],
                BoughtOn[Pool1], BoughtOn[Pool2], BoughtOn[Pool3], BoughtOn[Pool4], Saved, Green, M.Desk.Books.Cash);
        }
    };
}

static void PacingChecks()
{
    using namespace PacingSim;
    Section("The pace of the climb");
    constexpr int32 Lucks = 4, Span = 130;
    std::printf("        (the day each made-up owner buys or reaches something, 0 for not in %d days)\n", Span);
    bool Sound = true, Steady = true, Near = true, OneAtATime = true, Lasts = true, Climbs = true, Arrives = true, Spends = true, Works = true, Ignored = true;
    for (const FHabits& Who : {Careful, Average, Sloppy})
        for (ETaste Taste : {ETaste::Cheapest, ETaste::SuitesOnly, ETaste::BigFirst})
            for (int32 Luck = 0; Luck < Lucks; ++Luck)
            {
                FRun Run(Who, Taste, Luck);
                Run.Play(Span);
                if (Taste == ETaste::Cheapest && !Luck) Run.Print();
                Sound &= Run.Sound;
                OneAtATime &= Run.MostGrandInADay() <= 1;
                const bool Lax = Who.Name == Sloppy.Name;
                if (Lax) Ignored &= !Run.EventsHeld || (Run.EventsNet < 0 && Run.EventsNet >= -40 * Run.EventsHeld);
                // An owner who turns down the wing and the works has chosen to wait for the suites.
                if (Taste == ETaste::SuitesOnly) continue;
                if (Lax)
                {
                    // Careless owners get less, later, but they do get there.
                    for (int32 G : {Lot, Wing, Neon, Donut, Cowboy}) Works &= Run.BoughtOn[G] > 0 && Run.BoughtOn[G] <= 60;
                    continue;
                }
                // The money goes somewhere the whole way: about two days of late takings in the till on an ordinary night.
                Spends &= Run.UsualCash() <= 3500;
                Arrives &= Run.RoadDone > 0 && Run.RoadDone <= 95 && Run.Fame.Day >= Run.RoadDone && Run.Fame.Day <= Run.RoadDone + 10;
                Steady &= Run.LongestWait(Run.LastBuy()) <= 11 && Run.LongestIdle(Run.LastBuy() - 1) <= 6;
                Near &= Run.Farthest() <= 12;
                Lasts &= Run.BoughtOn[Ufo] >= 23 && Run.BoughtOn[Ufo] <= 80;
                if (Who.Name == Careful.Name) Climbs &= Run.Fame.Day >= 60 && Run.Fame.Day <= 90 && Run.LastBuy() >= Run.Fame.Day - 7;
            }
    CHECK(Sound, "Three kinds of owner in 36 runs: a guest every night, no debt, and no purchase touches the money kept for the night");
    CHECK(Steady, "Until everything is bought, a careful or an average owner never waits 12 days for the next purchase, or a week with nothing to save for");
    CHECK(Near, "What they save for next is never more than 12 days of takings away");
    CHECK(OneAtATime, "Nobody buys two things of $1,000 or more on one day, even an owner who skips the wing and the works to save for suites");
    CHECK(Lasts, "The dearest suite takes at least three weeks, and an average owner gets it within 80 days, gold stars, pool and all");
    CHECK(Climbs, "A careful owner takes 60 to 90 days to the five-star ending, and is still buying things in its last week");
    CHECK(Arrives, "An average owner finishes the road to five stars within 95 days, and minding every guest from then on has the 5.0 ten days later at most");
    CHECK(Spends, "On the way there the till holds $3,500 or less on an ordinary night, so the money never piles up");
    CHECK(Works, "A sloppy owner gets the lot, the wing, the neon, the donut and the cowboy suite within 60 days");
    CHECK(Ignored, "A sloppy owner who accepts events and ignores them loses a little on them, $40 each at most");

    // The same average owner, who goes on making the usual mistakes to the end.
    {
        bool Ends = true;
        int32 Latest = 0, Most = 0;
        for (int32 Luck = 0; Luck < 16; ++Luck)
        {
            FRun Same(Average, Luck % 2 ? ETaste::BigFirst : ETaste::Cheapest, Luck);
            Same.Careless = true;
            Same.Play(200);
            Ends &= Same.Sound && Same.Fame.Famous();
            Latest = FMath::Max(Latest, Same.Fame.Day);
            Most = FMath::Max(Most, Same.Fame.Day - Same.RoadDone);
        }
        std::printf("        (an average owner who never takes more care is famous on day %d at the latest, up to %d days after the road is done)\n", Latest, Most);
        CHECK(Ends, "An average owner who never takes more care still gets the ending within 200 days");
    }

    // The night desk, for an owner who hires everyone and keeps a room for it, against the same owner with four staff.
    {
        int32 With = 0, Without = 0, Log = 0, Full = 0, Took = 0, Paid = 0, Pay = 0;
        bool Fine = true;
        for (FHabits Who : {Careful, Average})
            for (int32 Luck = 0; Luck < Lucks; ++Luck)
            {
                Who.Crew = Crew::Runner + 1;
                FRun Four(Who, ETaste::Cheapest, Luck);
                Four.Play(130);
                Who.Crew = Crew::Count;
                FRun Five(Who, ETaste::Cheapest, Luck);
                Five.NightOwl = true;
                Five.Play(130);
                Fine &= Four.Sound && Five.Sound && Four.Fame.Famous() && Five.Fame.Famous() && FMath::Abs(Five.Fame.Day - Four.Fame.Day) <= 14;
                With += Five.Fame.Day;
                Without += Four.Fame.Day;
                Log += Five.Late.Entries();
                Full += Five.Late.Complete();
                for (int32 Since : Five.Late.Since) if (Five.Late.Complete()) Took = FMath::Max(Took, Since);
                Paid += Five.M.Desk.Books.Total(ELedger::NightDesk);
                Pay += FNightDesk::Wage * 120;
            }
        std::printf("        (the ending comes on day %d on average with a night auditor and a room kept for them, day %d without; by day 130 the log has %.1f of 12 entries, %d of 8 are full, the last on day %d; 3 AM guests paid $%d a motel)\n",
            With / 8, Without / 8, Log / 8., Full, Took, Paid / 8);
        CHECK(Fine, "The night auditor never moves the ending by more than two weeks, and nobody is stuck");
        CHECK(Full == 8 && Took <= 120, "An owner who keeps a room for them fills the night log within 120 days");
        CHECK(Paid < Pay, "Over a whole game 3 AM guests pay less than the auditor costs");
    }

    // A tidy owner who never invests has the 5.0 and the level, and that is not enough.
    {
        FRun Idle(Careful, ETaste::Nothing);
        Idle.Play(150);
        CHECK(Idle.Sound && !Idle.Fame.Famous() && Idle.M.Desk.Rating() == FFame::Goal && Idle.M.Desk.Level() == FMotelGrowth::Levels && !Idle.TickedOn[RoadStep::Wing],
            "A perfect owner who buys nothing at all has 5.0 stars and level 4 after 150 days, and is not famous");
    }
    // Nothing an owner did in their first sixty days can rule the ending out: whoever they were, they run the place
    // well from then on, say yes to events and buy what they skipped.
    {
        bool Open = true;
        int32 Slowest = 0;
        for (FHabits Who : {Careful, Average, Sloppy})
            for (ETaste Taste : {ETaste::Cheapest, ETaste::SuitesOnly, ETaste::BigFirst, ETaste::Nothing})
                for (int32 Says = 0; Says < 2; ++Says)
                {
                    Who.Events = Says;
                    FRun Run(Who, Taste, Says);
                    Run.Play(60);
                    Open &= Run.Sound && !Run.Fame.Famous();
                    Run.H = Careful;
                    Run.Taste = ETaste::Cheapest;
                    Run.Play(150);
                    Open &= Run.Sound && Run.Fame.Famous();
                    Slowest = FMath::Max(Slowest, Run.Fame.Day);
                }
        std::printf("        (24 owners who changed their ways on day 60: the slowest is famous on day %d)\n", Slowest);
        CHECK(Open, "Whatever an owner bought, skipped, refused or neglected for sixty days, running the place well from then on gets the ending");
    }

    // Long after: the worst owner is never stuck.
    bool Lives = true;
    for (int32 Luck = 0; Luck < 2; ++Luck) Lives &= FRun(Sloppy, ETaste::BigFirst, Luck).Play(250).Sound;
    CHECK(Lives, "A sloppy owner who always buys the dearest thing first is never stuck in 250 days");

    // A motel from before this pass paid the old prices. Everything it bought is still there.
    FMotelSnapshot Then, Now;
    FReception& Desk = Then.Desk;
    Desk = AtLevel(3, 40);
    Desk.Wing = true;
    Desk.Works = 1 << SiteWork::Lot | 1 << SiteWork::Sign;
    Desk.Books.Record(1, ELedger::Upgrades, -600);
    Desk.Books.Record(1, ELedger::RoomPayment, 600);
    Then.Vending.Owned = 1 << Machine::Vending;
    Then.Themes.Rooms[5] = RoomTheme::FirstSuite;
    bool Kept = Now.Read(Then.Write()) && Now.Desk.Wing && Now.Desk.Works == Desk.Works && Now.Themes.RoomOf(Suite::Cowboy) == 5 && Now.Desk.Books.Cash == Desk.Books.Cash;
    Desk = AtLevel(4, 40);
    Desk.Wing = true;
    Desk.Works = (1 << SiteWork::Count) - 1;
    for (int32 I = 0; I < R::ReviewWindow; ++I) Desk.Receipts.Add(FReceipt{0, 0, 70, 1, 2});
    for (int32 S = 0; S < Suite::Count; ++S) Then.Themes.Rooms[3 + S] = RoomTheme::FirstSuite + S;
    Kept &= Now.Read(Then.Write()) && Now.Desk.Wing && Now.Desk.Works == Desk.Works && Now.Themes.Themed() == 3 && Now.Desk.Books.Cash == Desk.Books.Cash && Now.Desk.Rating() == 20;
    CHECK(Kept, "A save from before the prices moved keeps its wing, works, suites and cash, whatever its rating is now");
}
