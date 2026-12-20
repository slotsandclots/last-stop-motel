// Cloud logic checks for Last Stop Motel.
//
// These compile the game's own engine-free headers against the stand-ins in Stubs/ and check the
// rules that decide money, rooms, guests, supplies and upgrades. run.sh builds and runs this file;
// GitHub runs it on every pull request (.github/workflows/logic-checks.yml).
//
// To add a check: write CHECK(condition, "what should be true, in plain words") in a section below.
// The in-game playtest ("Play Demo.cmd" -check on the PC) still covers walking, aiming, the HUD
// and anything else that needs Unreal.
#include "Ledger.h"
#include "Housekeeping.h"
#include "Reception.h"
#include "Upgrades.h"
#include "Supplier.h"
#include "HandWork.h"
#include "Machines.h"
#include "SaveState.h"

// The real guest table, copied out of Reception.cpp by run.sh.
#include "GuestProfiles.inl"

#include <cstdio>

static int Passed = 0;
static int Failed = 0;

#define CHECK(Condition, Description) Check((Condition), (Description), __LINE__)

static void Check(bool Ok, const char* Description, int Line)
{
    if (Ok)
    {
        ++Passed;
        std::printf("  ok    %s\n", Description);
    }
    else
    {
        ++Failed;
        std::printf("  FAIL  %s  (LogicChecks.cpp line %d)\n", Description, Line);
    }
}

static void Section(const char* Name) { std::printf("\n%s\n", Name); }

static void CleanAndInspect(FRoomTurnover& Room)
{
    for (uint8 Task : {Chore::Trash, Chore::Bed, Chore::Sink, Chore::Towels})
        if (Room.Needs(Task)) Room.Complete(Task);
    Room.Inspect();
}

static void LedgerChecks()
{
    Section("Cash ledger");
    FLedger Till;
    CHECK(Till.Cash == 150 && FLedger::StartingCash == 150 && Till.Entries.IsEmpty(), "The motel opens with $150 and an empty ledger");
    CHECK(!Till.Spend(1, ELedger::Supplies, 0) && !Till.Spend(1, ELedger::Supplies, -5) && Till.Entries.IsEmpty(),
        "Zero or negative purchases are refused");
    CHECK(!Till.Spend(1, ELedger::Supplies, Till.Cash + 1) && Till.Cash == 150 && Till.Entries.IsEmpty(),
        "A purchase bigger than the cash is refused and records nothing");
    CHECK(Till.Spend(1, ELedger::Supplies, 40) && Till.Cash == 110 && Till.Entries.Num() == 1,
        "A purchase is paid once and recorded once");
    Till.Record(2, ELedger::RoomPayment, 75);
    Till.Record(2, ELedger::Operating, -20);
    Till.Record(3, ELedger::RoomPayment, 80);
    CHECK(Till.Total(ELedger::RoomPayment) == 155 && Till.Total(ELedger::Supplies) == -40 && Till.Total(ELedger::Operating) == -20,
        "Totals add up each kind of entry");
    CHECK(Till.DayTotal(2, ELedger::RoomPayment) == 75 && Till.DayTotal(3, ELedger::RoomPayment) == 80 && Till.DayTotal(1, ELedger::RoomPayment) == 0,
        "Day totals only count that day");
    CHECK(Till.Opening(1) == 150 && Till.Closing(1) == 110 && Till.Opening(2) == 110 && Till.Closing(2) == 165 &&
        Till.Closing(3) == Till.Cash && Till.Cash == 245,
        "Opening and closing balances chain from day to day and end at the cash on hand");
}

static void RoomChecks()
{
    Section("Room turnover");
    FRoomTurnover Room;
    CHECK(Room.Available() && Room.State() == ERoomState::Ready, "A new room starts ready");
    CHECK(!Room.Checkout(Chore::Full) && Room.Occupy() && !Room.Occupy(), "Only a ready room can take a guest, and only one");
    CHECK(!Room.Checkout(Chore::Full | Chore::Computer) && Room.State() == ERoomState::Occupied,
        "Checkout refuses chores that are not room chores");
    CHECK(Room.Checkout(Chore::Light) && Room.State() == ERoomState::Dirty && !Room.Needs(Chore::Trash) && Room.Needs(Chore::Bed),
        "Checkout leaves exactly the guest's chores");
    CHECK(!Room.Complete(Chore::Trash) && !Room.Inspect() && !Room.Occupy(), "A dirty room can't skip chores, pass inspection early or take a guest");
    CHECK(Room.Complete(Chore::Bed) && !Room.Complete(Chore::Bed) && Room.Complete(Chore::Sink) && Room.Complete(Chore::Towels),
        "Each chore is done once");
    CHECK(Room.CanInspect() && Room.Inspect() && Room.Available() && !Room.Inspect(), "A finished room passes inspection once and is ready again");
}

static void SupplyChecks()
{
    Section("Supplies");
    FSupplyBag Bag;
    CHECK(Bag.Capacity == 2 && !Bag.Full(), "The bag holds 2 of each product and starts empty");
    Bag.Sheets = Bag.Cleaner = Bag.Towels = 2;
    CHECK(Bag.Full() && Bag.Item(0) == 2 && &Bag.Item(2) == &Bag.Towels, "A bag with 2 of each is full");
    FRoomTurnover Room;
    Room.Occupy();
    Room.Checkout(Chore::Full);
    CHECK(!Bag.ShortFor(Room), "A full bag has what a dirty room needs");
    Bag.Cleaner = 0;
    CHECK(Bag.ShortFor(Room), "No cleaner means the vanity can't be done");
    Room.Complete(Chore::Sink);
    CHECK(!Bag.ShortFor(Room), "Once the vanity is done, cleaner isn't needed");

    bool Safe = true;
    for (int32 From = 0; From <= 4; ++From)
        for (int32 To = 0; To <= 4; ++To)
            for (int32 Asked = -1; Asked <= 6; ++Asked)
            {
                int32 A = From, B = To;
                const int32 Moved = FSupplyStock::Transfer(A, B, FSupplyStock::Limit, Asked);
                Safe &= Moved >= 0 && A >= 0 && B <= FSupplyStock::Limit && A + B == From + To && Moved <= FMath::Max(0, Asked);
            }
    CHECK(Safe, "Moving stock never goes below zero, overfills a shelf, or loses units");
    FSupplyStock Stock;
    CHECK(Stock.Rack[0] <= FSupplyStock::Limit && Stock.Rack[1] <= FSupplyStock::Limit && Stock.Rack[2] <= FSupplyStock::Limit,
        "The starting shelves fit their limit");
}

static void GuestChecks()
{
    Section("Guests and rates");
    bool Valid = true;
    for (int32 I = 0; I < FReception::Count; ++I)
    {
        const FTraveler& G = FReception::Profile(I);
        Valid &= G.Name && *G.Name && G.Request && *G.Request && G.Budget >= FReception::Rate(0) &&
            G.Turnover != 0 && (G.Turnover & ~Chore::Full) == 0;
    }
    CHECK(Valid, "Every guest has a name, a request, a budget that fits the cheapest room and real chores");
    CHECK(FReception::Rate(0) == 65 && FReception::Rate(1) == 70 && FReception::Rate(2) == 75 && FReception::Rate(3) == 80,
        "Rooms 101 to 104 cost $65, $70, $75 and $80");
}

static void DeskChecks()
{
    Section("Front desk");
    FReception Book;
    FRoomTurnover Rooms[4];
    CHECK(!Book.CheckIn(-1, Rooms[0]) && !Book.CheckIn(4, Rooms[0]), "Only rooms 101 to 104 can be sold");
    for (int32 I = 3; I >= 0; --I) Book.CheckIn(I, Rooms[I]);
    CHECK(Book.Staying() == 4 && Book.Customer() == INDEX_NONE && !Book.Collect(0, Rooms[0]),
        "No vacancy at capacity and no bills before morning");
    bool Distinct = true;
    for (int32 I = 0; I < 4; ++I)
        for (int32 J = I + 1; J < 4; ++J) Distinct &= Book.Stays[I].Visitor != Book.Stays[J].Visitor;
    CHECK(Distinct, "The same guest is never in two rooms");
    CHECK(Book.EndDay() && Book.Day == 2 && Book.Report == 1 && Book.Sold(1) == 4 && Book.Owed() == 290 &&
        Book.Books.Cash == FLedger::StartingCash - FReception::NightlyCost && !Book.EndDay(),
        "Ending a day charges running costs once and waits for checkouts");
    CHECK(!Book.CheckIn(0, Rooms[0]), "Nobody checks in while a bill is due");
    for (int32 I = 0; I < 4; ++I) Book.Collect(I, Rooms[I]);
    CHECK(Book.Staying() == 0 && Book.Customer() >= 0 && Book.Revenue() == 290 && Book.Receipts.Num() == 4 &&
        !Book.Collect(0, Rooms[0]), "A full house checks out exactly once");
    CHECK(Book.Receipts[0].Stars == 4 && Book.Receipts[1].Stars == 5 && Book.Receipts[3].Stars == 4,
        "Guest reviews reflect quiet and budget preferences");
    CHECK(Rooms[0].State() == ERoomState::Dirty && Rooms[3].State() == ERoomState::Dirty, "Checkout leaves rooms dirty");
    CHECK(!Book.EndDay(), "A night can't end with nobody staying");

    FReception Low;
    FRoomTurnover LowRooms[4];
    Low.CheckIn(0, LowRooms[0]);
    const int32 Most = Low.Books.Cash - FReception::NightlyCost;
    CHECK(Low.Spendable() == Most && !Low.Buy(ELedger::Supplies, Most + 1) && Low.Books.Entries.IsEmpty() &&
        Low.Buy(ELedger::Supplies, Most) && Low.Spendable() == 0 && !Low.Buy(ELedger::Supplies, 1),
        "Purchases leave tonight's power and water in the till");
    CHECK(Low.EndDay() && Low.Books.Cash == 0 && Low.Books.Closing(1) == 0, "Ending a night never takes cash below zero");
    CHECK(Low.Collect(0, LowRooms[0]) && Low.Books.Cash == FReception::Rate(0) && Low.Spendable() > 0,
        "The morning bill brings back money to spend");

    using R = FReception;
    bool Buttons = true;
    for (int32 I = 0; I < 4; ++I) Buttons &= R::Button({R::PanelX, R::RowTop + I * R::RowStep}) == I;
    Buttons &= R::Button({R::PanelX, R::AcceptY}) == 4 && R::Button({R::PanelX, R::MorningY}) == 5;
    Buttons &= R::Button({R::PanelX + 300, R::AcceptY}) == INDEX_NONE;
    CHECK(Buttons, "Each desk button is where the screen draws it, and only there");
}

// Plays 40 days with simple choices and checks the books after every step.
static void SimulationChecks()
{
    Section("40-day simulation");
    FReception Desk;
    FRoomTurnover Rooms[4];
    FToolkit Kit;
    bool NeverNegative = true, Balanced = true, Chained = true, NoDouble = true, AlwaysEnds = true;
    int32 CheckIns = 0;
    auto Audit = [&]
    {
        int32 Sum = FLedger::StartingCash;
        for (const FLedgerEntry& E : Desk.Books.Entries) Sum += E.Amount;
        Balanced &= Sum == Desk.Books.Cash;
        NeverNegative &= Desk.Books.Cash >= 0;
        for (int32 I = 0; I < 4; ++I)
            for (int32 J = I + 1; J < 4; ++J)
                NoDouble &= Desk.Stays[I].Visitor == INDEX_NONE || Desk.Stays[I].Visitor != Desk.Stays[J].Visitor;
    };
    for (int32 Day = 1; Day <= 40; ++Day)
    {
        while (Desk.Due() != INDEX_NONE)
        {
            const int32 I = Desk.Due();
            if (!Desk.Collect(I, Rooms[I])) break;
            Audit();
        }
        for (FRoomTurnover& Room : Rooms)
            if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
        // Sell rooms on most days, but leave one empty now and then.
        for (int32 I = 0; I < 4; ++I)
            if ((Day + I) % 5 != 0 && Desk.CheckIn(I, Rooms[I])) { ++CheckIns; Audit(); }
        if (Desk.Spendable() >= 20) Desk.Buy(ELedger::Supplies, 20);
        for (int32 U = 0; U < FToolkit::Count; ++U) Kit.Buy(U, Desk);
        Audit();
        if (!Desk.Staying()) Desk.CheckIn(0, Rooms[0]) && ++CheckIns;
        AlwaysEnds &= Desk.EndDay();
        Audit();
    }
    for (int32 D = 1; D < Desk.Day; ++D) Chained &= Desk.Books.Closing(D) == Desk.Books.Opening(D + 1);
    bool SummaryAddsUp = true;
    for (int32 D = 1; D < Desk.Day; ++D)
        SummaryAddsUp &= Desk.Books.Closing(D) - Desk.Books.Opening(D) ==
            Desk.Books.DayTotal(D, ELedger::RoomPayment) + Desk.Books.DayTotal(D, ELedger::Supplies) +
            Desk.Books.DayTotal(D, ELedger::Operating) + Desk.Books.DayTotal(D, ELedger::Upgrades);
    CHECK(AlwaysEnds && Desk.Day == 41, "Every night can end when someone is staying");
    CHECK(NeverNegative, "Cash never goes below zero");
    CHECK(Balanced, "Cash always equals $150 plus every ledger entry");
    CHECK(Chained && Desk.Books.Closing(Desk.Day) == Desk.Books.Cash, "Each day opens with the last day's closing cash");
    CHECK(SummaryAddsUp, "Each day's summary rows add up to the change in cash");
    CHECK(NoDouble, "No guest is ever booked into two rooms");
    CHECK(Desk.Receipts.Num() + Desk.Staying() == CheckIns, "Every guest who checks in pays exactly once");
    CHECK(Kit.Has(Upgrade::Cloth) && Kit.Has(Upgrade::Cart) && Kit.Has(Upgrade::Express),
        "The motel earns enough to buy every upgrade");
}

static void UpgradeChecks()
{
    Section("Upgrades");
    FToolkit Kit;
    FReception Desk;
    CHECK(Kit.Buy(Upgrade::Cart, Desk) && Desk.Books.Cash == FLedger::StartingCash - FToolkit::Price(Upgrade::Cart) &&
        !Kit.Buy(Upgrade::Cart, Desk) && !Kit.Buy(Upgrade::Express, Desk) && !Kit.Buy(FToolkit::Count, Desk) && !Kit.Buy(-1, Desk) &&
        Desk.Books.Entries.Num() == 1 && Desk.Books.Total(ELedger::Upgrades) == -FToolkit::Price(Upgrade::Cart) &&
        Kit.Has(Upgrade::Cart) && !Kit.Has(Upgrade::Express),
        "Upgrades are paid once and need enough cash");
    FToolkit Spare;
    FReception Tight;
    Tight.Books.Cash = FToolkit::Price(Upgrade::Cloth) + FReception::NightlyCost - 1;
    const bool Refused = !Spare.Buy(Upgrade::Cloth, Tight) && Tight.Books.Entries.IsEmpty();
    ++Tight.Books.Cash;
    CHECK(Refused && Spare.Buy(Upgrade::Cloth, Tight) && Tight.Books.Cash == FReception::NightlyCost,
        "Upgrades leave tonight's power and water in the till");
    CHECK(Kit.BagCapacity() == FToolkit::CartCapacity && FToolkit().BagCapacity() == FSupplyBag::BaseCapacity &&
        Kit.WipeRadius(50.) == 50. && FMath::IsNearlyEqual(Kit.DeliveryWait(60.f), 60.f),
        "Only owned upgrades change the work");
    CHECK(FMath::IsNearlyEqual(Spare.WipeRadius(50.), 85.) && FMath::IsNearlyEqual(FToolkit{1 << Upgrade::Express}.DeliveryWait(60.f), 20., 1e-4),
        "The cloth wipes 1.7 times wider and express shipping takes a third of the time");
    bool Words = true;
    for (int32 I = 0; I < FToolkit::Count; ++I)
        Words &= *FToolkit::Title(I) && *FToolkit::Pitch(I) && *FToolkit::Effect(I) && *FToolkit::Ready(I) && FToolkit::Price(I) > 0;
    CHECK(Words, "Every upgrade has a name, a price and store text");
}

static void StoreChecks()
{
    Section("Supply store");
    FSupplier Shop;
    Shop.Cart[0] = 1; Shop.Cart[1] = 2; Shop.Cart[2] = 3;
    CHECK(Shop.Total() == 20 + 24 + 48 && Shop.Boxes() == 6, "The cart total is the case prices times the cases");
    bool Supplies = Shop.Button({FSupplier::OrderX, FSupplier::OrderY}) == 6;
    for (int32 I = 0; I < FSupplier::Products; ++I)
    {
        const double Y = FSupplier::RowTop + I * FSupplier::RowStep;
        Supplies &= Shop.Button({FSupplier::MinusX, Y}) == I && Shop.Button({FSupplier::PlusX, Y}) == 3 + I;
    }
    CHECK(Supplies, "Each supplies page button is where the screen draws it");
    CHECK(Shop.Button({FSupplier::SuppliesTabX, FSupplier::TabY}) == FSupplier::SuppliesTab &&
        Shop.Button({FSupplier::UpgradesTabX, FSupplier::TabY}) == FSupplier::UpgradesTab,
        "Both page tabs work");
    Shop.UpgradesPage = true;
    bool Upgrades = Shop.Button({FSupplier::OrderX, FSupplier::OrderY}) == INDEX_NONE &&
        Shop.Button({FSupplier::PlusX, FSupplier::RowTop}) == INDEX_NONE;
    for (int32 I = 0; I < FToolkit::Count; ++I)
        Upgrades &= Shop.Button({FSupplier::BuyX, FSupplier::UpgradeTop + I * FSupplier::UpgradeStep}) == FSupplier::FirstUpgrade + I;
    CHECK(Upgrades, "On the upgrades page only the Buy buttons and tabs respond");
    CHECK(Shop.Button({FSupplier::UpgradesTabX, FSupplier::TabY}) == FSupplier::UpgradesTab, "Tabs still work on the upgrades page");
    FSupplier Front;
    bool Tabs = Front.Button({FSupplier::StaffTabX, FSupplier::TabY}) == FSupplier::StaffTab &&
        Front.Button({FSupplier::MachinesTabX, FSupplier::TabY}) == FSupplier::MachinesTab;
    const double Order[4] = {FSupplier::SuppliesTabX, FSupplier::UpgradesTabX, FSupplier::StaffTabX, FSupplier::MachinesTabX};
    for (int32 I = 0; I < 3; ++I) Tabs &= Order[I] + FSupplier::TabHalfWidth < Order[I + 1] - FSupplier::TabHalfWidth;
    CHECK(Tabs, "All four page tabs work and none overlap");
    Front.MachinesPage = true;
    const double PriceY = FSupplier::UpgradeTop + 2 * FSupplier::UpgradeStep;
    CHECK(Front.Button({FSupplier::BuyX, FSupplier::UpgradeTop}) == FSupplier::FirstMachine &&
        Front.Button({FSupplier::BuyX, FSupplier::UpgradeTop + FSupplier::UpgradeStep}) == FSupplier::FirstMachine + 1 &&
        Front.Button({FSupplier::BuyX - FSupplier::PriceStep, PriceY}) == FSupplier::PriceDown &&
        Front.Button({FSupplier::BuyX + FSupplier::PriceStep, PriceY}) == FSupplier::PriceUp &&
        Front.Button({FSupplier::BuyX, PriceY}) == INDEX_NONE && Front.Button({FSupplier::OrderX, FSupplier::OrderY}) == INDEX_NONE &&
        Front.Button({FSupplier::MinusX, FSupplier::RowTop}) == INDEX_NONE,
        "On the machines page only its buttons and the tabs respond");
}

static void VendingChecks()
{
    Section("Ice and vending machines");
    FVending V;
    FReception Desk;
    FRoomTurnover Rooms[4];
    CHECK(!V.Has(Machine::Ice) && !V.Has(Machine::Vending) && !V.Stock && V.ItemPrice == FVending::StartPrice,
        "The drinks corner starts out of order, empty, at $2 an item");
    CHECK(!V.Load() && !V.CanLoad() && !V.Stock, "Nothing loads into a machine the motel does not own");
    CHECK(V.Buy(Machine::Vending, Desk) && !V.Buy(Machine::Vending, Desk) && !V.Buy(FVending::Count, Desk) && !V.Buy(-1, Desk) &&
        Desk.Books.Cash == FLedger::StartingCash - FVending::Price(Machine::Vending) && Desk.Books.Entries.Num() == 1 &&
        Desk.Books.Total(ELedger::Upgrades) == -FVending::Price(Machine::Vending),
        "A machine is paid for once, as a tools and upgrades line");
    FVending Spare;
    FReception Tight;
    Tight.Books.Cash = FVending::Price(Machine::Ice) + FReception::NightlyCost - 1;
    const bool Refused = !Spare.Buy(Machine::Ice, Tight) && Tight.Books.Entries.IsEmpty();
    ++Tight.Books.Cash;
    CHECK(Refused && Spare.Buy(Machine::Ice, Tight) && Tight.Books.Cash == FReception::NightlyCost,
        "Buying a machine leaves tonight's power and water in the till");
    CHECK(V.Load() && V.Stock == 12 && V.Load() && V.Stock == 24 && !V.Load() && V.Stock == 24,
        "A case adds 12 and the machine holds 24");
    V.Stock = 13;
    CHECK(!V.CanLoad() && !V.Load() && V.Stock == 13, "A full case only goes in when all 12 fit");
    V.Stock = 24;
    CHECK(!V.SetPrice(0) && !V.SetPrice(6) && V.ItemPrice == 2 && V.SetPrice(5) && V.SetPrice(1) && V.ItemPrice == 1,
        "The price runs from $1 to $5");
    V.SetPrice(2);

    // A night with all six guests' habits: rooms 101 to 104 hold June, Ben, Maya and Sam.
    for (int32 I = 0; I < 4; ++I) Rooms[I] = FRoomTurnover{};
    FReception Night;
    Night.Next = 0;
    Night.CheckIn(0, Rooms[0]);   // June Ellis
    Night.CheckIn(1, Rooms[1]);   // Ben Ortiz
    Night.CheckIn(2, Rooms[2]);   // Maya Reed
    Night.Next = 5;
    Night.CheckIn(3, Rooms[3]);   // Sam Brooks
    CHECK(Night.Stays[0].Visitor == 0 && Night.Stays[1].Visitor == 1 && Night.Stays[2].Visitor == 2 && Night.Stays[3].Visitor == 5,
        "Test night: June, Ben, Maya and Sam are staying");
    CHECK(FVending::Demand(Night, 2) == 8 && FVending::Demand(Night, 3) == 7 && FVending::Demand(Night, 4) == 5 &&
        FVending::Demand(Night, 5) == 0, "Higher prices sell to fewer guests: 8 items at $2, 7 at $3, 5 at $4, none at $5");
    FVending Both;
    Both.Owned = (1 << Machine::Ice) | (1 << Machine::Vending);
    Both.Stock = 24;
    Both.SetPrice(3);
    const int32 Before = Night.Books.Cash;
    CHECK(Both.CloseNight(Night) && Night.Day == 2 && Night.Report == 1, "The machines sell, then the night closes");
    const FNightSales& L = Both.Last;
    CHECK(L.Night == 1 && L.Items == 7 && L.IceBags == 2 && L.Takings == 7 * 3 + 2 * FVending::IcePrice && Both.Stock == 17,
        "At $3 June, Ben and Sam buy 7 items and June and Maya buy ice: $25");
    CHECK(L.Passed == 1 && L.PassedGuest == 2, "Maya Reed is named as the guest who found $3 too much");
    CHECK(Night.Books.DayTotal(1, ELedger::Machines) == 25 &&
        Night.Books.Cash == Before + 25 - FReception::NightlyCost, "The takings are one ledger line on the night they were made");
    const FLedger& B = Night.Books;
    CHECK(B.Closing(1) - B.Opening(1) == B.DayTotal(1, ELedger::RoomPayment) + B.DayTotal(1, ELedger::Supplies) +
        B.DayTotal(1, ELedger::Upgrades) + B.DayTotal(1, ELedger::Operating) + B.DayTotal(1, ELedger::Wages) +
        B.DayTotal(1, ELedger::Machines), "The day summary still adds up with the machine line");

    // Running out: three items left for eight wanted at $2.
    FReception Short;
    FRoomTurnover ShortRooms[4];
    Short.Next = 5;
    Short.CheckIn(3, ShortRooms[3]);   // Sam wants 3
    Short.Next = 1;
    Short.CheckIn(0, ShortRooms[0]);   // Ben wants 2
    FVending Low;
    Low.Owned = 1 << Machine::Vending;
    Low.Stock = 3;
    Low.Sell(Short);
    CHECK(Low.Stock == 0 && Low.Last.Items == 3 && Low.Last.Missed == 2 && Low.Last.IceBags == 0 && Low.Last.Takings == 6,
        "An empty machine loses the sales it could not make, and no ice is sold without the ice machine");
    FVending None;
    FReception Empty;
    CHECK(!None.CloseNight(Empty) && Empty.Day == 1 && Empty.Books.Entries.IsEmpty(), "No night closes and nothing sells with no one staying");
    FVending Idle;
    FReception Quiet;
    FRoomTurnover QuietRooms[4];
    Quiet.CheckIn(0, QuietRooms[0]);
    CHECK(Idle.CloseNight(Quiet) && Quiet.Books.DayTotal(1, ELedger::Machines) == 0 && Quiet.Books.Entries.Num() == 1,
        "Without machines a night adds no machine line");

    // Forty nights with both machines, restocked when there is room for a case.
    FReception Desk2;
    FRoomTurnover Rooms2[4];
    FVending Run;
    bool AddsUp = true, NeverNegative = true, StockOk = true;
    int32 Sold = 0;
    for (int32 Day = 1; Day <= 40; ++Day)
    {
        while (Desk2.Due() != INDEX_NONE)
        {
            const int32 I = Desk2.Due();
            if (!Desk2.Collect(I, Rooms2[I])) break;
        }
        for (FRoomTurnover& Room : Rooms2)
            if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
        for (int32 I = 0; I < 4; ++I)
            if ((Day + I) % 4 != 0) Desk2.CheckIn(I, Rooms2[I]);
        for (int32 M = 0; M < FVending::Count; ++M) Run.Buy(M, Desk2);
        if (Run.CanLoad() && Desk2.Spendable() >= FVending::CasePrice && Desk2.Buy(ELedger::Supplies, FVending::CasePrice)) Run.Load();
        Run.SetPrice(2 + Day % 3);
        if (!Desk2.Staying()) Desk2.CheckIn(0, Rooms2[0]);
        Run.CloseNight(Desk2);
        Sold += Run.Last.Items;
        NeverNegative &= Desk2.Books.Cash >= 0;
        StockOk &= Run.Stock >= 0 && Run.Stock <= FVending::Capacity;
    }
    const FLedger& R = Desk2.Books;
    for (int32 D = 1; D < Desk2.Day; ++D)
        AddsUp &= R.Closing(D) - R.Opening(D) == R.DayTotal(D, ELedger::RoomPayment) + R.DayTotal(D, ELedger::Supplies) +
            R.DayTotal(D, ELedger::Upgrades) + R.DayTotal(D, ELedger::Operating) + R.DayTotal(D, ELedger::Wages) +
            R.DayTotal(D, ELedger::Machines);
    CHECK(Desk2.Day == 41 && AddsUp && NeverNegative && StockOk, "Forty nights with the machines: every summary adds up and cash stays above zero");
    CHECK(Run.Has(Machine::Ice) && Run.Has(Machine::Vending) && Sold > 0 && R.Total(ELedger::Machines) > FVending::Price(0) + FVending::Price(1),
        "Over forty nights the machines earn back what they cost");

    // The machines are kept in the save, and a damaged save cannot overfill them.
    FMotelSnapshot Save;
    Save.Vending = Both;
    Save.Boxes.Add({FVending::BoxItem, -265, -575, 0, 0});
    Save.ShipItems.Add(FVending::BoxItem);
    Save.ShipSeconds.Add(9);
    FMotelSnapshot Back;
    CHECK(Back.Read(Save.Write()) && Back.Vending.Owned == Both.Owned && Back.Vending.Stock == 17 && Back.Vending.ItemPrice == 3 &&
        Back.Vending.Last.Items == 7 && Back.Vending.Last.Takings == 25 && Back.Vending.Last.PassedGuest == 2,
        "The machines, their stock, price and last night are saved");
    CHECK(Back.Boxes.Num() == 1 && Back.Boxes[0].Item == FVending::BoxItem && Back.ShipItems.Num() == 1,
        "A case of cans and snacks waiting or on the way is saved");
    FMotelSnapshot Bad;
    CHECK(Bad.Read(TEXT("version=1\nday=4\nmachines=99\nvending.stock=500\nvending.price=40\nboxes=3\nbox.0.item=3\nbox.1.item=3\nbox.2.item=3\n")) &&
        Bad.Vending.Owned == 3 && Bad.Vending.Stock == FVending::Capacity && Bad.Vending.ItemPrice == FVending::HighestPrice &&
        Bad.Boxes.Num() == FVending::MaxBoxes, "A damaged save is clamped: 24 items, $5 at most, two cases");
    FMotelSnapshot Old;
    CHECK(Old.Read(TEXT("version=1\nday=2\nvending.stock=10\n")) && !Old.Vending.Owned && !Old.Vending.Stock &&
        Old.Vending.ItemPrice == FVending::StartPrice, "A save from before the machines loads them out of order and empty");
    FMotelSnapshot Ledger;
    CHECK(Ledger.Read(TEXT("version=1\nday=2\nledger=1\nledger.0.day=1\nledger.0.kind=5\nledger.0.amount=9\n")) &&
        Ledger.Desk.Books.Total(ELedger::Machines) == 9 && Ledger.Desk.Books.Cash == FLedger::StartingCash + 9,
        "Machine takings in a save count towards the cash");

    // The parcel names for a vending case.
    CHECK(FString(FSupplier::Title(FVending::BoxItem)) == FString(TEXT("Cans + snacks")) &&
        FString(FSupplyStock::Name(FVending::BoxItem)) == FString(TEXT("Vending")) && FVending::BoxItem >= FSupplier::Products,
        "A vending case is labelled as cans and snacks and never counts as a supply product");
    bool Words = true;
    for (int32 I = 0; I < FVending::Count; ++I)
        Words &= *FVending::Title(I) && *FVending::Pitch(I) && *FVending::Effect(I) && FVending::Price(I) > 0;
    CHECK(Words, "Every machine has a name, a price and store text");
}

static void CloseUpChecks()
{
    Section("Close-up view math");
    FHandWork Work;
    const FVector Centre(220, -230, 100);
    Work.Frame({64, -233, 150}, Centre, 600);
    const FVector2D Middle = Work.Project(Centre);
    CHECK(FMath::Abs(Middle.X) < 1e-6 && FMath::Abs(Middle.Y) < 1e-6, "The thing being worked on sits at the middle of the view");
    bool RoundTrip = true;
    for (FVector2D At : {FVector2D(0, 0), FVector2D(200, -120), FVector2D(-448, 200), FVector2D(300, 250)})
    {
        const FVector2D Back = Work.Project(Work.AtDepth(At, Centre));
        RoundTrip &= FMath::Abs(Back.X - At.X) < 1e-6 && FMath::Abs(Back.Y - At.Y) < 1e-6;
    }
    CHECK(RoundTrip, "A point on screen maps into the room and back to the same spot");
    Work.Cursor = {448, 200};
    CHECK(Work.OverFill() && !Work.OverBin(), "The Fill bag button is hit where it is drawn");
}

int main()
{
    std::printf("Last Stop Motel logic checks\n");
    LedgerChecks();
    RoomChecks();
    SupplyChecks();
    GuestChecks();
    DeskChecks();
    SimulationChecks();
    UpgradeChecks();
    StoreChecks();
    VendingChecks();
    CloseUpChecks();
    std::printf("\n%d passed, %d failed\n", Passed, Failed);
    if (Failed) std::printf("LOGIC CHECKS FAILED\n");
    else std::printf("LOGIC CHECKS PASSED\n");
    return Failed ? 1 : 0;
}
