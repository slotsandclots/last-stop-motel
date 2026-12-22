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
#include "Finds.h"
#include "Regulars.h"
#include "SaveState.h"
#include "Breakfast.h"
#include "Clerk.h"
#include "Repairs.h"
#include "OpeningSound.h"
#include "Handyman.h"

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

// Puts a guest in a room, so the desk no longer keeps the money for a case of each supply back.
static void Lodge(FReception& Desk, int32 Room = 3) { Desk.Stays[Room].Visitor = 0; }

static void UpgradeChecks()
{
    Section("Upgrades");
    FToolkit Kit;
    FReception Desk;
    CHECK(!Kit.Buy(Upgrade::Cart, Desk) && Desk.Books.Entries.IsEmpty(), "With nobody staying, the cart would take the money for supplies, so it waits");
    Lodge(Desk);
    CHECK(Kit.Buy(Upgrade::Cart, Desk) && Desk.Books.Cash == FLedger::StartingCash - FToolkit::Price(Upgrade::Cart) &&
        !Kit.Buy(Upgrade::Cart, Desk) && !Kit.Buy(Upgrade::Express, Desk) && !Kit.Buy(FToolkit::Count, Desk) && !Kit.Buy(-1, Desk) &&
        Desk.Books.Entries.Num() == 1 && Desk.Books.Total(ELedger::Upgrades) == -FToolkit::Price(Upgrade::Cart) &&
        Kit.Has(Upgrade::Cart) && !Kit.Has(Upgrade::Express),
        "Upgrades are paid once and need enough cash");
    FToolkit Spare;
    FReception Tight;
    Lodge(Tight);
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
    Tabs &= Front.Button({FSupplier::RoomsTabX, FSupplier::TabY}) == FSupplier::RoomsTab;
    const double Order[5] = {FSupplier::SuppliesTabX, FSupplier::UpgradesTabX, FSupplier::StaffTabX, FSupplier::RoomsTabX, FSupplier::MachinesTabX};
    for (int32 I = 0; I < 4; ++I) Tabs &= Order[I] + FSupplier::TabHalfWidth < Order[I + 1] - FSupplier::TabHalfWidth;
    CHECK(Tabs, "All five page tabs work and none overlap");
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
    CHECK(!V.Buy(Machine::Vending, Desk) && !V.Owned, "With nobody staying, a machine never takes the money for supplies");
    Lodge(Desk);
    CHECK(V.Buy(Machine::Vending, Desk) && !V.Buy(Machine::Vending, Desk) && !V.Buy(FVending::Count, Desk) && !V.Buy(-1, Desk) &&
        Desk.Books.Cash == FLedger::StartingCash - FVending::Price(Machine::Vending) && Desk.Books.Entries.Num() == 1 &&
        Desk.Books.Total(ELedger::Upgrades) == -FVending::Price(Machine::Vending),
        "A machine is paid for once, as a tools and upgrades line");
    FVending Spare;
    FReception Tight;
    Lodge(Tight);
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

// Room rates the owner sets, guest reviews and the motel rating they add up to.
static void RatingChecks()
{
    Section("Room rates and motel rating");
    using R = FReception;
    {
        FReception Desk;
        bool Defaults = Desk.Rating() == 40 && Desk.Arrivals() == 4 && Desk.WillPay(0) == R::Profile(0).Budget;
        for (int32 I = 0; I < 4; ++I) Defaults &= Desk.Prices[I] == R::Rate(I);
        CHECK(Defaults, "A new motel is rated 4.0, expects 4 guests a day and starts at the usual rates");
        int32 Steps = 0;
        while (Desk.SetRate(0, -1)) ++Steps;
        const bool Floor = Desk.Prices[0] == R::MinRate && Steps == (R::Rate(0) - R::MinRate) / R::RateStep;
        while (Desk.SetRate(0, 1)) {}
        CHECK(Floor && Desk.Prices[0] == R::MaxRate && !Desk.SetRate(0, 1) && !Desk.SetRate(4, 1) && !Desk.SetRate(-1, 1),
            "Rates move in $5 steps between $55 and $120, one room at a time");
    }
    {
        // June hopes to pay $79. $95 is $16 over: she takes the room and gives two stars fewer.
        FReception Desk;
        FRoomTurnover Rooms[4];
        Desk.Prices[2] = 95;
        CHECK(!Desk.TooDear(2) && Desk.Advice(2).Contains(TEXT("Expect to lose 2 stars")) && Desk.CheckIn(2, Rooms[2]) &&
            Desk.Stays[2].Rate == 95 && Desk.Stays[2].Budget == 79, "A guest takes a room over budget and the desk warns about the stars");
        Desk.SetRate(2, 3);
        CHECK(Desk.Stays[2].Rate == 95, "A guest already staying keeps the rate they agreed to");
        // Ben wants quiet; room 101 is by the office. At $100 he is $15 over his $85, still within reach.
        Desk.Prices[0] = 100;
        CHECK(Desk.CheckIn(0, Rooms[0]), "A guest stretches up to $20 over budget");
        Desk.EndDay();
        Desk.Collect(0, Rooms[0]);
        Desk.Collect(2, Rooms[2]);
        const FReceipt& Ben = Desk.Receipts[0];
        const FReceipt& June = Desk.Receipts[1];
        CHECK(June.Stars == 3 && June.Over == 16 && !June.Noisy && R::Reasons(June) == FString(TEXT("$16 over budget")),
            "Each $10 or part of it over budget costs a star, and the review says why");
        CHECK(Ben.Stars == 2 && Ben.Noisy && Ben.Over == 15 &&
            R::Reasons(Ben) == FString(TEXT("Wanted a quiet room, $15 over budget")) && Desk.Books.Total(ELedger::RoomPayment) == 195,
            "A noisy room and a high price both show as reasons, and the guest still pays the agreed rate");
        // (2 + 3 + six gaps at 4 stars) / 8 = 3.625, shown as 3.6.
        CHECK(Desk.Rating() == 36,
            "The rating averages the reviews with the motel's starting reputation filling the gaps");
    }
    {
        // Maya hopes to pay $70, so she walks away from anything over $90.
        FReception Desk;
        FRoomTurnover Rooms[4];
        Desk.Next = 2;
        Desk.Prices[1] = 95;
        CHECK(Desk.TooDear(1) && Desk.Advice(1).Contains(TEXT("won't pay")) && !Desk.CheckIn(1, Rooms[1]) &&
            Rooms[1].Available() && Desk.Walkins == 0, "A guest won't take a room priced more than $20 over their budget");
        Desk.SetRate(1, -1);
        CHECK(!Desk.TooDear(1) && Desk.CheckIn(1, Rooms[1]), "Lowering the rate wins them back");
        Desk.Prices[3] = 90;
        CHECK(Desk.Advice(3).Contains(TEXT("$5 over")) && Desk.Customer() == 3 && Desk.Advice(0).Contains(TEXT("quieter")),
            "Advice is about the guest now waiting: Cal hopes to pay $85 and wants quiet");
    }
    {
        // A poor rating brings fewer guests and smaller budgets; a great one brings more and bigger.
        FReception Poor;
        FRoomTurnover Rooms[4];
        for (int32 I = 0; I < R::ReviewWindow; ++I) Poor.Receipts.Add({0, 0, 65, 1, 2});
        CHECK(Poor.Rating() == 20 && Poor.Arrivals() == 1 && Poor.WillPay(0) == R::Profile(0).Budget - 20,
            "At 2.0 stars one guest comes a day and budgets drop by $20");
        CHECK(Poor.CheckIn(0, Rooms[0]) && Poor.Customer() == INDEX_NONE && !Poor.CheckIn(1, Rooms[1]) && Rooms[1].Available(),
            "Once today's guests are in, nobody else walks in even with rooms free");
        CHECK(Poor.EndDay() && Poor.Walkins == 0 && Poor.Due() == 0, "The night still ends, and tomorrow brings new guests");
        Poor.Collect(0, Rooms[0]);
        CHECK(Poor.Customer() != INDEX_NONE, "An empty motel always has a guest to sell a room to");
        FReception Great;
        for (int32 I = 0; I < R::ReviewWindow; ++I) Great.Receipts.Add({0, 0, 65, 1, 5});
        Great.Receipts.Add({0, 0, 65, 1, 1});
        for (int32 I = 0; I < R::ReviewWindow; ++I) Great.Receipts.Add({0, 0, 65, 1, 5});
        CHECK(Great.Rating() == 50 && Great.Arrivals() == 4 && Great.WillPay(0) == R::Profile(0).Budget + 10,
            "Only the last eight reviews count, and a 5.0 motel's guests pay $10 more");
        CHECK(R::ArrivalsAt(38) == 4 && R::ArrivalsAt(37) == 3 && R::ArrivalsAt(30) == 3 && R::ArrivalsAt(29) == 2 &&
            R::ArrivalsAt(22) == 2 && R::ArrivalsAt(21) == 1 && R::ArrivalsAt(10) == 1,
            "Guests a day: 4 from 3.8 stars, 3 from 3.0, 2 from 2.2, otherwise 1");
    }
    {
        // Thirty days at the usual rates against thirty days charging $40 over everything.
        auto Play = [](int32 Markup, int32& Guests, int32& Earned)
        {
            FReception Desk;
            FRoomTurnover Rooms[4];
            for (int32 I = 0; I < 4; ++I) Desk.Prices[I] = FMath::Min(R::MaxRate, R::Rate(I) + Markup);
            Guests = 0;
            for (int32 Day = 1; Day <= 30; ++Day)
            {
                while (Desk.Due() != INDEX_NONE) { const int32 I = Desk.Due(); Desk.Collect(I, Rooms[I]); }
                for (FRoomTurnover& Room : Rooms)
                    if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
                for (int32 Tries = 0; Tries < 8 && Desk.Customer() != INDEX_NONE; ++Tries)
                {
                    // Offer the dearest room the guest will take; lower it if nobody will.
                    int32 Pick = INDEX_NONE;
                    for (int32 I = 0; I < 4; ++I)
                        if (Rooms[I].Available() && !Desk.TooDear(I) && (Pick < 0 || Desk.Prices[I] > Desk.Prices[Pick])) Pick = I;
                    if (Pick == INDEX_NONE)
                    {
                        for (int32 I = 0; I < 4; ++I) Desk.SetRate(I, -1);
                        continue;
                    }
                    if (Desk.CheckIn(Pick, Rooms[Pick])) ++Guests;
                }
                if (!Desk.EndDay()) return false;
            }
            Earned = Desk.Books.Total(ELedger::RoomPayment);
            return true;
        };
        int32 FairGuests = 0, FairEarned = 0, GreedyGuests = 0, GreedyEarned = 0;
        const bool Ran = Play(0, FairGuests, FairEarned) && Play(40, GreedyGuests, GreedyEarned);
        CHECK(Ran && GreedyGuests < FairGuests, "Overcharging every guest drags the rating down until fewer guests come");
        std::printf("        (30 days: usual rates %d guests $%d, $40 over %d guests $%d)\n", FairGuests, FairEarned, GreedyGuests, GreedyEarned);
    }
    {
        // Reviewer's case: a housekeeper on the books, supplies bought with nobody staying, then the
        // cheapest room sold. The morning's first bill still covers last night's power and wages.
        FReception Desk;
        FRoomTurnover Rooms[4];
        CHECK(Desk.Employ(Crew::Housekeeper) && Desk.Buy(ELedger::Supplies, Desk.Books.Cash) && Desk.Books.Cash == 0,
            "With nobody staying, supplies may use every dollar");
        while (Desk.SetRate(0, -1)) {}
        CHECK(Desk.Floor() == 70 && Desk.Price(0) == 70 && Desk.CheckIn(0, Rooms[0]) && Desk.EndDay() &&
            Desk.OwedPower + Desk.OwedWages == R::NightlyCost + FHousekeeper::Wage,
            "With the housekeeper on the books the lowest rate is $70: power, wages and a room's supplies");
        CHECK(Desk.Collect(0, Rooms[0]) && Desk.Books.Cash == 70 - R::NightlyCost - FHousekeeper::Wage && !Desk.OwedPower && !Desk.OwedWages &&
            Desk.Books.Cash >= R::RoomSupplies, "Even the cheapest bill pays what the till was short and leaves a room's supplies");
        FReception NoStaff;
        while (NoStaff.SetRate(0, -1)) {}
        CHECK(NoStaff.Floor() == R::MinRate && NoStaff.Price(0) == R::MinRate && NoStaff.Prices[0] == R::MinRate,
            "With no staff the lowest rate is $55");
        CHECK(NoStaff.Employ(Crew::Housekeeper) && NoStaff.Price(0) == 70 && NoStaff.SetRate(0, 1) && NoStaff.Price(0) == 75,
            "Hiring lifts any cheaper room to $70, and + goes on from there");
        bool Supplies = R::RoomSupplies * 4 == FSupplier::Price(0) + FSupplier::Price(1) + FSupplier::Price(2);
        CHECK(Supplies, "A room's supplies are a quarter of one case of each product");
        bool NeverNegative = true;
        for (int32 Cut = 0; Cut <= R::MaxRate; Cut += 5)
        {
            FReception T;
            FRoomTurnover TR[4];
            T.Employ(Crew::Housekeeper);
            T.Buy(ELedger::Supplies, FMath::Max(1, T.Books.Cash - Cut));
            for (int32 I = 0; I < 4; ++I) while (T.SetRate(I, -1)) {}
            T.CheckIn(3, TR[3]);
            T.EndDay();
            T.Collect(3, TR[3]);
            NeverNegative &= T.Books.Cash >= 0;
        }
        CHECK(NeverNegative, "At the lowest rates, any amount left in the till keeps cash at zero or above");
    }
    {
        // Refurbishing adds $10 to whatever rate the owner sets, and keeps quiet guests happy in 101.
        FReception Desk;
        FRoomTurnover Rooms[4];
        Desk.Books.Cash = 300;
        Desk.SetRate(0, 2);
        CHECK(Desk.Refurbish(0) && Desk.Price(0) == R::Rate(0) + 10 + R::RefurbBonus && Desk.Prices[0] == R::Rate(0) + 10,
            "A refurbished room charges the owner's rate plus the deluxe bonus");
        Desk.Next = 1;
        Desk.SetRate(0, -2);
        CHECK(Desk.CheckIn(0, Rooms[0]) && Desk.Stays[0].Rate == R::Rate(0) + R::RefurbBonus && Desk.EndDay() &&
            Desk.Collect(0, Rooms[0]) && Desk.Receipts.Last().Stars == 5 && !Desk.Receipts.Last().Noisy,
            "Ben, who wants quiet, gives a refurbished Room 101 five stars");
        // Ben asks for a wake-up call and nobody books it.
        FReception Calls;
        FRoomTurnover CR[4];
        Calls.Next = 1;
        Calls.CheckIn(3, CR[3]);
        Calls.Raise(3);
        Calls.EndDay();
        Calls.Collect(3, CR[3]);
        CHECK(Calls.Receipts.Last().Stars == 4 && R::Reasons(Calls.Receipts.Last()) == FString(TEXT("Never got a wake-up call")),
            "An unanswered request costs a star and the review says which");
    }
    {
        // QA's soft lock: an owner who keeps the housekeeper, sells one room a night at the lowest rate the
        // guest will take and only buys a case when a product runs out must never end up with every room
        // dirty, nobody staying and too little cash for the case they need. 320 runs of 200 nights with
        // random rates, hiring, refurbishing and bad reviews, as QA ran it.
        unsigned Seed = 12345;
        auto Roll = [&](int32 N) { Seed = Seed * 1103515245u + 12345u; return int32((Seed >> 16) % unsigned(N)); };
        int32 Stuck = 0, Negative = 0, Unsold = 0, Nights = 0;
        for (int32 Run = 0; Run < 320; ++Run)
        {
            FReception Desk;
            FRoomTurnover Rooms[4];
            int32 Units[3] = {Roll(5), Roll(5), Roll(5)};
            const int32 Style = Run % 8;
            if (Style >= 4) Desk.Employ(Crew::Housekeeper);
            // Some runs start from a terrible reputation, as after a run of bad reviews.
            if (Style % 2) for (int32 I = 0; I < R::ReviewWindow; ++I) Desk.Receipts.Add({0, 0, 65, 1, 1});
            for (int32 Night = 0; Night < 200; ++Night)
            {
                while (Desk.Due() != INDEX_NONE) { const int32 I = Desk.Due(); Desk.Collect(I, Rooms[I]); }
                Negative += Desk.Books.Cash < 0;
                if (Style == 6 && Roll(10) == 0) { if (Desk.Payroll) Desk.Dismiss(Crew::Housekeeper); else Desk.Employ(Crew::Housekeeper); }
                if (Style == 7 && Roll(15) == 0) Desk.Refurbish(Roll(4));
                // Half the styles keep every room at the lowest rate, as QA's stuck owner did; the rest wander.
                for (int32 I = 0; I < 4; ++I)
                    if (Style % 2) while (Desk.SetRate(I, -1)) {}
                    else Desk.SetRate(I, Roll(3) - 1);
                // Clean what the stock allows, buying a case only for a product that has run out.
                for (FRoomTurnover& Room : Rooms)
                {
                    if (Room.State() != ERoomState::Dirty) continue;
                    for (int32 P = 0; P < 3; ++P)
                        if (!Units[P] && Desk.Buy(ELedger::Supplies, FSupplier::Price(P))) Units[P] += 4;
                    if (Units[0] && Units[1] && Units[2])
                    {
                        for (int32 P = 0; P < 3; ++P) --Units[P];
                        CleanAndInspect(Room);
                    }
                }
                // Sell to whoever walks in, dropping rates until they take a room.
                for (int32 Tries = 0; Tries < 40 && Desk.Customer() != INDEX_NONE; ++Tries)
                {
                    int32 Pick = INDEX_NONE;
                    for (int32 I = 0; I < 4; ++I)
                        if (Rooms[I].Available() && !Desk.TooDear(I)) Pick = I;
                    if (Pick == INDEX_NONE)
                    {
                        bool Free = false;
                        for (int32 I = 0; I < 4; ++I) Free |= Rooms[I].Available();
                        if (!Free) break;
                        for (int32 I = 0; I < 4; ++I) Desk.SetRate(I, -1);
                        continue;
                    }
                    Desk.CheckIn(Pick, Rooms[Pick]);
                    if (Style < 6 || Roll(2)) break; // one room a night, or sometimes more
                }
                if (!Desk.Staying())
                {
                    // Nobody staying: either no room is ready (stuck if stock and cash can't fix it) or the guest refused.
                    bool Ready = false;
                    for (int32 I = 0; I < 4; ++I) Ready |= Rooms[I].Available();
                    if (Ready) ++Unsold; else ++Stuck;
                    break;
                }
                Desk.EndDay();
                ++Nights;
            }
        }
        CHECK(!Stuck && !Unsold && !Negative && Nights == 320 * 200,
            "320 long runs at the lowest rates, with and without the housekeeper, never get stuck or go below zero");
        std::printf("        (%d nights played, %d stuck, %d unsold, %d below zero)\n", Nights, Stuck, Unsold, Negative);
    }
    {
        // The desk's - and + are hit where the screen draws them, and the row still selects elsewhere.
        bool Arrows = true;
        for (int32 I = 0; I < 4; ++I)
        {
            const double Y = R::RowTop + I * R::RowStep;
            Arrows &= R::Button({R::MinusX, Y}) == R::FirstMinus + I && R::Button({R::PlusX, Y}) == R::FirstPlus + I &&
                R::Button({R::PanelX, Y}) == I && R::Button({R::MinusX - R::ArrowHalf - 2, Y}) == I;
        }
        CHECK(Arrows && R::PlusX + R::ArrowHalf <= R::PanelX + 258 && R::PlusOf(R::FirstPlus + 3) == 3,
            "Each room's - and + buttons are where the desk draws them, inside the panel");
    }
    {
        // Rates, today's walk-ins, review reasons and a guest's budget survive a save.
        FMotelSnapshot A;
        FReception& D = A.Desk;
        D.Prices[0] = 60; D.Prices[3] = 95;
        const bool In = D.CheckIn(3, A.Rooms[3]);
        D.Receipts.Add({1, 0, 90, 1, 3});
        D.Receipts.Last().Noisy = true; D.Receipts.Last().Over = 5; D.Receipts.Last().Missed = GuestAsk::Towels;
        FMotelSnapshot B;
        const bool Loaded = B.Read(A.Write());
        CHECK(In && Loaded && B.Desk.Prices[0] == 60 && B.Desk.Prices[3] == 95 && B.Desk.Prices[1] == R::Rate(1) && B.Desk.Walkins == 1 &&
            B.Desk.Stays[3].Budget == D.Stays[3].Budget && B.Desk.Receipts[0].Noisy && B.Desk.Receipts[0].Over == 5 && B.Desk.Receipts[0].Missed == GuestAsk::Towels && B.Write() == A.Write(),
            "Rates, today's guests, review reasons and budgets survive a save");
        FMotelSnapshot Odd;
        CHECK(Odd.Read(TEXT("version=1\nday=2\nprice.0.rate=999\nprice.1.rate=3\nprice.2.rate=67\nwalkins=50\n")) &&
            Odd.Desk.Prices[0] == R::MaxRate && Odd.Desk.Prices[1] == R::MinRate && Odd.Desk.Prices[2] == 65 && Odd.Desk.Walkins == 4 &&
            Odd.Desk.Prices[3] == R::Rate(3), "Damaged rates load onto the $5 steps between $55 and $120");
        FMotelSnapshot Old;
        CHECK(Old.Read(TEXT("version=1\nday=3\n")) && Old.Desk.Prices[2] == R::Rate(2) && Old.Desk.Walkins == 0,
            "A save from before room rates loads with the usual rates");
    }
}

// A room checked out by one guest, with a find hidden where the test says. Returns the find's index.
static int32 Plant(FLostAndFound& Lost, int32 Room, int32 Item, EFindSpot Spot, int32 Guest = 0, int32 Receipt = INDEX_NONE)
{
    FFind F;
    F.Item = Item;
    F.Room = Room;
    F.Guest = Guest;
    F.Receipt = Receipt;
    F.Spot = Spot;
    F.Day = 1;
    Lost.Finds.Add(F);
    return Lost.Finds.Num() - 1;
}

static void FindsChecks()
{
    Section("Left-behind finds");
    bool Grouped = true, Priced = true, Named = true;
    for (int32 I = 0; I < FLostAndFound::Items; ++I)
    {
        const FFindItem& What = FLostAndFound::Item(I);
        const EFindTier Expected = I < 4 ? EFindTier::Common : I < 8 ? EFindTier::Uncommon : I < 11 ? EFindTier::Rare : EFindTier::OneOfAKind;
        Grouped &= What.Tier == Expected;
        Priced &= What.Value > 0 && What.Tip > 0 && What.Shape <= 2;
        for (int32 J = 0; J < I; ++J) Named &= FString(What.Name) != FString(FLostAndFound::Item(J).Name);
    }
    CHECK(Grouped, "Twelve finds: four common, four uncommon, three rare and one of a kind, in that order");
    CHECK(Priced && Named, "Every find has its own name, a sale value and a tip");
    CHECK(FLostAndFound::Item(11).Value > FLostAndFound::Item(8).Value && FLostAndFound::Item(8).Value > FLostAndFound::Item(4).Value &&
        FLostAndFound::Item(4).Value > FLostAndFound::Item(0).Value, "Rarer finds are worth more");

    // Thousands of checkouts: about 40% leave something, rarer tiers turn up less often, never in a spot the
    // turnover won't reach, and never two hidden in one room.
    FLostAndFound Lost;
    int32 Left = 0, Tiers[4] = {0, 0, 0, 0};
    bool Reachable = true, OnePerRoom = true;
    const int32 Checkouts = 20000;
    for (int32 N = 0; N < Checkouts; ++N)
    {
        const int32 Room = N % 4;
        const uint8 Turnover = N % 3 ? Chore::Full : Chore::Light;
        const int32 I = Lost.Leave(Room, N % FReception::Count, INDEX_NONE, 1, Turnover);
        if (I == INDEX_NONE) continue;
        ++Left;
        const FFind& F = Lost.Finds[I];
        ++Tiers[int32(FLostAndFound::Item(F.Item).Tier)];
        Reachable &= Turnover == Chore::Full || F.Spot != EFindSpot::Bin;
        OnePerRoom &= Lost.Leave(Room, 0, INDEX_NONE, 1, Chore::Full) == INDEX_NONE;
        Lost.Discover(Room, 0);
    }
    const double Share = double(Left) / Checkouts;
    CHECK(Share > .37 && Share < .43, "About 40% of checkouts leave something behind");
    CHECK(Tiers[0] > Tiers[1] && Tiers[1] > Tiers[2] && Tiers[2] > Tiers[3] && Tiers[3] > 0, "Common finds are most frequent, one of a kind the rarest");
    CHECK(Reachable, "A find is never hidden in a bin the guest left clean");
    CHECK(OnePerRoom, "A room hides at most one find at a time");

    FLostAndFound Same, Again;
    bool Repeatable = true;
    for (int32 N = 0; N < 200; ++N)
    {
        const int32 A = Same.Leave(N % 4, 1, INDEX_NONE, 1, Chore::Full), B = Again.Leave(N % 4, 1, INDEX_NONE, 1, Chore::Full);
        Repeatable &= A == B && (A == INDEX_NONE || (Same.Finds[A].Item == Again.Finds[B].Item && Same.Finds[A].Spot == Again.Finds[B].Spot));
        Same.Discover(N % 4, 0);
        Again.Discover(N % 4, 0);
    }
    CHECK(Repeatable, "The same seed leaves the same finds, so a loaded game carries on the same way");

    // Finding: each spot is reached by its own job, and the inspection catches whatever is left.
    FLostAndFound Box;
    const int32 Pillow = Plant(Box, 0, 4, EFindSpot::Pillow);
    CHECK(Box.Discover(0, Chore::Trash) == INDEX_NONE && Box.Discover(0, Chore::Sink) == INDEX_NONE &&
        Box.Finds[Pillow].State == EFindState::Hidden, "Clearing the bin or the vanity doesn't turn up something under the pillow");
    CHECK(Box.Discover(0, Chore::Bed) == Pillow && Box.Finds[Pillow].State == EFindState::Waiting && Box.Revealed == 1 &&
        Box.LastFound == Pillow, "Changing the bed finds it and puts it in the lost and found box");
    const int32 Bin = Plant(Box, 1, 0, EFindSpot::Bin);
    CHECK(Box.Discover(1, Chore::Trash) == Bin, "Clearing the bin finds what was in it");
    const int32 Television = Plant(Box, 2, 1, EFindSpot::Television);
    CHECK(Box.Discover(2, Chore::Bed) == INDEX_NONE && Box.Discover(2, 0) == Television && Box.Revealed == 3,
        "The final inspection finds what was behind the TV");
    CHECK(Box.Discover(2, 0) == INDEX_NONE && Box.Revealed == 3, "Nothing is found twice");

    // Nights: a waiting find goes back with a tip and a star, or after three nights becomes the motel's.
    FReception Desk;
    FRoomTurnover Rooms[4];
    Desk.CheckIn(0, Rooms[0]);
    Desk.EndDay();
    Desk.Collect(0, Rooms[0]);
    const int32 StarsBefore = Desk.Receipts[0].Stars;
    FLostAndFound Calls;
    bool Settled = true, TipsBooked = true, StarsCapped = true;
    int32 Returned = 0, Kept = 0, TipTotal = 0;
    for (int32 N = 0; N < 400; ++N) Plant(Calls, N % 4, N % FLostAndFound::Items, EFindSpot::Television, 0, 0);
    for (int32 N = 0; N < 400; ++N) Calls.Discover(N % 4, 0), Calls.Finds[N].State = EFindState::Waiting;
    for (int32 Night = 1; Night <= FLostAndFound::HoldNights; ++Night)
    {
        const int32 CashBefore = Desk.Books.Cash;
        int32 Tips = 0;
        for (const auto& Call : Calls.Night(Desk, Desk.Day)) Tips += Call.Tip;
        TipsBooked &= Desk.Books.Cash == CashBefore + Tips && Desk.Books.DayTotal(Desk.Day, ELedger::LostAndFound) >= Tips;
        TipTotal += Tips;
        StarsCapped &= Desk.Receipts[0].Stars <= 5;
    }
    for (const FFind& F : Calls.Finds)
    {
        Settled &= F.State == EFindState::Returned || F.State == EFindState::Unclaimed;
        Returned += F.State == EFindState::Returned;
        Kept += F.State == EFindState::Unclaimed;
    }
    CHECK(Settled, "After three nights every find has gone back to its guest or is the motel's to keep");
    CHECK(Returned > 120 && Kept > 120, "Some guests call back and some never do");
    CHECK(TipsBooked && TipTotal > 0, "Tips are paid into the till and booked as lost and found");
    CHECK(StarsCapped && Desk.Receipts[0].Stars == FMath::Min(5, StarsBefore + Returned), "A call back adds a star to that stay, never above five");
    CHECK(Desk.Books.Closing(Desk.Day) == Desk.Books.Cash, "The books still reconcile after tips");

    // Keeping and selling.
    FReception Shop;
    FLostAndFound Case;
    const int32 Waiting = Plant(Case, 0, 8, EFindSpot::Television);
    Case.Discover(0, 0);
    CHECK(!Case.Display(Waiting, 1) && Case.Sell(Waiting, Shop) == 0 && Shop.Books.Entries.IsEmpty(),
        "A find can't be kept or sold while its guest may still call");
    Case.Finds[Waiting].State = EFindState::Unclaimed;
    CHECK(Case.Display(Waiting, 1) && Case.InCase(8) == Waiting && Case.Collected() == 1, "An unclaimed find goes in the display case");
    const int32 Twin = Plant(Case, 1, 8, EFindSpot::Television);
    Case.Finds[Twin].State = EFindState::Unclaimed;
    CHECK(!Case.Display(Twin, 1) && Case.Collected() == 1, "The case holds one of each find");
    const int32 Cash = Shop.Books.Cash;
    CHECK(Case.Sell(Twin, Shop) == FLostAndFound::Item(8).Value && Shop.Books.Cash == Cash + FLostAndFound::Item(8).Value &&
        Shop.Books.Total(ELedger::LostAndFound) == FLostAndFound::Item(8).Value, "Selling a spare pays its value into the till");
    CHECK(Case.Sell(Twin, Shop) == 0 && Shop.Books.Cash == Cash + FLostAndFound::Item(8).Value, "A find is sold only once");
    CHECK(Case.Sell(Waiting, Shop) > 0 && Case.InCase(8) == INDEX_NONE && Case.Collected() == 0, "Selling from the case leaves a gap on the board");

    // The panel: every button is where it is drawn, and none overlap.
    bool Hits = true;
    TSet<int32> Seen;
    for (int32 R = 0; R < FLostAndFound::BoxRows; ++R)
    {
        Hits &= FLostAndFound::Button(FLostAndFound::RowButton(R, false)) == FLostAndFound::FirstDisplay + R;
        Hits &= FLostAndFound::Button(FLostAndFound::RowButton(R, true)) == FLostAndFound::FirstSell + R;
        Seen.Add(FLostAndFound::FirstDisplay + R);
        Seen.Add(FLostAndFound::FirstSell + R);
    }
    for (int32 I = 0; I < FLostAndFound::Items; ++I)
    {
        Hits &= FLostAndFound::Button(FLostAndFound::CaseSellButton(I)) == FLostAndFound::FirstCaseSell + I;
        Seen.Add(FLostAndFound::FirstCaseSell + I);
    }
    CHECK(Hits && Seen.Num() == 2 * FLostAndFound::BoxRows + FLostAndFound::Items, "Each lost and found button is hit where it is drawn");
    CHECK(FLostAndFound::Button({27, FLostAndFound::BoxTop + FLostAndFound::ButtonDrop}) == INDEX_NONE &&
        FLostAndFound::Button({-450, FLostAndFound::BoxTop}) == INDEX_NONE,
        "Clicking a find's name or the gap between the halves does nothing");
    bool Inside = FLostAndFound::RowButton(0, true).X + FLostAndFound::ButtonHalfWidth < FLostAndFound::BoardLeft;
    for (int32 I = 0; I < FLostAndFound::Items; ++I)
    {
        const FVector2D C = FLostAndFound::Cell(I);
        Inside &= C.X + FLostAndFound::CellWidth / 2 <= 560 && C.Y - FLostAndFound::CellHeight / 2 >= -190 && C.Y + FLostAndFound::CellHeight / 2 <= 200;
    }
    CHECK(Inside, "The box and the board stay inside the panel without touching");

    FReception Front;
    FLostAndFound Panel;
    const int32 First = Plant(Panel, 0, 5, EFindSpot::Television);
    Panel.Discover(0, 0);
    CHECK(Panel.Click(FLostAndFound::FirstDisplay, Front).StartsWith("Hold") && Panel.Finds[First].State == EFindState::Waiting,
        "The panel says to hold a find its guest may still call about");
    Panel.Finds[First].State = EFindState::Unclaimed;
    CHECK(Panel.Click(FLostAndFound::FirstDisplay, Front).Contains("on display") && Panel.InCase(5) == First, "Display puts the box's first find in the case");
    CHECK(Panel.Click(FLostAndFound::FirstCaseSell + 5, Front).StartsWith("Sold") && Front.Books.Total(ELedger::LostAndFound) == FLostAndFound::Item(5).Value,
        "Sell under a spot on the board sells that find");
    CHECK(Panel.Click(FLostAndFound::FirstCaseSell + 5, Front).IsEmpty() && Panel.Click(FLostAndFound::FirstSell + 3, Front).IsEmpty(),
        "Buttons for empty spots and rows do nothing");

    // Saving keeps every find and the seed; a damaged save can't hide two things in a clean room.
    FMotelSnapshot Snap;
    Snap.Desk = Desk;
    Snap.Rooms[3].Occupy();
    Snap.Rooms[3].Checkout(Chore::Full);
    Plant(Snap.Finds, 3, 2, EFindSpot::Pillow, 1, 0);
    const int32 Shown = Plant(Snap.Finds, 1, 9, EFindSpot::Bin);
    Snap.Finds.Finds[Shown].State = EFindState::Displayed;
    Snap.Finds.Finds.Add(Calls.Finds[0]);
    Snap.Finds.Roll(100);
    Snap.Desk.Books.Record(Snap.Desk.Day, ELedger::LostAndFound, 7);
    FMotelSnapshot Loaded;
    CHECK(Loaded.Read(Snap.Write()) && Loaded.Finds.Finds.Num() == 3 && Loaded.Finds.Seed == Snap.Finds.Seed,
        "A save keeps every find and where the dice left off");
    bool Kept3 = true;
    for (int32 I = 0; I < 3; ++I)
    {
        const FFind& A = Snap.Finds.Finds[I];
        const FFind& B = Loaded.Finds.Finds[I];
        Kept3 &= A.Item == B.Item && A.Room == B.Room && A.Guest == B.Guest && A.Spot == B.Spot && A.State == B.State && A.Nights == B.Nights;
    }
    CHECK(Kept3 && Loaded.Finds.HiddenIn(3) == 0 && Loaded.Finds.InCase(9) == 1, "Hidden, displayed and settled finds load as they were");
    CHECK(Loaded.Desk.Books.Total(ELedger::LostAndFound) == Snap.Desk.Books.Total(ELedger::LostAndFound) &&
        Loaded.Desk.Books.Cash == Snap.Desk.Books.Cash, "Lost and found money survives a save");
    FSaveText Bad = FSaveText::Parse(Snap.Write());
    Bad.Set("finds", 5);
    Bad.Set("find.3.item", 9);
    Bad.Set("find.3.state", int32(EFindState::Displayed));
    Bad.Set("find.4.item", 2);
    Bad.Set("find.4.room", 0);
    Bad.Set("find.4.state", int32(EFindState::Hidden));
    FMotelSnapshot Fixed;
    CHECK(Fixed.Read(Bad.ToText()) && Fixed.Finds.Finds.Num() == 5 && Fixed.Finds.Finds[3].State == EFindState::Unclaimed &&
        Fixed.Finds.Finds[4].State == EFindState::Waiting, "A damaged save can't put two of one find in the case or hide one in a clean room");

    // Sixty days with finds: cash stays honest and the board never shows more than there is.
    FReception Motel;
    FRoomTurnover Doors[4];
    FLostAndFound Days;
    bool Honest = true, AddsUp = true, Bounded = true;
    int32 Turned = 0, Sold = 0;
    for (int32 Day = 1; Day <= 60; ++Day)
    {
        while (Motel.Due() != INDEX_NONE)
        {
            const int32 I = Motel.Due();
            if (!Motel.Collect(I, Doors[I])) break;
            Days.Leave(I, Motel.Receipts.Last().Visitor, Motel.Receipts.Num() - 1, Motel.Day, Doors[I].Left());
        }
        for (int32 I = 0; I < 4; ++I)
        {
            if (Doors[I].State() != ERoomState::Dirty) continue;
            for (uint8 Task : {Chore::Trash, Chore::Bed, Chore::Sink, Chore::Towels})
                if (Doors[I].Needs(Task) && Doors[I].Complete(Task)) Turned += Days.Discover(I, Task) != INDEX_NONE;
            Doors[I].Inspect();
            Turned += Days.Discover(I, 0) != INDEX_NONE;
        }
        // Keep the first of each find, sell the rest.
        const TArray<int32> InBox = Days.Box();
        for (int32 I : InBox)
            if (Days.Finds[I].State == EFindState::Unclaimed && !Days.Display(I, Motel.Day)) Sold += Days.Sell(I, Motel) > 0;
        for (int32 I = 0; I < 4; ++I) Motel.CheckIn(I, Doors[I]);
        if (!Motel.EndDay()) { Honest = false; break; }
        Days.Night(Motel, Motel.Report);
        Honest &= Motel.Books.Cash >= 0 && Motel.Books.Closing(Motel.Day) == Motel.Books.Cash;
        Bounded &= Days.Collected() <= FLostAndFound::Items;
    }
    for (int32 D = 1; D < Motel.Day; ++D)
        AddsUp &= Motel.Books.Closing(D) - Motel.Books.Opening(D) == Motel.Books.DayTotal(D, ELedger::RoomPayment) +
            Motel.Books.DayTotal(D, ELedger::Operating) + Motel.Books.DayTotal(D, ELedger::LostAndFound);
    CHECK(Turned > 30 && Sold > 0 && Days.Collected() > 3, "Sixty days turn up dozens of finds, some kept and some sold");
    CHECK(Honest && AddsUp && Bounded, "With finds, cash never drops below zero and every day's rows still add up");
}

#include "RoadReportChecks.inl"
// Motel levels and the guests each one brings (Growth.h).
#include "GrowthChecks.h"
#include "DonutChecks.inl"
// Regulars have their own file, so their checks stay out of the way of everyone else's.
#include "RegularChecks.inl"
// Room themes have their own file, so their checks stay together.
#include "ThemeChecks.h"
#include "FameChecks.h"

#include "RunnerChecks.inl"

// Runs the clerk for Seconds of desk time, carrying out whatever they get to. Returns jobs done.
static int32 RunClerk(FDeskClerk& Clerk, FReception& Desk, FRoomTurnover* Rooms, float Seconds, int32 Avoid = INDEX_NONE, bool Free = true, FRegulars* Book = nullptr)
{
    int32 Done = 0;
    for (float T = 0; T < Seconds; T += 1.f)
    {
        const FClerkTask Task = Clerk.Work(1.f, Desk, Rooms, Avoid, Free, Book);
        if (Task.Job != EClerkJob::None) Done += FDeskClerk::Do(Task, Desk, Rooms, Book);
    }
    return Done;
}

// The clerk and the regulars: the clerk gives a regular their wish or leaves them for the owner.
static void ClerkRegularChecks()
{
    using RegularSim::FMotel;
    using G = FRegulars;
    Section("The clerk and the regulars");
    {
        FMotel M;
        FDeskClerk Clerk;
        Clerk.Hire();
        const bool Came = M.Until(G::Dale);
        M.Desk.Report = 0;
        // Room 104 still needs cleaning; the other three are ready.
        M.Rooms[3] = FRoomTurnover{};
        M.Rooms[3].Occupy();
        M.Rooms[3].Checkout(Chore::Bed);
        const bool Dirty = M.Rooms[3].State() == ERoomState::Dirty && M.Rooms[0].Available();
        CHECK(Came && Dirty && FDeskClerk::BestRoom(M.Desk, M.Rooms, INDEX_NONE) != INDEX_NONE &&
            FDeskClerk::BestRoom(M.Desk, M.Rooms, INDEX_NONE, &M.Book) == INDEX_NONE,
            "With Room 104 not ready the clerk has other rooms, but none for Dale");
        CHECK(RunClerk(Clerk, M.Desk, M.Rooms, 60, INDEX_NONE, true, &M.Book) == 0 && M.Desk.Staying() == 0 && Clerk.State == EClerkState::Stuck &&
            Clerk.Hold == EClerkHold::Wish && !Clerk.NeedsDecision() && Clerk.Status(M.Desk, M.Rooms, INDEX_NONE, &M.Book) == FString("Dale is waiting for Room 104"),
            "The clerk keeps Dale waiting for Room 104 and never seats him in a room that costs a star");
        CHECK(M.Book.RoomToReady(M.Desk, M.Rooms) == 3, "The housekeeper is still sent to Room 104 first while the clerk holds Dale");
        CHECK(!FDeskClerk::CheckIn(M.Desk, 0, M.Rooms, &M.Book) && M.Desk.Staying() == 0, "The clerk's check-in refuses a room that misses the wish");
        CleanAndInspect(M.Rooms[3]);
        const int32 Served = M.Desk.DeskServed;
        CHECK(RunClerk(Clerk, M.Desk, M.Rooms, 6, INDEX_NONE, true, &M.Book) == 1 && M.Desk.Stays[3].Visitor == G::Visitor(G::Dale) &&
            M.Book.Memory[G::Dale].Seated == 1 && M.Desk.DeskServed == Served + 1,
            "Once Room 104 is ready the clerk seats Dale in his favorite room and the stay is noted");
        const bool Closed = M.Night();
        M.Desk.Report = 0;
        Clerk.NewDay();
        Clerk.Sleepy = false;
        const int32 Jobs = RunClerk(Clerk, M.Desk, M.Rooms, 30, INDEX_NONE, true, &M.Book);
        const FRegularMemory& Mem = M.Book.Memory[G::Dale];
        CHECK(Closed && Jobs >= 1 && Mem.Visits == 1 && Mem.Kept == 1 && !Mem.Seated && !Mem.Snubbed && Mem.Due > M.Desk.Day &&
            !M.Desk.Receipts.Last().Snubbed, "The clerk takes Dale's bill and he remembers a stay with his wish granted");
    }
    {
        // Dot's wish is about the price, so the clerk asks no more than the rate in her book.
        FMotel M;
        FDeskClerk Clerk;
        Clerk.Hire();
        const bool Came = M.Until(G::Dot);
        M.Desk.Report = 0;
        M.Book.Memory[G::Dot].LastRate = M.Desk.Lowest(0);
        const int32 Book = M.Book.Memory[G::Dot].LastRate;
        for (int32 I = 0; I < 4; ++I) M.Desk.Prices[I] = 80;
        const int32 Jobs = RunClerk(Clerk, M.Desk, M.Rooms, 6, INDEX_NONE, true, &M.Book);
        int32 Paid = 0;
        for (const FStay& S : M.Desk.Stays) if (S.Visitor == G::Visitor(G::Dot)) Paid = S.Rate;
        CHECK(Came && Jobs == 1 && M.Book.Memory[G::Dot].Seated == 1 && Paid == Book && M.Desk.Price(0) == 80 && M.Desk.Price(1) == 80,
            "The clerk seats Dot at the rate in her book, whatever the board says, and leaves the board alone");
    }
    {
        // Vern only gets a room he hasn't investigated.
        FMotel M;
        FDeskClerk Clerk;
        Clerk.Hire();
        const bool Came = M.Until(G::Vern);
        M.Desk.Report = 0;
        M.Book.Memory[G::Vern].Rooms = 0b1011;
        const int32 Jobs = RunClerk(Clerk, M.Desk, M.Rooms, 6, INDEX_NONE, true, &M.Book);
        CHECK(Came && Jobs == 1 && M.Desk.Stays[2].Visitor == G::Visitor(G::Vern) && M.Book.Memory[G::Vern].Seated == 1,
            "The clerk gives Vern the one room he hasn't investigated");
    }
    {
        // An ordinary walk-in is treated just as before, with or without the regulars' book.
        FMotel A, B;
        FDeskClerk CA, CB;
        CA.Hire();
        CB.Hire();
        A.Checkouts();
        B.Checkouts();
        A.Desk.Report = B.Desk.Report = 0;
        const int32 JA = RunClerk(CA, A.Desk, A.Rooms, 60), JB = RunClerk(CB, B.Desk, B.Rooms, 60, INDEX_NONE, true, &B.Book);
        bool Same = JA == JB && JA > 0;
        for (int32 I = 0; I < 4; ++I) Same &= A.Desk.Stays[I].Visitor == B.Desk.Stays[I].Visitor;
        CHECK(Same, "The regulars' book changes nothing about how the clerk seats ordinary walk-ins");
    }
}

static void CrewChecks()
{
    using R = FReception;
    Section("A crew on the payroll");
    {
        FReception Desk;
        FRoomTurnover Rooms[4];
        CHECK(R::WageOf(Crew::Housekeeper) == 35 && R::WageOf(Crew::Clerk) == 45 && FHousekeeper::Wage == 35 && FDeskClerk::Wage == 45,
            "The housekeeper is paid $35 a night and the clerk $45");
        CHECK(Desk.Employ(Crew::Housekeeper) && Desk.Employ(Crew::Clerk) && Desk.Payroll == 80 && Desk.WagesDue == 80 &&
            Desk.Spendable() == 150 - R::NightlyCost - 80, "Each hire's wage for today is held back from spending");
        CHECK(!Desk.Employ(Crew::Clerk) && !Desk.Employ(7) && !Desk.Employ(-1) && Desk.Payroll == 80, "Nobody can be hired twice, and unknown jobs are refused");
        CHECK(Desk.Floor() == 70, "The lowest room rate counts the housekeeper's wage only, however big the crew");
        Desk.Dismiss(Crew::Clerk);
        CHECK(Desk.Payroll == 35 && Desk.WagesDue == 80 && Desk.Employs(Crew::Housekeeper) && !Desk.Employs(Crew::Clerk),
            "Letting the clerk go stops tomorrow's wage; today's is still owed");
        Desk.Books.Cash = R::NightlyCost + 80;
        CHECK(Desk.Spendable() == 0 && Desk.Employ(Crew::Clerk) && Desk.WagesDue == 80, "Hiring them back the same day costs nothing more");
        Desk.Dismiss(Crew::Clerk);
        Desk.Books.Cash = 150;
        CHECK(Desk.CheckIn(0, Rooms[0]) && Desk.EndDay() && Desk.Books.DayTotal(1, ELedger::Wages) == -80 && Desk.WagesDue == 35 &&
            Desk.Books.Cash == 150 - R::NightlyCost - 80, "The night pays everyone who worked that day, once");
        Desk.Collect(0, Rooms[0]);
        CleanAndInspect(Rooms[0]);
        CHECK(Desk.CheckIn(0, Rooms[0]) && Desk.EndDay() && Desk.Books.DayTotal(2, ELedger::Wages) == -35 && Desk.Worked == 1 << Crew::Housekeeper,
            "The night after, the clerk who was let go is paid nothing more");
        FReception Poor;
        Poor.Books.Cash = R::NightlyCost + 35 + 44;
        CHECK(Poor.Employ(Crew::Housekeeper) && !Poor.Employ(Crew::Clerk) && Poor.Payroll == 35, "A second hire needs their own wage in spendable cash");
    }
    {
        // A crew the motel can't afford: one cheap room a night with both on the books.
        FReception Desk;
        FRoomTurnover Rooms[4];
        Desk.Books.Cash = R::NightlyCost + 80;
        Desk.Employ(Crew::Housekeeper);
        Desk.Employ(Crew::Clerk);
        Desk.Buy(ELedger::Supplies, 70);
        while (Desk.SetRate(0, -1)) {}
        Desk.Next = 2;
        CHECK(Desk.Books.Cash == 30 && Desk.CheckIn(0, Rooms[0]) && Desk.EndDay() && Desk.Books.Cash == 0 && Desk.OwedPower == 0 &&
            Desk.OwedWages == 25 && Desk.Books.DayTotal(1, ELedger::Wages) == -10,
            "A short till pays the power first, then the housekeeper, whose unpaid wage waits for the morning");
        CHECK(Desk.WalkedOut == 1 << Crew::Clerk && !Desk.Employs(Crew::Clerk) && Desk.Employs(Crew::Housekeeper) && Desk.Payroll == 35 && Desk.WagesDue == 35 &&
            Desk.BackPay == 45, "The clerk, whom the till couldn't pay at all, goes home and is owed the day as back pay");
        CHECK(Desk.Collect(0, Rooms[0]) && Desk.Books.Cash == 70 - 25 && !Desk.OwedWages && Desk.Books.Cash >= R::RoomSupplies,
            "The morning's first bill covers the housekeeper's wage and leaves a room's supplies, as before");
        CleanAndInspect(Rooms[0]);
        CHECK(Desk.CheckIn(0, Rooms[0]) && Desk.EndDay() && !Desk.WalkedOut && Desk.Employs(Crew::Housekeeper) && Desk.BackPay == 45 &&
            Desk.Books.DayTotal(2, ELedger::Wages) == -25 - (Desk.OwedWages ? 35 - Desk.OwedWages : 35),
            "The housekeeper is never sent home by a short till, and back pay never comes out of the till by itself");
        // Reviewer's dodge: free work by letting the till run dry and hiring again each morning. Back pay closes it.
        Desk.Collect(0, Rooms[0]);
        const int32 Spare = Desk.Spendable();
        CHECK(Spare < 45 + 45 && !Desk.Employ(Crew::Clerk) && Desk.BackPay == 45, "The clerk won't come back until the back pay and today's wage are both in the till");
        Desk.Books.Record(Desk.Day, ELedger::RoomPayment, 200);
        const int32 Cash = Desk.Books.Cash, PaidSoFar = Desk.Books.Total(ELedger::Wages);
        CHECK(Desk.Employ(Crew::Clerk) && Desk.BackPay == 0 && Desk.Books.Cash == Cash - 45 && Desk.Books.Total(ELedger::Wages) == PaidSoFar - 45 &&
            Desk.WagesDue == 80, "Hiring them back settles the back pay on the spot and holds today's wage as usual");
        // Paid in part: the clerk takes what there is and still leaves.
        FReception Part;
        FRoomTurnover PR[4];
        Part.Employ(Crew::Clerk);
        Part.Buy(ELedger::Supplies, 100);
        CHECK(Part.Floor() == R::MinRate && Part.Books.Cash == 50 && Part.CheckIn(0, PR[0]) && Part.EndDay() && Part.Books.Cash == 0 &&
            Part.Books.DayTotal(1, ELedger::Wages) == -30 && Part.WalkedOut == 1 << Crew::Clerk && !Part.OwedWages && !Part.Payroll && Part.BackPay == 15,
            "A clerk paid $30 of $45 takes it, goes home and is owed the other $15; a clerk alone doesn't raise the lowest rate");
        // Let go by the owner earlier that day: still paid what the till has, and nobody walks out.
        FReception Gone;
        FRoomTurnover GR[4];
        Gone.Employ(Crew::Clerk);
        Gone.Dismiss(Crew::Clerk);
        CHECK(Gone.CheckIn(0, GR[0]) && Gone.EndDay() && !Gone.WalkedOut && Gone.Books.DayTotal(1, ELedger::Wages) == -45 && Gone.WagesDue == 0 && !Gone.BackPay,
            "A clerk let go during the day is paid for it that night");
        FReception Dodge;
        FRoomTurnover DR[4];
        Dodge.Books.Cash = R::NightlyCost + 45;
        Dodge.Employ(Crew::Clerk);
        Dodge.Buy(ELedger::Supplies, 65);
        Dodge.Dismiss(Crew::Clerk);
        CHECK(Dodge.CheckIn(0, DR[0]) && Dodge.EndDay() && !Dodge.WalkedOut && Dodge.BackPay == 45,
            "Letting the clerk go before an empty till closes the night still leaves their day owed");
        bool Adds = true;
        for (int32 D = 1; D < Desk.Day; ++D)
            Adds &= Desk.Books.Closing(D) - Desk.Books.Opening(D) == Desk.Books.DayTotal(D, ELedger::RoomPayment) +
                Desk.Books.DayTotal(D, ELedger::Operating) + Desk.Books.DayTotal(D, ELedger::Wages) + Desk.Books.DayTotal(D, ELedger::Supplies);
        CHECK(Adds && Desk.Books.Closing(Desk.Day) == Desk.Books.Cash, "Through all of it every day's rows add up to the change in cash");
    }
    {
        // A crew the motel can afford is never sent home: four rooms a night at the usual rates.
        FReception Desk;
        FRoomTurnover Rooms[4];
        FDeskClerk Clerk;
        Desk.Employ(Crew::Housekeeper);
        Desk.Employ(Crew::Clerk);
        Clerk.Hire();
        bool Kept = true;
        for (int32 Night = 0; Night < 40; ++Night)
        {
            for (FRoomTurnover& Room : Rooms) if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
            RunClerk(Clerk, Desk, Rooms, 120);
            Kept &= Desk.Staying() > 0 && Desk.EndDay() && !Desk.WalkedOut && !Desk.OwedWages;
            Clerk.NewDay();
            // The owner reads the summary and starts the day; the clerk then collects the bills.
            Desk.Report = 0;
            RunClerk(Clerk, Desk, Rooms, 60);
        }
        CHECK(Kept && Desk.Payroll == 80 && Desk.Books.Cash > 1000, "A full motel pays both wages every night and still gets richer");
        std::printf("        (40 nights with housekeeper and clerk: $%d in the till, rated %d.%d)\n", Desk.Books.Cash, Desk.Rating() / 10, Desk.Rating() % 10);
    }
}

static void ClerkChecks()
{
    using R = FReception;
    Section("Front desk clerk");
    {
        FReception Desk;
        FRoomTurnover Rooms[4];
        FDeskClerk Clerk;
        CHECK(!Clerk.Hired() && Clerk.Work(60, Desk, Rooms, INDEX_NONE, true).Job == EClerkJob::None && Desk.Staying() == 0,
            "Nobody works the desk until a clerk is hired");
        Clerk.Hire();
        // June, a road tripper who doesn't mind the office, hopes to pay $79.
        CHECK(FDeskClerk::BestRoom(Desk, Rooms, INDEX_NONE) == 1, "A guest who doesn't mind the office gets the dearest room beside it, keeping the quiet end free");
        CHECK(Clerk.Work(5, Desk, Rooms, INDEX_NONE, true).Job == EClerkJob::None && Clerk.State == EClerkState::Serving,
            "A check-in takes the clerk a few seconds");
        const FClerkTask First = Clerk.Work(1, Desk, Rooms, INDEX_NONE, true);
        CHECK(First.Job == EClerkJob::CheckIn && First.Room == 1 && FDeskClerk::Do(First, Desk, Rooms) && Desk.Stays[1].Visitor == 0 &&
            Desk.Stays[1].Rate == 80 && Desk.Price(1) == 70 && Rooms[1].State() == ERoomState::Occupied && Desk.DeskServed == 1,
            "The clerk checks June into Room 102 at what she hopes to pay, and the board keeps the owner's $70");
        CHECK(Desk.Stays[1].Budget == Desk.WillPay(0) + FDeskClerk::Charm, "Great with guests: June now hopes to pay $5 more than she walked in with");
        // Ben wants quiet: only 103 and 104 will do.
        CHECK(FDeskClerk::BestRoom(Desk, Rooms, INDEX_NONE) == 3 && FDeskClerk::BestRoom(Desk, Rooms, 3) == 2,
            "A quiet guest gets the dearest quiet room, but never the room the owner is standing in");
        CHECK(RunClerk(Clerk, Desk, Rooms, 6, INDEX_NONE, false) == 0 && Desk.Staying() == 1, "The clerk stands by while the owner is using the desk");
        CHECK(RunClerk(Clerk, Desk, Rooms, 30) == 3 && Desk.Staying() == 4 && Desk.Customer() == INDEX_NONE && Clerk.State == EClerkState::Idle,
            "Left alone, the clerk fills the motel");
        bool NoStarsLost = true;
        for (int32 I = 0; I < 4; ++I)
        {
            const FStay& S = Desk.Stays[I];
            NoStarsLost &= S.Rate <= S.Budget && !(R::Profile(S.Visitor).Quiet && Desk.Noisy(I));
        }
        CHECK(NoStarsLost, "Nobody the clerk checked in will take a star off for price or noise");
        // Wake-up calls are booked; towel runs are left for the owner.
        Desk.Raise(3);
        Desk.Raise(1);
        CHECK(Desk.Stays[3].Ask == GuestAsk::WakeUp && Desk.Stays[1].Ask == GuestAsk::Towels && RunClerk(Clerk, Desk, Rooms, 20) == 1 &&
            Desk.Stays[3].AskState == EAskState::Answered && Desk.Stays[1].AskState == EAskState::Waiting,
            "The clerk books a wake-up call and leaves the towel run to the owner");
        CHECK(Desk.EndDay() && Desk.DeskServedClosed == 4 && Desk.DeskServed == 0, "The day's summary knows how many guests the clerk saw to");
        Clerk.NewDay();
        CHECK(RunClerk(Clerk, Desk, Rooms, 20) == 0 && Desk.Due() != INDEX_NONE, "The clerk waits while the day's summary is on the desk screen");
        Desk.Report = 0;
        CHECK(RunClerk(Clerk, Desk, Rooms, 30) == 4 && Desk.Due() == INDEX_NONE && Desk.Receipts.Num() == 4 && Desk.DeskServed == 4,
            "In the morning the clerk collects every bill");
        bool FiveStars = true;
        for (const FReceipt& Bill : Desk.Receipts) FiveStars &= Bill.Stars == (Bill.Missed ? 4 : 5);
        CHECK(FiveStars && Desk.Receipts[1].Missed == GuestAsk::Towels, "Only the towels nobody took cost a star");
    }
    {
        // Rates set by hand past what the guest hopes for don't get in the clerk's way.
        FReception Desk;
        FRoomTurnover Rooms[4];
        FDeskClerk Clerk;
        Clerk.Hire();
        for (int32 I = 0; I < 4; ++I) Desk.SetRate(I, 6);
        CHECK(Desk.Price(0) == 95 && !Desk.TooDear(0) && FDeskClerk::BestRoom(Desk, Rooms, INDEX_NONE) == 1 && FDeskClerk::Asks(Desk, 1) == 80,
            "The owner could sell June a $95 room for a lost star or two; the clerk asks her for $80");
        CHECK(RunClerk(Clerk, Desk, Rooms, 6) == 1 && Desk.Stays[1].Rate == 80 && Desk.Price(1) == 100, "The clerk sells Room 102 for $80, and its own rate stays $100");
        for (int32 I : {0, 2, 3}) { Rooms[I].Occupy(); Rooms[I].Checkout(Chore::Full); }
        CHECK(RunClerk(Clerk, Desk, Rooms, 20) == 0 && Clerk.State == EClerkState::Stuck && Clerk.Hold == EClerkHold::NoRoom && !Clerk.NeedsDecision(),
            "With no room ready the clerk says so, and that needs cleaning, not a decision");
        // Ben wants quiet and only the rooms beside the office are ready; then the owner is standing in the one that would do.
        FReception Noise;
        FRoomTurnover NR[4];
        FDeskClerk Second;
        Second.Hire();
        Noise.Next = 1;
        NR[2].Occupy();
        NR[2].Checkout(Chore::Full);
        CHECK(RunClerk(Second, Noise, NR, 10, 3) == 0 && Second.Hold == EClerkHold::OwnerInRoom && !Second.NeedsDecision() &&
            Second.Status(Noise, NR, 3) == FString(TEXT("Waiting for you to leave Room 104")),
            "When the only room that suits is the one the owner is standing in, the clerk waits for them to leave it");
        NR[3].Occupy();
        NR[3].Checkout(Chore::Full);
        CHECK(RunClerk(Second, Noise, NR, 10) == 0 && Second.Hold == EClerkHold::Noise && Second.NeedsDecision() &&
            Second.Status(Noise, NR, INDEX_NONE) == FString(TEXT("Ben Ortiz needs a quiet room")),
            "When only rooms beside the office are ready for a quiet guest, the clerk says it is the noise");
        // A poor rating at the lowest rates: nothing left to lower, so the owner has to check the guest in.
        FReception Low;
        FRoomTurnover LowRooms[4];
        Low.Employ(Crew::Housekeeper);
        for (int32 I = 0; I < R::ReviewWindow; ++I) Low.Receipts.Add({0, 0, 65, 1, 2});
        for (int32 I = 0; I < 4; ++I) while (Low.SetRate(I, -1)) {}
        Low.Next = 2;
        CHECK(Low.WillPay(2) == 50 && FDeskClerk::Holding(Low, LowRooms, INDEX_NONE) == EClerkHold::Price && !Low.TooDear(0),
            "At a two-star rating with rates on the floor, Maya is the owner's to check in: the clerk won't cost a star");
        FReception Quiet;
        FRoomTurnover QR[4];
        Quiet.Next = 1;
        QR[2].Occupy();
        QR[3].Occupy();
        CHECK(FDeskClerk::BestRoom(Quiet, QR, INDEX_NONE) == INDEX_NONE, "Ben is never put beside the office");
        Quiet.Books.Cash = 300;
        Quiet.Refurbish(0);
        CHECK(FDeskClerk::BestRoom(Quiet, QR, INDEX_NONE) == 0 && Quiet.Price(0) == 75, "A refurbished Room 101 is quiet enough for him");
    }
    {
        // The quirk's downside: a nap on a slow day. Rare, short and never costly.
        FReception Desk;
        FRoomTurnover Rooms[4];
        FDeskClerk Clerk;
        Clerk.Hire();
        RunClerk(Clerk, Desk, Rooms, 40);
        CHECK(!Clerk.Sleepy && RunClerk(Clerk, Desk, Rooms, 600) == 0 && Clerk.State == EClerkState::Idle && Clerk.Naps == 0,
            "The clerk never naps on the day they are hired");
        int32 SleepyDays = 0, Longest = 0, Gap = 0;
        bool EarlyNap = false;
        for (int32 Day = 0; Day < 600; ++Day)
        {
            Clerk.NewDay();
            SleepyDays += Clerk.Sleepy;
            EarlyNap |= Clerk.Sleepy && Day < 2;
            Gap = Clerk.Sleepy ? 0 : Gap + 1;
            Longest = FMath::Max(Longest, Gap);
        }
        CHECK(SleepyDays >= 99 && SleepyDays <= 100 && Longest <= 11 && !EarlyNap,
            "One day in every six is a sleepy one, never the first two, and never more than eleven days apart");
        std::printf("        (%d sleepy days in 600, longest gap %d)\n", SleepyDays, Longest);
        while (!Clerk.Sleepy) Clerk.NewDay();
        // Letting go and hiring back the same day doesn't cancel a sleepy day, and the boss at the desk keeps them awake.
        Clerk.LetGo();
        Clerk.Hire();
        CHECK(Clerk.Sleepy && !Clerk.Napped && RunClerk(Clerk, Desk, Rooms, 60, INDEX_NONE, false) == 0 && Clerk.State == EClerkState::Idle && Clerk.Naps == 0,
            "A rehire doesn't cancel a sleepy day, and nobody dozes off beside the boss");
        Desk.Report = 1;
        CHECK(RunClerk(Clerk, Desk, Rooms, 60) == 0 && Clerk.State == EClerkState::Idle && Clerk.Naps == 0, "Nor while waiting for the owner to start the day");
        Desk.Report = 0;
        CHECK(RunClerk(Clerk, Desk, Rooms, 19) == 0 && Clerk.State == EClerkState::Idle && Clerk.Work(1, Desk, Rooms, INDEX_NONE, true).Job == EClerkJob::None &&
            Clerk.State == EClerkState::Napping && Clerk.Naps == 1, "On a sleepy day, twenty quiet seconds and the clerk nods off");
        CHECK(Clerk.Wake() && Clerk.State == EClerkState::Idle && !Clerk.Wake(), "The owner coming to the desk wakes them at once");
        CHECK(RunClerk(Clerk, Desk, Rooms, 600) == 0 && Clerk.State == EClerkState::Idle && Clerk.Naps == 1, "One nap a day at most");
        // A phone ringing wakes them before long.
        Desk.Raise(0);
        Desk.Raise(1);
        Desk.Raise(2);
        Desk.Raise(3);
        while (!Clerk.Sleepy) Clerk.NewDay();
        Clerk.NewDay();
        while (!Clerk.Sleepy) Clerk.NewDay();
        for (int32 I = 0; I < 4; ++I) Desk.Stays[I].AskState = EAskState::Quiet;
        RunClerk(Clerk, Desk, Rooms, 20);
        CHECK(Clerk.State == EClerkState::Napping, "Asleep again on another sleepy day");
        CHECK(Clerk.Naps == 2 && Desk.Raise(3) && RunClerk(Clerk, Desk, Rooms, 11) == 0 && Clerk.State == EClerkState::Napping &&
            RunClerk(Clerk, Desk, Rooms, 1 + 6) == 1 && Desk.Stays[3].AskState == EAskState::Answered,
            "A ringing phone wakes the clerk within twelve seconds, and the call is booked");
        // Even a call that comes in at the last second is booked at closing time.
        FReception Late;
        FRoomTurnover LR[4];
        FDeskClerk Sleeper;
        Sleeper.Hire();
        Late.Next = 1;
        Late.CheckIn(3, LR[3]);
        Late.Raise(3);
        Sleeper.State = EClerkState::Napping;
        CHECK(Sleeper.CloseUp(Late) == 1 && Late.EndDay() && Late.Collect(3, LR[3]) && Late.Receipts.Last().Stars == 5 && Late.Receipts.Last().Tip == R::ThankYouTip,
            "A wake-up call still waiting at closing time is booked, nap or no nap, so it never costs a star");
        FDeskClerk Nobody;
        FReception Unstaffed;
        FRoomTurnover UR[4];
        Unstaffed.Next = 1;
        Unstaffed.CheckIn(3, UR[3]);
        Unstaffed.Raise(3);
        CHECK(Nobody.CloseUp(Unstaffed) == 0 && Unstaffed.Stays[3].AskState == EAskState::Waiting, "Without a clerk, nobody books it for the owner");
    }
    {
        // Saving: who is on the books, what the clerk did today and the rest of their day.
        FMotelSnapshot Before;
        Before.Desk.Employ(Crew::Housekeeper);
        Before.Desk.Employ(Crew::Clerk);
        Before.Desk.Dismiss(Crew::Housekeeper);
        Before.Desk.BackPay = 15;
        Before.ClerkDays = 9;
        Before.ClerkSlot = 4;
        Before.Desk.DeskServed = 3;
        Before.Desk.DeskServedClosed = 5;
        Before.Desk.OwedWages = 20;
        Before.ClerkSleepy = true;
        Before.ClerkNapped = true;
        Before.ClerkSeed = 0xABCD1234u;
        Before.Hired = false;
        FMotelSnapshot After;
        CHECK(After.Read(Before.Write()) && After.Desk.Employs(Crew::Clerk) && !After.Desk.Employs(Crew::Housekeeper) && !After.Hired &&
            After.Desk.Payroll == 45 && After.Desk.WagesDue == 80 && After.Desk.OwedWages == 20 && After.Desk.DeskServed == 3 &&
            After.Desk.DeskServedClosed == 5 && After.ClerkSleepy && After.ClerkNapped && After.ClerkSeed == 0xABCD1234u &&
            After.Desk.BackPay == 15 && After.ClerkDays == 9 && After.ClerkSlot == 4,
            "A save keeps the crew, wages owed and the clerk's day");
        FMotelSnapshot LetGoToday;
        LetGoToday.Desk.Employ(Crew::Clerk);
        LetGoToday.Desk.Dismiss(Crew::Clerk);
        CHECK(After.Read(LetGoToday.Write()) && !After.Desk.Employs(Crew::Clerk) && After.Desk.Worked == 1 << Crew::Clerk && After.Desk.WagesDue == 45 && !After.Desk.Payroll,
            "A clerk let go today is still owed today's wage after a save and load");
        const FString Cheap = TEXT("version=1\nday=4\nowedpower=20\nowedwages=35\nhired=1\npayroll=35\nstay.0.visitor=1\nstay.0.rate=0\nstay.0.night=3\n");
        FMotelSnapshot Edited;
        CHECK(Edited.Read(Cheap) && Edited.Desk.Stays[0].Rate >= R::MinRate && Edited.Desk.Collect(0, Edited.Rooms[0]) && Edited.Desk.Books.Cash >= 0,
            "An edited save can't hold a bill too small to cover what the till was short");
        // A save from before the clerk existed: housekeeper hired, wage due, no crew lists.
        const FString Old = TEXT("version=1\nday=4\npayroll=35\nwagesdue=35\nhired=1\n");
        FMotelSnapshot Loaded;
        CHECK(Loaded.Read(Old) && Loaded.Hired && Loaded.Desk.Employs(Crew::Housekeeper) && !Loaded.Desk.Employs(Crew::Clerk) &&
            Loaded.Desk.Payroll == 35 && Loaded.Desk.WagesDue == 35, "An older save still has its housekeeper and no clerk");
        const FString LetGo = TEXT("version=1\nday=4\npayroll=0\nwagesdue=35\nhired=0\n");
        CHECK(Loaded.Read(LetGo) && !Loaded.Hired && Loaded.Desk.Payroll == 0 && Loaded.Desk.WagesDue == 35,
            "An older save where the housekeeper was let go today still owes that day's wage");
        const FString Damaged = TEXT("version=1\nday=4\ncrew=99\nworked=0\nhired=1\n");
        CHECK(Loaded.Read(Damaged) && Loaded.Desk.OnBooks < 1 << Crew::Count && (Loaded.Desk.Worked & Loaded.Desk.OnBooks) == Loaded.Desk.OnBooks &&
            Loaded.Desk.Payroll == R::Wages(Loaded.Desk.OnBooks) && Loaded.Desk.WagesDue == R::Wages(Loaded.Desk.Worked),
            "A damaged save can't leave wages out of step with who is on the books");
    }
    {
        // The store page's staff buttons, from the top. HandymanChecks.inl checks the row below.
        FSupplier Shop;
        Shop.StaffPage = true;
        CHECK(Shop.Button({FSupplier::BuyX, FSupplier::UpgradeTop}) == FSupplier::StaffButton &&
            Shop.Button({FSupplier::BuyX, FSupplier::StaffRowY(Crew::Clerk)}) == FSupplier::ClerkButton &&
            Shop.Button({FSupplier::BuyX, FSupplier::UpgradeTop + FSupplier::StaffStep / 2}) == INDEX_NONE &&
            Shop.Button({0, FSupplier::UpgradeTop}) == INDEX_NONE, "The Staff page has a button for each hire and nothing between them");
    }
    {
        // QA's soft lock again with a clerk at the desk: an owner who only cleans and orders, 200 nights a run.
        unsigned Seed = 2468;
        auto Roll = [&](int32 N) { Seed = Seed * 1103515245u + 12345u; return int32((Seed >> 16) % unsigned(N)); };
        int32 Stuck = 0, Negative = 0, Nights = 0, Walked = 0;
        for (int32 Run = 0; Run < 160; ++Run)
        {
            FReception Desk;
            FRoomTurnover Rooms[4];
            FDeskClerk Clerk;
            int32 Units[3] = {Roll(5), Roll(5), Roll(5)};
            Desk.Employ(Crew::Housekeeper);
            if (Desk.Employ(Crew::Clerk)) Clerk.Hire();
            if (Run % 2) for (int32 I = 0; I < R::ReviewWindow; ++I) Desk.Receipts.Add({0, 0, 65, 1, 1});
            for (int32 Night = 0; Night < 200; ++Night)
            {
                Desk.Report = 0;
                // The owner collects by hand if the clerk has gone home.
                if (Clerk.Hired()) RunClerk(Clerk, Desk, Rooms, 40);
                while (Desk.Due() != INDEX_NONE) { const int32 I = Desk.Due(); Desk.Collect(I, Rooms[I]); }
                Negative += Desk.Books.Cash < 0;
                if (Run % 4 >= 2) for (int32 I = 0; I < 4; ++I) Desk.SetRate(I, Roll(3) - 1);
                for (FRoomTurnover& Room : Rooms)
                {
                    if (Room.State() != ERoomState::Dirty) continue;
                    for (int32 P = 0; P < 3; ++P)
                        if (!Units[P] && Desk.Buy(ELedger::Supplies, FSupplier::Price(P))) Units[P] += 4;
                    if (Units[0] && Units[1] && Units[2])
                    {
                        for (int32 P = 0; P < 3; ++P) --Units[P];
                        CleanAndInspect(Room);
                    }
                }
                if (Clerk.Hired()) RunClerk(Clerk, Desk, Rooms, 40);
                // Whoever the clerk wouldn't place, the owner places wherever they'll go, dropping rates if need be.
                for (int32 Tries = 0; Tries < 40 && Desk.Customer() != INDEX_NONE; ++Tries)
                {
                    int32 Pick = INDEX_NONE;
                    for (int32 I = 0; I < 4; ++I)
                        if (Rooms[I].Available() && !Desk.TooDear(I)) Pick = I;
                    if (Pick != INDEX_NONE) { Desk.CheckIn(Pick, Rooms[Pick]); continue; }
                    bool Lowered = false;
                    for (int32 I = 0; I < 4; ++I) if (Rooms[I].Available()) Lowered |= Desk.SetRate(I, -1);
                    if (!Lowered) break;
                }
                if (!Desk.Staying()) { ++Stuck; break; }
                Clerk.CloseUp(Desk);
                Desk.EndDay();
                if ((Desk.WalkedOut >> Crew::Clerk) & 1) { Clerk.LetGo(); ++Walked; }
                Clerk.NewDay();
                ++Nights;
            }
        }
        CHECK(Stuck == 0 && Negative == 0 && Nights == 160 * 200, "With a clerk and a housekeeper on the books, no run gets stuck and cash never drops below zero");
        std::printf("        (%d nights played, %d stuck, %d below zero, clerk sent home in %d of 160 runs)\n", Nights, Stuck, Negative, Walked);
    }
}

static void RepairChecks()
{
    using R = FReception;
    Section("Breakdowns and repairs");
    {
        FReception Desk;
        FVending Machines;
        FRepairs Fix;
        CHECK(Fix.Count() == 0 && Fix.First() == INDEX_NONE && Fix.Fix(0, Desk, Machines) == FRepairs::EFix::NotBroken && Desk.Books.Cash == 150,
            "A new motel has nothing broken, and mending a working tap does nothing and costs nothing");
        CHECK(!Fix.Break(Fault::IceMachine, Desk, Machines) && !Fix.Break(Fault::DrinksMachine, Desk, Machines) && !Fix.Break(9, Desk, Machines) && !Fix.Break(-1, Desk, Machines),
            "A machine that hasn't been bought can't break, and unknown things are refused");
        CHECK(Fix.Break(1, Desk, Machines) && Fix.IsBroken(1) && !Fix.Break(1, Desk, Machines) && Fix.Count() == 1 && Fix.Drips() == 1 && Fix.Breakdowns == 1,
            "The tap in Room 102 starts to drip, once");
        CHECK(Fix.Prompt(1) == FString(TEXT("Mend Room 102's tap  /  $10 parts")) && Fix.Prompt(0).IsEmpty(), "Aiming at it shows what the parts cost");
        // A dripping tap costs $5 of water a night, on the night's own power and water line.
        FRoomTurnover Rooms[4];
        Desk.CheckIn(0, Rooms[0]);
        CHECK(Fix.PayDrips(Desk) == 5 && Fix.DripDay == 1 && Fix.DripBill == 5 && Desk.EndDay() && Desk.Books.DayTotal(1, ELedger::Operating) == -R::NightlyCost - 5 && Desk.Books.Cash == 150 - 25,
            "A dripping tap adds $5 to the night's power and water");
        CHECK(Fix.Fix(1, Desk, Machines) == FRepairs::EFix::Working && Desk.Books.Cash == 125 - 10 && Desk.Books.DayTotal(2, ELedger::Upgrades) == -10 && Fix.IsBroken(1),
            "The first go with the toolbox buys the parts");
        CHECK(Fix.Prompt(1) == FString(TEXT("Keep mending Room 102's tap  /  2 of 3")) && Fix.Fix(1, Desk, Machines) == FRepairs::EFix::Working &&
            Desk.Books.Cash == 115 && Fix.Fix(1, Desk, Machines) == FRepairs::EFix::Mended && !Fix.IsBroken(1) && Fix.Mended == 1 && Desk.Books.Cash == 115,
            "Two more goes mend it, and the parts are paid for only once");
        CHECK(Fix.PayDrips(Desk) == 0, "A mended tap wastes no water");
        // Not enough cash for parts: nothing happens, and tonight's power stays in the till.
        FReception Poor;
        FRepairs Stuck;
        Poor.Books.Cash = R::NightlyCost + 9;
        Stuck.Break(0, Poor, Machines);
        CHECK(Stuck.Fix(0, Poor, Machines) == FRepairs::EFix::Short && Stuck.NextStep(0) == 0 && Poor.Books.Cash == 29 && Stuck.IsBroken(0),
            "Without $10 to spare the tap stays broken and nothing is charged");
        Poor.Books.Cash = R::NightlyCost + 3;
        CHECK(Stuck.PayDrips(Poor) == 3 && Poor.Books.Cash == R::NightlyCost && Stuck.PayDrips(Poor) == 0,
            "The wasted water only comes out of spare cash: tonight's power stays in the till, and a till with nothing spare is let off");
        // Reviewer's case: the owner kept exactly the promised reserve, and a drip must not cost them the clerk.
        FReception Crewed;
        FRoomTurnover CR[4];
        FVending None;
        FRepairs Drip;
        Crewed.Books.Cash = 400;
        Crewed.Employ(Crew::Housekeeper);
        Crewed.Employ(Crew::Clerk);
        Crewed.CheckIn(0, CR[0]);
        Drip.Break(1, Crewed, None);
        Drip.Break(2, Crewed, None);
        Crewed.Buy(ELedger::Upgrades, Crewed.Spendable());
        CHECK(Crewed.Books.Cash == R::NightlyCost + 80 && Drip.PayDrips(Crewed) == 0 && None.CloseNight(Crewed) && !Crewed.WalkedOut && !Crewed.BackPay &&
            !Crewed.OwedWages && Crewed.Books.Cash == 0, "With only the night's reserve in the till, two dripping taps leave the power and both wages paid in full");
    }
    {
        // What each fault costs while it is left.
        FReception Desk;
        FRoomTurnover Rooms[4];
        FVending Machines;
        FRepairs Fix;
        Desk.Books.Cash = 400;
        Machines.Buy(Machine::Ice, Desk);
        Machines.Buy(Machine::Vending, Desk);
        Machines.Load();
        Desk.CheckIn(0, Rooms[0]);
        CHECK(Fix.Break(Fault::IceMachine, Desk, Machines) && Fix.Break(Fault::DrinksMachine, Desk, Machines) && Machines.Down == 3 &&
            !Machines.Runs(Machine::Ice) && !Machines.Runs(Machine::Vending) && Machines.Has(Machine::Ice),
            "Bought machines can break, and the machines are told");
        const FNightSales Dead = Machines.Sell(Desk);
        CHECK(Dead.Takings == 0 && Dead.Items == 0 && Dead.IceBags == 0 && Machines.Stock == 12 && Desk.Books.Total(ELedger::Machines) == 0,
            "Broken machines sell nothing and keep their stock");
        for (int32 Go = 0; Go < FRepairs::Steps; ++Go) Fix.Fix(Fault::IceMachine, Desk, Machines);
        for (int32 Go = 0; Go < FRepairs::Steps; ++Go) Fix.Fix(Fault::DrinksMachine, Desk, Machines);
        const FNightSales Alive = Machines.Sell(Desk);
        CHECK(Machines.Down == 0 && Alive.IceBags == 1 && Alive.Items == 2 && Desk.Books.Total(ELedger::Upgrades) == -140 - 40,
            "Mended for $20 of parts each, they sell to June again");
        FReception Road;
        FVending None;
        FRepairs Letters;
        const int32 Usual = Road.Arrivals();
        CHECK(Usual == 4 && Letters.Break(Fault::Sign, Road, None) && Road.SignOut && Road.Arrivals() == 3 && FRepairs::Parts(Fault::Sign) == 15,
            "A flickering sign brings one walk-in fewer");
        for (int32 I = 0; I < 4; ++I) Road.Receipts.Add({0, 0, 65, 1, 1});
        const int32 Slow = Road.Rating();
        CHECK(Slow < 30 && Slow >= 22 && R::ArrivalsAt(Slow) == 2 && Road.Arrivals() == 2, "A motel already down to two walk-ins loses none to the sign");
        for (int32 I = 0; I < R::ReviewWindow; ++I) Road.Receipts.Add({0, 0, 65, 1, 1});
        CHECK(Road.Arrivals() == 1, "With a dead sign and a one-star rating, one guest still finds the motel, as without it");
        Road.Books.Cash = 100;
        for (int32 Go = 0; Go < FRepairs::Steps; ++Go) Letters.Fix(Fault::Sign, Road, None);
        CHECK(!Road.SignOut && Letters.Count() == 0, "Mending the sign brings the traffic back");
    }
    {
        // How often things break: nothing in the first days, never more than two at once, about one every three or four nights.
        FReception Desk;
        FVending Machines;
        FRepairs Fix;
        Machines.Owned = 3;
        int32 Broke = 0, Most = 0, LongestCalm = 0, Calm = 0, Early = 0, BackToBack = 0, Last = -10, Kinds = 0;
        for (int32 Night = 0; Night < 600; ++Night)
        {
            ++Desk.Day;
            const int32 Thing = Fix.Night(Desk, Machines);
            if (Thing != INDEX_NONE)
            {
                ++Broke;
                Kinds |= 1 << Thing;
                Early += Desk.Day < FRepairs::FirstDay;
                BackToBack += Night - Last <= FRepairs::QuietNights;
                Last = Night;
                Calm = 0;
            }
            else ++Calm;
            LongestCalm = FMath::Max(LongestCalm, Calm);
            Most = FMath::Max(Most, Fix.Count());
            // The owner mends everything every third night.
            if (Night % 3 == 2)
                for (int32 I = 0; I < Fault::Count; ++I)
                    while (Fix.IsBroken(I)) { Desk.Books.Cash = 500; Fix.Fix(I, Desk, Machines); }
        }
        CHECK(Broke > 120 && Broke < 240 && Most <= FRepairs::MostBroken && Early == 0 && BackToBack == 0 && LongestCalm <= FRepairs::SureNights &&
            Kinds == (1 << Fault::WingTap) - 1,
            "Something breaks every three or four nights: never early, never two nights running, never more than two at once, and everything takes its turn (the closed wing's taps never do)");
        std::printf("        (%d breakdowns in 600 nights, longest quiet spell %d nights)\n", Broke, LongestCalm);
        // An owner who never mends anything: two things stay broken and nothing more piles up.
        FRepairs Neglect;
        FReception Lazy;
        Lazy.Day = 10;
        for (int32 Night = 0; Night < 100; ++Night) Neglect.Night(Lazy, Machines);
        CHECK(Neglect.Count() == FRepairs::MostBroken && Neglect.Breakdowns == FRepairs::MostBroken, "Left alone, breakdowns stop at two");
        // Mending everything after long neglect isn't punished with a breakdown the very next night.
        int32 Punished = 0;
        for (int32 Trial = 0; Trial < 200; ++Trial)
        {
            FRepairs Late;
            FReception Owner;
            Late.Seed += Trial * 104729u;
            Owner.Day = 10;
            Owner.Books.Cash = 1000;
            for (int32 Night = 0; Night < 30; ++Night) Late.Night(Owner, Machines);
            for (int32 I = 0; I < Fault::Count; ++I) while (Late.IsBroken(I)) Late.Fix(I, Owner, Machines);
            Punished += Late.Night(Owner, Machines) != INDEX_NONE;
        }
        CHECK(Punished < 120, "After mending everything, the next night is an ordinary one, not a certain breakdown");
        std::printf("        (%d of 200 broke again the next night)\n", Punished);
    }
    {
        // Neglect is never a dead end: 200 nights of an owner who mends nothing still sells rooms and never goes below zero.
        unsigned Seed = 97531;
        auto Roll = [&](int32 N) { Seed = Seed * 1103515245u + 12345u; return int32((Seed >> 16) % unsigned(N)); };
        int32 Stuck = 0, Negative = 0, Nights = 0;
        for (int32 Run = 0; Run < 80; ++Run)
        {
            FReception Desk;
            FRoomTurnover Rooms[4];
            FVending Machines;
            FRepairs Fix;
            Fix.Seed += Run * 7919u;
            int32 Units[3] = {Roll(5), Roll(5), Roll(5)};
            if (Run % 2) Desk.Employ(Crew::Housekeeper);
            // QA's hardest owner: a terrible reputation, the lowest rates and one room sold a night.
            const bool Hard = Run % 4 == 3;
            if (Hard) for (int32 I = 0; I < R::ReviewWindow; ++I) Desk.Receipts.Add({0, 0, 65, 1, 1});
            // Half the runs start with a tap already dripping that is never mended.
            if (Run % 8 >= 4) Fix.Break(Roll(4), Desk, Machines);
            for (int32 Night = 0; Night < 200; ++Night)
            {
                while (Desk.Due() != INDEX_NONE) { const int32 I = Desk.Due(); Desk.Collect(I, Rooms[I]); }
                Negative += Desk.Books.Cash < 0;
                if (Run % 4 >= 2) for (int32 I = 0; I < 4; ++I) while (Desk.SetRate(I, -1)) {}
                for (FRoomTurnover& Room : Rooms)
                {
                    if (Room.State() != ERoomState::Dirty) continue;
                    for (int32 P = 0; P < 3; ++P)
                        if (!Units[P] && Desk.Buy(ELedger::Supplies, FSupplier::Price(P))) Units[P] += 4;
                    if (Units[0] && Units[1] && Units[2])
                    {
                        for (int32 P = 0; P < 3; ++P) --Units[P];
                        CleanAndInspect(Room);
                    }
                }
                for (int32 Tries = 0; Tries < 40 && Desk.Customer() != INDEX_NONE; ++Tries)
                {
                    int32 Pick = INDEX_NONE;
                    for (int32 I = 0; I < 4; ++I)
                        if (Rooms[I].Available() && !Desk.TooDear(I)) Pick = I;
                    if (Pick != INDEX_NONE) { Desk.CheckIn(Pick, Rooms[Pick]); if (Hard) break; continue; }
                    bool Lowered = false;
                    for (int32 I = 0; I < 4; ++I) if (Rooms[I].Available()) Lowered |= Desk.SetRate(I, -1);
                    if (!Lowered) break;
                }
                if (!Desk.Staying()) { ++Stuck; break; }
                Fix.PayDrips(Desk);
                Machines.CloseNight(Desk);
                Fix.Night(Desk, Machines);
                Negative += Desk.Books.Cash < 0;
                ++Nights;
            }
        }
        CHECK(Stuck == 0 && Negative == 0 && Nights == 80 * 200, "An owner who never mends anything still never gets stuck or goes below zero");
        std::printf("        (%d nights played, %d stuck, %d below zero)\n", Nights, Stuck, Negative);
    }
    {
        // Saving keeps what is broken and where the dice left off; a half-done repair starts again.
        FMotelSnapshot Before;
        Before.Vending.Owned = 1 << Machine::Ice;
        Before.Repairs.Break(2, Before.Desk, Before.Vending);
        Before.Repairs.Break(Fault::IceMachine, Before.Desk, Before.Vending);
        Before.Desk.Books.Cash = 100;
        CHECK(Before.Repairs.Fix(2, Before.Desk, Before.Vending) == FRepairs::EFix::Working && Before.Desk.Books.Cash == 90, "Parts bought, one go done");
        Before.Repairs.Calm = 3;
        Before.Repairs.Mended = 4;
        Before.Repairs.Seed = 0x12345678u;
        FMotelSnapshot After;
        CHECK(After.Read(Before.Write()) && After.Repairs.IsBroken(2) && After.Repairs.IsBroken(Fault::IceMachine) && After.Repairs.Count() == 2 &&
            After.Repairs.NextStep(2) == 1 && After.Repairs.Calm == 3 && After.Repairs.Mended == 4 && After.Repairs.Seed == 0x12345678u &&
            After.Vending.Down == 1 && !After.Desk.SignOut && After.Repairs.Breakdowns == 2,
            "A save keeps what is broken and how far each repair has got, and the machines know straight after loading");
        CHECK(After.Repairs.Fix(2, After.Desk, After.Vending) == FRepairs::EFix::Working && After.Repairs.Fix(2, After.Desk, After.Vending) == FRepairs::EFix::Mended &&
            After.Desk.Books.Total(ELedger::Upgrades) == -10, "A repair carried through a save and load is not charged for its parts twice");
        const FString Old = TEXT("version=1\nday=4\n");
        CHECK(After.Read(Old) && After.Repairs.Count() == 0 && After.Vending.Down == 0 && !After.Desk.SignOut, "An older save loads with nothing broken");
        const FString Damaged = TEXT("version=1\nday=4\nrepairs.broken=127\n");
        CHECK(After.Read(Damaged) && After.Repairs.Count() == FRepairs::MostBroken && !After.Repairs.IsBroken(Fault::IceMachine) &&
            !After.Repairs.IsBroken(Fault::DrinksMachine) && After.Vending.Down == 0,
            "A damaged save can't break a machine that was never bought, or more than two things");
    }
}

#include "OpeningChecks.inl"
#include "CriticChecks.inl"
// VIP guests have their own file too.
#include "VipChecks.inl"
#include "SuiteChecks.inl"
#include "HallChecks.inl"
#include "HandymanChecks.inl"
// Weekend events.
#include "EventChecks.inl"
#include "SoundChecks.inl"
#include "VoiceChecks.inl"
#include "PolishChecks.inl"
#include "BulbChecks.inl"
// The road to five stars and the gold star rooms.
#include "RoadChecks.inl"
#include "PoolChecks.inl"

// The whole economy, day 1 to the ending.
#include "BreakfastChecks.inl"
#include "NightChecks.inl"
#include "PacingChecks.inl"
#include "PlayReviewChecks.inl"
// The debug menu and the numbers it changes.
#include "TuningChecks.inl"

int main(int Many, char** Words)
{
    if (Many > 1 && std::string(Words[1]) == "--voice-lines") return ListVoiceLines();
    std::printf("Last Stop Motel logic checks\n");
    LedgerChecks();
    RoomChecks();
    SupplyChecks();
    GuestChecks();
    DeskChecks();
    SimulationChecks();
    RatingChecks();
    UpgradeChecks();
    StoreChecks();
    VendingChecks();
    CloseUpChecks();
    FindsChecks();
    GrowthChecks();
    WingChecks();
    WorksChecks();
    DonutChecks();
    RegularChecks();
    ThemeChecks();
    FameChecks();
    RoadReportChecks();
    CriticArrivalChecks();
    CriticJudgeChecks();
    CriticRatingChecks();
    CriticSaveChecks();
    CrewChecks();
    ClerkChecks();
    RepairChecks();
    ClerkRegularChecks();
    OpeningChecks();
    VipChecks();
    HallChecks();
    HandymanChecks();
    RunnerChecks();
    SuiteChecks();
    EventChecks();
    SoundRecipeChecks();
    SoundRuleChecks();
    VoiceChecks();
    ScreenChecks();
    QuietLineChecks();
    LobbyWayChecks();
    RoadSignChecks();
    BulbChecks();
    GoldStarChecks();
    RoadChecks();
    PoolChecks();
    BreakfastChecks();
    NightChecks();
    PacingChecks();
    PlayReviewChecks();
    TuningChecks();
    std::printf("\n%d passed, %d failed\n", Passed, Failed);
    if (Failed) std::printf("LOGIC CHECKS FAILED\n");
    else std::printf("LOGIC CHECKS PASSED\n");
    return Failed ? 1 : 0;
}
