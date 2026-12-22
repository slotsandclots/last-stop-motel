// Cloud logic checks for the breakfast counter (Source/LastStopMotel/Breakfast.h). Included by LogicChecks.cpp after
// GrowthChecks.h, whose AtLevel it uses.

namespace BreakfastSim
{
    using R = FReception;
    using B = FBreakfast;
    using W = FBreakfastWork;
    using P = FBreakfastPlan;

    // A morning on day 2 with this many guests to check out and this much in the till.
    struct FMorning
    {
        FReception Desk = AtLevel(2, 1000);
        FRoomTurnover Rooms[R::MaxRooms];
        FBreakfast Kitchen;
        FRoomThemes Themes;
        FMorning(int32 Guests, int32 Cash)
        {
            Desk.Day = 2;
            Desk.Wing = true;
            Kitchen.Owned = true;
            for (int32 I = 0; I < Guests; ++I)
            {
                Rooms[I].Restore(int32(ERoomState::Occupied), 0);
                Desk.Stays[I] = FStay{I % 6, 60, 1, 100};
            }
            Desk.Books.Record(2, ELedger::RoomPayment, Cash - Desk.Books.Cash);
        }
        uint8 Leave(int32 I)
        {
            if (!Themes.Collect(Desk, I, Rooms[I])) return 255;
            return Kitchen.Thank(Desk);
        }
        int32 Spent() const
        {
            int32 Sum = 0;
            for (int32 I = 0; I < Desk.Books.Entries.Num(); ++I) if (Desk.Books.Entries[I].Kind == ELedger::Breakfast) Sum -= Desk.Books.Entries[I].Amount;
            return Sum;
        }
    };
}

static void BreakfastChecks()
{
    using namespace BreakfastSim;
    Section("The breakfast counter");

    // ----- Buying it -----
    {
        FReception Low = AtLevel(1, 5000), Poor = AtLevel(2, B::Price + 40), Fine = AtLevel(2, 2000);
        FBreakfast Kitchen;
        CHECK(Kitchen.Buy(Low) == EBreakfastSale::Level && Low.Books.Cash == 5000 && Kitchen.Buy(Poor) == EBreakfastSale::Short && !Kitchen.Owned,
            "The counter needs level 2, and money beyond tonight's bills and a case of each supply");
        CHECK(Kitchen.Buy(Fine) == EBreakfastSale::Done && Fine.Books.Cash == 2000 - B::Price && Kitchen.Buy(Fine) == EBreakfastSale::Here && Fine.Books.Cash == 2000 - B::Price, "It is bought once");
        CHECK(Kitchen.BuySign(Fine) == EBreakfastSale::Early, "The Help Yourself sign waits until the owner has made some breakfasts");
        Kitchen.Made = B::SignAfter;
        CHECK(Kitchen.BuySign(Fine) == EBreakfastSale::Done && Kitchen.Sign && Fine.Books.Cash == 2000 - B::Price - B::SignPrice && Kitchen.BuySign(Fine) == EBreakfastSale::Here, "Then it is bought once too");
    }

    // ----- One morning -----
    {
        FMorning M(3, 500);
        const int32 Cash = M.Desk.Books.Cash;
        CHECK(M.Kitchen.Ready(M.Desk) && M.Kitchen.Owed(M.Desk) == 0 && M.Kitchen.Serve(M.Desk, Fed::Golden) && M.Desk.Books.Cash == Cash - 3 * B::ServingCost && M.Spent() == 3 * B::ServingCost,
            "Breakfast for three costs three helpings, once");
        CHECK(!M.Kitchen.Serve(M.Desk, Fed::Golden) && M.Desk.Books.Cash == Cash - 3 * B::ServingCost && M.Kitchen.Made == 1, "A second breakfast the same morning is refused and costs nothing");
        CHECK(M.Kitchen.Owed(M.Desk) == 3 * B::GoldenTip, "The desk knows the tips to come");
        FMorning Bare(1, 500);
        const uint8 None = Bare.Kitchen.Thank(Bare.Desk);
        const uint8 First = M.Leave(0);
        const FReceipt Bill = M.Desk.Receipts.Last();
        Bare.Leave(0);
        const FReceipt Plain = Bare.Desk.Receipts.Last();
        CHECK(!None && !Plain.Breakfast && Bill.Amount == Plain.Amount + B::GoldenTip && Bill.Tip == Plain.Tip + B::GoldenTip && Bill.Stars == Plain.Stars && Plain.Stars == 5,
            "A guest who had breakfast adds the tip to the bill. One who had none pays and rates exactly as before.");
        CHECK(Fed::Kind(First) == Fed::Golden && Bill.Breakfast == First && !B::Praise(Bill).IsEmpty() && B::Praise(Plain).IsEmpty(), "Their review says so, and only theirs");
        CHECK(M.Kitchen.TipDue(M.Desk, 0) == 0 && M.Kitchen.Owed(M.Desk) == 2 * B::GoldenTip && !M.Kitchen.Thank(M.Desk) && M.Desk.Receipts.Last().Amount == Bill.Amount, "Nobody tips twice");
    }

    // ----- What it forgives -----
    {
        auto After = [](bool Noisy, uint8 Missed, int32 Over, uint8 How, int32 Visitor = 0)
        {
            FMorning M(1, 500);
            M.Desk.Receipts.Add(FReceipt{Visitor, 0, 60, 1, FMath::Max(1, 5 - int32(Noisy) - int32(Missed != 0) - R::PriceStars(Over))});
            M.Desk.Receipts.Last().Noisy = Noisy;
            M.Desk.Receipts.Last().Missed = Missed;
            M.Desk.Receipts.Last().Over = Over;
            if (How == Fed::Plain) M.Kitchen.Sign = true;
            else { M.Kitchen.Rooms = 1; M.Kitchen.Kind = How; }
            M.Kitchen.Thank(M.Desk);
            return M.Desk.Receipts.Last();
        };
        CHECK(After(true, 0, 0, Fed::Golden).Stars == 5 && After(true, 0, 0, Fed::Burnt).Stars == 5 && After(false, GuestAsk::Towels, 0, Fed::Soft).Stars == 5, "A breakfast made by hand, even a burnt one, gives back a star lost to office noise or an unanswered call");
        const FReceipt Both = After(true, GuestAsk::Towels, 0, Fed::Golden);
        CHECK(Both.Stars == 4 && !Both.Noisy && Both.Missed == GuestAsk::Towels && (Both.Breakfast & Fed::Star), "One star, not two");
        CHECK(After(false, 0, 1, Fed::Golden).Stars == 5 - R::PriceStars(1) && !(After(false, 0, 1, Fed::Golden).Breakfast & Fed::Star), "Being overcharged is not forgiven");
        CHECK(After(false, GuestAsk::Towels, 0, Fed::Golden, R::FirstVip).Stars == 4, "A VIP's call stays theirs to forgive");
        const FReceipt Self = After(true, 0, 0, Fed::Plain);
        CHECK(Self.Stars == 4 && Self.Noisy && Self.Tip == B::PlainTip, "A help-yourself waffle earns its tip and forgives nothing");
        CHECK(After(false, 0, 0, Fed::Golden).Stars == 5, "Nobody goes over five stars");
    }

    // ----- Money -----
    {
        bool Kept = true, Plain = true, Worth = true;
        for (int32 Guests = 0; Guests <= R::MaxRooms; ++Guests)
            for (int32 Cash = 0; Cash <= 300; ++Cash)
                for (int32 Sign = 0; Sign < 2; ++Sign)
                {
                    FMorning M(Guests, Cash);
                    M.Kitchen.Sign = Sign != 0;
                    const int32 Floor = R::NightlyCost + R::SupplyReserve;
                    const bool Done = M.Kitchen.Serve(M.Desk, Fed::Soft);
                    Kept &= Done ? M.Desk.Books.Cash >= Floor && Guests > 0 : M.Desk.Books.Cash == Cash;
                    Plain &= Done == (Guests > 0 && Cash - Guests * B::ServingCost >= Floor);
                    while (M.Desk.Due() != INDEX_NONE)
                    {
                        const int32 Bills = M.Spent(), I = M.Desk.Due();
                        const uint8 Ate = M.Leave(I);
                        Kept &= Ate != 255 && (M.Spent() == Bills || M.Desk.Books.Cash >= Floor);
                        Kept &= !Done || Fed::Kind(Ate) == Fed::Soft;
                    }
                    Kept &= !Done || M.Spent() == Guests * B::ServingCost;
                }
        Worth &= B::ServingCost <= B::PlainTip && B::PlainTip < B::HandTip && B::HandTip <= B::GoldenTip;
        CHECK(Kept, "At any number of guests from none to eight and any cash, ingredients never touch tonight's bills or a case of each supply, and nobody is stopped from checking out");
        CHECK(Plain, "Breakfast is refused only when there is nobody to eat it or the money isn't there");
        CHECK(Worth, "A waffle made by hand is worth more than one guests make themselves, and both cover the batter");
        FMorning Alone(0, 500);
        CHECK(!Alone.Kitchen.Ready(Alone.Desk) && !Alone.Kitchen.Serve(Alone.Desk, Fed::Golden), "No guests, no breakfast");
        FMorning Bills(2, 500);
        Bills.Desk.OwedPower = 450;
        CHECK(!Bills.Kitchen.Ready(Bills.Desk), "An owner behind on the power bill pays that first");
    }

    // ----- Help yourself -----
    {
        FMorning M(4, 500);
        M.Kitchen.Sign = true;
        CHECK(M.Kitchen.Owed(M.Desk) == 4 * B::PlainTip, "With the sign up everyone tips a little without any breakfast made");
        M.Leave(0);
        const int32 Spent = M.Spent();
        const bool Served = M.Kitchen.Serve(M.Desk, Fed::Golden);
        CHECK(Spent == B::ServingCost && Served && M.Kitchen.Owed(M.Desk) == 3 * B::GoldenTip && Fed::Kind(M.Leave(1)) == Fed::Golden && M.Spent() == 4 * B::ServingCost,
            "The owner can still make breakfast for the rest, and nobody's is paid for twice");
    }

    // ----- Saving mid-morning -----
    {
        FMorning M(3, 500);
        M.Kitchen.Sign = true;
        M.Kitchen.Serve(M.Desk, Fed::Golden);
        M.Leave(0);
        FMotelSnapshot Then, Now;
        Then.Desk = M.Desk;
        for (int32 I = 0; I < R::MaxRooms; ++I) Then.Rooms[I] = M.Rooms[I];
        Then.Breakfast = M.Kitchen;
        const FString Text = Then.Write();
        const bool Loads = Now.Read(Text);
        CHECK(Loads && Now.Breakfast.Owned && Now.Breakfast.Sign && Now.Breakfast.Made == 1 && Now.Breakfast.Seen == M.Kitchen.Seen && Now.Breakfast.Rooms == 6 && Now.Breakfast.Kind == Fed::Golden &&
            Now.Desk.Receipts.Last().Breakfast == M.Desk.Receipts.Last().Breakfast && Now.Desk.Books.Cash == M.Desk.Books.Cash && Now.Write() == Text, "A save halfway through checkout brings all of it back");
        CHECK(!Now.Breakfast.Ready(Now.Desk) && Now.Breakfast.Owed(Now.Desk) == 2 * B::GoldenTip, "Loading it doesn't open the kitchen again or pay the first guest's tip twice");
        FMotelSnapshot Odd;
        Then.Breakfast.Rooms = 255;
        const bool Reads = Odd.Read(Then.Write());
        CHECK(Reads && Odd.Breakfast.Rooms == 6, "A save can't feed a guest who has left");
        Then.Breakfast.Day = 1;
        CHECK(Odd.Read(Then.Write()) && Odd.Breakfast.Rooms == 0, "Yesterday's breakfast is gone");
        Then.Breakfast = FBreakfast{};
        CHECK(Odd.Read(Then.Write()) && !Odd.Breakfast.Owned && Odd.Breakfast.Made == 0, "A motel without the counter loads without it");
        FMotelSnapshot Small;
        Small.Desk.Day = 3;
        Small.Breakfast.Owned = true;
        CHECK(Odd.Read(Small.Write()) && Odd.Breakfast.Owned, "Loading never takes the counter away, whatever the level");
    }

    // ----- The waffle -----
    {
        W Work;
        Work.Tick(100);
        const bool Cold = Work.Cook == 0 && !Work.CanOpen();
        Work.Batter = true;
        Work.Tick(W::SetAt - .1f);
        const bool Early = !Work.CanOpen();
        Work.Tick(.2f);
        const bool Soft = Work.CanOpen() && Work.Kind() == Fed::Soft;
        Work.Tick(W::Golden() - W::SetAt);
        const bool Gold = Work.Kind() == Fed::Golden;
        Work.Tick(W::Burnt() - W::Golden());
        const bool Burnt = Work.Kind() == Fed::Burnt && Work.CanOpen();
        Work.Tick(1000);
        CHECK(Cold && Early && Soft && Gold && Burnt && Work.Cook == W::Coal(), "Batter sets, turns golden, then burns, and the lid opens at any point after it sets");
        CHECK(W::Burnt() - W::Golden() >= 4 && W::Golden() <= 12, "Golden lasts at least four seconds and is never a long wait");
        const float Was = W::BurntAt;
        W::BurntAt = 2;
        const bool Safe = W::Burnt() > W::Golden() && W::Coal() > W::Burnt();
        W::BurntAt = Was;
        CHECK(Safe, "The times stay in order wherever the debug menu puts them");
        // Any order of the steps ends with breakfast on the counter, and there is always a hint for the next.
        bool Ends = true;
        for (int32 Order = 0; Order < 6; ++Order)
        {
            W Go;
            const int32 Steps[3] = {Order / 2, (Order / 2 + 1 + Order % 2) % 3, (Order / 2 + 2 - Order % 2) % 3};
            for (int32 Step : Steps)
            {
                Ends &= !Go.Complete() && !Go.Hint().IsEmpty() && Go.Hint().Len() <= 60;
                if (Step == 0) { Go.Batter = true; Go.Tick(9); Ends &= Go.CanOpen(); Go.Out = true; }
                if (Step == 1) for (int32 I = 0; I < 3; ++I) { Ends &= Go.ToPour() == I; Go.Mugs |= uint8(1 << I); }
                if (Step == 2) for (int32 I = 0; I < 2; ++I) { Ends &= Go.ToPeel() == I; Go.Fruit |= uint8(1 << I); }
            }
            Ends &= Go.Complete() && Go.Steps() == W::AllSteps && Go.ToPour() == INDEX_NONE && Go.ToPeel() == INDEX_NONE;
        }
        CHECK(Ends, "The coffee, the fruit and the waffle can be done in any order, and there is always a next step to read");

        FMorning M(1, 5000);
        uint32 Shown = 0;
        for (int32 I = 0; I < Waffle::Count; ++I)
        {
            M.Kitchen.Serve(M.Desk, Fed::Golden);
            Shown |= 1u << M.Kitchen.Pattern;
            ++M.Desk.Day;
        }
        CHECK(Shown == (1u << Waffle::Count) - 1 && M.Kitchen.Seen == Shown, "The iron shows all eight patterns in the first eight breakfasts");
        int32 Bits[Waffle::Count] = {};
        bool Inside = true;
        for (const Waffle::FBump& Bump : Waffle::Bumps())
        {
            ++Bits[Bump.Pattern];
            const double A = Bump.Turn * 3.14159265 / 180;
            for (int32 SX : {-1, 1})
                for (int32 SY : {-1, 1})
                {
                    // The corners of a square bit, the ends of a round one.
                    const double X = SX * Bump.Wide / 2 * (Bump.Round ? .71 : 1), Y = SY * Bump.Tall / 2 * (Bump.Round ? .71 : 1);
                    Inside &= FMath::Square(Bump.Right + X * std::cos(A) - Y * std::sin(A)) + FMath::Square(Bump.Up + X * std::sin(A) + Y * std::cos(A)) <= FMath::Square(Waffle::Across / 2 - .4);
                }
        }
        bool All = true;
        for (int32 N : Bits) All &= N >= 3 && N <= 10;
        CHECK(All && Inside, "Every pattern has its bits, and all of them are on the waffle");
    }

    // ----- Words -----
    {
        size_t Longest = 0, Praise = 0;
        FMorning M(3, 500);
        W Work;
        auto Measure = [&](const FString& Text) { Longest = FMath::Max(Longest, size_t(Text.Len())); };
        Measure(M.Kitchen.Prompt(M.Desk, Work));
        Work.Day = 2;
        Work.Batter = true;
        Measure(M.Kitchen.Prompt(M.Desk, Work));
        Measure(M.Kitchen.SignPrompt(M.Desk));
        M.Kitchen.Made = B::SignAfter;
        Measure(M.Kitchen.SignPrompt(M.Desk));
        FReception Poor = M.Desk;
        Poor.Books.Cash = 10;
        Measure(M.Kitchen.Prompt(Poor, Work));
        Measure(M.Kitchen.SignPrompt(Poor));
        FBreakfast Crate;
        Measure(Crate.Prompt(M.Desk, Work));
        Measure(Crate.Prompt(Poor, Work));
        Measure(Crate.Prompt(AtLevel(1, 500), Work));
        for (uint8 Kind = Fed::Plain; Kind < Fed::Kinds; ++Kind)
            for (int32 I = 0; I < Waffle::Count; ++I)
            {
                FReceipt Bill;
                Bill.Breakfast = Fed::Pack(Kind, I, true);
                Praise = FMath::Max(Praise, size_t(B::Praise(Bill).Len()));
                Praise = Fed::Kind(Bill.Breakfast) == Kind && Fed::Pattern(Bill.Breakfast) == I ? Praise : 999;
            }
        std::printf("        longest prompt %zu, longest praise %zu\n", Longest, Praise);
        CHECK(Longest <= 40 && Praise <= 52, "Every prompt and every guest's line is short enough for its place on screen");
    }

    // ----- Where it stands -----
    {
        // The floor each thing in the lobby takes, as X from, X to, Y from, Y to.
        struct FFloor { const char* What; double X0, X1, Y0, Y1; };
        const FFloor Floors[] = {{"desk", 193, 287, -483, -151}, {"coffee bar", 470, 510, -535, -455}, {"sofa", 435, 505, -779, -541}, {"coffee table", 342, 398, -705, -615}, {"plant", 371, 429, -819, -761},
            {"supply shelf", 25, 213, -814, -764}, {"cart", 230, 320, -813, -755}, {"lost and found", 60, 180, -55, -15}, {"hall of fame", 200, 352, -20, 0}, {"brochures", 10, 27, -535, -495}, {"entrance", -10, 60, -490, -270},
            {"clerk", 307, 357, -425, -375}, {"runner", 33, 77, -552, -508}, {"housekeeper", 275, 325, -705, -655}, {"guest at the desk", 119, 169, -406, -356}};
        const double X0 = P::MiddleX - P::Deep / 2, X1 = P::MiddleX + P::Deep / 2, Y0 = P::MiddleY - P::Long / 2, Y1 = P::MiddleY + P::Long / 2;
        bool Clear = X0 >= 13.5;
        double Aisle = 1e9;
        for (const FFloor& F : Floors)
        {
            const double GapX = FMath::Max(F.X0 - X1, X0 - F.X1), GapY = FMath::Max(F.Y0 - Y1, Y0 - F.Y1);
            const double Gap = FMath::Max(GapX, GapY);
            if (Gap < 12) std::printf("        too near: %s, %.0f\n", F.What, Gap);
            Clear &= Gap >= 12;
        }
        CHECK(Clear, "The counter keeps clear of the desk, coffee bar, lounge, shelves, cases, brochures, entrance and everyone's place to stand");
        // The lobby's own props (DressingData.h), each taken as a box, however it is turned.
        int32 Props = 0;
        for (const auto& Piece : MotelDressing::SitePieces)
        {
            if (Piece.Parent) continue;
            const double R = Piece.Pitch || Piece.Yaw || Piece.Roll ? .71 : .5;
            const bool Apart = Piece.X - Piece.SizeX * R >= X1 || Piece.X + Piece.SizeX * R <= X0 || Piece.Y - Piece.SizeY * R >= Y1 || Piece.Y + Piece.SizeY * R <= Y0 || Piece.Z + Piece.SizeZ * R <= .5 || Piece.Z - Piece.SizeZ * R >= 150;
            if (Apart) continue;
            ++Props;
            std::printf("        in the way: %s at %.0f,%.0f,%.0f, %.0f by %.0f by %.0f\n", Piece.Hex, Piece.X, Piece.Y, Piece.Z, Piece.SizeX, Piece.SizeY, Piece.SizeZ);
        }
        CHECK(!Props, "None of the lobby's props stands or hangs where the counter goes");
        // The staff's own rounds: a figure is 22 from the middle to the side.
        typedef FLobbyWay L;
        auto Nearest = [&](FVector At, const TArray<FVector>& Way)
        {
            double Least = 1e9;
            for (const FVector& To : Way)
            {
                for (int32 S = 0; S <= 200; ++S)
                {
                    const double X = At.X + (To.X - At.X) * S / 200, Y = At.Y + (To.Y - At.Y) * S / 200;
                    const double DX = FMath::Max(0., FMath::Max(X0 - X, X - X1)), DY = FMath::Max(0., FMath::Max(Y0 - Y, Y - Y1));
                    Least = FMath::Min(Least, FMath::Sqrt(DX * DX + DY * DY));
                }
                At = To;
            }
            return Least;
        };
        const FVector Home(55, -530, 0), Shelf(245, -715, 0), Drinks(45, 1985, 0), Keeper(300, -680, 0);
        TArray<FVector> Way;
        for (const FVector& A : {Home, Shelf, Drinks})
            for (const FVector& To : {Home, Shelf, Drinks})
            {
                L::Route(A, To, false, false, Way);
                Aisle = FMath::Min(Aisle, Nearest(A, Way));
            }
        Way.Reset();
        Way.Add(L::DoorIn());
        Way.Add(L::DoorOut());
        Aisle = FMath::Min(Aisle, Nearest(Keeper, Way));
        std::printf("        nearest a staff round comes to the counter: %.0f cm\n", Aisle);
        CHECK(Aisle >= 24, "Nobody on the staff's rounds walks through it");
        // Nothing on it overlaps or hangs over an edge.
        bool Apart = true;
        for (int32 I = 0; I < P::Things; ++I)
        {
            const P::FThing& A = P::Thing(I);
            Apart &= FMath::Abs(A.Across) + A.Wide / 2 <= P::Long / 2 && A.X - A.Deep / 2 >= X0 && A.X + A.Deep / 2 <= X1;
            for (int32 J = 0; J < I; ++J)
            {
                const P::FThing& C = P::Thing(J);
                const bool Off = FMath::Abs(A.Across - C.Across) >= (A.Wide + C.Wide) / 2 || FMath::Abs(A.X - C.X) >= (A.Deep + C.Deep) / 2;
                if (!Off) std::printf("        %d and %d overlap\n", I, J);
                Apart &= Off;
            }
        }
        CHECK(Apart, "Everything on the counter has its own space");
        // The close-up: everything to grab, and where it goes, is well inside the picture and apart from the rest.
        FHandWork Hands;
        P::Frame(Hands);
        bool Seen = true;
        TArray<FVector2D> Grabs;
        for (const FVector& At : {P::Pot(), P::JugRest(), P::Handle(), P::Fruit(0), P::Fruit(1), P::Mug(0), P::Mug(1), P::Mug(2), P::IronMiddle(), P::FruitOut(0), P::FruitOut(1), P::On(P::Plate)})
        {
            const FVector2D On = Hands.Project(At);
            std::printf("        %.0f,%.0f", On.X, On.Y);
            Seen &= FMath::Abs(On.X) <= 575 && FMath::Abs(On.Y) <= 250;
            Grabs.Add(On);
        }
        std::printf("\n");
        CHECK(Seen, "Everything the owner handles is well inside the close-up");
        double Tight = 1e9;
        for (int32 I = 0; I < 4; ++I) for (int32 J = 0; J < I; ++J) Tight = FMath::Min(Tight, (Grabs[I] - Grabs[J]).Size());
        CHECK(Tight >= 100, "The pot, the jug, the handle and the fruit are far enough apart to grab the right one");
    }


    // ----- What to go for next -----
    {
        FReception Desk = AtLevel(2, 100);
        FVending Corner;
        FRoomThemes Decor;
        FBreakfast Kitchen;
        Desk.Works = 1 << SiteWork::Lot;
        CHECK(FQuietLine::Goal(Desk, Corner, Decor, nullptr, &Kitchen).Contains("breakfast counter"), "At level 2, once the lot is done, the end of the day says to save for the breakfast counter");
        Kitchen.Owned = true;
        CHECK(!FQuietLine::Goal(Desk, Corner, Decor, nullptr, &Kitchen).Contains("breakfast"), "Once it is there the line moves on");
        CHECK(!FQuietLine::Next(AtLevel(1, 5000), Corner, Decor, nullptr, &Kitchen).IsEmpty(), "And it always has something to say");
    }
}
