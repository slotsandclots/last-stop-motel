// The World's Largest Donut (Growth.h, Reception.h): the dearest of the building works.
// Included after GrowthChecks.h, whose AtLevel it uses.

// The same motel with eight more reviews that add up to Sum stars, so its rating is Sum / 8.
static FReception Reviewed(FReception Desk, int32 Sum)
{
    for (int32 I = 0; I < FReception::ReviewWindow; ++I)
        Desk.Receipts.Add(FReceipt{0, 0, 70, 1, Sum / FReception::ReviewWindow + (I < Sum % FReception::ReviewWindow)});
    return Desk;
}

struct FDonutRun
{
    int32 Gain = 0, CheckIns = 0, Souvenirs = 0, BoughtOn = 0;
    bool Sound = true;
};

// Plays days with an owner who asks each guest Over dollars more than they hope to pay, and who buys the
// wing, the lot and (if they want it) the donut as soon as the motel has earned them and can pay.
static FDonutRun DonutDays(FReception Run, int32 Days, bool WantsDonut, int32 Over)
{
    using R = FReception;
    FDonutRun Out;
    FRoomTurnover Beds[R::MaxRooms];
    for (int32 I = 0; I < Run.Rooms(); ++I) Beds[I].Restore(int32(ERoomState::Dirty), Chore::Full);
    const int32 Start = Run.Books.Cash;
    for (int32 Day = 0; Day < Days; ++Day)
    {
        while (Run.Due() != INDEX_NONE)
        {
            const int32 I = Run.Due();
            if (!Run.Collect(I, Beds[I])) { Out.Sound = false; return Out; }
        }
        // The works come first, before the supplies: the greediest order there is.
        Run.OpenWing(Beds);
        Run.BuyWork(SiteWork::Lot);
        if (WantsDonut && Run.BuyWork(SiteWork::Donut)) Out.BoughtOn = Run.Day;
        for (int32 I = 0; I < Run.Rooms(); ++I)
            if (Beds[I].State() == ERoomState::Dirty && Run.Buy(ELedger::Supplies, R::RoomSupplies)) CleanAndInspect(Beds[I]);
        for (int32 I = 0; I < Run.Rooms() && Run.Customer() != INDEX_NONE; ++I)
        {
            Run.Prices[I] = FMath::Max(Run.Lowest(I), FMath::Min(R::MaxRate, Run.WillPay(Run.Customer()) + Over));
            Out.CheckIns += Run.CheckIn(I, Beds[I]);
        }
        Out.Sound &= Run.Staying() > 0 && Run.Staying() <= Run.Rooms() && Run.Walkins <= Run.Arrivals();
        if (!Run.EndDay()) { Out.Sound = false; return Out; }
        Out.Sound &= Run.Books.Cash >= 0;
    }
    int32 Sum = FLedger::StartingCash;
    for (const FLedgerEntry& E : Run.Books.Entries) Sum += E.Amount;
    Out.Sound &= Sum == Run.Books.Cash;
    Out.Souvenirs = Run.Books.Total(ELedger::Souvenirs);
    Out.Gain = Run.Books.Cash - Start;
    return Out;
}

static void DonutChecks()
{
    Section("The World's Largest Donut");
    using R = FReception;
    const FSiteWorkPlan& Plan = FSiteWorks::Plan(SiteWork::Donut);
    CHECK(Plan.Price == 2400 && Plan.Level == 3 && Plan.Rating == 40 && FSiteWorks::DonutWalkins == 1 && FSiteWorks::SouvenirPrice == 5 &&
        Plan.Price > MotelPlan::WingPrice && Plan.Price > FSiteWorks::Plan(SiteWork::Lot).Price + FSiteWorks::Plan(SiteWork::Sign).Price,
        "The donut costs what the board and the README say, and is the motel's biggest building work");

    // The gates, each just missed and then just met.
    FReception Two = AtLevel(2, 5000), Under = Reviewed(AtLevel(3, 5000), 31), Edge = Reviewed(AtLevel(3, 5000), 32);
    CHECK(Two.Rating() == 50 && !Two.BuyWork(SiteWork::Donut) && Under.Level() == 3 && Under.Rating() == 39 && !Under.BuyWork(SiteWork::Donut) &&
        Two.Works == 0 && Under.Works == 0 && Two.Books.Cash == 5000 && Under.Books.Cash == 5000 && Edge.Level() == 3 && Edge.Rating() == 40 && Edge.BuyWork(SiteWork::Donut),
        "It needs level 3 and 4.0 stars: level 2 at 5.0 or level 3 at 3.9 is refused and pays nothing");
    const int32 Kept = R::NightlyCost + 4 * R::RoomSupplies;
    FReception Short = AtLevel(4, Plan.Price + Kept - 1), Just = AtLevel(4, Plan.Price + Kept);
    const bool Bought = !Short.BuyWork(SiteWork::Donut) && Just.BuyWork(SiteWork::Donut);
    CHECK(Bought && Short.Works == 0 && Just.Books.Cash == Kept && Just.Books.Entries.Last().Kind == ELedger::Upgrades &&
        Just.Books.Entries.Last().Amount == -Plan.Price && !Just.BuyWork(SiteWork::Donut) && Just.Books.Cash == Kept,
        "It is paid for once, as an upgrade, and leaves tonight's power and a case of each product in the till");

    // One more walk-in, whatever the rating, the road and the sign leave, but never more guests than rooms.
    bool Capped = true, Told = true;
    int32 Helped = 0;
    for (int32 Wing = 0; Wing < 2; ++Wing)
        for (int32 Sum = R::ReviewWindow; Sum <= 5 * R::ReviewWindow; ++Sum)
        {
            FReception Plain = Reviewed(AtLevel(4, 5000), Sum);
            Plain.Wing = Wing != 0;
            FReception Iced = Plain;
            Iced.Works = 1 << SiteWork::Donut;
            for (int32 Day = 1; Day <= 40; ++Day)
                for (int32 Out = 0; Out < 2; ++Out)
                {
                    Plain.Day = Iced.Day = Day;
                    Plain.SignOut = Iced.SignOut = Out != 0;
                    const int32 Without = Plain.Arrivals(), With = Iced.Arrivals();
                    Capped &= With == FMath::Min(Without + 1, Iced.Rooms()) && With >= Without && With <= Iced.Rooms();
                    Told &= Iced.DonutDrew() == With - Without && Plain.DonutDrew() == 0 && Iced.WillPay(0) == Plain.WillPay(0);
                    Helped += With > Without;
                }
        }
    CHECK(Capped && Helped > 0, "At every rating, on every road report, wing or not, sign lit or dead: one more walk-in, never more guests than rooms");
    CHECK(Told, "The summary's count of guests who came for the donut is exact, and room budgets don't change");
    FReception Full = AtLevel(4, 5000);
    Full.Works = 1 << SiteWork::Donut;
    const bool AtFull = Full.Arrivals() == Full.Rooms() && Full.DonutDrew() == 0;
    Full.SignOut = true;
    CHECK(AtFull && Full.Arrivals() == Full.Rooms() && Full.DonutDrew() == 1, "A motel that is full anyway gets nobody extra, and the donut makes up for a dead roadside sign");

    // Souvenirs.
    CHECK(FSiteWorks::DayTrippersAt(10) == 4 && FSiteWorks::DayTrippersAt(37) == 4 && FSiteWorks::DayTrippersAt(38) == 6 && FSiteWorks::DayTrippersAt(43) == 6 &&
        FSiteWorks::DayTrippersAt(44) == 8 && FSiteWorks::DayTrippersAt(47) == 8 && FSiteWorks::DayTrippersAt(48) == 10 && FSiteWorks::DayTrippersAt(50) == 10,
        "More day-trippers stop the better the rating: four at worst, ten from 4.8 stars");
    FRoomTurnover Beds[R::MaxRooms];
    FReception Shop = AtLevel(4, 5000), Bare = AtLevel(4, 5000);
    Shop.BuyWork(SiteWork::Donut);
    const bool NoneYet = !Shop.EndDay() && Shop.Books.Total(ELedger::Souvenirs) == 0;
    Shop.CheckIn(0, Beds[0]);
    Bare.CheckIn(0, Beds[1]);
    const int32 Before = Shop.Books.Cash;
    CHECK(NoneYet && Shop.EndDay() && Shop.Books.DayTotal(1, ELedger::Souvenirs) == 50 && Shop.Books.Cash == Before + 50 - R::NightlyCost &&
        Bare.EndDay() && Bare.Books.Total(ELedger::Souvenirs) == 0,
        "Ten souvenirs at $5 go in the till once, when the night is closed, and a motel without the donut sells none");
    FReception Broke = AtLevel(4, 0);
    Broke.Works = 1 << SiteWork::Donut;
    Broke.CheckIn(0, Beds[2]);
    Broke.EndDay();
    CHECK(Broke.OwedPower == 0 && Broke.Books.Cash == 50 - R::NightlyCost, "Souvenirs are counted before the bills, so they can pay for the power");

    // Saves.
    FMotelSnapshot Keep, Back, Cheat, Older;
    Keep.Desk = Shop;
    Keep.Rooms[0] = Beds[0];
    CHECK(Back.Read(Keep.Write()) && Back.Desk.HasWork(SiteWork::Donut) && Back.Desk.Books.Total(ELedger::Souvenirs) == 50 && Back.Desk.Books.Cash == Shop.Books.Cash &&
        Back.Desk.Arrivals() == Shop.Arrivals() && Back.Write() == Keep.Write(), "The donut and its souvenir sales survive a save");
    Keep.Desk = AtLevel(2, 5000);
    CHECK(Cheat.Read(Keep.Write() + TEXT("works=5\n")) && Cheat.Desk.Works == 1 && Older.Read(Keep.Write()) && !Older.Desk.HasWork(SiteWork::Donut),
        "A save from before has no donut, and an edited one can't add it below level 3");

    // Sixty days at level 4 with the wing and the lot, with and without the donut.
    FReception Rich = AtLevel(4, 4000);
    const FDonutRun With = DonutDays(Rich, 60, true, 0), Without = DonutDays(Rich, 60, false, 0);
    const int32 Worth = With.Gain + Plan.Price - Without.Gain;
    std::printf("    sixty days: the donut brought in $%d, of it $%d souvenirs, and %d more guests\n", Worth, With.Souvenirs, With.CheckIns - Without.CheckIns);
    CHECK(With.Sound && Without.Sound && With.BoughtOn == 1 && Without.Souvenirs == 0 && With.CheckIns > Without.CheckIns,
        "Sixty days with and without the donut: cash matches the ledger, never below zero, and the donut fills rooms on slow days");
    CHECK(Worth > Plan.Price && Worth < 4 * Plan.Price, "It earns its price back within sixty days, and not many times over");

    // From a brand new motel: when does a well-run one raise the donut?
    const FDonutRun Climb = DonutDays(FReception(), 90, true, 0);
    std::printf("    a new motel that sells well raises the donut on day %d\n", Climb.BoughtOn);
    CHECK(Climb.Sound && Climb.BoughtOn >= 8 && Climb.BoughtOn <= 60, "A new motel that buys the wing and the lot first can still save up for the donut");

    // No soft lock: bought with the least cash allowed, then run badly for a hundred days.
    bool Safe = true;
    for (int32 Over : {0, 10, 20})
    {
        const FDonutRun Thin = DonutDays(AtLevel(4, Plan.Price + Kept), 100, true, Over);
        Safe &= Thin.Sound && Thin.Gain + Plan.Price + Kept > 0;
        FReception Last = AtLevel(4, Kept);
        Last.Works = 1 << SiteWork::Donut;
        const FDonutRun Spent = DonutDays(Last, 100, true, Over);
        Safe &= Spent.Sound && Spent.Gain > 0;
    }
    CHECK(Safe, "Spending the last allowed dollar on it, even with prices that upset every guest, never leaves the motel stuck");
}
