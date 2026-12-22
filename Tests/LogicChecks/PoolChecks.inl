// Cloud logic checks for the swimming pool (Source/LastStopMotel/Pool.h): buying it in stages, where it stands, who
// swims, the leaves, the board and the save. Included by LogicChecks.cpp after RoadChecks.inl, whose Grown it uses. How
// it paces the climb is checked in PacingChecks.inl.

namespace PoolTest
{
    using R = FReception;
    using P = FPoolPlace;
    static FSwimPool At(int32 Built, int32 Left = 0)
    {
        FSwimPool Pool;
        Pool.Built = Built;
        Pool.Left = Left;
        return Pool;
    }
    // Every place on the deck and the steps the owner can walk to from the lot, on a 6 cm grid.
    struct FWalk
    {
        static constexpr int32 Wide = 140, Long = 190, Grid = 6;
        std::vector<char> Seen = std::vector<char>(Wide * Long, 0);
        static double X(int32 I) { return P::West - 60 + I * Grid; }
        static double Y(int32 J) { return -P::HalfY - 70 + J * Grid; }
        explicit FWalk(int32 Built)
        {
            auto Stand = [&](int32 I, int32 J)
            {
                const double AtX = X(I), AtY = Y(J);
                return (P::InPlot(AtX, AtY, -4) || (AtX > P::East - 10 && AtX < P::StepsTo && FMath::Abs(AtY) < P::StepsHalf - 4)) &&
                    !P::Wet(AtX, AtY) && P::Free(Built, AtX, AtY, P::Body);
            };
            std::vector<int32> Todo;
            for (int32 J = 0; J < Long; ++J) for (int32 I = 0; I < Wide; ++I)
                if (X(I) > P::East && Stand(I, J)) { Seen[J * Wide + I] = 1; Todo.push_back(J * Wide + I); }
            while (!Todo.empty())
            {
                const int32 K = Todo.back(), I = K % Wide, J = K / Wide;
                Todo.pop_back();
                for (int32 Way = 0; Way < 4; ++Way)
                {
                    const int32 A = I + (Way == 0) - (Way == 1), B = J + (Way == 2) - (Way == 3);
                    if (A < 0 || B < 0 || A >= Wide || B >= Long || Seen[B * Wide + A] || !Stand(A, B)) continue;
                    Seen[B * Wide + A] = 1;
                    Todo.push_back(B * Wide + A);
                }
            }
        }
        bool Reaches(double AtX, double AtY, double Within) const
        {
            for (int32 J = 0; J < Long; ++J) for (int32 I = 0; I < Wide; ++I)
                if (Seen[J * Wide + I] && FMath::Square(X(I) - AtX) + FMath::Square(Y(J) - AtY) <= Within * Within) return true;
            return false;
        }
    };
}

static void PoolChecks()
{
    using namespace PoolTest;
    Section("The swimming pool");
    TArray<FString> News;
    {
        // Bought one stage at a time, each finished some mornings later.
        R Desk = RoadTest::Grown();
        FSwimPool Pool;
        int32 Paid = 0, Dearest = 0;
        bool Climbs = true, Waits = true;
        for (int32 S = 0; S < PoolStage::Count; ++S)
        {
            const FPoolPlan& Next = FSwimPool::Plan(S);
            const int32 Cash = Desk.Books.Cash;
            Climbs &= Next.Price > Dearest && Next.Level >= 3 && Next.Level <= FMotelGrowth::Levels && (!S || Next.Rating >= FSwimPool::Plan(S - 1).Rating);
            Dearest = Next.Price;
            Paid += Next.Price;
            Climbs &= Pool.Buy(Desk) == EPoolSale::Done && Desk.Books.Cash == Cash - Next.Price && Pool.Built == S && Pool.Working();
            Waits &= Pool.Buy(Desk) == EPoolSale::Busy && Desk.Books.Cash == Cash - Next.Price;
            for (int32 N = 1; N <= Next.Nights; ++N)
            {
                ++Desk.Day;
                News.Reset();
                Waits &= Pool.Built == S && Pool.Morning(Desk, false, News) == (N == Next.Nights || S > PoolStage::Water);
                Waits &= Pool.Built == S + (N == Next.Nights);
            }
            Waits &= News.Num() > 0 && News[0] == FString(Next.Ready);
        }
        CHECK(Climbs && Pool.Finished() && Pool.Buy(Desk) == EPoolSale::Finished, "The pool is bought in four stages, each dearer than the last");
        CHECK(Waits, "Each is finished some mornings after it is paid for, says so, and holds up the next until then");
        CHECK(Desk.Books.Total(ELedger::Upgrades) == -Paid, "Every stage is in the ledger with the other upgrades");
        std::printf("        (all four cost $%d)\n", Paid);
    }
    {
        R Low = AtLevel(2, 40), Grown = RoadTest::Grown(0);
        Low.Books.Record(1, ELedger::RoomPayment, 9000);
        FSwimPool Pool;
        CHECK(Pool.Buy(Low) == EPoolSale::Level && Low.Books.Total(ELedger::Upgrades) == 0, "A motel below level 3 is told so and pays nothing");
        while (Grown.Rating() >= FSwimPool::Plan(0).Rating) Grown.Receipts.Add(FReceipt{0, 0, 70, 1, 1});
        CHECK(Pool.Buy(Grown) == EPoolSale::Rating, "So is one with too low a rating");
        R Tight = RoadTest::Grown(1000);
        const int32 Need = FSwimPool::Plan(0).Price - Tight.ProjectBudget();
        Tight.Books.Record(1, ELedger::RoomPayment, Need - 1);
        const int32 Cash = Tight.Books.Cash;
        const bool Refused = Pool.Buy(Tight) == EPoolSale::Short && Tight.Books.Cash == Cash && !Pool.Working();
        Tight.Books.Record(1, ELedger::RoomPayment, 1);
        CHECK(Refused && Pool.Buy(Tight) == EPoolSale::Done && Tight.ProjectBudget() == 0 && Tight.Books.Cash >= R::NightlyCost + R::SupplyReserve,
            "It leaves the night's bills and the supplies reserve in the till, to the dollar");
    }
    {
        // Where it stands, in the lot's own space.
        const double West = P::CentreX + P::West, East = P::CentreX + P::StepsTo, South = P::CentreY - P::HalfY, North = P::CentreY + P::HalfY;
        const double Board = P::CentreX + P::BoardX;
        const double NorthFence = 2090 + MotelPlan::NorthEnd - MotelPlan::FirstRooms * MotelPlan::RoomPitch;
        CHECK(West - -1755 >= 12.5 + 2 * P::Body + 20 && NorthFence - North >= 200, "The owner can walk between the pool and both fences");
        CHECK(South - 1300 >= 200 && South > 1300, "It stands clear of the weekend event ground and its bunting posts");
        CHECK(-815 - East >= 2 * P::Body + 40 && -815 - (Board + 3) >= 2 * P::Body + 10 && -806 > Board, "The parking stalls, the station wagon and a lane beside them stay free, board and all");
        // The highest Y the opening's pickup ever reaches, its own width added, and the drive's opening in the fence.
        double Highest = -1e9;
        for (double T = 0; T < FOpeningPlan::Length; T += .05) Highest = FMath::Max(Highest, FOpeningPlan::Truck(T).Spot.X > -1800 ? FOpeningPlan::Truck(T).Spot.Y : -1e9);
        CHECK(Highest + 320 < South && South > 620, "The pickup and the drive never come near it");
        // Guests, staff and deliveries keep to the walkway, the lobby and the sign.
        double Nearest = 1e9;
        auto Point = [&](const FVector& At) { Nearest = FMath::Min(Nearest, FMath::Max(At.X - East, 0.) + FMath::Max(South - At.Y, 0.)); };
        for (int32 I = 0; I < R::MaxRooms; ++I) Point(FVector(-100, MotelPlan::DoorY(I), 0));
        for (int32 I = 0; I < 4; ++I) Point(FLobbyWay::Lap(I));
        Point(FVector(-1660, FLobbyWay::Guest().Y, 0));
        Point(FLobbyWay::CornerOut());
        Point(FHandyman::Home());
        Point(FHandyman::Spot(Fault::Sign));
        CHECK(Nearest >= 600, "No guest, member of staff or delivery ever passes within six metres of it");
        bool Beside = true;
        for (int32 I = 0; I < 16; ++I)
        {
            const FVector At = P::Aside(I);
            Beside &= !P::InPlot(At.X, At.Y, P::Body + 4) && FMath::Abs(At.Y - P::BoardY) > 37 + P::Body && P::CentreX + At.X < -815 - P::Body;
        }
        CHECK(Beside, "Whoever is in the way when the builders come is put down beside the board, on open ground");
    }
    {
        // Walking on it, at every stage that has water.
        bool Fits = true, Reach = true, Safe = true, Apart = true;
        P::FBlock All[P::MostBlocks];
        for (int32 Built = 0; Built <= PoolStage::Count; ++Built)
            for (int32 Fence = 0; Fence < 2; ++Fence)
            {
                const int32 N = P::Blocks(Built, Fence, All);
                Fits &= N <= P::MostBlocks && (Fence ? N == 4 : Built <= PoolStage::Water ? N == 0 : N >= 6);
                for (int32 I = 0; I < N; ++I) Fits &= All[I].WideX > 0 && All[I].WideY > 0 && All[I].Top > All[I].Bottom;
            }
        for (int32 Built = PoolStage::Water + 1; Built <= PoolStage::Count; ++Built)
        {
            const FWalk Walk(Built);
            // The eye is 161 cm above the deck and the owner reaches 260 cm.
            const double Down = P::Deck + 161 - P::WaterTop, Across = FMath::Sqrt(260. * 260. - Down * Down) - 8;
            for (int32 I = 0; I < P::Spots; ++I) Reach &= Walk.Reaches(P::LeafX(I), P::LeafY(I), Across) && P::Wet(P::LeafX(I), P::LeafY(I));
            for (double X = -P::WaterX; X <= P::WaterX; X += 5)
                for (double Y = -P::WaterY; Y <= P::WaterY; Y += 5)
                {
                    const FVector Back = P::Dry(Built, X, Y);
                    Safe &= !P::Wet(Back.X, Back.Y) && P::InPlot(Back.X, Back.Y, -P::Body) && P::Free(Built, Back.X, Back.Y, P::Body) && Walk.Reaches(Back.X, Back.Y, 7);
                }
        }
        CHECK(Fits, "The builders' fence stands until there is water, then the deck and what is on it");
        CHECK(P::Step <= 23 && P::Deck - P::Step <= 23, "The steps are low enough to climb");
        CHECK(Reach, "Every clump of leaves can be netted from somewhere the owner can walk to");
        CHECK(Safe, "Whoever walks into the water is put back on open deck, with a way to the steps, wherever they went in");
        for (int32 I = 0; I < R::MaxRooms; ++I)
        {
            Apart &= P::Wet(P::SwimmerX(I), P::SwimmerY(I)) && P::SwimmerY(I) < 100;
            for (int32 J = 0; J < P::Spots; ++J) Apart &= FMath::Abs(P::SwimmerX(I) - P::LeafX(J)) > 55;
            for (int32 J = 0; J < I; ++J) Apart &= FMath::Abs(P::SwimmerY(I) - P::SwimmerY(J)) >= 55;
        }
        CHECK(Apart, "Six swimmers fit without touching each other, the leaves or the end of the slide");
    }
    {
        // Who swims, and what it does for the review.
        R Desk = RoadTest::Grown();
        FSwimPool Pool = At(PoolStage::Water + 1);
        int32 Cool = 4, Warm = 4, HotDays = 0;
        while (FSwimPool::Hot(Cool)) ++Cool;
        while (!FSwimPool::Hot(Warm)) ++Warm;
        for (int32 D = 4; D < 504; ++D) HotDays += FSwimPool::Hot(D);
        CHECK(HotDays > 150 && HotDays < 250, "About two days in five are hot");
        CHECK(Pool.Places(Cool) == 1 && Pool.Places(Warm) == 3 && At(3).Places(Cool) == 2 && At(4).Places(Cool) == 3 && At(1).Places(Warm) == 0 && At(1, 1).Places(Warm) == 0,
            "One guest a day swims in a new pool, one more with each later stage, and two more on a hot day");
        Desk.Day = Cool;
        CHECK(Pool.Swim(2, Desk) && !Pool.Swim(3, Desk) && Pool.Swimmer(2) && !Pool.Swimmer(3), "The first guest in gets the place");
        auto After = [&](int32 Room, int32 Visitor, int32 Stars, int32 Over, bool Noisy, uint8 Missed)
        {
            FReceipt Bill{Visitor, Room, 70, Cool, Stars};
            Bill.Over = Over;
            Bill.Noisy = Noisy;
            Bill.Missed = Missed;
            Desk.Receipts.Add(Bill);
            const int32 Cash = Desk.Books.Cash;
            const bool Back = Pool.Thank(Desk);
            return Desk.Books.Cash != Cash ? 0 : Back ? Desk.Receipts.Last().Stars : -Desk.Receipts.Last().Stars;
        };
        CHECK(After(3, 1, 4, 0, true, GuestAsk::None) == -4 && !Desk.Receipts.Last().Swam, "A guest who didn't swim forgives nothing");
        CHECK(After(2, 1, 4, 0, true, GuestAsk::None) == 5 && Desk.Receipts.Last().Swam && !Desk.Receipts.Last().Noisy && !Pool.Swimmer(2), "One who did gives back the star for a noisy room, says so in the review, and pays nothing extra");
        auto Dip = [&](int32 Room) { Pool.Swam |= uint8(1 << Room); };
        Dip(0);
        CHECK(After(0, 1, 3, 0, true, GuestAsk::Towels) == 4 && Desk.Receipts.Last().Missed == GuestAsk::Towels, "Only one star comes back for a swim");
        Dip(0);
        CHECK(After(0, 1, 3, 15, false, GuestAsk::None) == -3, "A star lost to the price never does");
        Dip(0);
        CHECK(After(0, R::FirstVip, 4, 0, false, GuestAsk::WakeUp) == -4, "Nor one for a VIP's wish");
        bool Says = true;
        for (int32 I = 0; I < 30; ++I) Says &= FString(FSwimPool::Praise(FReceipt{I % 9, I % 6, 70, I, 5})).Len() <= 30;
        CHECK(Says, "What a swimmer writes fits the Tab panel");
    }
    {
        // Leaves.
        R Desk = RoadTest::Grown();
        Desk.Day = 30;
        FSwimPool Pool = At(PoolStage::Count);
        News.Reset();
        int32 Clear = 0;
        while (!Pool.Dirty() && Clear < 99) { ++Clear; ++Desk.Day; Pool.Morning(Desk, false, News); }
        CHECK(Clear == FSwimPool::ClearNights && Pool.Open() && Pool.ToSkim() == P::Spots, "Leaves blow in after a few nights, and the pool stays open at first");
        int32 Lies = 0;
        while (Pool.Open() && Lies < 99) { ++Lies; ++Desk.Day; Pool.Morning(Desk, false, News); }
        const int32 Rated = Desk.Rating();
        CHECK(Lies == FSwimPool::GreenAfter && !Pool.Places(Desk.Day) && !Pool.Swim(1, Desk), "Left alone it goes green and closes, and nobody swims");
        for (int32 N = 0; N < 40; ++N) { ++Desk.Day; Pool.Morning(Desk, false, News); }
        CHECK(Pool.Closed() && Pool.Finished() && Desk.Rating() == Rated && FRoadToFive::Of(Desk, FRoomThemes(), FGoldStars(), 0, Pool).Met(RoadStep::Pool), "However long that lasts it costs no star, no stage and no tick");
        const bool Thing = Pool.IsOdd(FSwimPool::OddSpot) && Pool.Odd() == 0;
        bool Lines = true;
        for (int32 I = 0; I < P::Spots; ++I)
        {
            const FString Said = Pool.Skim(I);
            Lines &= !Said.IsEmpty() && Pool.Skim(I).IsEmpty() && Pool.Closed() == (I < P::Spots - 1);
        }
        CHECK(Lines && Thing && Pool.Open() && Pool.Skims == 1 && !Pool.Dirty(), "Six presses with the net open it again, and the first skim turns up something odd");
        CHECK(Pool.Skim(0).IsEmpty() && Pool.Skim(-1).IsEmpty() && Pool.Skim(99).IsEmpty() && Pool.Skims == 1, "There is nothing to net in clear water");
        std::set<int32> Things;
        int32 Plain = 0;
        for (int32 K = 0; K < FSwimPool::OddEvery * FSwimPool::Odds; ++K)
        {
            Pool.Skims = K;
            if (Pool.Odd() == INDEX_NONE) ++Plain;
            else Things.insert(Pool.Odd());
        }
        CHECK(int32(Things.size()) == FSwimPool::Odds && Plain == FSwimPool::Odds * (FSwimPool::OddEvery - 1), "One skim in three finds one of five odd things, each in turn");
        // With a handyman it never closes.
        FSwimPool Kept = At(PoolStage::Count);
        bool Always = true;
        int32 Seen = 0;
        FSwimPool Late = Kept;
        while (Late.Open()) { ++Desk.Day; Late.Morning(Desk, false, News); }
        for (int32 N = 0; N < 3; ++N) { ++Desk.Day; Late.Morning(Desk, false, News); }
        ++Desk.Day;
        Late.Morning(Desk, true, News);
        CHECK(Late.Open() && !Late.Dirty(), "A handyman who was busy when it closed skims it on their next free morning");
        for (int32 N = 0; N < 60; ++N) { ++Desk.Day; Kept.Morning(Desk, true, News); Always &= Kept.Open(); Seen += Kept.Dirty(); }
        CHECK(Always && Seen > 10 && Kept.Skims == 10, "A handyman with nothing to mend skims it the morning it would close, and the owner still has the days before");
        bool Short = true;
        for (const FString& Line : News) Short &= Line.Len() <= 74;
        CHECK(Short, "Every notice about the pool fits on one line");
    }
    {
        // The board, the prompts and the road.
        bool Fits = true, Asks = true;
        for (int32 Built = 0; Built <= PoolStage::Count; ++Built)
            for (int32 Left : {0, 1, 2})
                for (int32 Green = 0; Green < 2; ++Green)
                {
                    if (Built == PoolStage::Count && Left) continue;
                    FSwimPool Pool = At(Built, Left);
                    if (Green && Pool.HasWater()) { Pool.Nights = 50; Pool.Floating = FSwimPool::AllSpots; }
                    // The board is 74 cm wide, and a letter a little over half as wide as it is tall.
                    const double Sizes[FSwimPool::BoardLines] = {5, 7, 11, 3.8, 3.8};
                    for (int32 L = 0; L < FSwimPool::BoardLines; ++L)
                        Fits &= Pool.BoardLine(L).Len() > 0 && Pool.BoardLine(L).Len() * Sizes[L] * .56 <= 70;
                    for (R Desk : {RoadTest::Grown(), RoadTest::Grown(0), AtLevel(2, 40), AtLevel(3, 40)})
                    {
                        Asks &= Pool.Prompt(Desk).Len() > 0 && Pool.Prompt(Desk).Len() <= 38;
                        const FRoadToFive Road = FRoadToFive::Of(Desk, FRoomThemes(), FGoldStars(), 0, Pool);
                        Asks &= Road.Line(RoadStep::Pool).Len() <= FRoadLayout::MostLetters && Road.Met(RoadStep::Pool) == Pool.Finished();
                    }
                }
        CHECK(Fits, "Every line of the pool's board fits it, at every stage");
        CHECK(Asks, "Every prompt and every line of the road about the pool fits");
        const R Desk = RoadTest::Grown();
        auto Line = [&](const FSwimPool& Pool) { return FRoadToFive::Of(Desk, FRoomThemes(), FGoldStars(), 0, Pool).Line(RoadStep::Pool); };
        CHECK(Line(At(0)) == FString(TEXT("Swimming pool  /  0 of 4, $1500 at its board")) && Line(At(1, 2)) == FString(TEXT("Swimming pool  /  1 of 4, builders at work")) &&
            Line(At(4)) == FString(TEXT("Swimming pool  /  4 of 4")), "The road says how far the pool has got and what is next");
    }
    {
        // Saves, at any point.
        bool Same = true;
        for (int32 Built = 0; Built <= PoolStage::Count; ++Built)
            for (int32 Left = 0; Left < 3; ++Left)
                for (int32 Bits : {0, 5, 63})
                {
                    if ((!Built && !Left) || (Built == PoolStage::Count && Left)) continue;
                    FMotelSnapshot Then, Now;
                    Then.Desk = RoadTest::Grown();
                    Then.Desk.Day = 40;
                    Then.Desk.Stays[1] = FStay{2, 70, 40};
                    Then.Pool = At(Built, Left);
                    if (Built > PoolStage::Water) { Then.Pool.Nights = 5; Then.Pool.Floating = uint8(Bits); Then.Pool.Swam = 2; Then.Pool.Today = 1; Then.Pool.Skims = 7; }
                    FReceipt Bill{1, 2, 70, 39, 5};
                    Bill.Swam = Bits == 5;
                    Then.Desk.Receipts.Add(Bill);
                    Same &= Now.Read(Then.Write()) && Now.Pool.Built == Built && Now.Pool.Left == Left && Now.Pool.Nights == Then.Pool.Nights && Now.Pool.Floating == Then.Pool.Floating &&
                        Now.Pool.Swam == Then.Pool.Swam && Now.Pool.Today == Then.Pool.Today && Now.Pool.Skims == Then.Pool.Skims && Now.Desk.Receipts.Last().Swam == Bill.Swam &&
                        Now.Desk.Books.Cash == Then.Desk.Books.Cash;
                }
        CHECK(Same, "The pool comes back from a save as it was: every stage, half built, half skimmed or with a guest in it");
        FMotelSnapshot Then, Now;
        Then.Desk = RoadTest::Grown();
        Then.Desk.Day = 40;
        Then.Fame.Day = 30;
        const FString Old = Then.Write();
        CHECK(!Old.Contains(TEXT("pool.")) && Now.Read(Old) && !Now.Pool.Built && !Now.Pool.Working() && Now.Fame.Famous(), "A save from before the pool has none, and a motel that was famous still is");
        // A lower rating or a later change to the levels never takes a stage away from a motel that earned it.
        Then.Pool = At(PoolStage::Count);
        for (int32 I = 0; I < R::ReviewWindow; ++I) Then.Desk.Receipts.Add(FReceipt{0, 0, 70, 39, 1});
        CHECK(Now.Read(Then.Write()) && Now.Pool.Finished(), "A bad week takes no stage away");
        FMotelSnapshot Cheat;
        Cheat.Pool = At(PoolStage::Count);
        const bool Dropped = Now.Read(Cheat.Write()) && !Now.Pool.Built;
        Cheat.DebugUsed = true;
        CHECK(Dropped && Now.Read(Cheat.Write()) && Now.Pool.Finished(), "A pool nobody earned is dropped, and one from the debug menu stays");
        FSaveText Junk;
        for (const TCHAR* Key : {TEXT("pool.built"), TEXT("pool.left"), TEXT("pool.nights"), TEXT("pool.floating"), TEXT("pool.skims"), TEXT("pool.swam"), TEXT("pool.today")}) Junk.Set(Key, 987654321);
        FSwimPool Odd;
        Odd.Load(Junk, Then.Desk);
        CHECK(Odd.Finished() && !Odd.Working() && !Odd.Swam && Odd.Today <= R::MaxRooms && Odd.Floating <= FSwimPool::AllSpots, "Damaged numbers are held to what play can do");
    }
}
