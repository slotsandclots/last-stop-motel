#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Machines.h"
#include "Reception.h"
#include "Supplier.h"

// The stock runner, the fourth rung of the staff ladder (Staff page of the desk computer). The runner
// carries delivered boxes in from the lobby door, keeps the supply shelf filled from its cartons, phones in
// a new case when something runs low and loads the drinks machine. The owner can still do any of it by hand.
// This header holds only the rules; MotelSite walks the figure and carries out what Work hands back with Do.
enum class ERunnerState : uint8 { Off, Idle, Ordering, Fetching, Carrying, Refilling, Lapping, Waiting };
// Where the runner should be standing for the job in hand. Here means wherever they are.
enum class ERunnerGoal : uint8 { Home, Here, Box, Shelf, Machine, Lap };
enum class ERunnerJob : uint8 { None, Order, PickUp, Shelve, Load, Refill, PutDown };
// Why something is not being done: not enough to spend, automatic orders are switched off, the owner's cart
// already holds the most cases the store allows, the carton or machine has no room for a waiting box, or the
// owner is at the shelf or the computer or has not started the day.
enum class ERunnerHold : uint8 { None, Money, OrdersOff, Cart, CartonFull, MachineFull, AtShelf, AtComputer, DayNotStarted };

struct FRunnerTask
{
    ERunnerJob Job = ERunnerJob::None;
    // The product: 0 to 2 are supplies, FVending::BoxItem is a case for the drinks machine.
    int32 Item = INDEX_NONE;
    int32 Box = INDEX_NONE;
};

// Everything the runner looks at before deciding what to do.
struct FRunnerView
{
    const FReception& Desk;
    const FSupplyStock& Stock;
    const FVending& Vending;
    // The delivery boxes, and which one the owner is carrying.
    const FParcel* Parcels;
    int32 Count;
    int32 Held;
    const TArray<FShipment>& Shipments;
    // Cases of each supply waiting in the owner's cart.
    const int32* Cart;
    bool OwnerAtShelf;
    bool OwnerAtComputer;

    // Boxes of a product at the door, in anyone's hands or on the way.
    int32 Boxes(int32 Item) const
    {
        int32 N = 0;
        for (int32 I = 0; I < Count; ++I) N += Parcels[I].Item == Item;
        for (const FShipment& Order : Shipments)
            for (int32 Each : Order.Items) N += Each == Item;
        return N;
    }
    // Units of a supply on the shelf and in its carton.
    int32 Shelved(int32 Item) const { return Stock.Rack[Item] + Stock.Cases[Item]; }
    // The same with every box counted, which is what decides an automatic order.
    int32 Units(int32 Item) const { return Shelved(Item) + Boxes(Item) * FSupplyStock::Limit; }
    // Whether a box could go straight to its place. A new carton only fits once the old one is empty, and what
    // is left in the old one can be moved up to the shelf first. A drinks case needs room for all twelve.
    bool Fits(int32 Item) const { return Item == FVending::BoxItem ? Vending.CanLoad() : Shelved(Item) <= FSupplyStock::Limit; }
};

struct FStockRunner
{
    // ---- Who has to be on staff before the runner can be hired. This is the one place to change it: the
    // handyman is the rung below, so set these two lines to Crew::Handyman once that hire is in the game.
    static constexpr int32 After = Crew::Clerk;
    static const TCHAR* AfterText() { return TEXT("front desk clerk"); }
    static bool Offered(const FReception& Desk) { return Desk.Employs(After); }

    // ---- Placeholder tuning.
    static constexpr int32 Wage = FReception::WageOf(Crew::Runner);
    // A supply is ordered, one case at a time, once this many units or fewer are left with every box counted.
    static constexpr int32 OrderAt = 4;
    // A drinks case is ordered once a whole case would fit, and only while this much would still be left to
    // spend: a case of each supply, so cans never cost the motel its sheets.
    static constexpr int32 DrinksAt = FVending::Capacity - FVending::CaseUnits;
    static constexpr int32 KeptForSupplies = 4 * FReception::RoomSupplies;
    // The shelf is topped up from its carton once a product is down to this many on the shelf.
    static constexpr int32 RefillAt = 2;
    // Seconds on the phone for one case, lifting a box, and putting stock in its place.
    static constexpr float PhoneSeconds = 4.f;
    static constexpr float LiftSeconds = 1.f;
    static constexpr float PlaceSeconds = 3.f;
    // The runner's one quirk (blueprint section 9). Upside: they jog everywhere, faster than anyone else walks.
    static constexpr float JogSpeed = 260.f;
    static constexpr float CarrySpeed = 230.f;
    // Downside: one day in every LapOdds (never the first two after hiring), the first box they shelve is
    // celebrated with a victory lap round the roadside sign, empty-handed. It takes about ten seconds and
    // never happens while a supply has run out, so nobody waits on it for stock.
    static constexpr int32 LapOdds = 6;

    ERunnerState State = ERunnerState::Off;
    ERunnerGoal Goal = ERunnerGoal::Home;
    // The box being walked to while Goal is Box, and the box in the runner's hands. A carried box keeps its
    // place in the box list and the spot it came from, so a save made now, or letting the runner go, puts it
    // back there and never loses it.
    int32 Target = INDEX_NONE;
    int32 Carry = INDEX_NONE;
    // The product being ordered while Ordering.
    int32 Phoning = INDEX_NONE;
    float Clock = 0;
    ERunnerHold Hold = ERunnerHold::None;
    int32 HoldItem = INDEX_NONE;
    // Automatic orders, switched on and off on the Staff page.
    bool Orders = true;
    // Boxes put away since the runner was first hired.
    int32 Moved = 0;
    // Today has a victory lap in it, whether it has been run, and the lap going on now.
    bool LapDay = false;
    bool Lapped = false;
    bool OnLap = false;
    // Nights closed since hiring, and which day of the current run of LapOdds days has the lap.
    int32 Days = 0;
    int32 Slot = 0;
    uint32 Seed = 0x2F6E2B1Du;

    bool Hired() const { return State != ERunnerState::Off; }
    // Letting the runner go and hiring them back the same day changes nothing about their day.
    void Hire()
    {
        if (Hired()) return;
        Rest();
        State = ERunnerState::Idle;
    }
    void LetGo()
    {
        Rest();
        State = ERunnerState::Off;
    }
    // A night has closed. Each run of LapOdds days has exactly one with a lap, on a day the dice pick.
    // A box in hand is still in hand in the morning.
    void NewDay()
    {
        if (!Hired()) return;
        if (Days % LapOdds == 0)
        {
            Seed = Seed * 1664525u + 1013904223u;
            Slot = int32((Seed >> 16) % uint32(LapOdds));
        }
        LapDay = Days % LapOdds == Slot && Days >= 2;
        ++Days;
        Lapped = false;
    }

    static int32 CasePrice(int32 Item) { return Item == FVending::BoxItem ? FVending::CasePrice : FSupplier::Price(Item); }
    static const TCHAR* Short(int32 Item) { return Item == 0 ? TEXT("Sheets") : Item == 1 ? TEXT("Cleaner") : Item == 2 ? TEXT("Towels") : TEXT("Cans"); }
    static const TCHAR* Lower(int32 Item) { return Item == 0 ? TEXT("sheets") : Item == 1 ? TEXT("cleaner") : Item == 2 ? TEXT("towels") : TEXT("cans"); }

    // The case to order now, or INDEX_NONE with the reason nothing is being ordered (None when nothing is low).
    // Supplies come first, the one with the fewest units left before the others. Only Spendable money is ever
    // used, so the night's power, water and wages stay in the till even while no guest is staying.
    int32 NextOrder(const FRunnerView& V, ERunnerHold& Why, int32& WhyItem) const
    {
        Why = ERunnerHold::None;
        WhyItem = INDEX_NONE;
        auto Decide = [&](int32 Item, int32 Kept) -> int32
        {
            Why = !Orders ? ERunnerHold::OrdersOff : V.Desk.Report ? ERunnerHold::DayNotStarted : V.OwnerAtComputer ? ERunnerHold::AtComputer :
                CasePrice(Item) + Kept > V.Desk.Spendable() ? ERunnerHold::Money : ERunnerHold::None;
            WhyItem = Why == ERunnerHold::None ? INDEX_NONE : Item;
            return Why == ERunnerHold::None ? Item : INDEX_NONE;
        };
        int32 Low = INDEX_NONE, Full = INDEX_NONE;
        for (int32 I = 0; I < FSupplier::Products; ++I)
        {
            if (V.Units(I) > OrderAt) continue;
            // The owner's cart counts toward the store's limit, or placing it later would go over.
            if (V.Boxes(I) + V.Cart[I] >= FSupplier::MaxPerProduct) { if (Full == INDEX_NONE) Full = I; continue; }
            if (Low == INDEX_NONE || V.Units(I) < V.Units(Low)) Low = I;
        }
        if (Low != INDEX_NONE) return Decide(Low, 0);
        if (Full != INDEX_NONE)
        {
            Why = ERunnerHold::Cart;
            WhyItem = Full;
            return INDEX_NONE;
        }
        if (!V.Vending.Has(Machine::Vending) || V.Vending.Stock > DrinksAt || V.Boxes(FVending::BoxItem)) return INDEX_NONE;
        return Decide(FVending::BoxItem, KeptForSupplies);
    }
    // The box to bring in next: never the one the owner is carrying, and only one that has somewhere to go.
    // The supply with the least on the shelf comes first and cans last. A box being walked to is kept.
    int32 NextBox(const FRunnerView& V) const
    {
        auto Good = [&](int32 I) { return I >= 0 && I < V.Count && I != V.Held && V.Parcels[I].Item != INDEX_NONE && V.Fits(V.Parcels[I].Item); };
        if (Goal == ERunnerGoal::Box && Good(Target)) return Target;
        int32 Best = INDEX_NONE, BestLeft = 0;
        for (int32 I = 0; I < V.Count; ++I)
        {
            if (!Good(I)) continue;
            const int32 Item = V.Parcels[I].Item;
            const int32 Left = Item == FVending::BoxItem ? 100 : V.Shelved(Item);
            if (Best == INDEX_NONE || Left < BestLeft) { Best = I; BestLeft = Left; }
        }
        return Best;
    }
    static bool NeedsRefill(const FSupplyStock& Stock)
    {
        for (int32 I = 0; I < FSupplier::Products; ++I)
            if (Stock.Rack[I] <= RefillAt && Stock.Cases[I] > 0) return true;
        return false;
    }

    // Advances the runner by Dt seconds. There says the figure is standing where Goal wanted it when Work last
    // returned. Returns a job to carry out now with Do, or a task with Job None.
    FRunnerTask Work(float Dt, const FRunnerView& V, bool There)
    {
        if (!Hired()) return {};
        Hold = ERunnerHold::None;
        HoldItem = INDEX_NONE;
        if (Carry != INDEX_NONE && (Carry >= V.Count || V.Parcels[Carry].Item == INDEX_NONE)) Carry = INDEX_NONE;
        if (Carry != INDEX_NONE)
        {
            const int32 Item = V.Parcels[Carry].Item;
            const bool Drinks = Item == FVending::BoxItem;
            // Stay out of the owner's way while they are busy at the shelf.
            if (!Drinks && V.OwnerAtShelf)
            {
                Go(ERunnerGoal::Home);
                State = ERunnerState::Waiting;
                Hold = ERunnerHold::AtShelf;
                HoldItem = Item;
                return {};
            }
            if (Go(Drinks ? ERunnerGoal::Machine : ERunnerGoal::Shelf)) There = false;
            State = ERunnerState::Carrying;
            if (!There) { Clock = 0; return {}; }
            // The owner got there first and filled the space: put the box down beside it and move on.
            if (!V.Fits(Item)) return {ERunnerJob::PutDown, Item, Carry};
            if (!Timed(Dt, PlaceSeconds)) return {};
            return {Drinks ? ERunnerJob::Load : ERunnerJob::Shelve, Item, Carry};
        }
        if (OnLap)
        {
            if (Go(ERunnerGoal::Lap)) There = false;
            State = ERunnerState::Lapping;
            if (!There) return {};
            OnLap = false;
        }
        ERunnerHold Why;
        int32 WhyItem;
        const int32 Buying = NextOrder(V, Why, WhyItem);
        if (Buying != INDEX_NONE)
        {
            if (Go(ERunnerGoal::Here) || Phoning != Buying) Clock = 0;
            Phoning = Buying;
            State = ERunnerState::Ordering;
            if (!Timed(Dt, PhoneSeconds)) return {};
            return {ERunnerJob::Order, Buying, INDEX_NONE};
        }
        const int32 Box = NextBox(V);
        if (Box != INDEX_NONE)
        {
            if (Go(ERunnerGoal::Box, Box)) There = false;
            State = ERunnerState::Fetching;
            if (!There) { Clock = 0; return {}; }
            if (!Timed(Dt, LiftSeconds)) return {};
            return {ERunnerJob::PickUp, V.Parcels[Box].Item, Box};
        }
        if (NeedsRefill(V.Stock) && !V.OwnerAtShelf)
        {
            if (Go(ERunnerGoal::Shelf)) There = false;
            State = ERunnerState::Refilling;
            if (!There) { Clock = 0; return {}; }
            if (!Timed(Dt, PlaceSeconds)) return {};
            return {ERunnerJob::Refill, INDEX_NONE, INDEX_NONE};
        }
        // Nothing to do. If something is low or a box is waiting, say why it isn't being seen to.
        Go(ERunnerGoal::Home);
        Hold = Why;
        HoldItem = WhyItem;
        for (int32 I = 0; I < V.Count && Hold == ERunnerHold::None; ++I)
        {
            if (I == V.Held || V.Parcels[I].Item == INDEX_NONE) continue;
            HoldItem = V.Parcels[I].Item;
            Hold = HoldItem == FVending::BoxItem ? ERunnerHold::MachineFull : ERunnerHold::CartonFull;
        }
        State = Hold == ERunnerHold::None ? ERunnerState::Idle : ERunnerState::Waiting;
        return {};
    }

    // Moves what fits from each carton up to its shelf.
    static void Refill(FSupplyStock& Stock, int32 Item)
    {
        FSupplyStock::Transfer(Stock.Cases[Item], Stock.Rack[Item], FSupplyStock::Limit, FSupplyStock::Limit);
    }
    // The rules' side of a job from Work. True when it was done. After an Order the caller sends the case on
    // its way, as the store does; Down is where a box that no longer fits is put down.
    bool Do(const FRunnerTask& Task, FReception& Desk, FSupplyStock& Stock, FVending& Vending, FParcel* Parcels, const FVector& Down)
    {
        switch (Task.Job)
        {
        case ERunnerJob::Order:
            return CasePrice(Task.Item) <= Desk.Spendable() && Desk.Buy(ELedger::Supplies, CasePrice(Task.Item));
        case ERunnerJob::PickUp:
            Carry = Task.Box;
            Target = INDEX_NONE;
            return true;
        case ERunnerJob::Shelve:
        {
            Refill(Stock, Task.Item);
            if (Stock.Cases[Task.Item] > 0) return false;
            Stock.Cases[Task.Item] = FSupplyStock::Limit;
            Refill(Stock, Task.Item);
            Finish(Desk, Parcels);
            bool Out = false;
            for (int32 I = 0; I < FSupplier::Products; ++I) Out |= Stock.Rack[I] + Stock.Cases[I] == 0;
            if (LapDay && !Lapped && !Out) Lapped = OnLap = true;
            return true;
        }
        case ERunnerJob::Load:
            if (!Vending.Load()) return false;
            Finish(Desk, Parcels);
            return true;
        case ERunnerJob::Refill:
            for (int32 I = 0; I < FSupplier::Products; ++I) Refill(Stock, I);
            return true;
        case ERunnerJob::PutDown:
            Parcels[Carry].Spot = Down;
            Parcels[Carry].Yaw = 0;
            Carry = INDEX_NONE;
            return true;
        default: return false;
        }
    }

    // The product the runner is carrying or on the way to pick up, or INDEX_NONE.
    int32 Bringing(const FParcel* Parcels) const
    {
        const int32 Box = Carry != INDEX_NONE ? Carry : Goal == ERunnerGoal::Box ? Target : INDEX_NONE;
        return !Hired() || Box == INDEX_NONE ? INDEX_NONE : Parcels[Box].Item;
    }
    // Whether the owner has something to sort out before a supply can be ordered.
    bool NeedsOwner() const
    {
        return State == ERunnerState::Waiting && HoldItem != FVending::BoxItem &&
            (Hold == ERunnerHold::Money || Hold == ERunnerHold::OrdersOff || Hold == ERunnerHold::Cart);
    }

    // One short line on what the runner is doing, or why something isn't being done, for the HUD and the
    // Staff page. It has room for about 38 letters.
    FString Status(const FRunnerView& V) const
    {
        const TCHAR* What = Short(HoldItem);
        switch (State)
        {
        case ERunnerState::Off: return TEXT("Not hired");
        case ERunnerState::Ordering: return FString::Printf(TEXT("Phoning in a case of %s"), Lower(Phoning));
        case ERunnerState::Fetching: return FString::Printf(TEXT("Fetching the %s box"), Lower(Bringing(V.Parcels)));
        case ERunnerState::Carrying:
            return Goal == ERunnerGoal::Machine ? FString(TEXT("Taking cans to the drinks machine")) :
                FString::Printf(TEXT("Taking %s to the shelf"), Lower(Bringing(V.Parcels)));
        case ERunnerState::Refilling: return TEXT("Topping up the supply shelf");
        case ERunnerState::Lapping: return TEXT("Running a victory lap");
        case ERunnerState::Waiting:
            switch (Hold)
            {
            case ERunnerHold::Money:
                return HoldItem == FVending::BoxItem ? FString::Printf(TEXT("Cans low  /  Keeping $%d for supplies"), KeptForSupplies) :
                    FString::Printf(TEXT("%s low  /  $%d, and $%d to spend"), What, CasePrice(HoldItem), V.Desk.Spendable());
            case ERunnerHold::OrdersOff: return FString::Printf(TEXT("%s low  /  Orders switched off"), What);
            case ERunnerHold::Cart: return FString::Printf(TEXT("%s low  /  Your cart is full"), What);
            case ERunnerHold::CartonFull: return FString::Printf(TEXT("%s box waits  /  Shelf is full"), What);
            case ERunnerHold::MachineFull: return FString::Printf(TEXT("Cans wait  /  %d still in the machine"), V.Vending.Stock);
            case ERunnerHold::AtShelf: return TEXT("Waiting for you to leave the shelf");
            case ERunnerHold::AtComputer: return TEXT("Waiting for you to leave the computer");
            case ERunnerHold::DayNotStarted: return TEXT("Waiting for you to start the day");
            default: break;
            }
            break;
        default: break;
        }
        return V.Shipments.Num() ? TEXT("Watching the road for the delivery") : TEXT("Stretching by the lobby door");
    }

    // The day summary's wages line once the runner has done something: what each of the staff got done.
    static FString WagesLine(const FReception& Desk)
    {
        FString Text = TEXT("Wages");
        if (Desk.StaffRoomsClosed) Text += FString::Printf(TEXT("  /  %d %s"), Desk.StaffRoomsClosed, Desk.StaffRoomsClosed == 1 ? TEXT("room") : TEXT("rooms"));
        if (Desk.DeskServedClosed) Text += FString::Printf(TEXT("  /  %d at desk"), Desk.DeskServedClosed);
        Text += FString::Printf(TEXT("  /  %d %s in"), Desk.BoxesRunClosed, Desk.BoxesRunClosed == 1 ? TEXT("box") : TEXT("boxes"));
        return Text;
    }
    // What the summary says when the till couldn't pay the runner, or the runner and others with them.
    static FString LeftNote(const FReception& Desk)
    {
        const bool Alone = Desk.WalkedOut == 1 << Crew::Runner;
        const int32 Owing = Desk.OwedPower + Desk.OwedWages;
        if (Owing) return FString::Printf(TEXT("Till $%d short: the first bill covers it. The %s went home unpaid."), Owing, Alone ? TEXT("runner") : TEXT("crew"));
        return FString::Printf(TEXT("The till couldn't pay the %s in full, so they went home."), Alone ? TEXT("runner") : TEXT("crew"));
    }

private:
    // Changes where the runner should be. True when that is somewhere new, so they aren't there yet.
    bool Go(ERunnerGoal Where, int32 Box = INDEX_NONE)
    {
        if (Goal == Where && Target == Box) return false;
        Goal = Where;
        Target = Box;
        Clock = 0;
        return true;
    }
    bool Timed(float Dt, float Seconds)
    {
        Clock += Dt;
        if (Clock < Seconds) return false;
        Clock = 0;
        return true;
    }
    // The box in hand has been put away.
    void Finish(FReception& Desk, FParcel* Parcels)
    {
        Parcels[Carry] = FParcel{};
        Carry = INDEX_NONE;
        ++Moved;
        ++Desk.BoxesRun;
    }
    void Rest()
    {
        Goal = ERunnerGoal::Home;
        Target = Carry = Phoning = HoldItem = INDEX_NONE;
        Clock = 0;
        Hold = ERunnerHold::None;
        OnLap = false;
    }
};
