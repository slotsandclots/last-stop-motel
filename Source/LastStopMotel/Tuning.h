#pragma once
#include "CoreMinimal.h"
#include "Growth.h"
#include "Reception.h"
#include "Supplier.h"
#include "Upgrades.h"
#include "Machines.h"
#include "Suites.h"
#include "GoldStars.h"
#include "Pool.h"
#include "RoadToFive.h"
#include "Fame.h"
#include "Vip.h"
#include "Critics.h"
#include "Finds.h"
#include "Events.h"
#include "Breakfast.h"
#include "Clerk.h"
#include "NightDesk.h"
#include "StockRunner.h"
#include "Repairs.h"
#include "SoundBook.h"
#include "VoiceBook.h"

// The numbers the debug menu (F8) can change while the game runs, and the text file that remembers them.
//
// To put another number on the menu:
//   1. Where it is defined, change "static constexpr" to "static inline". Anything the compiler worked out from it has
//      to be worked out while playing instead, and a static_assert about it becomes a check in TuningChecks.inl.
//   2. Add one line for it in FTuning's constructor below. Its usual value is whatever it is when the game starts.
// Never raise the level of something a motel can already own without reading FReception::KeepsAt first.

// Settings with no rules behind them: how the game looks and moves.
struct FFeel
{
    static inline float Fov = 90.f;
    static inline float Bloom = .675f;
    static inline float Sun = 6.f;
    static inline float SunHeight = 29.f;
    static inline float SunTurn = 37.f;
    static inline float Sky = 1.4f;
    static inline float Fog = .016f;
    // Percentages of what the lights inside and the bedside lamps usually give.
    static inline float Indoors = 100.f;
    static inline float Lamps = 100.f;
    // Percentages of the usual walking speeds.
    static inline float GuestWalk = 100.f;
    static inline float StaffWalk = 100.f;
    // How fast time runs. Always 1 again after a restart.
    static inline float GameSpeed = 1.f;
};

enum class EDebugPage : uint8 { Shortcuts, Money, Guests, Ending, Events, Staff, Repairs, Feel, Look, Sound, Count };

// A shortcut on the menu's first page.
enum class EDebugDo : uint8
{
    None, Cash, MoreCash, GoodReviews, BadReview, ReadyRooms, Restock, Deliver, BreakThing, MendAll, BringVip, OfferEvent,
    NextMorning, UnlockAll, ShowEnding, PlayOpening, FrameRate, ResetAll, GoBack
};

struct FKnob
{
    EDebugPage Page = EDebugPage::Shortcuts;
    // The name in the text file, and on the menu. Unit is "$" for money or a word that follows the number.
    FString Key;
    FString Label;
    FString Unit;
    // Where the number lives: one of the two. Both are empty for a shortcut, and for a number that belongs to
    // something in the level until that is there (FTuning::Bind).
    int32* Whole = nullptr;
    float* Part = nullptr;
    float Low = 0, High = 0, Step = 1;
    float Usual = 0;
    // A level's number while nothing is bound.
    float Held = 0;
    bool Bound = true;
    // Whether the text file remembers it.
    bool Kept = true;
    EDebugDo Do = EDebugDo::None;

    float Value() const { return Whole ? float(*Whole) : Part ? *Part : Held; }
    bool IsNumber() const { return Do == EDebugDo::None; }
    bool Moved() const { return IsNumber() && !FMath::IsNearlyEqual(Value(), Usual, Step * .01f); }
    // Whether whole steps show in full with this many parts to 1.
    bool Exact(int32 Parts) const { return FMath::IsNearlyEqual(Step * Parts, float(FMath::FloorToInt(Step * Parts + .5f)), .001f) && Step * Parts > .5f; }
    // The number as the menu shows it.
    FString Text() const
    {
        const float V = Value();
        const int32 Places = Exact(1) ? 0 : Exact(10) ? 1 : Exact(100) ? 2 : 3;
        const FString Number = Places == 0 ? FString::Printf(TEXT("%.0f"), V) : Places == 1 ? FString::Printf(TEXT("%.1f"), V) :
            Places == 2 ? FString::Printf(TEXT("%.2f"), V) : FString::Printf(TEXT("%.3f"), V);
        return Unit == FString(TEXT("$")) ? (V < 0 ? FString(TEXT("-$")) + FString::Printf(TEXT("%.0f"), -V) : Unit + Number) : Number + Unit;
    }
};

struct FTuning
{
    TArray<FKnob> Knobs;

    static FTuning& Get()
    {
        static FTuning Only;
        return Only;
    }
    static const TCHAR* PageName(EDebugPage Page)
    {
        static const TCHAR* Names[int32(EDebugPage::Count)] = {TEXT("Shortcuts"), TEXT("Money"), TEXT("Guests"), TEXT("Ending"),
            TEXT("Events"), TEXT("Staff"), TEXT("Repairs"), TEXT("Feel"), TEXT("Look"), TEXT("Sound")};
        return Names[FMath::Clamp(int32(Page), 0, int32(EDebugPage::Count) - 1)];
    }

    int32 Find(const FString& Key) const
    {
        for (int32 I = 0; I < Knobs.Num(); ++I) if (Knobs[I].Key == Key) return I;
        return INDEX_NONE;
    }
    // Moves a number, held to its range and its steps. Returns whether it changed.
    bool Set(int32 I, float To)
    {
        if (!Knobs.IsValidIndex(I) || !Knobs[I].IsNumber() || !(To > -1e9f && To < 1e9f)) return false;
        FKnob& K = Knobs[I];
        const float Was = K.Value();
        // Steps are counted from the usual value, so going up and back down lands exactly on it.
        const float Held = FMath::Clamp(To, K.Low, K.High);
        const int32 Steps = int32(FMath::FloorToInt((Held - K.Usual) / K.Step + .5f));
        const float Now = Held == K.Low || Held == K.High ? Held : FMath::Clamp(Steps ? K.Usual + Steps * K.Step : K.Usual, K.Low, K.High);
        if (FMath::IsNearlyEqual(Now, Was, K.Step * .01f)) return false;
        if (K.Whole) *K.Whole = int32(FMath::FloorToInt(Now + .5f));
        else if (K.Part) *K.Part = Now;
        K.Held = Now;
        Settle();
        return true;
    }
    bool Nudge(int32 I, int32 Steps) { return Knobs.IsValidIndex(I) && Set(I, Knobs[I].Value() + Steps * Knobs[I].Step); }
    bool Reset(int32 I) { return Knobs.IsValidIndex(I) && Set(I, Knobs[I].Usual); }
    bool ResetPage(EDebugPage Page)
    {
        bool Any = false;
        for (int32 I = 0; I < Knobs.Num(); ++I) if (Knobs[I].Page == Page) Any |= Reset(I);
        return Any;
    }
    bool ResetAll()
    {
        bool Any = false;
        for (int32 I = 0; I < Knobs.Num(); ++I) Any |= Reset(I);
        return Any;
    }
    int32 Moved() const
    {
        int32 N = 0;
        for (const FKnob& K : Knobs) N += K.Moved();
        return N;
    }

    // Ties a number to the thing in the level that holds it. What it holds now is its usual value, unless the menu or
    // the text file already had something else in mind.
    void Bind(const TCHAR* Key, float* Where)
    {
        const int32 I = Find(Key);
        if (I == INDEX_NONE || !Where) return;
        FKnob& K = Knobs[I];
        const bool Wanted = K.Moved();
        K.Usual = *Where;
        K.Part = Where;
        K.Bound = true;
        if (Wanted) *Where = K.Held;
        else K.Held = *Where;
    }
    // Call before that thing goes away. The number is remembered for the next one.
    void Unbind(const float* Where)
    {
        for (FKnob& K : Knobs)
        {
            if (!K.Part || K.Part != Where) continue;
            K.Held = *K.Part;
            K.Part = nullptr;
            K.Bound = false;
        }
    }

    // The numbers that follow from others: what a room's supplies cost, and the case of each kept back for an empty
    // motel (Reception.h).
    static void Settle()
    {
        int32 Cases = 0;
        for (int32 I = 0; I < FSupplier::Products; ++I) Cases += FSupplier::Price(I);
        FReception::RoomSupplies = (Cases + 3) / 4;
        FReception::SupplyReserve = 4 * FReception::RoomSupplies;
    }

    // Everything that isn't at its usual value, one "key=value" a line.
    FString Write() const
    {
        FString Text;
        for (const FKnob& K : Knobs)
            if (K.Kept && K.Moved()) Text += FString::Printf(TEXT("%s=%.4f\n"), *K.Key, K.Value());
        return Text;
    }
    // Puts everything back to usual and then follows the text. Lines it doesn't know or can't read are skipped, and a
    // number out of range is held to it, so no file can break the game.
    void Read(const FString& Text)
    {
        for (int32 I = 0; I < Knobs.Num(); ++I) if (Knobs[I].Kept) Reset(I);
        FString Key;
        double Number = 0, Place = 1;
        int32 Digits = 0;
        bool InValue = false, Minus = false, Point = false, Bad = false;
        auto Finish = [&]()
        {
            const int32 I = InValue && !Bad && Digits > 0 && Digits < 12 ? Find(Key) : INDEX_NONE;
            if (I != INDEX_NONE && Knobs[I].Kept) Set(I, float(Minus ? -Number : Number));
            Key.Empty();
            Number = 0;
            Place = 1;
            Digits = 0;
            InValue = Minus = Point = Bad = false;
        };
        for (int32 I = 0; I < Text.Len(); ++I)
        {
            const TCHAR C = Text[I];
            if (C == TEXT('\n') || C == TEXT('\r')) { Finish(); continue; }
            if (C == TEXT(' ') || C == TEXT('\t')) continue;
            if (!InValue)
            {
                if (C == TEXT('=')) InValue = true;
                else Key.AppendChar(C);
            }
            else if (C == TEXT('-') && !Digits && !Point && !Minus) Minus = true;
            else if (C == TEXT('.') && !Point) Point = true;
            else if (C >= TEXT('0') && C <= TEXT('9'))
            {
                ++Digits;
                if (Point) Number += (C - TEXT('0')) * (Place *= .1);
                else Number = Number * 10 + (C - TEXT('0'));
            }
            else Bad = true;
        }
        Finish();
    }

private:
    FKnob& Add(EDebugPage Page, FString Key, FString Label, const TCHAR* Unit, float Low, float High, float Step)
    {
        FKnob K;
        K.Page = Page;
        K.Key = Key;
        K.Label = Label;
        K.Unit = Unit;
        K.Low = Low;
        K.High = High;
        K.Step = Step;
        return Knobs[Knobs.Add(K)];
    }
    void Whole(EDebugPage Page, FString Key, FString Label, const TCHAR* Unit, int32& Where, int32 Low, int32 High, int32 Step = 1)
    {
        FKnob& K = Add(Page, Key, Label, Unit, float(Low), float(High), float(Step));
        K.Whole = &Where;
        K.Usual = K.Held = float(Where);
    }
    void Part(EDebugPage Page, FString Key, FString Label, const TCHAR* Unit, float& Where, float Low, float High, float Step)
    {
        FKnob& K = Add(Page, Key, Label, Unit, Low, High, Step);
        K.Part = &Where;
        K.Usual = K.Held = Where;
    }
    // A number held by something in the level. Usual is only shown until that thing is there.
    void Later(EDebugPage Page, FString Key, FString Label, const TCHAR* Unit, float Usual, float Low, float High, float Step)
    {
        FKnob& K = Add(Page, Key, Label, Unit, Low, High, Step);
        K.Usual = K.Held = Usual;
        K.Bound = false;
    }
    void Do(EDebugDo What, FString Label)
    {
        FKnob& K = Add(EDebugPage::Shortcuts, FString(), Label, TEXT(""), 0, 0, 1);
        K.Do = What;
        K.Kept = false;
    }

    FTuning()
    {
        using P = EDebugPage;
        const TCHAR* Dollars = TEXT("$");
        const TCHAR* Percent = TEXT("%");
        const TCHAR* None = TEXT("");
        const TCHAR* Seconds = TEXT(" s");
        const TCHAR* Days = TEXT(" days");

        Do(EDebugDo::Cash, TEXT("Add $100"));
        Do(EDebugDo::MoreCash, TEXT("Add $1,000"));
        Do(EDebugDo::NextMorning, TEXT("Skip to the next morning"));
        Do(EDebugDo::ReadyRooms, TEXT("Clean and ready every empty room"));
        Do(EDebugDo::Restock, TEXT("Fill the bag, the shelf and the drinks machine"));
        Do(EDebugDo::Deliver, TEXT("Deliver every order now"));
        Do(EDebugDo::GoodReviews, TEXT("Add ten 5-star reviews"));
        Do(EDebugDo::BadReview, TEXT("Add a 1-star review"));
        Do(EDebugDo::BringVip, TEXT("Bring a VIP today"));
        Do(EDebugDo::OfferEvent, TEXT("Offer a weekend event"));
        Do(EDebugDo::BreakThing, TEXT("Break something"));
        Do(EDebugDo::MendAll, TEXT("Mend everything, lamp bulbs too"));
        Do(EDebugDo::UnlockAll, TEXT("Own the wing, works, pool, machines, upgrades"));
        Do(EDebugDo::ShowEnding, TEXT("Show the five-star ending"));
        Do(EDebugDo::PlayOpening, TEXT("Play the opening"));
        Part(P::Shortcuts, TEXT("game.speed"), TEXT("Game speed"), TEXT("x"), FFeel::GameSpeed, .5f, 6, .5f);
        Knobs.Last().Kept = false;
        Do(EDebugDo::FrameRate, TEXT("Show or hide the frame rate"));
        Do(EDebugDo::ResetAll, TEXT("Put every number back to usual"));
        Do(EDebugDo::GoBack, TEXT("Go back to before I used shortcuts"));

        Whole(P::Money, TEXT("night.cost"), TEXT("Power and water a night"), Dollars, FReception::NightlyCost, 0, 200, 5);
        Whole(P::Money, TEXT("rate.max"), TEXT("Highest room rate"), Dollars, FReception::MaxRate, 90, 400, 5);
        Whole(P::Money, TEXT("tip.call"), TEXT("Tip for an answered call"), Dollars, FReception::ThankYouTip, 0, 50);
        Whole(P::Money, TEXT("case.sheets"), TEXT("Case of sheets"), Dollars, FSupplier::CasePrices[0], 0, 100, 2);
        Whole(P::Money, TEXT("case.cleaner"), TEXT("Case of cleaner"), Dollars, FSupplier::CasePrices[1], 0, 100, 2);
        Whole(P::Money, TEXT("case.towels"), TEXT("Case of towels"), Dollars, FSupplier::CasePrices[2], 0, 100, 2);
        Whole(P::Money, TEXT("case.drinks"), TEXT("Case of cans and snacks"), Dollars, FVending::CasePrice, 0, 60, 2);
        Whole(P::Money, TEXT("tool.cloth"), TEXT("Microfiber cloth"), Dollars, FToolkit::Prices[Upgrade::Cloth], 0, 500, 10);
        Whole(P::Money, TEXT("tool.cart"), TEXT("Housekeeping cart"), Dollars, FToolkit::Prices[Upgrade::Cart], 0, 1000, 10);
        Whole(P::Money, TEXT("tool.express"), TEXT("Express delivery"), Dollars, FToolkit::Prices[Upgrade::Express], 0, 500, 10);
        Whole(P::Money, TEXT("price.ice"), TEXT("Ice machine"), Dollars, FVending::Prices[Machine::Ice], 0, 500, 10);
        Whole(P::Money, TEXT("price.drinks"), TEXT("Drinks machine"), Dollars, FVending::Prices[Machine::Vending], 0, 1000, 10);
        Whole(P::Money, TEXT("price.refurbish"), TEXT("Refurbish a room"), Dollars, FReception::RefurbPrice, 0, 1000, 10);
        Whole(P::Money, TEXT("price.wing"), TEXT("Open the closed wing"), Dollars, MotelPlan::WingPrice, 0, 10000, 100);
        Whole(P::Money, TEXT("price.lot"), TEXT("Repave the lot"), Dollars, FSiteWorks::Live(SiteWork::Lot).Price, 0, 10000, 50);
        Whole(P::Money, TEXT("price.neon"), TEXT("Neon sign"), Dollars, FSiteWorks::Live(SiteWork::Sign).Price, 0, 10000, 50);
        Whole(P::Money, TEXT("price.donut"), TEXT("Giant donut"), Dollars, FSiteWorks::Live(SiteWork::Donut).Price, 0, 20000, 100);
        Whole(P::Money, TEXT("souvenir"), TEXT("Donut souvenir"), Dollars, FSiteWorks::SouvenirPrice, 0, 50);
        Whole(P::Money, TEXT("price.cowboy"), TEXT("Cowboy suite"), Dollars, FSuites::Live(Suite::Cowboy).Price, 0, 20000, 100);
        Whole(P::Money, TEXT("price.haunted"), TEXT("Haunted suite"), Dollars, FSuites::Live(Suite::Haunted).Price, 0, 20000, 100);
        Whole(P::Money, TEXT("price.ufo"), TEXT("UFO suite"), Dollars, FSuites::Live(Suite::Ufo).Price, 0, 20000, 100);
        Whole(P::Money, TEXT("price.breakfast"), TEXT("Breakfast counter"), Dollars, FBreakfast::Price, 0, 10000, 50);
        Whole(P::Money, TEXT("price.helpyourself"), TEXT("Help Yourself sign"), Dollars, FBreakfast::SignPrice, 0, 1000, 10);
        Whole(P::Money, TEXT("breakfast.after"), TEXT("Breakfasts before the Help Yourself sign"), None, FBreakfast::SignAfter, 0, 50);
        Whole(P::Money, TEXT("breakfast.cost"), TEXT("Breakfast ingredients, each guest"), Dollars, FBreakfast::ServingCost, 0, 20);
        Whole(P::Money, TEXT("tip.breakfast.gold"), TEXT("Tip for a golden waffle"), Dollars, FBreakfast::GoldenTip, 0, 50);
        Whole(P::Money, TEXT("tip.breakfast"), TEXT("Tip for a pale or burnt waffle"), Dollars, FBreakfast::HandTip, 0, 50);
        Whole(P::Money, TEXT("tip.breakfast.self"), TEXT("Tip for a help-yourself waffle"), Dollars, FBreakfast::PlainTip, 0, 50);
        Whole(P::Money, TEXT("star.first"), TEXT("First gold star"), Dollars, FGoldStars::FirstPrice, 0, 20000, 100);
        Whole(P::Money, TEXT("star.step"), TEXT("Each star after costs more by"), Dollars, FGoldStars::PriceStep, 0, 5000, 100);

        Whole(P::Money, TEXT("price.pool.dig"), TEXT("Pool: the hole"), Dollars, FSwimPool::Live(PoolStage::Pit).Price, 0, 20000, 100);
        Whole(P::Money, TEXT("price.pool.water"), TEXT("Pool: tiles and water"), Dollars, FSwimPool::Live(PoolStage::Water).Price, 0, 20000, 100);
        Whole(P::Money, TEXT("price.pool.loungers"), TEXT("Pool: loungers and lights"), Dollars, FSwimPool::Live(PoolStage::Loungers).Price, 0, 20000, 100);
        Whole(P::Money, TEXT("price.pool.slide"), TEXT("Pool: the slide"), Dollars, FSwimPool::Live(PoolStage::Slide).Price, 0, 20000, 100);

        Whole(P::Guests, TEXT("guests.more"), TEXT("Extra guests a day"), None, FReception::MoreGuests, -5, 5);
        Whole(P::Guests, TEXT("budget.more"), TEXT("Every guest pays more by"), Dollars, FReception::MoreBudget, -50, 200, 5);
        Whole(P::Guests, TEXT("budget.lot"), TEXT("The repaved lot adds"), Dollars, FSiteWorks::LotBudget, 0, 50);
        Whole(P::Guests, TEXT("budget.stretch"), TEXT("Goes over budget by up to"), Dollars, FReception::Stretch, 0, 100, 5);
        Whole(P::Guests, TEXT("level.2"), TEXT("Review stars for level 2"), None, FMotelGrowth::LevelStars[2], 5, 1000, 5);
        Whole(P::Guests, TEXT("level.3"), TEXT("Review stars for level 3"), None, FMotelGrowth::LevelStars[3], 5, 2000, 10);
        Whole(P::Guests, TEXT("level.4"), TEXT("Review stars for level 4"), None, FMotelGrowth::LevelStars[4], 5, 4000, 10);
        Whole(P::Guests, TEXT("finds.chance"), TEXT("Leaves something behind"), Percent, FLostAndFound::LeaveChance, 0, 100, 5);
        Later(P::Guests, TEXT("call.seconds"), TEXT("Calls the desk after"), Seconds, 25, 1, 300, 1);
        Whole(P::Guests, TEXT("vip.gap"), TEXT("Least time between VIPs"), Days, FVips::MinGap, 1, 30);
        Whole(P::Guests, TEXT("vip.tip"), TEXT("VIP tips"), Percent, FVips::TipPercent, 0, 500, 10);
        Whole(P::Guests, TEXT("critic.gap"), TEXT("Least time between critics"), Days, FCritics::MinGap, 1, 60);

        Whole(P::Guests, TEXT("pool.swimmers"), TEXT("Swimmers a day in a new pool"), None, FSwimPool::FirstSwimmers, 0, FReception::MaxRooms);
        Whole(P::Guests, TEXT("pool.hot"), TEXT("More swimmers on a hot day"), None, FSwimPool::HotSwimmers, 0, FReception::MaxRooms);
        Whole(P::Guests, TEXT("pool.clear"), TEXT("The pool stays clear for"), TEXT(" nights"), FSwimPool::ClearNights, 1, 30);
        Whole(P::Guests, TEXT("pool.green"), TEXT("Leaves turn it green after"), TEXT(" nights"), FSwimPool::GreenAfter, 1, 30);

        Whole(P::Ending, TEXT("ending.rating"), TEXT("Rating needed, in tenths of a star"), None, FFame::Goal, 40, 50);
        Whole(P::Ending, TEXT("ending.suites"), TEXT("Themed suites needed"), None, FRoadToFive::NeedSuites, 0, Suite::Count);
        Whole(P::Ending, TEXT("ending.photos"), TEXT("Signed VIP photos needed"), None, FRoadToFive::NeedPhotos, 0, FReception::Vips);
        Whole(P::Ending, TEXT("ending.events"), TEXT("Weekend events needed"), None, FRoadToFive::NeedEvents, 0, 20);
        Whole(P::Ending, TEXT("ending.stars"), TEXT("Gold star rooms needed"), None, FRoadToFive::NeedStars, 0, FReception::MaxRooms);
        Whole(P::Ending, TEXT("ending.pool"), TEXT("Pool stages needed"), None, FRoadToFive::NeedPool, 0, PoolStage::Count);

        Whole(P::Events, TEXT("event.gap"), TEXT("Least time between events"), Days, FMotelEvents::MinGap, 1, 40);
        Whole(P::Events, TEXT("event.pay"), TEXT("What an event pays"), Percent, FMotelEvents::PayPercent, 0, 500, 10);

        Whole(P::Staff, TEXT("wage.housekeeper"), TEXT("Housekeeper's wage"), Dollars, FReception::WagePay[Crew::Housekeeper], 5, 200, 5);
        Whole(P::Staff, TEXT("wage.clerk"), TEXT("Clerk's wage"), Dollars, FReception::WagePay[Crew::Clerk], 5, 200, 5);
        Whole(P::Staff, TEXT("wage.handyman"), TEXT("Handyman's wage"), Dollars, FReception::WagePay[Crew::Handyman], 5, 200, 5);
        Whole(P::Staff, TEXT("wage.runner"), TEXT("Stock runner's wage"), Dollars, FReception::WagePay[Crew::Runner], 5, 200, 5);
        Whole(P::Staff, TEXT("wage.auditor"), TEXT("Night auditor's wage"), Dollars, FReception::WagePay[Crew::Auditor], 5, 200, 5);
        Later(P::Staff, TEXT("chore.seconds"), TEXT("Housekeeper, each chore"), Seconds, 10, .5f, 60, .5f);
        Later(P::Staff, TEXT("clerk.seconds"), TEXT("Clerk, each guest"), Seconds, 6, .5f, 60, .5f);
        Later(P::Staff, TEXT("handyman.seconds"), TEXT("Handyman, each step"), Seconds, 8, .5f, 60, .5f);
        Part(P::Staff, TEXT("clerk.breakfast"), TEXT("Clerk waits for your breakfast"), Seconds, FBreakfast::ClerkWaits, 0, 120, 5);
        Whole(P::Staff, TEXT("clerk.nap"), TEXT("Clerk naps one day in"), None, FDeskClerk::NapOdds, 3, 60);
        Part(P::Staff, TEXT("runner.jog"), TEXT("Runner's speed, empty hands"), TEXT(" cm/s"), FStockRunner::JogSpeed, 50, 800, 10);
        Part(P::Staff, TEXT("runner.carry"), TEXT("Runner's speed with a box"), TEXT(" cm/s"), FStockRunner::CarrySpeed, 50, 800, 10);
        Whole(P::Staff, TEXT("late.odds"), TEXT("Someone odd comes at 3 AM one night in"), None, FNightDesk::VisitOdds, 1, 30);
        Whole(P::Staff, TEXT("late.rate"), TEXT("A 3 AM guest pays"), Dollars, FNightDesk::NightRate, 0, 200, 5);
        Whole(P::Staff, TEXT("late.hear"), TEXT("You hear the bell one time in"), None, FNightDesk::HearOdds, 1, 30);
        Whole(P::Staff, TEXT("late.story"), TEXT("Auditor halves one bill in"), None, FNightDesk::StoryOdds, 1, 30);
        Part(P::Staff, TEXT("staff.walk"), TEXT("Staff walking speed"), Percent, FFeel::StaffWalk, 25, 400, 5);

        Whole(P::Repairs, TEXT("break.odds"), TEXT("Something breaks one night in"), None, FRepairs::Odds, 1, 50);
        Whole(P::Repairs, TEXT("break.sure"), TEXT("Certain to break after"), TEXT(" nights"), FRepairs::SureNights, 2, 100);
        Whole(P::Repairs, TEXT("break.most"), TEXT("Most things broken at once"), None, FRepairs::MostBroken, 0, 6);

        Later(P::Feel, TEXT("you.walk"), TEXT("Your walking speed"), TEXT(" cm/s"), 320, 100, 1200, 10);
        Later(P::Feel, TEXT("you.reach"), TEXT("How far you can reach"), TEXT(" cm"), 260, 100, 800, 10);
        Later(P::Feel, TEXT("mouse"), TEXT("Mouse sensitivity"), None, 1.5f, .1f, 6, .1f);
        Part(P::Feel, TEXT("fov"), TEXT("Field of view"), TEXT(" degrees"), FFeel::Fov, 60, 120, 1);
        Later(P::Feel, TEXT("door.seconds"), TEXT("A door takes"), Seconds, .46f, .1f, 3, .02f);
        Part(P::Feel, TEXT("waffle.golden"), TEXT("A waffle is golden after"), Seconds, FBreakfastWork::GoldenAt, 1, 60, .5f);
        Part(P::Feel, TEXT("waffle.burnt"), TEXT("A waffle burns after"), Seconds, FBreakfastWork::BurntAt, 2, 90, .5f);
        Later(P::Feel, TEXT("delivery.seconds"), TEXT("A delivery takes"), Seconds, 60, 1, 600, 1);
        Part(P::Feel, TEXT("guest.walk"), TEXT("Guest walking speed"), Percent, FFeel::GuestWalk, 25, 400, 5);

        Part(P::Look, TEXT("look.sun"), TEXT("Sunlight"), None, FFeel::Sun, 0, 20, .25f);
        Part(P::Look, TEXT("look.sunheight"), TEXT("Sun height"), TEXT(" degrees"), FFeel::SunHeight, 2, 90, 1);
        Part(P::Look, TEXT("look.sunturn"), TEXT("Sun direction"), TEXT(" degrees"), FFeel::SunTurn, -180, 180, 5);
        Part(P::Look, TEXT("look.sky"), TEXT("Light from the sky"), None, FFeel::Sky, 0, 6, .1f);
        Part(P::Look, TEXT("look.fog"), TEXT("Haze"), None, FFeel::Fog, 0, .1f, .002f);
        Part(P::Look, TEXT("look.indoors"), TEXT("Lights indoors"), Percent, FFeel::Indoors, 0, 500, 10);
        Part(P::Look, TEXT("look.lamps"), TEXT("Bedside lamps"), Percent, FFeel::Lamps, 0, 500, 10);
        Part(P::Look, TEXT("look.bloom"), TEXT("Glow round bright things"), None, FFeel::Bloom, 0, 3, .025f);

        Part(P::Sound, TEXT("voices"), TEXT("Voices"), None, FVoiceBook::Gain, 0, 3, .05f);
        for (int32 I = 0; I < FSoundBook::Count; ++I)
        {
            const TCHAR* Name = FSoundBook::Cue(EMotelSound(I)).Name;
            Whole(P::Sound, FString(TEXT("sound.")) + FString(Name), Spaced(Name), Percent, FSoundBook::MixNow.Percent[I], 0, 300, 10);
        }
        Settle();
    }

public:
    // "DoorShut" as "Door shut".
    static FString Spaced(const FString& Name)
    {
        FString Out;
        for (int32 I = 0; I < Name.Len(); ++I)
        {
            const TCHAR C = Name[I];
            const bool Capital = C >= TEXT('A') && C <= TEXT('Z');
            if (I && Capital) Out.AppendChar(TEXT(' '));
            Out.AppendChar(I && Capital ? TCHAR(C + 32) : C);
        }
        return Out;
    }
    // The sound a row is about, or Count.
    static EMotelSound SoundOf(const FKnob& K)
    {
        for (int32 I = 0; I < FSoundBook::Count; ++I) if (K.Whole == &FSoundBook::MixNow.Percent[I]) return EMotelSound(I);
        return EMotelSound::Count;
    }
};
