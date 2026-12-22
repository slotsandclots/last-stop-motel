// Themed suites (Suites.h, the second half of Themes.h, SuiteData.h): the rules, the money and the scenery.
// Included after VipChecks.inl and GrowthChecks.h, whose FMotel and AtLevel it uses.
#include "SuiteData.h"

namespace SuiteSim
{
    using R = FReception;
    // A well-run motel, played from day one: rooms go to guests they suit, at what each hopes to pay, and
    // spare money goes into the property, cheapest first. Suites come last unless they are the point.
    struct FRun
    {
        VipSim::FMotel M;
        int32 BuiltOn[Suite::Count] = {0, 0, 0};
        int32 Fixed = 0, Quirks = 0, Fans = 0, SuiteNights = 0, Unsold = 0;
        bool Sound = true, WantsSuites = true, Works = true, Minds = true, Crewed = false;
        // Dollars asked over what each guest hopes to pay.
        int32 Over = 0;
        FRun() : M(0, 1, 5)
        {
            M.Desk = FReception{};
            M.Corner = FVending{};
            M.Book = FRegulars{};
            M.Vips = FVips{};
        }
        int32 PriceFor(int32 Guest, int32 Room) const
        {
            const FReception& D = M.Desk;
            int32 Hope = D.WillPayIn(Guest, Room) + Over - (D.IsRefurbished(Room) ? R::RefurbBonus : 0);
            Hope = FMath::Max(D.Floor(), FMath::Min(D.TopRate(Room), Hope / 5 * 5));
            // Dot pays what the book says, and the pie champion what the prize pays.
            const int32 Reg = FRegulars::Waiting(D), Vip = FVips::Waiting(D);
            while (Hope > D.Floor() && ((Reg != INDEX_NONE && FRegulars::Wish(Reg) == EWish::SamePrice && !M.Book.Grants(D, Reg, Room, Hope)) ||
                (Vip != INDEX_NONE && FVips::Card(Vip).Wish == EVipWish::Rate && !FVips::Grants(D, Vip, Room, Hope)))) Hope -= 5;
            return Hope;
        }
        void Spend()
        {
            FReception& D = M.Desk;
            if (Works)
            {
                M.Corner.Buy(Machine::Vending, D);
                M.Corner.Buy(Machine::Ice, D);
                for (int32 I = 0; I < R::FirstRooms; ++I) if (!D.IsRefurbished(I) && D.Spendable() > 200) D.Refurbish(I);
                D.OpenWing(M.Rooms);
                for (int32 W = 0; W < SiteWork::Count; ++W) M.Corner.BuyWork(W, D);
            }
            if (Crewed && D.Day > 5)
                for (int32 J = 0; J < Crew::Count; ++J) if (!D.Employs(J) && D.Spendable() > 250) D.Employ(J);
            if (!WantsSuites) return;
            for (int32 S = 0; S < Suite::Count; ++S)
                for (int32 I = D.Rooms() - 1; I >= 0 && !M.Themes.Built(S); --I)
                    if (M.Themes.BuySuite(I, S, D) == ESuiteSale::Done) BuiltOn[S] = D.Day;
            D.Decor = FVips::Decor(M.Themes);
        }
        bool Day()
        {
            FReception& D = M.Desk;
            while (D.Due() != INDEX_NONE)
            {
                const int32 I = D.Due();
                const int32 S = M.Themes.SuiteIn(I);
                FThemeThanks Thanks;
                if (!M.Themes.Collect(D, I, M.Rooms[I], &Thanks)) return false;
                M.Book.Remember(D);
                M.Vips.Remember(D, M.Book.News);
                M.Book.News.Reset();
                SuiteNights += S != Suite::None;
                Fans += S != Suite::None && Thanks.Tip > 0;
                Quirks += Thanks.Quirk != Suite::None;
            }
            if (Minds)
                for (int32 S = 0; S < Suite::Count; ++S) Fixed += M.Themes.Settle(S);
            // Supplies come first: a room that can't be cleaned can't be sold.
            Spend();
            for (int32 I = 0; I < D.Rooms(); ++I)
                if (M.Rooms[I].State() == ERoomState::Dirty && D.Buy(ELedger::Supplies, R::RoomSupplies)) CleanAndInspect(M.Rooms[I]);
            while (D.Customer() != INDEX_NONE)
            {
                int32 Best = INDEX_NONE, BestScore = -100000;
                const int32 Guest = D.Customer();
                for (int32 I = 0; I < D.Rooms(); ++I)
                {
                    if (!M.Rooms[I].Available() || D.Stays[I].Visitor != INDEX_NONE) continue;
                    const int32 Reg = FRegulars::Waiting(D);
                    const bool Granted = (Reg == INDEX_NONE || M.Book.Grants(D, Reg, I, D.Lowest(I))) && FVips::Grants(D, FVips::Waiting(D), I, D.Lowest(I));
                    const int32 Score = (Granted ? 1000 : 0) - (R::Profile(Guest).Quiet && D.Noisy(I) ? 1000 : 0) + (M.Themes.Loves(Guest, I) ? 200 : 0) + D.ExtraIn(I);
                    if (Score > BestScore) { Best = I; BestScore = Score; }
                }
                if (Best == INDEX_NONE) break;
                D.Prices[Best] = PriceFor(Guest, Best);
                if (D.TooDear(Best)) D.Prices[Best] = D.Floor();
                if (!M.CheckIn(Best)) { ++Unsold; break; }
                if (D.Stays[Best].Ask != GuestAsk::None && D.Stays[Best].AskState != EAskState::Answered) { D.Stays[Best].AskState = EAskState::Waiting; D.Answer(Best, D.Stays[Best].Ask); }
            }
            Sound &= D.Staying() > 0 && !Unsold;
            if (M.Corner.Has(Machine::Vending) && M.Corner.Stock < 12 && D.Buy(ELedger::Supplies, FVending::CasePrice)) M.Corner.Stock += FMath::Min(FVending::CaseUnits, FVending::Capacity - M.Corner.Stock);
            if (!M.Night()) return false;
            Sound &= D.Books.Cash >= 0;
            return true;
        }
        void Play(int32 Days) { for (int32 I = 0; I < Days && Sound; ++I) Sound &= Day(); }
    };
}

static void SuiteChecks()
{
    using namespace SuiteSim;
    Section("Themed suites");
    using T = FRoomThemes;

    // The catalogue.
    {
        bool Real = true, Rising = true, Fits = true;
        int32 MostTip = 0, MostExtra = 0;
        for (int32 S = 0; S < Suite::Count; ++S)
        {
            const FSuitePlan& P = FSuites::Plan(S);
            Real &= std::strlen(P.Accent) == 6 && P.Price >= 800 && P.Price <= 5000 && P.Level >= 3 && P.Level <= FMotelGrowth::Levels &&
                P.Rating > 40 && P.Rating <= 50 && P.Extra % R::RateStep == 0 && P.Extra > R::RefurbBonus && P.Tip > 10;
            Real &= FSuites::MoveFee < P.Price && T::Kit(RoomTheme::FirstSuite + S).Name == P.Name && T::Kit(RoomTheme::FirstSuite + S).Tip == P.Tip;
            if (S) { const FSuitePlan& Q = FSuites::Plan(S - 1); Rising &= P.Price > Q.Price && P.Level >= Q.Level && P.Rating > Q.Rating && P.Extra > Q.Extra && P.Tip > Q.Tip; }
            // The same limits the kit rows keep to, and the desk's one-word names.
            Fits &= std::strlen(P.Pitch) <= 84 && std::strlen(P.Name) + std::strlen(P.Fans) <= 62 && std::strlen(P.Short) <= 9;
            Fits &= std::strlen(P.Verb) <= 30 && std::strlen(P.Fixed) <= 60 && std::strlen(P.Quirk) + 10 <= 82;
            MostTip = FMath::Max(MostTip, P.Tip);
            MostExtra = FMath::Max(MostExtra, P.Extra);
        }
        CHECK(Real && Rising, "Three suites, each dearer, harder to earn and worth more than the last, from $800 to $5,000");
        CHECK(Fits, "Every suite's lines fit the sheet, the desk and the notices");
        CHECK(MostTip == FSuites::BestTip && MostExtra == FSuites::BestExtra, "BestTip and BestExtra are the largest on any plan, so saves keep every tip and rate");
        CHECK(FSuites::Plan(Suite::Cowboy).Price == 1800 && FSuites::Plan(Suite::Haunted).Price == 3200 && FSuites::Plan(Suite::Ufo).Price == 4800 && FSuites::MoveFee == 150 &&
            FSuites::Plan(0).Extra == 30 && FSuites::Plan(1).Extra == 40 && FSuites::Plan(2).Extra == 60 && FSuites::Plan(0).Tip == 15 && FSuites::Plan(1).Tip == 20 &&
            FSuites::Plan(2).Tip == 25 && FSuites::Plan(0).Level == 3 && FSuites::Plan(1).Level == 4 && FSuites::Plan(2).Level == 4 && FSuites::Plan(0).Rating == 43 &&
            FSuites::Plan(1).Rating == 44 && FSuites::Plan(2).Rating == 47 && FSuites::StaysPerQuirk == 5, "The numbers are the ones in the README");
    }

    // Buying: each gate just missed and then just met.
    {
        T None;
        FReception Two = AtLevel(2, 9000), Three = AtLevel(3, 9000);
        CHECK(None.CheckSuite(2, Suite::Cowboy, Two) == ESuiteSale::Level && None.CheckSuite(2, Suite::Cowboy, Three) == ESuiteSale::Done &&
            None.CheckSuite(2, Suite::Haunted, Three) == ESuiteSale::Level && None.CheckSuite(2, Suite::Ufo, Three) == ESuiteSale::Level,
            "The cowboy suite opens up at level 3 and the other two at level 4");
        bool Rated = true;
        for (int32 S = 0; S < Suite::Count; ++S)
        {
            // Of all the averages eight reviews can make, the first that shows the rating it needs.
            int32 Sum = 0;
            while (Reviewed(AtLevel(4, 9000), Sum).Rating() < FSuites::Plan(S).Rating) ++Sum;
            Rated &= None.CheckSuite(2, S, Reviewed(AtLevel(4, 9000), Sum - 1)) == ESuiteSale::Rating && None.CheckSuite(2, S, Reviewed(AtLevel(4, 9000), Sum)) == ESuiteSale::Done;
        }
        CHECK(Rated, "Each suite needs its star rating, and one star less in the last eight reviews is refused");
        bool Exact = true;
        for (int32 S = 0; S < Suite::Count; ++S)
        {
            const int32 Kept = R::NightlyCost + 4 * R::RoomSupplies, Price = FSuites::Plan(S).Price;
            FReception Short = AtLevel(4, Price + Kept - 1), Just = AtLevel(4, Price + Kept);
            T A, B;
            Exact &= A.BuySuite(2, S, Short) == ESuiteSale::Short && Short.Books.Cash == Price + Kept - 1 && !A.Built(S) && Short.ExtraIn(2) == 0 && Short.Prices[2] == R::Rate(2);
            Exact &= B.BuySuite(2, S, Just) == ESuiteSale::Done && Just.Books.Cash == Kept && B.RoomOf(S) == 2 && Just.Books.Entries.Last().Kind == ELedger::Upgrades;
            // The till that is left can still ready a room for tonight.
            Exact &= Just.Budget(ELedger::Supplies) >= 4 * R::RoomSupplies;
        }
        CHECK(Exact, "A suite costs exactly its price, leaves power, water and a case of each supply in the till, and a dollar short pays nothing");

        FReception Desk = AtLevel(4, 20000);
        FRoomTurnover Doors[R::MaxRooms];
        T Decor;
        Decor.Buy(2, RoomTheme::Fishing, Desk);
        Desk.Refurbish(2);
        const int32 Was = Desk.Prices[2], Shown = Desk.Price(2);
        CHECK(Decor.BuySuite(2, Suite::Cowboy, Desk) == ESuiteSale::Done && Decor.In(2) == RoomTheme::FirstSuite && Decor.SuiteIn(2) == Suite::Cowboy && Desk.IsRefurbished(2) &&
            Desk.Prices[2] == Was + 30 && Desk.Price(2) == Shown + 30 && Desk.ExtraIn(2) == 30 && Decor.Themed() == 1,
            "A suite replaces the room's kit, keeps its refurbishment and puts the rate up by what it is worth");
        int32 Cash = Desk.Books.Cash;
        CHECK(Decor.Buy(2, RoomTheme::Atomic, Desk) == EThemeSale::Suite && Decor.SuiteIn(2) == Suite::Cowboy && Decor.CheckSuite(2, Suite::Cowboy, Desk) == ESuiteSale::Here &&
            Decor.BuySuite(2, Suite::Haunted, Desk) == ESuiteSale::Taken && Decor.BuySuite(4, Suite::Haunted, Desk) == ESuiteSale::Unknown &&
            Decor.BuySuite(-1, Suite::Haunted, Desk) == ESuiteSale::Unknown && Decor.BuySuite(1, 3, Desk) == ESuiteSale::Unknown && Desk.Books.Cash == Cash,
            "Neither a kit nor another suite can go over a suite, the closed wing takes none, and refusals are free");
        // A guest in either room holds up a move, and a guest in the room holds up a build.
        Doors[1].Restore(int32(ERoomState::Ready), 0);
        Doors[2].Restore(int32(ERoomState::Ready), 0);
        FReception Guests = Desk;
        FRoomTurnover One = Doors[1], Other = Doors[2];
        Guests.CheckIn(1, One);
        CHECK(Decor.CheckSuite(1, Suite::Haunted, Guests) == ESuiteSale::Occupied && Decor.CheckSuite(1, Suite::Cowboy, Guests) == ESuiteSale::Occupied &&
            Decor.CheckSuite(3, Suite::Cowboy, Guests) == ESuiteSale::Done, "Nobody builds around a guest");
        Guests.CheckIn(2, Other);
        CHECK(Guests.Stays[2].Visitor != INDEX_NONE && Decor.CheckSuite(3, Suite::Cowboy, Guests) == ESuiteSale::Away, "A suite with a guest in it stays put until they check out");
        // Moving.
        Decor.Buy(3, RoomTheme::Parlor, Desk);
        Cash = Desk.Books.Cash;
        const int32 There = Desk.Prices[3];
        Decor.Quirks = 1;
        CHECK(Decor.BuySuite(3, Suite::Cowboy, Desk) == ESuiteSale::Done && Desk.Books.Cash == Cash - 150 && Decor.In(2) == RoomTheme::None && Decor.RoomOf(Suite::Cowboy) == 3 &&
            Desk.Prices[2] == Was && Desk.ExtraIn(2) == 0 && Desk.Prices[3] == There + 30 && Desk.IsRefurbished(2) && !Decor.PlayingUp(Suite::Cowboy),
            "A move costs $150, leaves the old room plain at its old rate, and puts the centrepiece right");
        FReception Poor = Reviewed(Desk, 8);
        T Same = Decor;
        CHECK(Poor.Rating() < 43 && Same.BuySuite(1, Suite::Cowboy, Poor) == ESuiteSale::Done, "A motel that has slipped below the rating can still move the suite it owns");
        // The wing.
        FRoomTurnover All[R::MaxRooms];
        Desk.OpenWing(All);
        CHECK(Desk.Wing && Decor.BuySuite(5, Suite::Haunted, Desk) == ESuiteSale::Done && Decor.BuySuite(4, Suite::Ufo, Desk) == ESuiteSale::Done && Decor.Themed() == 3 &&
            Desk.Price(4) == R::Rate(4) + 60 && FVips::Decor(Decor) == 0b111000, "Once the wing is open its rooms take suites, and a vlogger who wants a theme is happy in any of them");
        // The top rate.
        while (Desk.SetRate(4, 1)) {}
        while (Desk.SetRate(0, 1)) {}
        CHECK(Desk.Price(4) == R::MaxRate + 60 && Desk.Price(0) == R::MaxRate, "A suite's rate goes above the usual top by what it is worth, and other rooms' don't");
        Decor.BuySuite(1, Suite::Ufo, Desk);
        CHECK(Desk.Prices[4] == R::MaxRate && Desk.Prices[1] <= R::MaxRate + 60, "A room a suite leaves is back within the usual top rate");
    }

    // The promises: a suite only ever adds to what a guest will pay.
    {
        bool Floors = true, NeverStuck = true, SameStars = true, Wishes = true, Clerks = true;
        int32 Tried = 0, Sold = 0;
        for (int32 S = 0; S < Suite::Count; ++S)
            for (int32 Stars = 1; Stars <= 5; ++Stars)
                for (int32 Staffed = 0; Staffed < 2; ++Staffed)
                    for (int32 Room = 0; Room < R::FirstRooms; ++Room)
                        for (int32 G = 0; G < R::Everyone; ++G)
                        {
                            FReception Plain = AtLevel(4, 9000);
                            for (int32 I = 0; I < R::ReviewWindow; ++I) Plain.Receipts.Add(FReceipt{0, 0, 70, 1, Stars});
                            Plain.Day = 30;
                            if (Staffed) Plain.Employ(Crew::Housekeeper);
                            (G < R::Count ? Plain.Next : G < R::FirstVip ? Plain.Caller : Plain.Vip) = G;
                            if (Plain.Customer() != G) continue;
                            ++Tried;
                            FReception Desk = Plain;
                            T Decor;
                            Decor.Rooms[Room] = RoomTheme::FirstSuite + S;
                            Decor.Tell(Desk);
                            Desk.Decor = FVips::Decor(Decor);
                            const int32 Extra = FSuites::Plan(S).Extra;
                            Floors &= Desk.Floor() == Plain.Floor() && Desk.Lowest(Room) == Plain.Lowest(Room) && Desk.Cheapest() == Plain.Cheapest() && Desk.WillPay(G) == Plain.WillPay(G);
                            for (int32 Price = Plain.Floor(); Price <= R::MaxRate; Price += R::RateStep)
                            {
                                Plain.Prices[Room] = Price;
                                Desk.Prices[Room] = Price + Extra;
                                // The same guest feels the same about the raised rate as about the plain one.
                                SameStars &= Desk.Price(Room) - Desk.WillPayIn(G, Room) == Plain.Price(Room) - Plain.WillPay(G) && (Plain.Price(Room) > Plain.WillPay(G) + R::Stretch || !Desk.TooDear(Room));
                            }
                            Desk.Prices[Room] = Desk.Floor();
                            NeverStuck &= !Desk.TooDear(Room);
                            FRegulars Book;
                            Book.Memory[2].LastRate = R::MinRate;
                            Book.Memory[2].Visits = 1;
                            const int32 Reg = FRegulars::Of(G), Vip = FVips::Of(G);
                            if (Reg != INDEX_NONE && FRegulars::Wish(Reg) == EWish::SamePrice) Wishes &= Book.Grants(Desk, Reg, Room, Desk.Price(Room));
                            if (Vip != INDEX_NONE) Wishes &= FVips::Grants(Desk, Vip, Room, Desk.Price(Room)) >= FVips::Grants(Plain, Vip, Room, Plain.Lowest(Room));
                            // Whatever the clerk will sell in a suite costs no star.
                            FRoomTurnover Doors[R::MaxRooms];
                            for (FRoomTurnover& Door : Doors) Door.Restore(int32(ERoomState::Ready), 0);
                            for (int32 Price = Desk.Floor(); Price <= Desk.TopRate(Room); Price += R::RateStep)
                            {
                                Desk.Prices[Room] = Price;
                                if (!FDeskClerk::Suits(Desk, Doors, Room, &Book)) continue;
                                ++Sold;
                                Clerks &= FDeskClerk::Asks(Desk, Room, &Book) <= Desk.WillPayIn(G, Room) + FDeskClerk::Charm && !(R::Profile(G).Quiet && Desk.Noisy(Room));
                            }
                        }
        CHECK(Tried > 1500 && Floors, "A suite never changes the lowest rate or what a guest pays for any other room");
        CHECK(NeverStuck, "At its lowest rate a suite can be sold to every guest, at every rating, with and without staff");
        CHECK(SameStars, "Putting the rate up by the suite's worth never costs a star or a sale the old rate didn't");
        CHECK(Wishes, "Dot's book and the pie champion's prize can always be met in a suite, and no other wish is harder there");
        CHECK(Sold > 0 && Clerks, "The clerk sells a suite only at a rate and to a guest that costs no star");
    }

    // Who loves them.
    {
        int32 Fans[Suite::Count] = {}, Famous[Suite::Count] = {};
        bool Once = true, Lines = true;
        for (int32 G = 0; G < R::Everyone; ++G)
        {
            int32 Loves = 0;
            for (int32 S = 0; S < Suite::Count; ++S)
                if (T::Adores(G, S)) { ++Loves; ++(G < R::Count ? Fans[S] : Famous[S]); }
            Once &= Loves <= 1 && (G >= R::Count || Loves == 1);
            const TCHAR* Said = T::FanLine(G);
            Lines &= (Said != nullptr) == (G >= R::Count && Loves == 1) && (!Said || std::strlen(Said) <= 82);
        }
        CHECK(Once && Fans[0] == 3 && Fans[1] == 3 && Fans[2] == 3 && Famous[0] == 2 && Famous[1] == 2 && Famous[2] == 2, "Every walk-in loves one suite, three each, and each suite has two better known fans");
        CHECK(T::Adores(R::Count + FRegulars::Vern, Suite::Haunted) && T::Adores(R::FirstVip + 5, Suite::Haunted) && Lines && !T::Adores(-1, 0) && !T::Adores(R::Everyone, 0) && !T::Adores(0, Suite::None),
            "Vern and the ghost-hunting crew love the haunted suite, and every better known fan has something to say");

        // June in the cowboy suite by the desk's own rules: tip, price, and the call she never got answered.
        VipSim::FMotel M;
        M.Themes.Rooms[2] = RoomTheme::FirstSuite;
        M.Themes.Tell(M.Desk);
        M.Desk.Prices[2] = M.Desk.TopRate(2);
        for (FRoomTurnover& Door : M.Rooms) Door.Restore(int32(ERoomState::Ready), 0);
        CHECK(M.Desk.Customer() == 0 && M.Desk.TooDear(2) && M.Themes.Advice(M.Desk, 2) == M.Desk.Advice(2), "A fan still won't pay the top rate for its own sake");
        M.Desk.Prices[2] = M.Desk.WillPayIn(0, 2) / 5 * 5;
        const FString Fan = M.Themes.Advice(M.Desk, 2);
        CHECK(Fan == TEXT("June Ellis will love the Cowboy suite. Expect a $15 tip.") && M.Themes.TipDue(M.Desk, 2) == 0, "The desk says when a guest will love a suite");
        const int32 Paid = M.Desk.Price(2);
        M.CheckIn(2);
        M.Desk.Raise(2);
        FThemeThanks Thanks;
        M.Night();
        CHECK(M.Themes.TipDue(M.Desk, 2) == 15 && M.Themes.Collect(M.Desk, 2, M.Rooms[2], &Thanks) && Thanks.Tip == 15 && Thanks.Star && M.Desk.Receipts.Last().Amount == Paid + 15 &&
            M.Desk.Receipts.Last().Stars == 5 && M.Desk.Receipts.Last().Over == 0, "She pays more, tips and forgives the call nobody answered");
        // Ben doesn't love it, but pays more too.
        M.Themes.Rooms[2] = RoomTheme::None; M.Themes.Rooms[3] = RoomTheme::FirstSuite; M.Themes.Tell(M.Desk);
        M.Desk.Next = 1;
        M.Desk.Vip = INDEX_NONE;
        M.Desk.Day = 1;
        M.Desk.Prices[3] = 70;
        const FString Other = M.Themes.Advice(M.Desk, 3);
        CHECK(M.Desk.Customer() == 1 && Other == FString::Printf(TEXT("This room matches the request. Hopes to pay $%d for the Cowboy suite."), M.Desk.WillPay(1) + 30), "Anyone else is told what they would pay for it");
        // A VIP's unanswered call is their missed wish. Its star is not handed back only to be taken again.
        VipSim::FMotel Radio;
        Radio.Themes.Rooms[3] = RoomTheme::FirstSuite + Suite::Ufo;
        Radio.Themes.Tell(Radio.Desk);
        for (FRoomTurnover& Door : Radio.Rooms) Door.Restore(int32(ERoomState::Ready), 0);
        Radio.Desk.Prices[3] = 70;
        Radio.Bring(0);
        Radio.CheckIn(3);
        Radio.Night();
        CHECK(Radio.Themes.Collect(Radio.Desk, 3, Radio.Rooms[3], &Thanks) && Thanks.Tip == 25 && !Thanks.Star && Radio.Desk.Receipts.Last().Stars == 4 && Radio.Desk.Receipts.Last().Missed == GuestAsk::WakeUp,
            "A radio host who loves the suite but slept through his show still takes that star");
    }

    // The centrepiece.
    {
        bool Cadence = true, Apart = true;
        for (int32 S = 0; S < Suite::Count; ++S)
        {
            int32 Last = 0;
            Cadence &= !FSuites::PlaysUp(S, 0) && !FSuites::PlaysUp(S, 1);
            for (int32 Block = 0; Block < 400; ++Block)
            {
                int32 Times = 0;
                for (int32 N = 1; N <= FSuites::StaysPerQuirk; ++N)
                    if (const int32 Stay = Block * FSuites::StaysPerQuirk + N; FSuites::PlaysUp(S, Stay))
                    {
                        ++Times;
                        Apart &= !Last || Stay - Last >= 3;
                        Last = Stay;
                    }
                Cadence &= Times == 1;
            }
        }
        CHECK(Cadence && Apart, "A centrepiece plays up once in every five stays, never after the first and never twice within three");
        T Decor;
        FReception Desk = AtLevel(4, 9000);
        CHECK(!Decor.Settle(Suite::Haunted) && Decor.ToSettle(Desk) == Suite::None, "With no suites there is nothing to put right");
        Decor.Rooms[3] = RoomTheme::FirstSuite + Suite::Haunted;
        Decor.Tell(Desk);
        Decor.Quirks = 1 << Suite::Haunted;
        Desk.Next = 2;
        const int32 Hopes = Desk.WillPayIn(2, 3);
        CHECK(Desk.Customer() == 2 && !Decor.Loves(2, 3) && Hopes == Desk.WillPay(2) + 40 && Decor.ToSettle(Desk) == Suite::Haunted &&
            Decor.Advice(Desk, 3) == TEXT("A fan of the Haunted suite, but Gerald is facing the wall. No tip."), "While it plays up the room is worth as much, but its fans keep their tip, and the desk says why");
        FRoomTurnover Door;
        Door.Restore(int32(ERoomState::Ready), 0);
        Desk.CheckIn(3, Door);
        CHECK(Decor.ToSettle(Desk) == Suite::None, "It is never on the to-do list while a guest is in the room");
        CHECK(Decor.Settle(Suite::Haunted) && Decor.Loves(2, 3) && !Decor.Settle(Suite::Haunted), "One go puts it right");
    }

    // What the sheet, the desk and the objective line say.
    {
        FReception Desk = AtLevel(4, 20000);
        FRoomTurnover All[R::MaxRooms];
        Desk.OpenWing(All);
        T Decor;
        Decor.Rooms[0] = RoomTheme::Flamingo;
        Decor.Rooms[1] = RoomTheme::FirstSuite;
        Decor.Rooms[2] = RoomTheme::FirstSuite + Suite::Haunted;
        bool Said = true, Short = true;
        auto Fits = [&](const FString& Text, int32 Most) { if (Text.IsEmpty() || Text.Len() > Most) { Short = false; std::printf("        too long: %s\n", *Text); } };
        for (int32 S = 0; S < Suite::Count; ++S)
            for (int32 Room = 0; Room < R::MaxRooms; ++Room)
            {
                Fits(Decor.SuiteTag(Room, S, Desk), 24);
                const FString Ask = Decor.SuiteAsk(Room, S);
                Fits(Ask, 112);
                Said &= Ask.Contains(FString::Printf(TEXT("$%d"), Decor.SuiteCost(S))) && Ask.Contains(TEXT("no refund")) == (Decor.In(Room) != RoomTheme::None);
                for (ESuiteSale Why : {ESuiteSale::Here, ESuiteSale::Level, ESuiteSale::Rating, ESuiteSale::Occupied, ESuiteSale::Short}) Fits(Decor.SuiteRefusal(Why, Room, S, Desk), 100);
                if (Decor.In(Room) != RoomTheme::None) Fits(Decor.SuiteRefusal(ESuiteSale::Taken, Room, S, Desk), 100);
                if (Decor.Built(S)) { Fits(Decor.SuiteRefusal(ESuiteSale::Away, Room, S, Desk), 100); Fits(Decor.SuiteDone(S, 2500, Desk), 100); Said &= Decor.SuiteDone(S, 1, Desk).StartsWith(TEXT("Paid")); }
                // The desk's line under the rooms, for every guest and suite, playing up or not.
                for (int32 Odd = 0; Odd < 2; ++Odd)
                    for (int32 G = 0; G < R::Everyone; ++G)
                    {
                        T Other;
                        FReception Front = AtLevel(4, 100);
                        Other.Rooms[2] = RoomTheme::FirstSuite + S;
                        Other.Quirks = uint8(Odd ? 7 : 0);
                        Other.Tell(Front);
                        Front.Prices[2] = 70;
                        (G < R::Count ? Front.Next : G < R::FirstVip ? Front.Caller : Front.Vip) = G;
                        const FRegulars Book;
                        FString Line = Book.Advice(Front, 2);
                        if (Line.IsEmpty()) Line = FVips::Advice(Front, 2);
                        Fits(Line.IsEmpty() ? Other.Advice(Front, 2) : Other.FanNote(Line, Front, 2), 78);
                    }
            }
        Fits(FSuites::Terms(), 103);
        Fits(FSuites::MoreTerms(), 103);
        CHECK(Short, "Every line about the suites fits its place on the sheet and the desk");
        CHECK(Said && FSuites::Terms().Contains(TEXT("No refunds")) && FSuites::Terms().Contains(TEXT("$150")), "The sheet names the price, what goes and the cost of a move before anyone pays");
        CHECK(Decor.ToBuild(Desk) == Suite::Ufo && T().ToBuild(Desk) == Suite::Cowboy && T().ToBuild(AtLevel(2, 9000)) == Suite::None && T().ToBuild(AtLevel(4, 900)) == Suite::None,
            "The to-do line offers the next suite only when it is earned and affordable");
    }

    // The sheet's buttons.
    {
        FSupplier Shop;
        Shop.ThemesPage = true;
        Shop.ThemeRooms = 6;
        bool Right = Shop.Button({FSupplier::RunnerTabX, FSupplier::RunnerTabY}) == FSupplier::SuitesTab && Shop.Button({FSupplier::BuyX, FSupplier::ThemeTop}) == FSupplier::FirstTheme;
        Shop.SuitesPage = true;
        for (int32 S = 0; S < Suite::Count; ++S) Right &= Shop.Button({FSupplier::BuyX, FSupplier::SuiteTop + S * FSupplier::SuiteStep}) == FSupplier::FirstSuite + S;
        for (int32 I = 0; I < 6; ++I) Right &= Shop.Button({FSupplier::PickX(I, 6), FSupplier::PickY}) == FSupplier::PickButton(I);
        Right &= Shop.Button({FSupplier::RunnerTabX, FSupplier::RunnerTabY}) == FSupplier::SuitesTab && Shop.Button({FSupplier::RoomsTabX, FSupplier::TabY}) == FSupplier::RoomsTab;
        bool Known = true;
        for (double X = -540; X <= 540; X += 6)
            for (double Y = -290; Y <= 290; Y += 6)
            {
                const int32 B = Shop.Button({X, Y});
                Known &= B == INDEX_NONE || B == FSupplier::SuitesTab || (B >= FSupplier::FirstSuite && B < FSupplier::FirstSuite + Suite::Count) || FSupplier::PickOf(B) != INDEX_NONE || Y < FSupplier::TabY + 23;
            }
        CHECK(Right && Known && FSupplier::RunnerTabY + FSupplier::RunnerTabHalfHeight < FSupplier::PickY - FSupplier::PickHalfHeight, "The Suites sheet has its tab, the room buttons and one button a suite, and nothing of the kits'");
        FSupplier Staff;
        Staff.StaffPage = true;
        CHECK(Staff.Button({FSupplier::RunnerTabX, FSupplier::RunnerTabY}) == FSupplier::RunnerTab, "The Staff page's button in the same place still goes to the runner");
    }

    // Saving.
    {
        VipSim::FMotel M;
        FRoomTurnover Wing[R::MaxRooms];
        M.Desk.Books.Record(1, ELedger::RoomPayment, 20000);
        M.Desk.OpenWing(Wing);
        M.Themes.Buy(0, RoomTheme::Parlor, M.Desk);
        M.Themes.BuySuite(2, Suite::Cowboy, M.Desk);
        M.Themes.BuySuite(5, Suite::Ufo, M.Desk);
        while (M.Desk.SetRate(5, 1)) {}
        M.Themes.Quirks = 1 << Suite::Ufo;
        M.Themes.SuiteStays[Suite::Ufo] = 17;
        M.Desk.Decor = FVips::Decor(M.Themes);
        const FString Text = M.Snapshot().Write();
        FMotelSnapshot Loaded;
        CHECK(Loaded.Read(Text) && Loaded.Themes.RoomOf(Suite::Cowboy) == 2 && Loaded.Themes.RoomOf(Suite::Ufo) == 5 && !Loaded.Themes.Built(Suite::Haunted) && Loaded.Themes.In(0) == RoomTheme::Parlor &&
            Loaded.Themes.PlayingUp(Suite::Ufo) && Loaded.Themes.SuiteStays[Suite::Ufo] == 17 && Loaded.Desk.Prices[5] == R::MaxRate + 60 && Loaded.Desk.ExtraIn(5) == 60 && Loaded.Desk.ExtraIn(2) == 30 &&
            Loaded.Desk.Prices[2] == M.Desk.Prices[2] && Loaded.Desk.Decor == M.Desk.Decor && Loaded.Desk.Books.Cash == M.Desk.Books.Cash && Loaded.Write() == Text,
            "Suites, their stays, a centrepiece playing up and a rate over $120 all survive a save");
        FMotelSnapshot Old;
        CHECK(Old.Read(TEXT("version=1\nday=3\ntheme.1.kit=2\nprice.0.rate=120\n")) && Old.Themes.In(1) == RoomTheme::Parlor && Old.Themes.Quirks == 0 && Old.Desk.ExtraIn(1) == 0 && Old.Desk.Prices[0] == R::MaxRate,
            "A save from before suites loads as it always did");
        FSaveText Bad = FSaveText::Parse(Text);
        Bad.Set(TEXT("theme.0.kit"), RoomTheme::FirstSuite);
        Bad.Set(TEXT("theme.1.kit"), RoomTheme::FirstSuite + 1);
        Bad.Set(TEXT("theme.3.kit"), RoomTheme::All);
        Bad.Set(TEXT("price.0.rate"), 9999);
        Bad.Set(TEXT("price.2.rate"), 9999);
        Bad.Set(TEXT("suite.quirk"), 1 << Suite::Haunted);
        Bad.Set(TEXT("suite.0.stays"), -5);
        FMotelSnapshot Fixed;
        CHECK(Fixed.Read(Bad.ToText()) && Fixed.Themes.RoomOf(Suite::Cowboy) == 0 && Fixed.Themes.In(2) == RoomTheme::None && Fixed.Themes.In(3) == RoomTheme::None && Fixed.Desk.Prices[0] == R::MaxRate + 30 &&
            Fixed.Desk.Prices[2] == R::MaxRate && Fixed.Themes.PlayingUp(Suite::Haunted) && Fixed.Themes.SuiteStays[0] == 0, "A damaged save keeps one of each suite, and no room above its own top rate");
        Bad.Set(TEXT("wing"), 0);
        FMotelSnapshot Shut;
        CHECK(Shut.Read(Bad.ToText()) && !Shut.Themes.Built(Suite::Ufo) && Shut.Desk.ExtraIn(5) == 0, "There is never a suite behind the wing's boards");
        FMotelSnapshot New;
        CHECK(New.Read(TEXT("version=1\nday=3\ntheme.0.kit=4\ntheme.2.kit=6\nsuite.quirk=7\n")) && New.Themes.Themed() == 0 && New.Themes.Quirks == 0, "Nor one in a motel without the level for it");
    }

    // The money, played out from day one.
    {
        FRun Without, With, Crewed, CrewedPlain, Lazy, Greedy;
        Without.WantsSuites = CrewedPlain.WantsSuites = false;
        Crewed.Crewed = CrewedPlain.Crewed = true;
        Crewed.Over = CrewedPlain.Over = -10;
        Lazy.Minds = false;
        Greedy.Over = 15;
        // What each suite costs in days of what the motel clears, over the five days before it is built.
        double Days[2][Suite::Count] = {};
        FRun* Runs[2] = {&With, &Crewed};
        for (int32 Which = 0; Which < 2; ++Which)
        {
            FRun& Run = *Runs[Which];
            TArray<int32> Till;
            for (int32 D = 0; D < 120; ++D)
            {
                Till.Add(Run.M.Desk.Books.Cash - Run.M.Desk.Books.Total(ELedger::Upgrades));
                Run.Play(1);
            }
            for (int32 S = 0; S < Suite::Count; ++S)
                if (const int32 On = Run.BuiltOn[S]; On > 6) Days[Which][S] = FSuites::Plan(S).Price / ((Till[On - 1] - Till[On - 6]) / 5.0);
        }
        Without.Play(120);
        CrewedPlain.Play(120);
        bool Goals = true;
        for (int32 S = 0; S < Suite::Count; ++S) Goals &= Days[0][S] >= 2 && Days[1][S] >= 3 && Days[1][S] <= 12;
        std::printf("        (on the best prices, built on days %d, %d and %d, each %.1f, %.1f and %.1f days of takings after costs)\n", With.BuiltOn[0], With.BuiltOn[1], With.BuiltOn[2], Days[0][0], Days[0][1], Days[0][2]);
        std::printf("        (with a full crew and lower prices, days %d, %d and %d: %.1f, %.1f and %.1f days each)\n", Crewed.BuiltOn[0], Crewed.BuiltOn[1], Crewed.BuiltOn[2], Days[1][0], Days[1][1], Days[1][2]);
        CHECK(With.Sound && Crewed.Sound && Goals && With.BuiltOn[0] < With.BuiltOn[1] && With.BuiltOn[1] < With.BuiltOn[2] && Crewed.BuiltOn[2] > Crewed.BuiltOn[1] && Crewed.BuiltOn[1] > Crewed.BuiltOn[0],
            "A well-run motel builds all three, one after another, and each takes days of earnings");
        const int32 Gain = With.M.Desk.Books.Cash - Without.M.Desk.Books.Cash, CrewGain = Crewed.M.Desk.Books.Cash - CrewedPlain.M.Desk.Books.Cash;
        std::printf("        (120 days: $%d without suites, $%d with; with a crew $%d and $%d. %d of %d suite nights were fans', and the centrepieces played up %d times)\n",
            Without.M.Desk.Books.Cash, With.M.Desk.Books.Cash, CrewedPlain.M.Desk.Books.Cash, Crewed.M.Desk.Books.Cash, With.Fans, With.SuiteNights, With.Quirks);
        CHECK(Gain > 0 && CrewGain > 0 && Gain < 4 * 5500, "They pay for themselves within the run, and don't swamp the rest of the motel");
        Lazy.Play(400);
        Greedy.Play(400);
        CHECK(Lazy.Sound && Lazy.Fixed == 0 && Lazy.M.Themes.Quirks == 7 && Lazy.M.Desk.Rating() >= 45, "An owner who never puts a centrepiece right loses fans' tips and nothing else, for 400 days");
        CHECK(Greedy.Sound && Greedy.M.Desk.Books.Cash > 0, "An owner who asks $15 too much for 400 days still sells rooms every day and is never stuck");
        // Everything spent the moment it can be, from a till with exactly enough, with the rating falling away.
        bool Alive = true;
        int32 Nights = 0;
        for (int32 S = 0; S < Suite::Count; ++S)
            for (int32 Spare = 0; Spare <= 60; Spare += 5)
                for (int32 Hired = 0; Hired < 2; ++Hired)
                {
                    FRun Broke;
                    Broke.WantsSuites = Broke.Works = false;
                    Broke.M.Desk = AtLevel(4, FSuites::Plan(S).Price + R::NightlyCost + 4 * R::RoomSupplies + Spare + Hired * 35);
                    if (Hired) Broke.M.Desk.Employ(Crew::Housekeeper);
                    Alive &= Broke.M.Themes.BuySuite(0, S, Broke.M.Desk) == ESuiteSale::Done;
                    Broke.Over = 15;
                    Broke.Play(40);
                    Nights += 40;
                    Alive &= Broke.Sound && Broke.M.Desk.Books.Cash > 100;
                }
        CHECK(Alive, "Spending the last allowed dollar on a suite never leaves a motel stuck");
        std::printf("        (%d nights from an emptied till, 0 stuck)\n", Nights);
    }

    // The scenery: every suite whole, nothing solid, nothing in the way of play.
    {
        namespace D = MotelSuites;
        struct FBlock { const char* What; double X0, X1, Y0, Y1, Z0, Z1; };
        // The kits' keep-out boxes (ThemeChecks.h), plus the cameras of the cleaning close-ups.
        static const FBlock Clear[] = {
            {"the bed and its covers", 252, 484, 226, 408, 3.6, 112},
            {"the doorway and the walk in", -40, 110, 35, 165, 4, 220},
            {"the vanity", 426, 493, 11.5, 130, 3.1, 226},
            {"the towel shelf", 270, 410, 11.5, 56, 80, 200},
            {"the nightstand and lamp", 418, 493, 130, 216, 3.1, 150},
            {"the bin", 122, 174, 386, 438, 3.1, 60},
            {"the inspection clipboard", 11.2, 32, 190, 240, 108, 180},
            {"the TV", 18, 32, 244, 396, 107, 197},
            {"a refurbished room's curtains and rail", 11.2, 17, 190, 430, 60, 226},
            {"a refurbished room's headboard and reading lights", 470, 493, 215, 419, 66, 160},
            {"a refurbished room's plant", 450, 482, 416, 448, 3.1, 96},
            {"the DELUXE plaque", -16, -10, 6, 28, 164, 180},
            {"a dripping tap's puddle", 375, 422, 36, 104, 0, 4},
            {"the bed close-up's camera", 172, 192, 307, 327, 248, 263},
            {"the bin close-up's camera", 138, 158, 200, 220, 168, 188},
            {"the towel close-up's camera", 330, 350, 230, 250, 141, 161},
            {"the sink close-up's camera", 327, 347, 100, 120, 166, 186},
        };
        bool Whole = D::Suites == Suite::Count && D::Moods == FSuites::Moods && D::PieceStart[0] == 0 && D::SignStart[0] == 0 && D::LampStart[0] == 0 &&
            D::PieceStart[D::Suites] == int32(UE_ARRAY_COUNT(D::Pieces)) && D::SignStart[D::Suites] == int32(UE_ARRAY_COUNT(D::Signs)) && D::LampStart[D::Suites] == int32(UE_ARRAY_COUNT(D::Lamps));
        bool Soft = true, Placed = true, OutOfTheWay = true, FromTheLot = true, Moods = true;
        const char* Blocked = nullptr;
        for (int32 S = 0; S < D::Suites; ++S)
        {
            bool Plaque = false, NamePlate = false, Landmark = false, Odd = false, Calm = false;
            for (int32 K = D::SignStart[S]; K < D::SignStart[S + 1]; ++K)
            {
                const D::FSign& L = D::Signs[K];
                Plaque |= L.X < 0 && L.X > -20;
                NamePlate |= L.X < -230 && L.Z > 255 && L.Z < 302;
                Moods &= L.Only >= -1 && L.Only < D::Moods;
            }
            for (int32 K = D::LampStart[S]; K < D::LampStart[S + 1]; ++K) Moods &= D::Lamps[K].Only >= -1 && D::Lamps[K].Only < D::Moods && D::Lamps[K].Radius <= 460;
            Whole &= D::PieceStart[S + 1] - D::PieceStart[S] >= 100 && D::LampStart[S + 1] - D::LampStart[S] >= 2 && D::LampStart[S + 1] - D::LampStart[S] <= 3;
            for (int32 K = D::PieceStart[S]; K < D::PieceStart[S + 1]; ++K)
            {
                const D::FPiece& P = D::Pieces[K];
                Soft &= !P.Solid && P.Only == -1 && P.Shape <= D::ShapeBall;
                Moods &= P.Parent < D::Moods;
                Odd |= P.Parent == D::Acting;
                Calm |= P.Parent == D::Calm;
                const double Rad = 3.14159265358979 / 180;
                const double SP = std::sin(P.Pitch * Rad), CP = std::cos(P.Pitch * Rad), SY = std::sin(P.Yaw * Rad), CY = std::cos(P.Yaw * Rad);
                const double SR = std::sin(P.Roll * Rad), CR = std::cos(P.Roll * Rad);
                const double Axes[3][3] = {{CP * CY, CP * SY, SP}, {SR * SP * CY - CR * SY, SR * SP * SY + CR * CY, -SR * CP},
                    {-(CR * SP * CY + SR * SY), CY * SR - CR * SP * SY, CR * CP}};
                const double Half[3] = {P.SizeX / 2.0, P.SizeY / 2.0, P.SizeZ / 2.0};
                double H[3] = {0, 0, 0};
                for (int32 Axis = 0; Axis < 3; ++Axis)
                {
                    // A turned ball doesn't fill the corners of its box.
                    double Round = 0;
                    for (int32 Side = 0; Side < 3; ++Side)
                    {
                        H[Axis] += std::fabs(Axes[Side][Axis]) * Half[Side];
                        Round += Axes[Side][Axis] * Half[Side] * Axes[Side][Axis] * Half[Side];
                    }
                    if (P.Shape == D::ShapeBall) H[Axis] = std::sqrt(Round);
                }
                const double X0 = P.X - H[0], X1 = P.X + H[0], Y0 = P.Y - H[1], Y1 = P.Y + H[1], Z0 = P.Z - H[2], Z1 = P.Z + H[2];
                // Inside the room, or out front: the plaque by the door, the name on the canopy's edge below
                // the fame banner, or the landmark on the roof. Never past the room's own width.
                const bool Room = X0 >= 9.9 && X1 <= 496.1 && Y0 >= 6.5 && Y1 <= 453.5 && Z0 >= 1 && Z1 <= 282;
                const bool ByDoor = X0 >= -16 && X1 <= 9.9 && Y0 >= 1 && Y1 <= 34 && Z0 > 100 && Z1 < 220;
                const bool Canopy = X0 >= -262 && X1 <= -230 && Y0 >= 60 && Y1 <= 400 && Z0 >= 255 && Z1 < 302;
                const bool Roof = X0 >= -225 && X1 <= 496 && Y0 >= 6.9 && Y1 <= 453.1 && Z0 >= 300 && Z1 <= 600;
                if (!(Room || ByDoor || Canopy || Roof)) { Placed = false; std::printf("        (suite %d piece %d out of place: %.1f..%.1f, %.1f..%.1f, %.1f..%.1f)\n", S, K, X0, X1, Y0, Y1, Z0, Z1); }
                Landmark |= Roof;
                for (const FBlock& Zone : Clear)
                    if (X1 > Zone.X0 && X0 < Zone.X1 && Y1 > Zone.Y0 && Y0 < Zone.Y1 && Z1 > Zone.Z0 && Z0 < Zone.Z1)
                    {
                        if (OutOfTheWay || Blocked != Zone.What) std::printf("        (suite %d piece %d reaches into %s: %.1f..%.1f, %.1f..%.1f, %.1f..%.1f)\n", S, K, Zone.What, X0, X1, Y0, Y1, Z0, Z1);
                        OutOfTheWay = false;
                        Blocked = Zone.What;
                    }
            }
            FromTheLot &= Plaque && NamePlate && Landmark;
            Moods &= Odd && Calm;
        }
        CHECK(Whole, "The scenery has pieces, signs and two or three lights for every suite");
        CHECK(Soft, "No piece has collision, so none can block the aim dot or a walk");
        CHECK(Placed, "Every piece is inside its room, or on the door plaque, the canopy's edge or the roof above it");
        CHECK(OutOfTheWay, "Suites keep clear of the bed, doorway, cleaning spots, close-up cameras, TV, puddles and everything a refurbished room adds");
        CHECK(FromTheLot, "Each suite has a plaque by the door, its name on the canopy and a landmark on the roof");
        CHECK(Moods, "Each centrepiece looks different when it plays up");
    }
}
