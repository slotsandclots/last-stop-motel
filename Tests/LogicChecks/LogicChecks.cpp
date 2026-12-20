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
#include "Finds.h"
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
    CloseUpChecks();
    FindsChecks();
    std::printf("\n%d passed, %d failed\n", Passed, Failed);
    if (Failed) std::printf("LOGIC CHECKS FAILED\n");
    else std::printf("LOGIC CHECKS PASSED\n");
    return Failed ? 1 : 0;
}
