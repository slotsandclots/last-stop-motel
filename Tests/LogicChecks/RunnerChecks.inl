// Checks for the stock runner (StockRunner.h): hiring, wages and back pay, the automatic orders, carrying
// boxes, the victory lap, saving, and long runs that never strand the motel.

// A small motel's stockroom: everything the runner looks at, with the walking replaced by a fixed time.
struct FRunnerWorld
{
    static constexpr int32 Spots = FSupplier::MaxBoxes + FVending::MaxBoxes;
    FReception Desk;
    FSupplyStock Stock;
    FVending Vending;
    FParcel Parcels[Spots];
    int32 Held = INDEX_NONE;
    TArray<FShipment> Shipments;
    int32 Cart[FSupplier::Products] = {0, 0, 0};
    bool AtShelf = false, AtComputer = false;
    FStockRunner Runner;
    double Clock = 0;
    float Trip = 0;
    ERunnerGoal LastGoal = ERunnerGoal::Home;
    int32 LastTarget = INDEX_NONE;
    // What happened: orders placed, dollars spent on them, orders that broke a rule, and boxes put down.
    int32 Ordered = 0, Spent = 0, Overspent = 0, PutDowns = 0, OverLimit = 0, TookHeld = 0, Refused = 0;

    FRunnerView View() const { return FRunnerView{Desk, Stock, Vending, Parcels, Spots, Held, Shipments, Cart, AtShelf, AtComputer}; }
    int32 Drop(int32 Item)
    {
        for (int32 I = 0; I < Spots; ++I)
            if (Parcels[I].Item == INDEX_NONE)
            {
                Parcels[I].Item = Item;
                Parcels[I].Spot = FVector(-70, -575 - I, 0);
                return I;
            }
        return INDEX_NONE;
    }
    int32 AtDoor() const
    {
        int32 N = 0;
        for (const FParcel& P : Parcels) N += P.Item != INDEX_NONE;
        return N;
    }
    void Run(float Seconds)
    {
        for (float T = 0; T < Seconds; T += 1.f)
        {
            Clock += 1;
            for (int32 K = 0; K < Shipments.Num();)
            {
                if (Shipments[K].Arrives > Clock) { ++K; continue; }
                for (int32 Item : Shipments[K].Items) if (Drop(Item) == INDEX_NONE) ++OverLimit;
                Shipments.RemoveAt(K);
            }
            const FRunnerTask Task = Runner.Work(1.f, View(), Trip <= 0);
            if (Task.Job != ERunnerJob::None)
            {
                const int32 Spare = Desk.Spendable(), Cash = Desk.Books.Cash;
                if (Task.Job == ERunnerJob::PickUp && Task.Box == Held) ++TookHeld;
                if (!Runner.Do(Task, Desk, Stock, Vending, Parcels, FVector(45, -600, 0))) ++Refused;
                else if (Task.Job == ERunnerJob::Order)
                {
                    const int32 Cost = Cash - Desk.Books.Cash;
                    ++Ordered;
                    Spent += Cost;
                    Overspent += Cost != FStockRunner::CasePrice(Task.Item) || Cost > Spare;
                    FShipment Order;
                    Order.Items.Add(Task.Item);
                    Order.Arrives = Clock + 60;
                    Shipments.Add(Order);
                    OverLimit += View().Boxes(Task.Item) + (Task.Item < 3 ? Cart[Task.Item] : 0) > (Task.Item < 3 ? FSupplier::MaxPerProduct : FVending::MaxBoxes);
                }
                else if (Task.Job == ERunnerJob::PutDown) ++PutDowns;
            }
            if (Runner.Goal != LastGoal || Runner.Target != LastTarget)
            {
                LastGoal = Runner.Goal;
                LastTarget = Runner.Target;
                Trip = 8;
            }
            else Trip -= 1;
        }
    }
};

static void RunnerChecks()
{
    using R = FReception;
    Section("Stock runner");
    {
        // Hiring and wages, exactly as the clerk's.
        R Desk;
        FRoomTurnover Rooms[4];
        Desk.Books.Cash = 400;
        CHECK(FStockRunner::Wage == 30 && R::WageOf(Crew::Runner) == 30 && R::WageOf(Crew::Housekeeper) == 35 && R::WageOf(Crew::Clerk) == 45, "The runner is paid $30 a night");
        Desk.Employ(Crew::Housekeeper);
        CHECK(!FStockRunner::Offered(Desk), "The runner isn't offered until the rung below is on staff");
        Desk.Employ(Crew::Clerk);
        CHECK(!FStockRunner::Offered(Desk) && Desk.Employ(Crew::Handyman) && FStockRunner::Offered(Desk), "The handyman is the rung below the runner");
        Desk.Dismiss(Crew::Handyman);
        Desk.Worked = 1 << Crew::Housekeeper | 1 << Crew::Clerk;
        Desk.WagesDue = R::Wages(Desk.Worked);
        CHECK(Desk.Employ(Crew::Runner) && Desk.Payroll == 110 && Desk.WagesDue == 110 && Desk.Spendable() == 400 - R::NightlyCost - 110 &&
            Desk.Books.Cash == 400, "The runner can be hired, and today's wage is held back from spending");
        CHECK(!Desk.Employ(Crew::Runner) && Desk.Floor() == 70, "Nobody hires them twice, and the lowest room rate stays at $70 with all three");
        Desk.Dismiss(Crew::Runner);
        CHECK(Desk.Payroll == 80 && Desk.WagesDue == 110 && Desk.Employ(Crew::Runner) && Desk.WagesDue == 110, "Let go, today is still owed; hired back the same day, nothing more is");
        CHECK(Desk.CheckIn(0, Rooms[0]) && Desk.EndDay() && Desk.Books.DayTotal(1, ELedger::Wages) == -110 && Desk.Employs(Crew::Runner) && !Desk.WalkedOut,
            "The night pays all three");
        R Poor;
        Poor.Books.Cash = R::NightlyCost + 29;
        CHECK(!Poor.Employ(Crew::Runner) && !Poor.Payroll && (Poor.Books.Cash = R::NightlyCost + 30) && Poor.Employ(Crew::Runner) && Poor.Spendable() == 0, "Hiring needs the whole wage in spendable cash");
    }
    {
        // A till that can't pay: power and the housekeeper first, then the clerk, and the runner is owed on their own tab.
        R Desk;
        FRoomTurnover Rooms[4];
        Desk.Books.Cash = R::NightlyCost + 110;
        Desk.Employ(Crew::Housekeeper);
        Desk.Employ(Crew::Clerk);
        Desk.Employ(Crew::Runner);
        Desk.Buy(ELedger::Supplies, 20);
        CHECK(Desk.CheckIn(0, Rooms[0]) && Desk.EndDay() && Desk.Books.Cash == 0 && Desk.WalkedOut == 1 << Crew::Runner && Desk.Employs(Crew::Clerk) && Desk.RunnerBackPay == 20 &&
            Desk.BackPay == 0 && !Desk.OwedWages && !Desk.OwedPower, "$20 short, the clerk is paid and the runner takes $10, goes home and is owed $20");
        CHECK(Crew::Names(Desk.WalkedOut) == FString("stock runner") && Crew::Names(14) == FString("crew"), "The summary names the runner, or the crew when three went home");
        Desk.Books.Record(Desk.Day, ELedger::RoomPayment, 200);
        const int32 Cash = Desk.Books.Cash;
        CHECK(Desk.Employ(Crew::Runner) && Desk.Books.Cash == Cash - 20 && !Desk.RunnerBackPay && Desk.WagesDue == 110, "Hiring them back settles only the runner's back pay");
        // One cheap room a night with the whole crew: the lowest rate still leaves the motel its supplies.
        R Cheap;
        FRoomTurnover CR[4];
        Cheap.Books.Cash = R::NightlyCost + 110;
        Cheap.Employ(Crew::Housekeeper);
        Cheap.Employ(Crew::Clerk);
        Cheap.Employ(Crew::Runner);
        Cheap.Buy(ELedger::Supplies, 110);
        while (Cheap.SetRate(0, -1)) {}
        bool Solvent = true;
        for (int32 Night = 0; Night < 60; ++Night)
        {
            Cheap.Next = 2;
            Solvent &= Cheap.CheckIn(0, CR[0]) && Cheap.Stays[0].Rate >= 70 && Cheap.EndDay() && Cheap.Books.Cash >= 0;
            Solvent &= Cheap.Collect(0, CR[0]) && Cheap.Budget(ELedger::Supplies) >= R::RoomSupplies && !Cheap.OwedPower && !Cheap.OwedWages;
            // A quarter of a case of each, as the floor counts it.
            Solvent &= Cheap.Buy(ELedger::Supplies, R::RoomSupplies);
            CleanAndInspect(CR[0]);
            if (Night == 0)
                CHECK(Cheap.WalkedOut == (1 << Crew::Clerk | 1 << Crew::Runner) && Cheap.BackPay == 45 && Cheap.RunnerBackPay == 30 && Cheap.Employs(Crew::Housekeeper),
                    "With no money for them the clerk and runner both go home, each owed their own day");
        }
        CHECK(Solvent && Cheap.Books.Cash > 0 && Cheap.BackPay == 45 && Cheap.RunnerBackPay == 30, "One $70 room a night then stays solvent for 60 nights, and back pay never leaves the till by itself");
    }
    {
        // The ordering rule.
        FRunnerWorld W;
        W.Desk.Books.Cash = 500;
        W.Run(30);
        CHECK(!W.Ordered && W.Runner.State == ERunnerState::Off, "Nobody orders or carries anything until a runner is hired");
        W.Runner.Hire();
        W.Run(30);
        CHECK(!W.Ordered && W.Stock.Rack[1] == 4 && W.Stock.Cases[1] == 1 && W.Stock.Rack[2] == 4 && W.Runner.State == ERunnerState::Idle,
            "With enough in stock nothing is ordered; low shelves are topped up from their cartons");
        W.Stock.Rack[2] = 4;
        W.Stock.Cases[2] = 0;
        W.Run(5);
        CHECK(W.Ordered == 1 && W.Spent == 16 && W.View().Boxes(2) == 1 && W.Desk.Books.Total(ELedger::Supplies) == -16, "Down to four sets of towels, the runner phones in one case at the store's price");
        W.Run(30);
        CHECK(W.Ordered == 1, "A case on the way counts, so it is not ordered twice");
        W.Run(80);
        CHECK(W.AtDoor() == 0 && W.Stock.Rack[2] == 4 && W.Stock.Cases[2] == 4 && W.Desk.BoxesRun == 1 && W.Runner.Moved == 1 && W.Runner.Carry == INDEX_NONE,
            "The delivered box is carried in and slotted as the towel carton");
        W.Runner.Orders = false;
        W.Stock.Rack[0] = 1;
        W.Stock.Cases[0] = 0;
        W.Run(30);
        CHECK(W.Ordered == 1 && W.Runner.Hold == ERunnerHold::OrdersOff && W.Runner.NeedsOwner() && W.Runner.Status(W.View()) == FString("Sheets low  /  Orders switched off"),
            "Switched off, nothing is ordered and the RUNNER line says so");
        W.Drop(0);
        W.Run(40);
        CHECK(W.Stock.Rack[0] == 4 && W.Stock.Cases[0] == 1 && !W.AtDoor(), "Boxes the owner orders are still carried in");
        W.Runner.Orders = true;
        W.Stock.Rack[0] = 0;
        W.Stock.Cases[0] = 0;
        W.AtComputer = true;
        W.Run(30);
        CHECK(W.Ordered == 1 && W.Runner.Hold == ERunnerHold::AtComputer, "The runner doesn't order while the owner is at the computer");
        W.AtComputer = false;
        W.Desk.Report = 1;
        W.Run(30);
        CHECK(W.Ordered == 1 && W.Runner.Hold == ERunnerHold::DayNotStarted, "Nor before the owner has started the day");
        W.Desk.Report = 0;
        W.Cart[0] = 4;
        W.Run(30);
        CHECK(W.Ordered == 1 && W.Runner.Hold == ERunnerHold::Cart && W.Runner.NeedsOwner(), "A cart already holding four cases of sheets blocks a fifth, and the line says so");
        W.Cart[0] = 3;
        W.Run(5);
        CHECK(W.Ordered == 2 && W.View().Boxes(0) + W.Cart[0] == FSupplier::MaxPerProduct && !W.OverLimit, "Placing the cart afterwards still can't pass the store's limit");
    }
    {
        // Money kept back is never touched, even with nobody staying, when the owner's own orders may use it.
        FRunnerWorld W;
        W.Desk.Books.Cash = R::NightlyCost + 30 + 19;
        W.Desk.Employ(Crew::Runner);
        W.Runner.Hire();
        for (int32 I = 0; I < 3; ++I) W.Stock.Rack[I] = W.Stock.Cases[I] = 0;
        W.Stock.Rack[1] = W.Stock.Rack[2] = 1;
        CHECK(W.Desk.Budget(ELedger::Supplies) == 69 && W.Desk.Spendable() == 19, "An empty motel's owner may spend the night's money on supplies");
        W.Run(60);
        CHECK(!W.Ordered && W.Desk.Books.Cash == 69 && W.Runner.Hold == ERunnerHold::Money && W.Runner.Status(W.View()) == FString("Sheets low  /  $20, and $19 to spend"),
            "The runner won't: a dollar short, they wait and say what is missing");
        W.Desk.Books.Record(1, ELedger::RoomPayment, 1);
        W.Run(5);
        CHECK(W.Ordered == 1 && W.Desk.Books.Cash == 50 && W.Desk.Spendable() == 0, "With the exact price to spend, the emptiest product is ordered first");
    }
    {
        // The drinks machine.
        FRunnerWorld W;
        W.Desk.Books.Cash = 500;
        W.Runner.Hire();
        W.Run(40);
        CHECK(!W.Ordered, "No drinks are ordered without a machine");
        W.Vending.Owned = 1 << Machine::Vending;
        W.Vending.Stock = 13;
        W.Run(40);
        CHECK(!W.Ordered, "Thirteen cans left: a case wouldn't fit, so none is ordered");
        W.Vending.Stock = 12;
        W.Run(120);
        CHECK(W.Ordered == 1 && W.Spent == 12 && W.Vending.Stock == 24 && !W.AtDoor(), "At twelve a case is ordered, fetched and loaded");
        const int32 Box = W.Drop(FVending::BoxItem);
        W.Run(60);
        CHECK(W.Parcels[Box].Item == FVending::BoxItem && W.Vending.Stock == 24 && W.Runner.Hold == ERunnerHold::MachineFull && !W.Runner.NeedsOwner() &&
            W.Runner.Status(W.View()) == FString("Cans wait  /  24 still in the machine"), "A case that doesn't fit is left at the door, and the line says why");
        W.Parcels[Box] = FParcel{};
        W.Vending.Stock = 0;
        W.Desk.Books.Cash = R::NightlyCost + FStockRunner::KeptForSupplies + 11;
        W.Run(60);
        CHECK(W.Ordered == 1 && W.Runner.Hold == ERunnerHold::Money && W.Runner.HoldItem == FVending::BoxItem && !W.Runner.NeedsOwner(), "Cans wait while buying them would leave less than a case of each supply");
        W.Desk.Books.Cash += 1;
        W.Run(6);
        CHECK(W.Ordered == 2 && W.Desk.Spendable() == FStockRunner::KeptForSupplies, "With a case of each supply left over, cans are ordered");
        W.Stock.Rack[0] = W.Stock.Cases[0] = 0;
        W.Vending.Stock = 0;
        W.Shipments.Empty();
        W.Run(6);
        CHECK(W.View().Boxes(0) == 1 && !W.View().Boxes(FVending::BoxItem), "Sheets come before cans when both are low");
    }
    {
        // Boxes: never the owner's, never one with nowhere to go, and never lost.
        FRunnerWorld W;
        W.Desk.Books.Cash = 500;
        W.Runner.Orders = false;
        W.Runner.Hire();
        W.Stock.Rack[0] = W.Stock.Cases[0] = 0;
        const int32 Mine = W.Drop(0);
        W.Held = Mine;
        W.Run(60);
        CHECK(!W.TookHeld && W.Runner.Carry == INDEX_NONE && W.Parcels[Mine].Item == 0 && W.Stock.Cases[0] == 0, "The runner never takes a box the owner is carrying");
        W.Held = INDEX_NONE;
        W.Run(4);
        CHECK(W.Runner.State == ERunnerState::Fetching && W.Runner.Bringing(W.Parcels) == 0, "Put down, it is the runner's next job");
        W.Held = Mine;
        W.Run(1);
        CHECK(W.Runner.State != ERunnerState::Fetching && W.Runner.Carry == INDEX_NONE, "If the owner picks it up first, the runner lets it go");
        W.Held = INDEX_NONE;
        const FVector From = W.Parcels[Mine].Spot;
        for (int32 T = 0; T < 40 && W.Runner.Carry == INDEX_NONE; ++T) W.Run(1);
        CHECK(W.Runner.Carry == Mine && W.Parcels[Mine].Item == 0 && W.Parcels[Mine].Spot == From, "A carried box keeps its place in the list and the spot it came from");
        // The owner is at the shelf: wait out of the way.
        W.AtShelf = true;
        W.Run(60);
        CHECK(W.Runner.Carry == Mine && W.Stock.Cases[0] == 0 && W.Runner.Goal == ERunnerGoal::Home && W.Runner.Hold == ERunnerHold::AtShelf, "While the owner is busy at the shelf the runner waits with the box");
        // The owner fills the space first: the box is put down, not lost, and other boxes still move.
        W.Stock.Rack[0] = W.Stock.Cases[0] = 4;
        W.AtShelf = false;
        W.Run(20);
        CHECK(W.PutDowns == 1 && W.Runner.Carry == INDEX_NONE && W.Parcels[Mine].Item == 0 && W.Runner.Hold == ERunnerHold::CartonFull, "A box that no longer fits is put down in the lobby");
        W.Stock.Rack[2] = 1;
        W.Stock.Cases[2] = 0;
        W.Drop(2);
        W.Run(40);
        CHECK(W.Stock.Rack[2] == 4 && W.Stock.Cases[2] == 1 && W.AtDoor() == 1, "Meanwhile the towels are shelved");
        W.Stock.Rack[0] = 3;
        W.Stock.Cases[0] = 1;
        W.Run(40);
        CHECK(W.Stock.Rack[0] == 4 && W.Stock.Cases[0] == 4 && !W.AtDoor(), "Once the last of the carton fits on the shelf, the waiting box goes in");
        // Let go mid-carry: the box is back where it was picked up.
        W.Stock.Rack[1] = W.Stock.Cases[1] = 0;
        const int32 Last = W.Drop(1);
        for (int32 T = 0; T < 40 && W.Runner.Carry == INDEX_NONE; ++T) W.Run(1);
        CHECK(W.Runner.Carry == Last, "The cleaner box is in hand");
        W.Runner.LetGo();
        CHECK(W.Runner.Carry == INDEX_NONE && W.Parcels[Last].Item == 1 && W.Stock.Cases[1] == 0, "Letting the runner go mid-carry leaves the box where it came from");
        CHECK(!W.Refused, "Every job the runner starts can be finished");
    }
    {
        // The victory lap: one day in six, never early, never with a supply out, and it always ends.
        FStockRunner Runner;
        Runner.Hire();
        int32 Laps = 0;
        bool Early = false;
        for (int32 Day = 0; Day < 600; ++Day)
        {
            Runner.NewDay();
            Laps += Runner.LapDay;
            Early |= Runner.LapDay && Day < 2;
        }
        CHECK(!Early && Laps >= 99 && Laps <= 100, "A victory lap comes one day in six, never on the first two mornings");
        FRunnerWorld W;
        W.Desk.Books.Cash = 500;
        W.Runner.Orders = false;
        W.Runner.Hire();
        W.Runner.LapDay = true;
        W.Stock.Rack[0] = W.Stock.Cases[0] = 0;
        W.Stock.Rack[1] = W.Stock.Cases[1] = 0;
        W.Drop(0);
        for (int32 T = 0; T < 60 && !W.Runner.Moved; ++T) W.Run(1);
        CHECK(W.Runner.Moved == 1 && !W.Runner.OnLap && !W.Runner.Lapped, "No lap while another supply has run out");
        W.Drop(1);
        for (int32 T = 0; T < 60 && W.Runner.Moved < 2; ++T) W.Run(1);
        CHECK(W.Runner.OnLap && W.Runner.Lapped && W.Runner.Carry == INDEX_NONE, "The next box shelved sets off the lap, empty-handed");
        W.Run(20);
        CHECK(!W.Runner.OnLap && W.Runner.State != ERunnerState::Lapping, "The lap ends and the runner is back at work");
        W.Stock.Rack[0] = 0;
        W.Stock.Cases[0] = 0;
        W.Drop(0);
        W.Run(60);
        CHECK(W.Runner.Moved == 3 && !W.Runner.OnLap, "One lap a day at most");
    }
    {
        // Saving. The box in the runner's hands is in the list of boxes, as MotelSite saves it.
        FRunnerWorld W;
        W.Desk.Books.Cash = 300;
        W.Desk.Employ(Crew::Clerk);
        W.Desk.Employ(Crew::Runner);
        W.Runner.Hire();
        W.Stock.Rack[0] = W.Stock.Cases[0] = 0;
        W.Drop(0);
        for (int32 T = 0; T < 60 && W.Runner.Carry == INDEX_NONE; ++T) W.Run(1);
        FMotelSnapshot Before;
        Before.Desk = W.Desk;
        Before.Desk.RunnerBackPay = 12;
        Before.Desk.BoxesRun = 2;
        Before.Desk.BoxesRunClosed = 3;
        Before.Runner = W.Runner;
        Before.Runner.Orders = false;
        Before.Runner.LapDay = Before.Runner.Lapped = true;
        Before.Runner.Days = 9;
        Before.Runner.Slot = 4;
        Before.Runner.Moved = 21;
        Before.Runner.Seed = 0xABCD1234u;
        for (const FParcel& P : W.Parcels)
            if (P.Item != INDEX_NONE) Before.Boxes.Add({P.Item, int32(P.Spot.X), int32(P.Spot.Y), int32(P.Yaw), int32(P.Spot.Z)});
        FMotelSnapshot After;
        CHECK(W.Runner.Carry != INDEX_NONE && After.Read(Before.Write()) && After.Boxes.Num() == 1 && After.Boxes[0].Item == 0 && After.Boxes[0].X == -70, "A box in the runner's hands is saved at the spot it came from");
        CHECK(After.Desk.Employs(Crew::Runner) && After.Desk.WagesDue == 75 && After.Desk.RunnerBackPay == 12 && After.Desk.BoxesRun == 2 && After.Desk.BoxesRunClosed == 3 &&
            !After.Runner.Orders && After.Runner.LapDay && After.Runner.Lapped && After.Runner.Days == 9 && After.Runner.Slot == 4 && After.Runner.Moved == 21 &&
            After.Runner.Seed == 0xABCD1234u && After.Runner.Carry == INDEX_NONE, "A save keeps the runner's job, wages, order switch and day");
        CHECK(After.Read(TEXT("version=1\nday=4\nhired=1\npayroll=35\ncrew=3\nworked=3\n")) && !After.Desk.Employs(Crew::Runner) && After.Desk.Employs(Crew::Clerk) && After.Desk.WagesDue == 80 &&
            !After.Desk.RunnerBackPay && After.Runner.Orders && !After.Runner.Hired(), "An older save loads with its crew, no runner and orders ready to be on");
    }
    {
        FSupplier Shop;
        Shop.StaffPage = true;
        const double Row1 = FSupplier::UpgradeTop, Row2 = Row1 + FSupplier::UpgradeStep;
        CHECK(Shop.Button({FSupplier::RunnerTabX, FSupplier::RunnerTabY}) == FSupplier::RunnerTab && Shop.Button({FSupplier::BuyX, Row1}) == FSupplier::StaffButton &&
            Shop.Button({FSupplier::BuyX, Row2}) == FSupplier::ClerkButton && Shop.Button({FSupplier::StaffTabX, FSupplier::TabY}) == FSupplier::StaffTab, "The Staff page's first sheet keeps its buttons and gains one to the runner's");
        Shop.RunnerPage = true;
        CHECK(Shop.Button({FSupplier::RunnerTabX, FSupplier::RunnerTabY}) == FSupplier::RunnerTab && Shop.Button({FSupplier::BuyX, Row1}) == FSupplier::RunnerButton &&
            Shop.Button({FSupplier::BuyX, Row2}) == FSupplier::RunnerOrders && Shop.Button({0, Row1}) == INDEX_NONE, "The runner's sheet has hire and order buttons");
    }
    {
        // The RUNNER line has room for about 38 letters.
        FRunnerWorld W;
        W.Vending.Owned = 1 << Machine::Vending;
        W.Desk.Books.Cash = 60;
        int32 Longest = 0;
        for (int32 State = 0; State <= int32(ERunnerState::Waiting); ++State)
            for (int32 Hold = 0; Hold <= int32(ERunnerHold::DayNotStarted); ++Hold)
                for (int32 Item = 0; Item <= FVending::BoxItem; ++Item)
                {
                    W.Runner.State = ERunnerState(State);
                    W.Runner.Hold = ERunnerHold(Hold);
                    W.Runner.HoldItem = W.Runner.Phoning = Item;
                    { const FString T = W.Runner.Status(W.View()); if (T.Len() > 38) std::printf("%s\n", *T); Longest = FMath::Max(Longest, T.Len()); }
                }
        CHECK(Longest <= 38, "Every line about the runner fits its panel");
    }
    {
        // Long runs: an owner who only cleans, sells and lets the runner do all the ordering they will, across
        // good and bad reputations, rates and machines, with the whole crew hired whenever it can be afforded.
        unsigned Seed = 97531;
        auto Roll = [&](int32 N) { Seed = Seed * 1103515245u + 12345u; return int32((Seed >> 16) % unsigned(N)); };
        int32 Stuck = 0, Negative = 0, Nights = 0, Walked = 0, Rehired = 0, Overspent = 0, OverLimit = 0, Refused = 0, Ordered = 0, Lost = 0, KeptSpent = 0;
        for (int32 Run = 0; Run < 160; ++Run)
        {
            FRunnerWorld W;
            FRoomTurnover Rooms[4];
            for (int32 I = 0; I < 3; ++I) { W.Stock.Rack[I] = Roll(5); W.Stock.Cases[I] = Roll(5); }
            if (Run % 3 == 0) W.Vending.Owned = 1 << Machine::Vending;
            if (Run % 2) for (int32 I = 0; I < R::ReviewWindow; ++I) W.Desk.Receipts.Add({0, 0, 65, 1, 1});
            // Half the owners never order by hand unless the motel would otherwise stand still.
            const bool Lazy = Run % 4 < 2;
            const int32 MostRooms = 1 + Roll(4);
            W.Desk.Employ(Crew::Housekeeper);
            for (int32 Night = 0; Night < 200; ++Night)
            {
                W.Desk.Report = 0;
                while (W.Desk.Due() != INDEX_NONE) { const int32 I = W.Desk.Due(); W.Desk.Collect(I, Rooms[I]); }
                if (Night % 5 == 0)
                {
                    W.Desk.Employ(Crew::Clerk);
                    W.Desk.Employ(Crew::Handyman);
                    if (FStockRunner::Offered(W.Desk) && W.Desk.Employ(Crew::Runner)) { W.Runner.Hire(); ++Rehired; }
                }
                if (Run % 5 == 4) for (int32 I = 0; I < 4; ++I) W.Desk.SetRate(I, Roll(3) - 1);
                W.Run(float(Roll(200)));
                auto Clean = [&]()
                {
                    for (FRoomTurnover& Room : Rooms)
                    {
                        if (Room.State() != ERoomState::Dirty) continue;
                        bool All = true;
                        for (int32 P = 0; P < 3; ++P) All &= FHousekeeper::InStock(W.Stock, P);
                        if (!All) return;
                        for (int32 P = 0; P < 3; ++P) FHousekeeper::Take(W.Stock, P);
                        CleanAndInspect(Room);
                    }
                };
                auto AnyReady = [&]() { bool Any = false; for (const FRoomTurnover& Room : Rooms) Any |= Room.Available(); return Any; };
                Clean();
                // The owner steps in by hand, as the store allows, when they like to or when no room is ready.
                for (int32 P = 0; P < 3; ++P)
                {
                    if ((Lazy && AnyReady()) || W.View().Units(P)) continue;
                    if (W.Desk.Buy(ELedger::Supplies, FSupplier::Price(P)))
                    {
                        FShipment Order;
                        Order.Items.Add(P);
                        Order.Arrives = W.Clock + 60;
                        W.Shipments.Add(Order);
                    }
                }
                W.Run(150);
                // Without a runner on staff the owner carries the boxes.
                for (int32 I = 0; I < FRunnerWorld::Spots; ++I)
                {
                    const int32 Item = W.Parcels[I].Item;
                    if (W.Runner.Hired() || Item == INDEX_NONE) continue;
                    if (Item == FVending::BoxItem) { if (W.Vending.Load()) W.Parcels[I] = FParcel{}; }
                    else if (!W.Stock.Cases[Item]) { W.Stock.Cases[Item] = 4; W.Parcels[I] = FParcel{}; }
                }
                Clean();
                for (int32 Tries = 0; Tries < 40 && W.Desk.Customer() != INDEX_NONE && W.Desk.Staying() < MostRooms; ++Tries)
                {
                    int32 Pick = INDEX_NONE;
                    for (int32 I = 0; I < 4; ++I) if (Rooms[I].Available() && !W.Desk.TooDear(I)) Pick = I;
                    if (Pick != INDEX_NONE) { W.Desk.CheckIn(Pick, Rooms[Pick]); continue; }
                    bool Lowered = false;
                    for (int32 I = 0; I < 4; ++I) if (Rooms[I].Available()) Lowered |= W.Desk.SetRate(I, -1);
                    if (!Lowered) break;
                }
                if (!W.Desk.Staying()) { ++Stuck; break; }
                W.Run(float(Roll(120)));
                Negative += W.Desk.Books.Cash < 0;
                // Boxes paid for are somewhere: at the door, in hand, on the way or put away.
                Lost += W.Runner.Carry != INDEX_NONE && W.Parcels[W.Runner.Carry].Item == INDEX_NONE;
                const int32 Kept = R::NightlyCost + W.Desk.WagesDue;
                const int32 Cash = W.Desk.Books.Cash, OrderedBefore = W.Ordered;
                W.Run(30);
                KeptSpent += W.Ordered > OrderedBefore && W.Desk.Books.Cash < FMath::Min(Cash, Kept);
                W.Vending.CloseNight(W.Desk);
                Negative += W.Desk.Books.Cash < 0;
                if ((W.Desk.WalkedOut >> Crew::Runner) & 1) { W.Runner.LetGo(); ++Walked; }
                W.Runner.NewDay();
                ++Nights;
            }
            Overspent += W.Overspent;
            OverLimit += W.OverLimit;
            Refused += W.Refused;
            Ordered += W.Ordered;
        }
        CHECK(Stuck == 0 && Negative == 0 && Nights == 160 * 200, "With a runner ordering for them, no owner gets stuck and cash never drops below zero");
        CHECK(Ordered > 1000 && Overspent == 0 && KeptSpent == 0, "Automatic orders never spend a dollar kept for power, water and wages");
        CHECK(OverLimit == 0 && Refused == 0 && Lost == 0, "They never pass the store's box limits, and no box or job is ever lost");
        std::printf("        (%d nights played, %d stuck, %d below zero, %d automatic orders, runner hired %d times and sent home %d)\n", Nights, Stuck, Negative, Ordered, Rehired, Walked);
    }
    {
        // A busy motel pays for the crew and never runs out while the runner orders.
        FRunnerWorld W;
        FRoomTurnover Rooms[4];
        W.Desk.Books.Cash = 400;
        W.Vending.Owned = 1 << Machine::Vending;
        for (int32 Job : {Crew::Housekeeper, Crew::Clerk, Crew::Runner}) W.Desk.Employ(Job);
        W.Runner.Hire();
        bool Kept = true;
        int32 Short = 0;
        for (int32 Night = 0; Night < 60; ++Night)
        {
            W.Desk.Report = 0;
            while (W.Desk.Due() != INDEX_NONE) { const int32 I = W.Desk.Due(); W.Desk.Collect(I, Rooms[I]); }
            for (FRoomTurnover& Room : Rooms)
            {
                if (Room.State() != ERoomState::Dirty) continue;
                W.Run(40);
                for (int32 P = 0; P < 3; ++P) Short += !FHousekeeper::Take(W.Stock, P);
                CleanAndInspect(Room);
            }
            for (int32 I = 0; I < 4 && W.Desk.Customer() != INDEX_NONE; ++I)
                if (Rooms[I].Available() && !W.Desk.TooDear(I)) W.Desk.CheckIn(I, Rooms[I]);
            W.Run(200);
            Kept &= W.Vending.CloseNight(W.Desk) && !W.Desk.WalkedOut && !W.Desk.OwedWages;
            W.Runner.NewDay();
        }
        CHECK(Kept && !Short && W.Desk.Books.Cash > 1000, "A full motel pays all three, never runs out of a supply in 60 nights and still gets richer");
        std::printf("        (60 nights with the runner: $%d in the till, %d cases ordered, %d boxes put away)\n", W.Desk.Books.Cash, W.Ordered, W.Runner.Moved);
    }
}
