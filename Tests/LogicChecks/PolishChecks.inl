// Checks for what the first Unreal playtest showed: crowded screens (HudLayout.h), a to-do line with nothing to say
// (QuietLine.h), staff walking through the guest at the desk (LobbyWay.h) and signs in each other's way (RoadSigns.h).
#include "HudLayout.h"
#include "QuietLine.h"
#include "LobbyWay.h"
#include "RoadSigns.h"
#include "SuiteData.h"
#include "Events.h"

static void ScreenChecks()
{
    Section("Day summary, status lines and page colours");
    bool Apart = true, Readable = true, Inside = true;
    for (int32 Rows = FSummaryLayout::AlwaysRows; Rows <= FSummaryLayout::MostRows; ++Rows)
    {
        const double Size = FSummaryLayout::Size(Rows);
        Readable &= Size >= 15;
        Apart &= FSummaryLayout::Step(Rows) >= Size + 1.9;
        Inside &= FSummaryLayout::MoneyY(Rows - 1, Rows) + Size <= FSummaryLayout::RuleY - 2;
    }
    CHECK(Apart && Readable && Inside, "Seven to nine money rows fit above the day's result, none on top of another");
    CHECK(FSummaryLayout::ResultY > FSummaryLayout::RuleY && FSummaryLayout::ResultY + FSummaryLayout::ResultSize < FSummaryLayout::ClosingY &&
        FSummaryLayout::ClosingY + FSummaryLayout::ClosingSize < FSummaryLayout::NoteRuleY && FSummaryLayout::NoteRuleY < FSummaryLayout::NoteTop &&
        FSummaryLayout::NoteSize < FSummaryLayout::NoteStep, "The result, closing cash and the notes each have their own space");
    CHECK(FSummaryLayout::NoteY(FSummaryLayout::Notes - 1) + FSummaryLayout::NoteSize <= FSummaryLayout::Bottom - 10,
        "Lost and found, the last line, keeps clear of the panel's bottom edge");
    CHECK(FSummaryLayout::Top > FSummaryLayout::Above && FSummaryLayout::Bottom < FSummaryLayout::Below && FSummaryLayout::Below == FReception::AcceptY - 27,
        "The summary's tile sits between the line above and the button below");
    CHECK(FSummaryLayout::LabelRoom(80) > 350, "A summary label has room beside a five-figure sum");
    bool Lists = true;
    for (int32 K = 0; K < FMotelEvents::Count; ++K) Lists &= FMotelEvents::Plan(K).Needs <= 6;
    CHECK(Lists, "Every event's checklist fits the two rows its result has");

    CHECK(FStatusLayout::RowTop(720, 0) - FStatusLayout::Pad >= FStatusLayout::TabPanels, "The desk's line fits under the Tab panels");
    CHECK(FStatusLayout::RowTop(720, 0) + FStatusLayout::Step + FStatusLayout::Pad <= 720 - FStatusLayout::Keys, "The status lines end above the row of keys");
    CHECK(FStatusLayout::Text < FStatusLayout::Step && FStatusLayout::Tall(FStatusLayout::Most) * FStatusLayout::Wide < .5 * 7 * 49 * 390,
        "A full staff, a delivery and a carried box take less than half the screen they did");

    typedef FPagePaint P;
    const FLinearColor Papers[] = {P::Page(), P::Row(), P::Key()};
    double Worst = 99;
    for (const FLinearColor& Paper : Papers)
        for (const FLinearColor& Text : {P::Soft(), P::Brand(), P::Ink()}) Worst = FMath::Min(Worst, P::Contrast(Text, Paper));
    for (const FLinearColor& Paper : {P::Page(), P::Row()}) Worst = FMath::Min(Worst, P::Contrast(P::Warn(), Paper));
    for (const FLinearColor& Paper : {P::Brand(), P::Tab(), P::TabOver()}) Worst = FMath::Min(Worst, P::Contrast(P::White(), Paper));
    Worst = FMath::Min(Worst, FMath::Min(P::Contrast(P::Brand(), P::Owned()), P::Contrast(P::Ink(), P::Hover())));
    std::printf("        worst contrast on the desk computer %.2f\n", Worst);
    CHECK(Worst >= P::Least, "All text on the desk computer has a contrast of at least 4.5 to 1");
    CHECK(P::Contrast(FLinearColor(.36f, .42f, .43f), P::Page()) < 2.5, "The grey the playtest found hard to read fails the same sum");
    bool Buttons = true;
    for (int32 K = 0; K < 3; ++K)
        Buttons &= P::Contrast(P::ButtonText(K > 0, K == 2), K == 0 ? P::Key() : K == 1 ? P::Brand() : P::Hover()) >= P::Least;
    CHECK(Buttons, "Button text can be read when the button is off, on and under the cursor");
}

static void QuietLineChecks()
{
    Section("The to-do line when the staff have it all in hand");
    FString First, Second;
    CHECK(FObjectiveLine::Split("Clerk: Napping  /  The desk wakes them  /  Save $40 more for the neon sign", First, Second) &&
        First == "Clerk: Napping  /  The desk wakes them" && Second == "Save $40 more for the neon sign", "A long line splits at its last break");
    CHECK(!FObjectiveLine::Split("Clean in any order", First, Second) && !FObjectiveLine::Split("", First, Second) && !FObjectiveLine::Split("  /  ", First, Second),
        "A line without two parts stays whole");

    FReception Desk;
    FVending Corner;
    FRoomThemes Decor;
    CHECK(FQuietLine::Next(Desk, Corner, Decor) == FString::Printf("Next hire: a housekeeper, $%d a night", FReception::WageOf(Crew::Housekeeper)), "It names the next rung of the staff ladder first");
    CHECK(FQuietLine::Goal(Desk, Corner, Decor).Contains("machine"), "While the day's end says what to save for, staffed or not");
    {
        // A motel that has earned the lot, with nobody hired: the way to morning names the lot, and so does a quiet moment once it is paid for.
        FReception Grown;
        for (int32 K = 0; K < 40; ++K) Grown.Receipts.Add({0, 0, 65, 1, 5});
        Grown.Stays[3].Visitor = 0;
        Grown.Works = uint8(1 << SiteWork::Sign | 1 << SiteWork::Donut);
        Grown.Wing = true;
        Grown.Books.Cash = FReception::NightlyCost + 1;
        const FString Saving = FString::Printf("Save $%d more for a repaved lot", FSiteWorks::Plan(SiteWork::Lot).Price - 1);
        const bool Poor = FQuietLine::Goal(Grown, Corner, Decor) == Saving && FQuietLine::Next(Grown, Corner, Decor).StartsWith("Next hire");
        Grown.Books.Cash = 5000;
        const FString Rich = FString::Printf("You can afford a repaved lot: $%d", FSiteWorks::Plan(SiteWork::Lot).Price);
        CHECK(Poor && FQuietLine::Goal(Grown, Corner, Decor) == Rich && FQuietLine::Next(Grown, Corner, Decor) == Rich,
            "Something big the motel has earned comes before a machine, and before the next hire once the till can pay for it");
    }
    Desk.OnBooks = uint8((1 << Crew::Count) - 1);
    Desk.Books.Cash = 0;
    const FString Broke = FQuietLine::Next(Desk, Corner, Decor);
    CHECK(Broke.StartsWith("Save $") && Broke.Contains("machine"), "With everyone hired and an empty till it says what to save for");
    Desk.Books.Cash = 5000;
    CHECK(FQuietLine::Next(Desk, Corner, Decor).StartsWith("You can afford "), "With the money there it says so");
    Corner.Owned = 3;
    // Worded from the plans themselves, so retuning them can't break this.
    const FString Unearned = FQuietLine::Next(Desk, Corner, Decor);
    CHECK(Unearned.StartsWith("Next: ") && Unearned.Contains(", at level ") && Unearned.Contains(" stars"), "Before anything is earned it says what earns the first thing");
    // Every mix of money, reviews, staff and purchases has something to say, short enough for its row.
    bool Always = true, True = true;
    int32 Longest = 0;
    for (int32 Reviews = 0; Reviews <= 120; Reviews += 15)
        for (int32 Cash = 0; Cash <= 6000; Cash += 500)
            for (int32 Have = 0; Have < 64; ++Have)
                for (int32 Staff : {0, 14, 15})
                {
                    FReception D;
                    FVending V;
                    FRoomThemes T;
                    for (int32 K = 0; K < Reviews; ++K) D.Receipts.Add({0, 0, 65, 1, 5});
                    D.Books.Cash = Cash;
                    D.OnBooks = uint8(Staff);
                    V.Owned = Have & 1 ? 3 : 0;
                    D.Wing = (Have & 2) != 0;
                    D.Works = uint8(Have & 4 ? 7 : 0);
                    for (int32 S = 0; S < Suite::Count; ++S) if ((Have >> (3 + S)) & 1) T.Rooms[S] = RoomTheme::FirstSuite + S;
                    // Refurbishing and stars go through their own mix.
                    FGoldStars G;
                    D.Refurbished = uint8((Reviews / 15 + Cash / 500) % 16);
                    G.Rooms = uint8(D.Refurbished & Have);
                    const FRoadToFive R = FRoadToFive::Of(D, T, G, 0);
                    const FString Says = FQuietLine::Next(D, V, T, &R), Goal = FQuietLine::Goal(D, V, T, &R);
                    Always &= !Says.IsEmpty() && !Goal.IsEmpty() && !Goal.Contains("hire");
                    Longest = FMath::Max(Longest, FMath::Max(Says.Len(), Goal.Len()));
                    for (const FQuietLine::FGoal& One : FQuietLine::Goals(D, V, T, &R))
                        if (Goal.StartsWith("You can afford") && Goal.Contains(One.Name)) True &= One.Price <= One.Purse && One.Earned(D);
                    if (Goal.Contains("afford a gold star"))
                    {
                        bool Any = false;
                        for (int32 I = 0; I < FReception::MaxRooms; ++I) Any |= G.Check(I, D) == EGoldSale::Done;
                        True &= Any;
                    }
                    if (Have == 63 && Staff == 15) True &= FQuietLine::Goals(D, V, T).Num() == 0;
                }
    CHECK(Always && Longest <= 52, "It always has something to say, on one row");
    CHECK(True, "It never says the motel can afford something it can't buy, or has already bought");

    // With everything else bought, the gold stars come up, then whatever the road to five stars still asks for.
    FReception Full;
    FVending Both;
    FRoomThemes Dressed;
    for (int32 K = 0; K < 120; ++K) Full.Receipts.Add({0, 0, 65, 1, 5});
    Full.Books.Cash = 60000;
    Full.OnBooks = 15;
    Full.Wing = true;
    Full.Works = 7;
    Full.Photos = 1;
    Both.Owned = 3;
    for (int32 S = 0; S < Suite::Count; ++S) Dressed.Rooms[S] = RoomTheme::FirstSuite + S;
    FGoldStars Gold;
    Full.Refurbished = 0;
    Gold.Rooms = 0x30;
    // The pool has its own checks (PoolChecks.inl); here it is finished.
    FSwimPool Swim;
    Swim.Built = PoolStage::Count;
    const FRoadToFive Bare = FRoadToFive::Of(Full, Dressed, Gold, 0, Swim);
    CHECK(FQuietLine::Goal(Full, Both, Dressed, &Bare) == FString::Printf("You can afford a refurbished room: $%d", FReception::RefurbPrice), "It doesn't offer a gold star while no room can take one");
    Gold.Rooms = 0;
    Full.Refurbished = 15;
    FRoadToFive Road = FRoadToFive::Of(Full, Dressed, Gold, 0, Swim);
    CHECK(FQuietLine::Goal(Full, Both, Dressed, &Road) == FString::Printf("You can afford a gold star room: $%d", FGoldStars::FirstPrice), "Gold stars are something to save for too");
    Road.Golden = FRoadToFive::NeedStars;
    CHECK(FQuietLine::Goal(Full, Both, Dressed, &Road) == "Next: signed VIP photos, 1 of 5", "Once everything is bought it names what the ending still asks for");
    Road.Photos = FRoadToFive::NeedPhotos;
    CHECK(FQuietLine::Goal(Full, Both, Dressed, &Road).Len() <= 52 && FQuietLine::Goal(Full, Both, Dressed, &Road).Contains("weekend events"), "One thing at a time, on one row");
    Road.Events = FRoadToFive::NeedEvents;
    CHECK(FQuietLine::Goal(Full, Both, Dressed, &Road).StartsWith("Nothing left to buy"), "And only then is there nothing left");
}

static bool CrossesDesk(const FVector& A, const FVector& B)
{
    // The desk's own footprint; a body's half width is kept off it by where the points are.
    for (int32 K = 0; K <= 200; ++K)
    {
        const double X = A.X + (B.X - A.X) * K / 200, Y = A.Y + (B.Y - A.Y) * K / 200;
        if (X > 193 && X < 287 && Y > -483 && Y < -151) return true;
    }
    return false;
}

static void LobbyWayChecks()
{
    Section("Walking round the guest at the desk");
    typedef FLobbyWay W;
    const FVector Home(55, -530, 0), Shelf(245, -715, 0), Drinks(45, 1985, 0), Keeper(300, -680, 0);
    // The least gap to the guest on a whole trip, or on the part before the last stop.
    auto Least = [](FVector At, const TArray<FVector>& Way)
    {
        double Gap = 1e9;
        for (const FVector& P : Way) { Gap = FMath::Min(Gap, W::Passes(At, P, W::Guest())); At = P; }
        return Gap;
    };
    TArray<FVector> Way;
    double Gap = 1e9;
    bool Arrives = true;
    const FVector Stops[] = {Home, Shelf, Drinks};
    for (const FVector& A : Stops)
        for (const FVector& B : Stops)
        {
            W::Route(A, B, false, false, Way);
            Gap = FMath::Min(Gap, Least(A, Way));
            Arrives &= Way.Num() > 0 && Way.Num() < 12 && Way.Last() == B;
        }
    // Boxes at the door, where deliveries land.
    for (double X : {-70., -135., -200., -265.})
        for (double Y : {-575., -640., -705., -770.})
            for (const FVector& A : Stops)
            {
                W::Route(A, FVector(X, Y, 0), false, true, Way);
                Gap = FMath::Min(Gap, Least(A, Way));
                Arrives &= W::Flat(Way.Last(), FVector(X, Y, 0)) <= W::Arm + .01;
                const FVector At = Way.Last();
                for (const FVector& B : {Shelf, Drinks})
                {
                    W::Route(At, B, false, false, Way);
                    Gap = FMath::Min(Gap, Least(At, Way));
                }
            }
    W::Route(Shelf, Home, true, false, Way);
    Gap = FMath::Min(Gap, Least(Shelf, Way));
    Arrives &= Way.Last() == W::Lap(W::LapCount - 1);
    std::printf("        nearest the runner's own rounds come to the guest: %.0f cm\n", Gap);
    CHECK(Arrives && Gap >= W::Clear - 1, "On every round from the door to the shelf, the machine and the lap, the runner keeps clear of the guest");
    CHECK(W::Passes(Shelf, FVector(150, -381, 0), W::Guest()) < 10, "The old way in went straight through them");
    const double KeeperGap = FMath::Min(W::Passes(Keeper, W::DoorIn(), W::Guest()), W::Passes(W::DoorIn(), W::DoorOut(), W::Guest()));
    CHECK(KeeperGap >= W::Clear, "The housekeeper keeps clear of them too");
    CHECK(W::DoorIn().Y - 30 > -490 && W::DoorIn().Y + 30 < -270 && W::DoorIn().Y == W::DoorOut().Y, "They go in and out through the entrance, not its frame");
    // A guest walks straight out through the middle of the entrance.
    CHECK(W::Guest().Y - W::DoorIn().Y >= W::Clear, "A guest on the way out has room beside anyone coming in");

    // A box the owner has put down anywhere on the lobby floor.
    int32 Boxes = 0, Through = 0, Far = 0, InDesk = 0, Closest = 999, Shut = 0;
    for (double X = 35; X <= 470; X += 15)
        for (double Y = -790; Y <= -40; Y += 15)
        {
            const FVector Box(X, Y, 0);
            const bool OnDesk = X > 170 && X < 310 && Y > -505 && Y < -130;
            if (OnDesk || W::Flat(Box, W::Guest()) < 25) continue;
            for (const FVector& A : {Home, Shelf, FVector(-100, -575, 0)})
            {
                ++Boxes;
                W::Route(A, Box, false, true, Way);
                const FVector End = Way.Num() ? Way.Last() : A;
                Far += W::Flat(End, Box) > W::Arm + .01;
                // Beside the guest there may be nowhere farther off to stand, but nothing on the way is nearer than that.
                const double Stood = FMath::Min(W::Clear, W::Flat(End, W::Guest()));
                Closest = FMath::Min(Closest, int32(Stood));
                Through += Least(A, Way) < Stood - 1;
                if (X < 170) for (int32 K = 0; K < Way.Num(); ++K) InDesk += CrossesDesk(K ? Way[K - 1] : A, Way[K]);
                // And on from there to the shelf.
                TArray<FVector> Back;
                W::Route(End, Shelf, false, false, Back);
                Through += Least(End, Back) < Stood - 1;
                Shut += !Back.Num() || !(Back.Last() == Shelf) || Back.Num() > 12;
                if (X < 170) for (int32 K = 0; K < Back.Num(); ++K) InDesk += CrossesDesk(K ? Back[K - 1] : End, Back[K]);
            }
        }
    std::printf("        %d box places tried: nearest stop to the guest %d cm, %d through them, %d short, %d into the desk\n", Boxes, Closest, Through, Far, InDesk);
    CHECK(Boxes > 3000 && Through == 0 && Closest >= 45, "Wherever in the lobby a box is left, the runner goes round the guest to it and back");
    CHECK(Far == 0 && Shut == 0 && InDesk == 0, "They always get within arm's length and back to the shelf, never through the desk and never stuck");
}

static bool BoardsMeet(const FRoadSigns::FBoard& A, const FRoadSigns::FBoard& B, double Gap)
{
    for (int32 Axis = 0; Axis < 3; ++Axis)
        if (A.High(Axis) + Gap <= B.Low(Axis) || B.High(Axis) + Gap <= A.Low(Axis)) return false;
    return true;
}
// Whether two boards facing the road overlap as seen from Eye. Both are cast onto the farther one's plane.
static bool SeenTogether(const FVector& Eye, const FRoadSigns::FBoard& A, const FRoadSigns::FBoard& B)
{
    const double Plane = 1000;
    auto Cast = [&](const FRoadSigns::FBoard& C, int32 Axis, bool High)
    {
        const double From = Axis == 1 ? Eye.Y : Eye.Z;
        return ((High ? C.High(Axis) : C.Low(Axis)) - From) * Plane / (C.Middle.X - Eye.X);
    };
    for (int32 Axis = 1; Axis < 3; ++Axis)
        if (Cast(A, Axis, true) <= Cast(B, Axis, false) || Cast(B, Axis, true) <= Cast(A, Axis, false)) return false;
    return true;
}

static void RoadSignChecks()
{
    Section("The five-star banner and the other big signs");
    typedef FRoadSigns R;
    // The banner with its row of stars.
    const double Tip = R::Reach(R::BannerStar);
    const double Top = R::BannerStarAt(0).Z + Tip, Low = R::Banner().Low(2);
    const R::FBoard Whole{FVector(-264, -493, (Top + Low) / 2), FVector(8, 264, Top - Low)};
    const R::FBoard Old{FVector(-228, 240, 350), FVector(6, 264, 100)};
    const R::FBoard Donut{FVector(250, -130, 668), FVector(130, 424, 424)};
    int32 Eyes = 0, Overlaps = 0, Before = 0, OverDonut = 0;
    for (double X = -2200; X <= -350; X += 50)
        for (double Y = -1100; Y <= 3300; Y += 50)
            for (double Z : {100., 160., 250.})
            {
                ++Eyes;
                const FVector Eye(X, Y, Z);
                Overlaps += SeenTogether(Eye, Whole, R::Billing());
                Before += SeenTogether(Eye, Old, R::Billing());
                if (Y >= -350) OverDonut += SeenTogether(Eye, Whole, Donut);
            }
    std::printf("        %d views: the old banner overlapped the donut's sign in %d, the new one in %d\n", Eyes, Before, Overlaps);
    CHECK(Before > 0 && Overlaps == 0, "From nowhere in the lot or on the road does FIVE STARS overlap the donut's sign");
    CHECK(OverDonut == 0, "From the entrance northward it doesn't cover the donut either");

    // Things already there: the sign itself, the weathervane the handyman adds, the donut, and the event ground.
    const R::FBoard Sign{FVector(-264, -493, 374), FVector(56, 306, 208)}, Vane{FVector(-264, -493, 523), FVector(8, 76, 100)};
    const R::FBoard Ground{FVector(-1420, 700, 250), FVector(500, 1300, 520)};
    bool Free = !BoardsMeet(Whole, Sign, 10) && !BoardsMeet(Whole, Vane, 10) && !BoardsMeet(Whole, Donut, 50) && !BoardsMeet(Whole, Ground, 50);
    for (int32 I = 0; I < 2; ++I) Free &= !BoardsMeet(R::BannerPost(I), Vane, 10) && BoardsMeet(R::BannerPost(I), Sign, 0) && R::BannerPost(I).High(2) >= Low;
    CHECK(Free, "It stands on the sign, over the weathervane, clear of the donut and the weekend events");
    // Every piece of every suite, in every room it could be in.
    bool Suites = true;
    int32 Outside = 0;
    for (const MotelSuites::FPiece& P : MotelSuites::Pieces)
    {
        const bool Out = P.X < -30 || P.Z > 300;
        Outside += Out;
        // Turned pieces are taken at their longest in every direction.
        const double Long = FMath::Max(double(P.SizeX), FMath::Max(double(P.SizeY), double(P.SizeZ)));
        for (int32 Room = 0; Out && Room < MotelPlan::MaxRooms; ++Room)
        {
            const R::FBoard Piece{FVector(P.X, P.Y + MotelPlan::RoomY(Room), P.Z), FVector(Long, Long, Long)};
            Suites &= !BoardsMeet(Whole, Piece, 50);
        }
    }
    CHECK(Outside > 10 && Suites, "No suite's canopy sign or roof landmark touches it, whichever room it is in");

    // The five small stars over the entrance and the roadside sign's near post.
    const double Point = R::Reach(R::DoorStar);
    auto Hidden = [&](const FVector& Eye, const FVector& Star)
    {
        const R::FBoard Small{Star, FVector(4, 2 * Point, 2 * Point)};
        return SeenTogether(Eye, Small, R::SignPost());
    };
    int32 Now = 0, Then = 0;
    for (double X = -1700; X <= -600; X += 50)
        for (double Y = -400; Y <= 1500; Y += 50)
            for (int32 I = 0; I < R::Stars; ++I)
            {
                Now += Hidden(FVector(X, Y, 158), R::DoorStarAt(I));
                Then += Hidden(FVector(X, Y, 158), FVector(-38, -456 + I * 38, 198));
            }
    CHECK(Then > 0 && Now == 0, "The post never hides one of the five small stars from the lot in front of the lobby and rooms");
    CHECK(Hidden(FVector(-1000, -250, 158), FVector(-38, -456, 198)), "From where the playtest's picture was taken it used to");
    bool Under = true;
    for (int32 I = 0; I < R::Stars; ++I)
        Under &= R::DoorStarAt(I).Y - Point > -490 && R::DoorStarAt(I).Y + Point < -207 && R::DoorStarAt(I).Z + Point < 211 &&
            FMath::Abs(R::DoorStarAt(I).Y - R::DoorString().Middle.Y) + Point <= R::DoorString().Size.Y / 2;
    CHECK(Under && R::DoorStarAt(1).Y - R::DoorStarAt(0).Y > 2 * Point, "All five hang on their string under RECEPTION without touching");
}
