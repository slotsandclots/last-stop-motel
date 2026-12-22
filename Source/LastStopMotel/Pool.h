#pragma once
#include "CoreMinimal.h"
#include "Reception.h"

// The swimming pool: the big thing a well-known motel saves for, out on the empty end of the lot. It is bought at its
// board in four stages, each finished some mornings after it is paid for: a hole, then tiles and water, then loungers,
// umbrellas and lights, and last the slide.
//   - With water in it, a few of the day's guests swim, more with each later stage and on a hot day. A swim makes up
//     for a star lost to office noise or a call nobody answered, never for a price. It pays nothing.
//   - Every few days leaves blow in, now and then with something odd among them. The owner nets them out with E. Left
//     for a couple of days the water goes green and the pool closes until it is skimmed. That never costs a star. A
//     handyman on staff gets to it the morning it would have closed.
//   - All four stages are a line on the road to five stars (RoadToFive.h).
// Prices are paced by Tests/LogicChecks/PacingChecks.inl. Pool.cpp builds it and runs the board and the net.
namespace PoolStage
{
    constexpr int32 Pit = 0, Water = 1, Loungers = 2, Slide = 3, Count = 4;
}

struct FPoolPlan
{
    // What the to-do line calls it, then the board's two lines, the prompt's verb and what is said once it is paid for.
    const TCHAR* Goal;
    const TCHAR* Board;
    const TCHAR* Effect;
    const TCHAR* Verb;
    const TCHAR* Paid;
    // The notice on the morning it is finished.
    const TCHAR* Ready;
    int32 Price;
    int32 Level;
    // In tenths of a star.
    int32 Rating;
    // Mornings until it is finished.
    int32 Nights;
};

// Where everything stands. The pool has its own space: X toward the building, Y north, Z up from the lot, all from the
// middle of the water. The checks prove that it keeps clear of the rest of the lot.
struct FPoolPlace
{
    // A solid block: its middle, its size, and how high it stands.
    struct FBlock
    {
        double X, Y, WideX, WideY, Bottom, Top;
        bool Holds(double AtX, double AtY, double Grow = 0) const { return FMath::Abs(AtX - X) < WideX / 2 + Grow && FMath::Abs(AtY - Y) < WideY / 2 + Grow; }
    };

    static constexpr double CentreX = -1330, CentreY = 2090, Ground = -2;
    // The plot, which the builders fence off and the deck then fills. The steps come out past its near side.
    static constexpr double West = -290, East = 330, HalfY = 500, StepsTo = 365, StepsHalf = 60;
    // The pool is raised: the water lies in a deck two steps up from the lot, so nothing has to be cut out of the ground.
    static constexpr double Deck = 40, Step = 20, WaterTop = 30;
    static constexpr double WaterX = 150, WaterY = 330;
    static constexpr double FenceTall = 110;
    // The board, beside the steps.
    static constexpr double BoardX = 415, BoardY = 125;
    // Half the player's width.
    static constexpr double Body = 30;

    static constexpr int32 MostBlocks = 18;
    // What can't be walked through: the builders' fence until there is water, then the deck, the steps, the water and
    // what stands on the deck. The water is solid too, so nobody can sink into it (see Wet).
    static int32 Blocks(int32 Built, bool Fenced, FBlock* Out)
    {
        int32 N = 0;
        const double MidX = (West + East) / 2, Long = East - West;
        if (Fenced)
        {
            Out[N++] = {West, 0, 8, HalfY * 2 + 8, 0, FenceTall};
            Out[N++] = {East, 0, 8, HalfY * 2 + 8, 0, FenceTall};
            Out[N++] = {MidX, -HalfY, Long, 8, 0, FenceTall};
            Out[N++] = {MidX, HalfY, Long, 8, 0, FenceTall};
            return N;
        }
        if (Built <= PoolStage::Water) return 0;
        Out[N++] = {(West - WaterX) / 2, 0, -WaterX - West, HalfY * 2, 0, Deck};
        Out[N++] = {(East + WaterX) / 2, 0, East - WaterX, HalfY * 2, 0, Deck};
        for (double Side : {-1., 1.}) Out[N++] = {0, Side * (HalfY + WaterY) / 2, WaterX * 2, HalfY - WaterY, 0, Deck};
        Out[N++] = {0, 0, WaterX * 2, WaterY * 2, 0, WaterTop};
        Out[N++] = {(East + StepsTo) / 2, 0, StepsTo - East, StepsHalf * 2, 0, Step};
        if (Built > PoolStage::Loungers)
        {
            for (int32 I = 0; I < Loungers; ++I) Out[N++] = {LoungerX, LoungerY(I), 62, 182, Deck, Deck + 42};
            for (double Side : {-1., 1.}) Out[N++] = {LoungerX, Side * UmbrellaY, 8, 8, Deck, Deck + 215};
            for (double Side : {-1., 1.}) for (double Post : {West + 8, East - 8}) Out[N++] = {Post, Side * (HalfY - 8), 8, 8, Deck, Deck + PostTall};
        }
        if (Built > PoolStage::Slide) Out[N++] = {0, TowerY, 104, 104, Deck, TowerTop};
        return N;
    }
    static constexpr int32 Loungers = 4;
    static constexpr double LoungerX = 285, UmbrellaY = 295;
    static constexpr double LoungerY(int32 I) { return I == 0 ? -400 : I == 1 ? -190 : I == 2 ? 190 : 400; }
    // The corner posts the lights hang from.
    static constexpr double PostTall = 290;
    static constexpr double TowerY = 440, TowerTop = 215;

    // Leaves float at six places by the sides, where a net reaches them, and up to six guests stand between them.
    static constexpr int32 Spots = 6;
    static constexpr double LeafX(int32 I) { return I % 2 ? 98 : -98; }
    static constexpr double LeafY(int32 I) { return -235 + I / 2 * 235; }
    static constexpr double SwimmerX(int32 I) { return I % 2 ? 26 : -30; }
    static constexpr double SwimmerY(int32 I) { return -260 + I * 62; }

    static bool InPlot(double X, double Y, double Grow = 0)
    {
        return (X > West - Grow && X < East + Grow && FMath::Abs(Y) < HalfY + Grow) || (X >= East && X < StepsTo + Grow && FMath::Abs(Y) < StepsHalf + Grow);
    }
    // Whether someone standing there is in the water. They get that far by walking off the edge.
    static bool Wet(double X, double Y) { return FMath::Abs(X) < WaterX - 8 && FMath::Abs(Y) < WaterY - 8; }
    static bool Free(int32 Built, double X, double Y, double Room)
    {
        FBlock All[MostBlocks];
        const int32 N = Blocks(Built, false, All);
        for (int32 I = 0; I < N; ++I) if (All[I].Top > Deck && All[I].Holds(X, Y, Room)) return false;
        return true;
    }
    // Where someone who walked into the water is put back: the nearest side with room to stand.
    static FVector Dry(int32 Built, double X, double Y)
    {
        constexpr double Out = Body + 14;
        const double Along = FMath::Clamp(Y, -WaterY, WaterY), Across = FMath::Clamp(X, -WaterX, WaterX);
        const FVector Sides[4] = {FVector(-WaterX - Out, Along, Deck), FVector(WaterX + Out, Along, Deck), FVector(Across, -WaterY - Out, Deck), FVector(Across, WaterY + Out, Deck)};
        const double Far[4] = {X + WaterX, WaterX - X, Y + WaterY, WaterY - Y};
        int32 Best = 0;
        double Least = 1e9;
        for (int32 I = 0; I < 4; ++I)
            if (Far[I] < Least && Free(Built, Sides[I].X, Sides[I].Y, Body + 2)) { Best = I; Least = Far[I]; }
        return Sides[Best];
    }
    // Beside the board, where the owner and any box are moved when work starts or ends around them.
    static FVector Aside(int32 I = 0) { return FVector(BoardX - 5 + (I % 2) * 60, BoardY + 95 + I * 55, 0); }
};

enum class EPoolSale : uint8 { Done, Finished, Busy, Level, Rating, Short };

struct FSwimPool
{
    // All the tuning is here and in the plans below. Nights the water stays clear after a skim, and mornings leaves can
    // then lie in it before it goes green.
    static inline int32 ClearNights = 4;
    static inline int32 GreenAfter = 2;
    // Guests who swim in a day with only water in it. Each later stage makes room for one more, and a hot day for some more.
    static inline int32 FirstSwimmers = 1;
    static inline int32 HotSwimmers = 2;
    // One skim in this many turns up something odd, starting with the first.
    static constexpr int32 OddEvery = 3;
    static constexpr int32 Odds = 5;
    static constexpr int32 OddSpot = FPoolPlace::Spots - 1;
    static constexpr uint8 AllSpots = (1 << FPoolPlace::Spots) - 1;

    static const FPoolPlan& Plan(int32 Stage) { return Live(Stage); }
    static FPoolPlan& Live(int32 Stage)
    {
        static FPoolPlan Plans[PoolStage::Count] = {
            {TEXT("a swimming pool"), TEXT("A SWIMMING POOL"), TEXT("Stage 1: a very good hole"), TEXT("Dig the pool"),
                TEXT("The digger is here  /  A hole by tomorrow morning"), TEXT("The hole is finished  /  Nobody has fallen in it yet"), 1500, 3, 40, 1},
            {TEXT("water for the pool"), TEXT("TILES + WATER"), TEXT("Guests swim and forgive a star"), TEXT("Fill the pool"),
                TEXT("The tilers have started  /  Water in two mornings"), TEXT("The pool is open  /  Guests who swim forgive a noisy night"), 2800, 4, 42, 2},
            {TEXT("pool loungers"), TEXT("LOUNGERS + LIGHTS"), TEXT("Room for one more swimmer"), TEXT("Buy loungers"),
                TEXT("Loungers ordered  /  Here tomorrow morning"), TEXT("The loungers are out  /  One already has a towel on it"), 3800, 4, 43, 1},
            {TEXT("a pool slide"), TEXT("A POOL SLIDE"), TEXT("One more swimmer, much louder"), TEXT("Build the slide"),
                TEXT("The slide came in nine parts  /  Ready in two mornings"), TEXT("The slide is up  /  The duck on top was not in the plans"), 5400, 4, 44, 2},
        };
        return Plans[FMath::Clamp(Stage, 0, PoolStage::Count - 1)];
    }

    // Stages finished, and mornings until the one being built is.
    int32 Built = 0;
    int32 Left = 0;
    // Mornings since the water was last clear of leaves, what still floats in it (one bit a place) and skims finished.
    int32 Nights = 0;
    uint8 Floating = 0;
    int32 Skims = 0;
    // One bit for each room whose guest swam, until they check out, and how many swam today.
    uint8 Swam = 0;
    int32 Today = 0;

    bool Working() const { return Left > 0; }
    bool Finished() const { return Built >= PoolStage::Count; }
    bool HasWater() const { return Built > PoolStage::Water; }
    // The builders' fence is up from the first day's digging until there is water.
    bool Fenced() const { return !HasWater() && (Built > 0 || Working()); }
    bool Dirty() const { return HasWater() && Floating != 0; }
    bool Closed() const { return Dirty() && Nights >= ClearNights + GreenAfter; }
    bool Open() const { return HasWater() && !Closed(); }

    // Two days in five are hot. It depends only on the day, so it needs no place in the save.
    static bool Hot(int32 Day) { return Day > 3 && ((uint32(Day) * 2654435761u) >> 16) % 5u < 2u; }
    int32 Places(int32 Day) const { return Open() ? FirstSwimmers + Built - PoolStage::Water - 1 + (Hot(Day) ? HotSwimmers : 0) : 0; }

    // ----- Buying -----

    EPoolSale Check(const FReception& Desk) const
    {
        if (Finished()) return EPoolSale::Finished;
        if (Working()) return EPoolSale::Busy;
        const FPoolPlan& Next = Plan(Built);
        if (Desk.Level() < Next.Level) return EPoolSale::Level;
        if (Desk.Rating() < Next.Rating) return EPoolSale::Rating;
        // It leaves in the till what every big purchase leaves.
        return Next.Price > Desk.ProjectBudget() ? EPoolSale::Short : EPoolSale::Done;
    }
    // Pays for the next stage. Anything refused charges nothing and changes nothing.
    EPoolSale Buy(FReception& Desk)
    {
        const EPoolSale Can = Check(Desk);
        if (Can != EPoolSale::Done) return Can;
        if (!Desk.Buy(ELedger::Upgrades, Plan(Built).Price)) return EPoolSale::Short;
        Left = FMath::Max(1, Plan(Built).Nights);
        return EPoolSale::Done;
    }

    // ----- The day -----

    // Call when a guest has just been checked in. Returns whether they go for a swim: whoever comes first, while there is room.
    bool Swim(int32 Room, const FReception& Desk)
    {
        if (Room < 0 || Room >= FReception::MaxRooms) return false;
        Swam &= uint8(~(1 << Room));
        if (Today >= Places(Desk.Day)) return false;
        Swam |= uint8(1 << Room);
        ++Today;
        return true;
    }
    bool Swimmer(int32 Room) const { return Room >= 0 && Room < FReception::MaxRooms && ((Swam >> Room) & 1) != 0; }
    // Call right after a bill is collected and the room's theme and gold star have had their say, before a critic's or a
    // regular's. A guest who swam says so in the review, and gives back one star lost to noise or a missed call. A VIP's
    // call is their wish (Vip.h), so theirs stands. Returns true when a star came back.
    bool Thank(FReception& Desk)
    {
        if (Desk.Receipts.IsEmpty()) return false;
        FReceipt& Bill = Desk.Receipts.Last();
        if (!Swimmer(Bill.Room)) return false;
        Swam &= uint8(~(1 << Bill.Room));
        Bill.Swam = true;
        const bool Call = Bill.Missed != GuestAsk::None && Bill.Visitor < FReception::FirstVip;
        if (!Bill.Noisy && !Call) return false;
        const int32 Was = Bill.Stars;
        if (Bill.Noisy) Bill.Noisy = false;
        else Bill.Missed = GuestAsk::None;
        // Counted again from the reasons left, so a stay already at one star only rises if it earned it.
        Bill.Stars = FMath::Max(1, 5 - int32(Bill.Noisy) - FReception::PriceStars(Bill.Over) - int32(Bill.Missed != GuestAsk::None) - int32(Bill.Snubbed));
        return Bill.Stars > Was;
    }
    // What a guest who swam puts in the review.
    static const TCHAR* Praise(const FReceipt& Bill)
    {
        static const TCHAR* Lines[] = {TEXT("Loved the pool"), TEXT("A pool! In a desert!"), TEXT("Swam. Twice"), TEXT("Pool: warm. Sandwich: wet"), TEXT("Would swim again")};
        return Lines[(Bill.Night + Bill.Room + Bill.Visitor) % int32(UE_ARRAY_COUNT(Lines))];
    }

    // ----- The net -----

    bool FloatsAt(int32 Spot) const { return Spot >= 0 && Spot < FPoolPlace::Spots && Dirty() && ((Floating >> Spot) & 1) != 0; }
    int32 ToSkim() const
    {
        int32 N = 0;
        for (int32 I = 0; I < FPoolPlace::Spots; ++I) N += FloatsAt(I);
        return N;
    }
    // The odd thing in the water with the leaves this time, or INDEX_NONE.
    int32 Odd() const { return Skims % OddEvery ? INDEX_NONE : Skims / OddEvery % Odds; }
    bool IsOdd(int32 Spot) const { return Spot == OddSpot && FloatsAt(Spot) && Odd() != INDEX_NONE; }
    static const TCHAR* OddName(int32 Thing)
    {
        static const TCHAR* Names[Odds] = {TEXT("the rubber duck"), TEXT("the boot"), TEXT("the gnome"), TEXT("the toaster"), TEXT("the cactus")};
        return Names[FMath::Clamp(Thing, 0, Odds - 1)];
    }
    static const TCHAR* OddLine(int32 Thing)
    {
        static const TCHAR* Lines[Odds] = {TEXT("A rubber duck  /  It was here first"), TEXT("One boot, left  /  Size 12, no questions"),
            TEXT("A garden gnome  /  He says the water is fine"), TEXT("A toaster  /  Unplugged, thankfully"), TEXT("A cactus in armbands  /  Safety first")};
        return Lines[FMath::Clamp(Thing, 0, Odds - 1)];
    }
    // Nets what floats at one place. Returns the line for the owner, or nothing when there is nothing there.
    FString Skim(int32 Spot)
    {
        if (!FloatsAt(Spot)) return {};
        const bool WasClosed = Closed();
        const int32 Thing = IsOdd(Spot) ? Odd() : INDEX_NONE;
        Floating &= uint8(~(1 << Spot));
        const int32 More = ToSkim();
        if (!More) Clear();
        const FString Found = Thing == INDEX_NONE ? FString(More ? TEXT("Leaves netted") : TEXT("The pool is clear")) : FString(OddLine(Thing));
        if (More) return Thing == INDEX_NONE ? Found + FString::Printf(TEXT("  /  %d more to go"), More) : Found;
        return Thing != INDEX_NONE ? Found : Found + (WasClosed ? TEXT("  /  Open again") : TEXT("  /  Good for a few days"));
    }

    // Call once a night has closed, on the new day. True when something on the lot looks different.
    bool Morning(const FReception& Desk, bool HandymanFree, TArray<FString>& News)
    {
        Today = 0;
        const bool Swims = HasWater();
        bool Changed = Swims;
        if (Left > 0 && --Left == 0)
        {
            News.Add(FString(Plan(Built).Ready));
            ++Built;
            if (!Swims) { Nights = 0; Floating = 0; }
            Changed = true;
        }
        if (!Swims) return Changed;
        const bool WasClosed = Closed();
        ++Nights;
        if (!Floating)
        {
            if (Nights >= ClearNights)
            {
                Nights = ClearNights;
                Floating = AllSpots;
                News.Add(FString(TEXT("Leaves in the pool  /  Skim them before it goes green")));
            }
        }
        else if (Closed())
        {
            // One who was busy the first morning gets to it on the next free one.
            if (HandymanFree)
            {
                News.Add(Odd() == INDEX_NONE ? FString(TEXT("The handyman skimmed the pool  /  It took all night and some singing")) :
                    FString::Printf(TEXT("The handyman skimmed the pool  /  And kept %s"), OddName(Odd())));
                Clear();
            }
            else if (!WasClosed) News.Add(FString(TEXT("The pool has gone green and closed  /  Skim it to open it again")));
        }
        if (Open() && Hot(Desk.Day) && Places(Desk.Day) > 0) News.Add(FString::Printf(TEXT("A hot day  /  Room for %d in the pool"), Places(Desk.Day)));
        return Changed;
    }

    // ----- What the board and the prompts say -----

    // At the board, as at the others: the one thing still missing, in few words.
    FString Prompt(const FReception& Desk) const
    {
        const FPoolPlan& Next = Plan(Built);
        const int32 Rated = Desk.Rating();
        switch (Check(Desk))
        {
        case EPoolSale::Finished: return Closed() ? TEXT("Pool closed  /  Skim the leaves") : TEXT("The pool is open");
        case EPoolSale::Busy: return FString::Printf(TEXT("Builders at work  /  %d %s"), Left, Left == 1 ? TEXT("morning") : TEXT("mornings"));
        case EPoolSale::Level: return FString::Printf(TEXT("Pool  /  Needs level %d (now %d)"), Next.Level, Desk.Level());
        case EPoolSale::Rating: return FString::Printf(TEXT("Pool  /  Needs %d.%d stars (now %d.%d)"), Next.Rating / 10, Next.Rating % 10, Rated / 10, Rated % 10);
        case EPoolSale::Short: return FString::Printf(TEXT("Pool $%d  /  Can spend $%d"), Next.Price, Desk.ProjectBudget());
        default: return FString::Printf(TEXT("%s  /  $%d"), Next.Verb, Next.Price);
        }
    }
    // The board's lines from the top: how the pool is, what comes next, its price, what it does and what it needs.
    static constexpr int32 BoardLines = 5;
    FString BoardLine(int32 Line) const
    {
        if (Line == 0) return Closed() ? TEXT("CLOSED: TOO GREEN") : HasWater() ? TEXT("THE POOL IS OPEN") : Working() || Built ? TEXT("DANGER: HOLE") : TEXT("COMING SOON, MAYBE");
        if (Working())
            return Line == 1 ? FString(Plan(Built).Board) : Line == 2 ? FString(TEXT("BUILDING")) :
                Line == 3 ? FString::Printf(TEXT("Ready in %d %s"), Left, Left == 1 ? TEXT("morning") : TEXT("mornings")) : FString(TEXT("The foreman is at lunch"));
        if (Finished())
            return Line == 1 ? FString(TEXT("POOL RULES")) : Line == 2 ? FString(TEXT("NO RUNNING")) : Line == 3 ? FString(TEXT("No diving. No accordions.")) : FString(TEXT("Cacti must wear armbands"));
        const FPoolPlan& Next = Plan(Built);
        return Line == 1 ? FString(Next.Board) : Line == 2 ? FString::Printf(TEXT("$%d"), Next.Price) : Line == 3 ? FString(Next.Effect) :
            FString::Printf(TEXT("LEVEL %d + %d.%d STARS"), Next.Level, Next.Rating / 10, Next.Rating % 10);
    }

    // Saving. TSave is FSaveText (SaveState.h); a template so this header doesn't need that one.
    template <typename TSave> void Save(TSave& S) const
    {
        if (!Built && !Left) return;
        S.Set(TEXT("pool.built"), Built);
        S.Set(TEXT("pool.left"), Left);
        S.Set(TEXT("pool.nights"), Nights);
        S.Set(TEXT("pool.floating"), Floating);
        S.Set(TEXT("pool.skims"), Skims);
        S.Set(TEXT("pool.swam"), Swam);
        S.Set(TEXT("pool.today"), Today);
    }
    // Desk must already hold its days, reviews and stays. Older saves have no pool. A stage paid for stays paid for: like the
    // works it only needs a level the reviews once earned, never the rating. Damaged numbers are held to what play can do.
    template <typename TSave> void Load(const TSave& S, const FReception& Desk)
    {
        *this = FSwimPool();
        const int32 Had = S.Get(TEXT("pool.built"), 0, 0, PoolStage::Count);
        while (Built < Had && Desk.KeepsAt(Plan(Built).Level)) ++Built;
        // Held to a month and not to the plan's own nights, which can change.
        if (Built == Had && Built < PoolStage::Count && Desk.KeepsAt(Plan(Built).Level)) Left = S.Get(TEXT("pool.left"), 0, 0, 30);
        Skims = S.Get(TEXT("pool.skims"), 0, 0, 1000000);
        if (!HasWater()) return;
        Nights = S.Get(TEXT("pool.nights"), 0, 0, 1000000);
        Floating = uint8(S.Get(TEXT("pool.floating"), 0, 0, AllSpots));
        Today = S.Get(TEXT("pool.today"), 0, 0, FReception::MaxRooms);
        const int32 Wet = S.Get(TEXT("pool.swam"), 0, 0, (1 << FReception::MaxRooms) - 1);
        for (int32 I = 0; I < Desk.Rooms(); ++I) if (((Wet >> I) & 1) && Desk.Stays[I].Visitor != INDEX_NONE) Swam |= uint8(1 << I);
    }

private:
    void Clear()
    {
        Floating = 0;
        Nights = 0;
        ++Skims;
    }
};
