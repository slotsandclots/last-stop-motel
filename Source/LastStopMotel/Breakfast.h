#pragma once
#include "CoreMinimal.h"
#include "HandWork.h"
#include "Reception.h"

// The breakfast counter under the lobby window: bought once, from motel level 2. On a morning with bills to collect
// the owner can make breakfast there by hand: batter in the iron, coffee in three mugs, fruit in the bowl, and the
// waffle out while it is golden.
//   - Everyone who hasn't checked out yet has some. They add a tip to their bill, a little more for a golden waffle,
//     and give back one star lost to office noise or a call nobody answered.
//   - It costs ServingCost a guest, once, when it goes out. That never comes out of tonight's bills or the money for a
//     case of each supply, so a short till means no breakfast rather than no clean room.
//   - No breakfast costs nothing. A pale or burnt waffle still counts as breakfast.
//   - After SignAfter breakfasts the owner can hang a HELP YOURSELF sign. From then on, guests the owner hasn't made
//     breakfast for make their own as they leave. They pay for the batter and a bit, and no star comes back.
// Breakfast.cpp builds the counter and runs the close-up. The prices and tips are on the debug menu (Tuning.h).

// What is pressed into the waffle. The iron decides.
namespace Waffle
{
    constexpr int32 Grid = 0, Heart = 1, Cactus = 2, Star = 3, Donut = 4, Saucer = 5, Jackalope = 6, Smile = 7, Count = 8;
    inline const TCHAR* Name(int32 Pattern)
    {
        static const TCHAR* Names[Count] = {TEXT("checked"), TEXT("heart"), TEXT("cactus"), TEXT("star"), TEXT("donut"), TEXT("flying saucer"), TEXT("jackalope"), TEXT("smiling")};
        return Names[Pattern < 0 || Pattern >= Count ? 0 : Pattern];
    }
    // One raised bit of a pattern. Right and Up are centimetres from the middle as the owner sees it, Wide runs to
    // the right before the bit is turned Turn degrees to the left. Round bits are flat balls.
    struct FBump
    {
        int32 Pattern;
        double Right, Up, Wide, Tall, Turn;
        bool Round;
    };
    constexpr double Across = 25;
    inline const TArray<FBump>& Bumps()
    {
        static const TArray<FBump> All = []()
        {
            TArray<FBump> List;
            auto Add = [&List](int32 Pattern, double Right, double Up, double Wide, double Tall, double Turn = 0, bool Round = false)
            {
                List.Add(FBump{Pattern, Right, Up, Wide, Tall, Turn, Round});
            };
            for (int32 I = -1; I <= 1; ++I)
            {
                Add(Grid, I * 5.5, 0, 1.6, 19 - 2.5 * (I * I));
                Add(Grid, 0, I * 5.5, 19 - 2.5 * (I * I), 1.6);
            }
            Add(Heart, -3.1, 2.6, 8.8, 8.8, 0, true);
            Add(Heart, 3.1, 2.6, 8.8, 8.8, 0, true);
            Add(Heart, 0, -.5, 8.6, 8.6, 45);
            Add(Cactus, 0, -.5, 4.4, 17);
            Add(Cactus, 0, 7.6, 4.4, 4.6, 0, true);
            Add(Cactus, -4, -1.5, 5, 2.8);
            Add(Cactus, -6, 1.5, 2.8, 7);
            Add(Cactus, 4, -4, 5, 2.8);
            Add(Cactus, 6, -1, 2.8, 7);
            Add(Star, 0, 0, 7, 7, 0, true);
            for (int32 I = 0; I < 5; ++I)
            {
                const double A = (90 + 72 * I) * 3.14159265 / 180;
                Add(Star, 5 * FMath::Cos(A), 5 * FMath::Sin(A), 9.5, 3.2, 90 + 72 * I);
            }
            for (int32 I = 0; I < 9; ++I)
            {
                const double A = 40 * I * 3.14159265 / 180;
                Add(Donut, 6.4 * FMath::Cos(A), 6.4 * FMath::Sin(A), 6, 6, 0, true);
            }
            Add(Saucer, 0, 1, 19, 6.4, 0, true);
            Add(Saucer, 0, 4.4, 8.4, 7.4, 0, true);
            Add(Saucer, -4.2, -5.2, 1.5, 7, -22);
            Add(Saucer, 0, -5.8, 1.5, 7);
            Add(Saucer, 4.2, -5.2, 1.5, 7, 22);
            Add(Jackalope, 0, -4.6, 9, 9, 0, true);
            Add(Jackalope, -2, 1.6, 2.6, 7.6, 6, true);
            Add(Jackalope, 2, 1.6, 2.6, 7.6, -6, true);
            Add(Jackalope, -5.6, 2.8, 1.5, 9, 28);
            Add(Jackalope, 5.6, 2.8, 1.5, 9, -28);
            Add(Jackalope, -7.8, 2.2, 1.4, 4.6, 72);
            Add(Jackalope, 7.8, 2.2, 1.4, 4.6, -72);
            Add(Smile, -4, 3.4, 3.2, 4.6, 0, true);
            Add(Smile, 4, 3.4, 3.2, 4.6, 0, true);
            for (int32 I = -2; I <= 2; ++I) Add(Smile, I * 3, -5.4 + .65 * I * I, 3.6, 1.8, 24 * I);
            return List;
        }();
        return All;
    }
}

// How a guest's breakfast was, as it goes on their review: the low bits of FReceipt::Breakfast. Plain is the one they
// made themselves.
namespace Fed
{
    constexpr uint8 None = 0, Plain = 1, Soft = 2, Golden = 3, Burnt = 4, Kinds = 5;
    constexpr uint8 Star = 8;
    constexpr int32 PatternShift = 4;
    constexpr uint8 Pack(uint8 Kind, int32 Pattern, bool StarBack) { return Kind == None ? None : uint8(Kind | (StarBack ? Star : 0) | (Pattern << PatternShift)); }
    constexpr uint8 Kind(uint8 Packed) { return Packed & 7; }
    constexpr int32 Pattern(uint8 Packed) { return Packed >> PatternShift; }
}

// The counter and everything on it, in the site's own centimetres. The owner stands on the lobby side and looks at
// the window, so Across runs to their right, which is south.
struct FBreakfastPlan
{
    static constexpr double MiddleX = 33, MiddleY = -637.5, Deep = 38, Long = 145, Top = 90;
    static FVector Spot(double AcrossBy, double X, double Z) { return FVector(X, MiddleY - AcrossBy, Z); }
    // What stands on the counter: where, and how much room it takes along it and away from the wall.
    struct FThing
    {
        const TCHAR* Name;
        double Across, X, Wide, Deep;
    };
    static constexpr int32 Maker = 0, MugA = 1, MugB = 2, MugC = 3, Bowl = 4, Iron = 5, Plate = 6, Jug = 7, Crate = 8, Things = 9;
    static const FThing& Thing(int32 I)
    {
        static const FThing List[Things] = {
            {TEXT("coffee maker"), -58, 32, 24, 34}, {TEXT("mug"), -37, 44, 10, 10}, {TEXT("mug"), -25, 44, 10, 10}, {TEXT("mug"), -13, 44, 10, 10},
            {TEXT("fruit bowl"), -24, 27, 23, 23}, {TEXT("waffle iron"), 9, 32, 30, 32}, {TEXT("plate"), 40, 28, 27, 27}, {TEXT("batter jug"), 34, 46.5, 10, 10},
            {TEXT("fruit crate"), 63, 34, 16, 28}};
        return List[I < 0 || I >= Things ? 0 : I];
    }
    static FVector On(int32 I, double Z = 0) { return Spot(Thing(I).Across, Thing(I).X, Top + Z); }
    static FVector Mug(int32 I) { return On(MugA + I, 5); }
    // The pot on its warmer, the jug, and the iron's handle: shut, and as far up as it goes.
    static FVector Pot() { return Spot(-58, 41, Top + 11); }
    static FVector JugRest() { return On(Jug, 8); }
    static FVector IronMiddle() { return On(Iron, 13); }
    static FVector Hinge() { return Spot(Thing(Iron).Across, 18, Top + 14); }
    static constexpr double HandleOut = 33;
    static FVector Handle() { return Hinge() + FVector(HandleOut, 0, 2); }
    static FVector Fruit(int32 I) { return On(Crate, I ? 13 : 12) + FVector(I ? 7 : -5, 0, 0); }
    static FVector FruitOut(int32 I) { return On(Bowl, I ? 13 : 12) + FVector(I ? 3 : -3, I ? 4 : -3, 0); }
    // The close-up's camera.
    static void Frame(FHandWork& Hands) { Hands.Frame(FVector(136, MiddleY, 176), FVector(31, MiddleY, 97), 1000); }
};

// One go at breakfast. It waits as it was when the owner steps away, except that the iron keeps cooking.
struct FBreakfastWork
{
    // Seconds in the iron: when it holds together, when it is golden and when it is too late. Then it just gets blacker.
    static inline float SetAt = 4, GoldenAt = 8, BurntAt = 14;
    static constexpr float CoalAfter = 6;
    int32 Day = 0;
    bool Batter = false;
    bool Out = false;
    float Cook = 0;
    // One bit for each mug and each piece of fruit.
    uint8 Mugs = 0;
    uint8 Fruit = 0;
    // Everything is on the counter but the till couldn't cover it.
    bool Unpaid = false;
    static constexpr uint8 AllMugs = 7, AllFruit = 3;

    bool Started() const { return Batter || Mugs || Fruit; }
    bool Complete() const { return Out && Mugs == AllMugs && Fruit == AllFruit; }
    // The gauge only makes sense with the times in order, wherever the debug menu puts them.
    static float Golden() { return FMath::Max(GoldenAt, SetAt); }
    static float Burnt() { return FMath::Max(BurntAt, Golden() + .5f); }
    static float Coal() { return Burnt() + CoalAfter; }
    bool CanOpen() const { return Batter && !Out && Cook >= SetAt; }
    void Tick(float Seconds) { if (Batter && !Out) Cook = FMath::Min(Cook + Seconds, Coal()); }
    uint8 Kind() const { return Cook < Golden() ? Fed::Soft : Cook < Burnt() ? Fed::Golden : Fed::Burnt; }
    int32 ToPour() const { return !(Mugs & 1) ? 0 : !(Mugs & 2) ? 1 : !(Mugs & 4) ? 2 : INDEX_NONE; }
    int32 ToPeel() const { return !(Fruit & 1) ? 0 : !(Fruit & 2) ? 1 : INDEX_NONE; }
    // Under the gauge.
    const TCHAR* Look() const
    {
        return Cook < SetAt ? TEXT("Still batter") : Cook < Golden() ? TEXT("Pale") : Cook < Burnt() ? TEXT("Golden! Lift the lid") :
            Cook < Coal() ? TEXT("Getting dark") : TEXT("Charcoal");
    }
    FString Hint() const
    {
        if (!Batter) return TEXT("Drag the jug over to the iron to pour the batter");
        const bool Rest = Mugs != AllMugs || Fruit != AllFruit;
        if (!Out && (Kind() != Fed::Soft || !Rest)) return CanOpen() && Kind() != Fed::Soft ? TEXT("Drag the handle up to lift the lid") : TEXT("Wait for it to turn golden");
        if (Mugs != AllMugs) return Out ? TEXT("Drag the coffee pot over the mugs") : TEXT("While it cooks, drag the coffee pot over the mugs");
        if (Fruit != AllFruit) return TEXT("Drag the fruit from the crate to the bowl");
        return TEXT("Breakfast is out");
    }
    int32 Steps() const { return int32(Batter) + int32(Out) + (Mugs & 1) + ((Mugs >> 1) & 1) + ((Mugs >> 2) & 1) + (Fruit & 1) + ((Fruit >> 1) & 1); }
    static constexpr int32 AllSteps = 7;
};

enum class EBreakfastSale : uint8 { Done, Here, Level, Early, Short };

struct FBreakfast
{
    static constexpr int32 GateLevel = 2;
    static inline int32 Price = 400;
    static inline int32 ServingCost = 2;
    static inline int32 HandTip = 5;
    static inline int32 GoldenTip = 6;
    static inline int32 PlainTip = 3;
    static inline int32 SignPrice = 90;
    static inline int32 SignAfter = 5;
    // How long a clerk holds the morning's first bill for the owner to get to the counter.
    static inline float ClerkWaits = 20;

    bool Owned = false;
    bool Sign = false;
    // Breakfasts made by hand, and one bit for each pattern the iron has shown.
    int32 Made = 0;
    uint8 Seen = 0;
    // The last morning the owner made breakfast, how it came out, and one bit for each room whose guest had some and
    // hasn't checked out yet. The bit goes with the bill, so a tip is only ever paid once.
    int32 Day = 0;
    uint8 Kind = Fed::None;
    int32 Pattern = 0;
    uint8 Rooms = 0;

    // ----- Buying -----

    EBreakfastSale Check(const FReception& Desk) const
    {
        return Owned ? EBreakfastSale::Here : Desk.Level() < GateLevel ? EBreakfastSale::Level : Price > Desk.ProjectBudget() ? EBreakfastSale::Short : EBreakfastSale::Done;
    }
    EBreakfastSale Buy(FReception& Desk)
    {
        const EBreakfastSale Can = Check(Desk);
        if (Can != EBreakfastSale::Done) return Can;
        if (!Desk.Buy(ELedger::Upgrades, Price)) return EBreakfastSale::Short;
        Owned = true;
        return EBreakfastSale::Done;
    }
    EBreakfastSale CheckSign(const FReception& Desk) const
    {
        return !Owned || Sign ? EBreakfastSale::Here : Made < SignAfter ? EBreakfastSale::Early : SignPrice > Desk.ProjectBudget() ? EBreakfastSale::Short : EBreakfastSale::Done;
    }
    EBreakfastSale BuySign(FReception& Desk)
    {
        const EBreakfastSale Can = CheckSign(Desk);
        if (Can != EBreakfastSale::Done) return Can;
        if (!Desk.Buy(ELedger::Upgrades, SignPrice)) return EBreakfastSale::Short;
        Sign = true;
        return EBreakfastSale::Done;
    }

    // ----- The morning -----

    // The rooms whose guests haven't checked out yet, one bit each.
    static uint8 Leaving(const FReception& Desk)
    {
        uint8 Mask = 0;
        for (int32 I = 0; I < FReception::MaxRooms; ++I)
            if (Desk.Stays[I].Visitor != INDEX_NONE && Desk.Stays[I].Night < Desk.Day) Mask |= uint8(1 << I);
        return Mask;
    }
    static int32 Count(uint8 Mask)
    {
        int32 N = 0;
        for (; Mask; Mask = uint8(Mask & (Mask - 1))) ++N;
        return N;
    }
    static int32 Guests(const FReception& Desk) { return Count(Leaving(Desk)); }
    static int32 Cost(const FReception& Desk) { return ServingCost * Guests(Desk); }
    // What the till can put toward ingredients once tonight's bills and a case of each supply are kept back, guests
    // or no guests. More is money about to come in.
    static int32 Spare(const FReception& Desk, int32 More = 0)
    {
        return Desk.Books.Cash + More - FReception::NightlyCost - Desk.WagesDue - Desk.OwedPower - Desk.OwedWages - FReception::SupplyReserve;
    }
    static bool Affords(const FReception& Desk, int32 Bill, int32 More = 0) { return Bill <= 0 || Spare(Desk, More) >= Bill; }
    bool MadeToday(const FReception& Desk) const { return Day == Desk.Day; }
    // There is someone to make breakfast for and the money to do it.
    bool Ready(const FReception& Desk) const { return Owned && !MadeToday(Desk) && Leaving(Desk) && Affords(Desk, Cost(Desk)); }
    // The iron takes its patterns in an order of its own, and shows all of them before any comes round again.
    int32 NextPattern() const { return (Made * 3) % Waffle::Count; }
    // Puts breakfast out for everyone who hasn't left. False, with nothing changed, when the till can't cover it or
    // there is no one to eat it.
    bool Serve(FReception& Desk, uint8 How)
    {
        if (!Ready(Desk) || !Desk.Buy(ELedger::Breakfast, Cost(Desk))) return false;
        Pattern = NextPattern();
        Seen |= uint8(1 << Pattern);
        ++Made;
        Day = Desk.Day;
        Kind = How;
        Rooms = Leaving(Desk);
        return true;
    }
    // Everyone left while the owner was busy: nobody pays, nobody tips, and the owner has a waffle.
    void EatAlone(const FReception& Desk, uint8 How)
    {
        Pattern = NextPattern();
        Day = Desk.Day;
        Kind = How;
        Rooms = 0;
    }
    int32 TipOf(uint8 How) const { return How == Fed::Golden ? GoldenTip : How == Fed::Plain ? PlainTip : How == Fed::None ? 0 : HandTip; }
    // What a guest about to check out will add to their bill, for the desk.
    int32 TipDue(const FReception& Desk, int32 Room) const
    {
        if (!Owned || Room < 0 || Room >= FReception::MaxRooms || !((Leaving(Desk) >> Room) & 1)) return 0;
        if ((Rooms >> Room) & 1) return TipOf(Kind);
        return Sign && Affords(Desk, ServingCost, Desk.Stays[Room].Rate) ? PlainTip : 0;
    }
    int32 Owed(const FReception& Desk) const
    {
        int32 Sum = 0;
        for (int32 I = 0; I < FReception::MaxRooms; ++I) Sum += TipDue(Desk, I);
        return Sum;
    }
    // Call once after a bill is collected and the room's theme and gold star have had their say, before a critic's, a
    // regular's or a VIP's own. Puts breakfast on the review and returns what it wrote there, or 0.
    uint8 Thank(FReception& Desk)
    {
        if (!Owned || Desk.Receipts.IsEmpty()) return Fed::None;
        FReceipt& Bill = Desk.Receipts.Last();
        const uint8 Bit = uint8(1 << Bill.Room);
        uint8 How = Rooms & Bit ? Kind : Fed::None;
        int32 Shown = Pattern;
        Rooms &= uint8(~Bit);
        if (How == Fed::None)
        {
            if (!Sign || !Affords(Desk, ServingCost) || !Desk.Buy(ELedger::Breakfast, ServingCost)) return Fed::None;
            How = Fed::Plain;
            Shown = Waffle::Grid;
        }
        const int32 Tip = TipOf(How);
        if (Tip)
        {
            Bill.Amount += Tip;
            Bill.Tip += Tip;
            Desk.Books.Record(Desk.Day, ELedger::RoomPayment, Tip);
        }
        bool StarBack = false;
        // A VIP's call is their wish, and Vip.h takes the star for that, so it is not given back here.
        const bool Call = Bill.Missed != GuestAsk::None && Bill.Visitor < FReception::FirstVip;
        if (How != Fed::Plain && (Bill.Noisy || Call))
        {
            const int32 Was = Bill.Stars;
            if (Bill.Noisy) Bill.Noisy = false;
            else Bill.Missed = GuestAsk::None;
            // Counted again from the reasons left, so a stay already at one star only rises if it earned it.
            Bill.Stars = FMath::Max(1, 5 - int32(Bill.Noisy) - FReception::PriceStars(Bill.Over) - int32(Bill.Missed != GuestAsk::None) - int32(Bill.Snubbed));
            StarBack = Bill.Stars > Was;
        }
        return Bill.Breakfast = Fed::Pack(How, Shown, StarBack);
    }

    // ----- What everyone says -----

    // On the review and the checkout notice, or nothing.
    static FString Praise(const FReceipt& Bill)
    {
        const uint8 How = Fed::Kind(Bill.Breakfast);
        if (How == Fed::None) return {};
        const TCHAR* Name = Waffle::Name(Fed::Pattern(Bill.Breakfast));
        FString Text = How == Fed::Plain ? FString(TEXT("Made their own waffle")) : How == Fed::Golden ? FString::Printf(TEXT("Loved the %s waffle"), Name) :
            How == Fed::Soft ? FString::Printf(TEXT("Ate the %s waffle with a spoon"), Name) : FString::Printf(TEXT("Called the %s waffle crunchy"), Name);
        if (Bill.Breakfast & Fed::Star) Text += TEXT(", star back");
        return Text;
    }
    // As breakfast goes out.
    FString News(int32 For, bool New) const
    {
        const TCHAR* Name = Waffle::Name(Pattern);
        FString Text = FString::Printf(TEXT("Breakfast for %d  /  "), For);
        Text += Kind == Fed::Golden ? FString::Printf(TEXT("A golden %s waffle"), Name) : Kind == Fed::Soft ? FString::Printf(TEXT("A %s waffle, on the soft side"), Name) :
            FString::Printf(TEXT("A %s waffle, in charcoal. They'll be polite."), Name);
        if (New) Text += FString::Printf(TEXT("  /  Pattern %d of %d"), Count(Seen), Waffle::Count);
        return Text;
    }
    // Aiming at the counter, or at the crate it comes in. Kept short: the prompt is narrow.
    FString Prompt(const FReception& Desk, const FBreakfastWork& Work) const
    {
        switch (Check(Desk))
        {
        case EBreakfastSale::Level: return FString::Printf(TEXT("Breakfast  /  Needs level %d (now %d)"), GateLevel, Desk.Level());
        case EBreakfastSale::Short: return FString::Printf(TEXT("Breakfast $%d  /  Can spend $%d"), Price, Desk.ProjectBudget());
        case EBreakfastSale::Done: return FString::Printf(TEXT("Set up breakfast  /  $%d"), Price);
        default: break;
        }
        if (MadeToday(Desk)) return Leaving(Desk) ? TEXT("Breakfast is served") : TEXT("Breakfast is over for today");
        if (!Leaving(Desk)) return TEXT("Nobody to make breakfast for");
        if (!Affords(Desk, Cost(Desk))) return FString::Printf(TEXT("Needs $%d  /  Collect a bill first"), Cost(Desk));
        const bool Begun = Work.Day == Desk.Day && Work.Started();
        return FString::Printf(TEXT("%s breakfast for %d  /  $%d"), Begun ? TEXT("Finish") : TEXT("Make"), Guests(Desk), Cost(Desk));
    }
    // Pressing E there when there is no breakfast to make.
    FString Refusal(const FReception& Desk) const
    {
        if (MadeToday(Desk)) return Leaving(Desk) ? TEXT("Breakfast is out  /  They thank you at checkout") : TEXT("One breakfast a day  /  See you in the morning");
        if (!Leaving(Desk)) return TEXT("Breakfast is for guests checking out  /  Come back in the morning");
        return FString::Printf(TEXT("The till can spare $%d and breakfast is $%d  /  Collect a bill first"), FMath::Max(0, Spare(Desk)), Cost(Desk));
    }
    FString SignPrompt(const FReception& Desk) const
    {
        switch (CheckSign(Desk))
        {
        case EBreakfastSale::Here: return Owned ? TEXT("Guests help themselves") : TEXT("");
        case EBreakfastSale::Early: return FString::Printf(TEXT("A sign  /  Make %d breakfasts (now %d)"), SignAfter, Made);
        case EBreakfastSale::Short: return FString::Printf(TEXT("Sign $%d  /  Can spend $%d"), SignPrice, Desk.ProjectBudget());
        default: return FString::Printf(TEXT("Hang a Help Yourself sign  /  $%d"), SignPrice);
        }
    }

    // Saving, the same way as Critics.h.
    template <typename TSave> void Write(TSave& S) const
    {
        S.Set(TEXT("breakfast.owned"), Owned);
        S.Set(TEXT("breakfast.sign"), Sign);
        S.Set(TEXT("breakfast.made"), Made);
        S.Set(TEXT("breakfast.seen"), Seen);
        S.Set(TEXT("breakfast.day"), Day);
        S.Set(TEXT("breakfast.kind"), Kind);
        S.Set(TEXT("breakfast.pattern"), Pattern);
        S.Set(TEXT("breakfast.rooms"), Rooms);
    }
    // Desk must already hold the loaded day and stays. A save from before breakfast has no counter. The level isn't
    // looked at, so moving it can never take the counter away.
    template <typename TSave> void Read(const TSave& S, const FReception& Desk)
    {
        *this = FBreakfast{};
        Owned = S.Get(TEXT("breakfast.owned"), 0) == 1;
        if (!Owned) return;
        Sign = S.Get(TEXT("breakfast.sign"), 0) == 1;
        Made = S.Get(TEXT("breakfast.made"), 0, 0, 1000000);
        Seen = uint8(S.Get(TEXT("breakfast.seen"), 0, 0, (1 << Waffle::Count) - 1));
        Day = S.Get(TEXT("breakfast.day"), 0, 0, Desk.Day);
        Kind = uint8(S.Get(TEXT("breakfast.kind"), Fed::None, Fed::None, Fed::Burnt));
        Pattern = S.Get(TEXT("breakfast.pattern"), 0, 0, Waffle::Count - 1);
        // Only a guest who is still to check out this morning can have had this morning's breakfast.
        if (Day == Desk.Day && Kind > Fed::Plain) Rooms = uint8(S.Get(TEXT("breakfast.rooms"), 0, 0, (1 << FReception::MaxRooms) - 1) & Leaving(Desk));
    }
};
