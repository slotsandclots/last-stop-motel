// Cloud checks for how the motel grows: levels earned from review stars and the guests each level brings.
// Included by LogicChecks.cpp, which provides CHECK, Section and CleanAndInspect. A failed check prints a line
// number in this file.
#pragma once

// Runs the motel until Guests have checked out, selling up to four rooms a day at Markup dollars over the
// usual rates (a guest who refuses that gets the room at its lowest rate). Tracks whether anyone arrived
// before their level, how soon each newcomer came, and the most quiet guests on one day.
struct FGrowthRun
{
    FReception Desk;
    FRoomTurnover Rooms[4];
    bool NobodyEarly = true, NeverDrops = true, NoDouble = true;
    bool Seen[FReception::Count] = {};
    int32 SeenAtLevel[FReception::Count] = {};
    // Check-ins between the motel reaching a level and that level's guest first arriving, at most.
    int32 LongestWait = 0;
    // The most guests wanting quiet who walked in on one day.
    int32 MostQuiet = 0;
    void Play(int32 Guests, int32 Markup = 0)
    {
        for (int32 I = 0; I < 4; ++I) Desk.Prices[I] = FReception::Rate(I) + Markup;
        int32 Level = Desk.Level(), SinceLevel = 0;
        for (int32 Day = 0; Day < 4000 && Desk.Receipts.Num() < Guests; ++Day)
        {
            while (Desk.Due() != INDEX_NONE)
            {
                const int32 I = Desk.Due();
                if (!Desk.Collect(I, Rooms[I])) break;
                NeverDrops &= Desk.Level() >= Level;
                if (Desk.Level() != Level) SinceLevel = 0;
                Level = Desk.Level();
            }
            int32 Quiet = 0;
            for (FRoomTurnover& Room : Rooms)
                if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
            for (int32 I = 0; I < 4; ++I)
            {
                const int32 Guest = Desk.Customer();
                if (Guest == INDEX_NONE) break;
                // A guest who won't pay the marked-up rate gets the room at its lowest rate instead.
                if (Desk.TooDear(I)) Desk.Prices[I] = Desk.Floor();
                if (!Desk.CheckIn(I, Rooms[I])) continue;
                Desk.Prices[I] = FReception::Rate(I) + Markup;
                NobodyEarly &= Guest < Desk.Pool() && FMotelGrowth::LevelOf(Guest) <= Desk.Level();
                ++SinceLevel;
                Quiet += FReception::Profile(Guest).Quiet;
                if (!Seen[Guest])
                {
                    Seen[Guest] = true;
                    SeenAtLevel[Guest] = Desk.Level();
                    if (Guest >= FMotelGrowth::FirstGuests) LongestWait = FMath::Max(LongestWait, SinceLevel);
                }
                for (int32 J = 0; J < 4; ++J) NoDouble &= J == I || Desk.Stays[J].Visitor != Guest;
            }
            MostQuiet = FMath::Max(MostQuiet, Quiet);
            if (!Desk.EndDay()) break;
        }
    }
};

static void GrowthChecks()
{
    Section("Motel levels and new guests");
    using G = FMotelGrowth;
    bool Climbing = true;
    for (int32 L = 1; L < G::Levels; ++L)
        Climbing &= G::StarsFor(L + 1) > G::StarsFor(L) && G::LevelAt(G::StarsFor(L + 1) - 1) == L && G::LevelAt(G::StarsFor(L + 1)) == L + 1 &&
            G::GuestsAt(L + 1) == G::GuestsAt(L) + 1 && *G::Brings(L + 1) && *G::Title(L + 1);
    CHECK(Climbing && G::StarsFor(1) == 0 && G::LevelAt(-5) == 1 && G::LevelAt(1000000) == G::Levels,
        "Each level needs more review stars than the last and brings exactly one new kind of guest");
    CHECK(G::ToNext(0) == G::StarsFor(2) && G::ToNext(G::StarsFor(2) - 1) == 1 && G::ToNext(G::StarsFor(2)) == G::StarsFor(3) - G::StarsFor(2) &&
        G::ToNext(G::StarsFor(G::Levels)) == 0, "The stars still to earn count down to each level and stop at the top one");
    CHECK(G::FirstGuests == 6 && G::Guests == FReception::Count && G::LevelOf(5) == 1 && G::LevelOf(6) == 2 && G::LevelOf(G::Guests - 1) == G::Levels,
        "The first six travelers stop from day one and the last arrives with the top level");

    int32 BestOfFirst = 0;
    for (int32 I = 0; I < G::FirstGuests; ++I) BestOfFirst = FMath::Max(BestOfFirst, FReception::Profile(I).Budget);
    bool PaysMore = true;
    for (int32 I = G::FirstGuests; I < FReception::Count; ++I)
        PaysMore &= FReception::Profile(I).Budget > BestOfFirst && FReception::Profile(I).Budget <= FReception::MaxRate &&
            (I == G::FirstGuests || FReception::Profile(I).Budget > FReception::Profile(I - 1).Budget);
    CHECK(PaysMore, "Each guest a level brings hopes to pay more than the guests before them, within what a room can charge");

    FReception New;
    CHECK(New.LifetimeStars() == 0 && New.Level() == 1 && New.Pool() == G::FirstGuests, "A new motel is level 1 with six travelers and no stars yet");

    // A well-run motel: usual rates, every room cleaned, up to four guests a day.
    FGrowthRun Good;
    Good.Play(400);
    bool AllCame = true, OnTime = true;
    for (int32 I = 0; I < FReception::Count; ++I)
    {
        AllCame &= Good.Seen[I];
        OnTime &= Good.SeenAtLevel[I] == G::LevelOf(I);
    }
    CHECK(Good.Desk.Level() == G::Levels && Good.NeverDrops, "A well-run motel climbs to the top level and never loses one");
    CHECK(Good.NobodyEarly, "Nobody stops at the motel before the level that brings them");
    CHECK(AllCame && OnTime && Good.LongestWait <= FReception::Count,
        "Every new guest turns up within one round of the desk after the motel reaches their level");
    int32 QuietRooms = 0;
    for (int32 I = 0; I < 4; ++I) QuietRooms += !Good.Desk.Noisy(I);
    CHECK(Good.MostQuiet <= QuietRooms && QuietRooms == 2,
        "No day brings more guests who want quiet than the motel has quiet rooms, at any level");
    CHECK(Good.NoDouble, "With nine travelers, the same guest is still never in two rooms");

    // The same motel charging $20 over the usual rates: guests still come, but leave fewer stars.
    FGrowthRun Greedy;
    Greedy.Play(400, 20);
    int32 GoodAt = 0, GreedyAt = 0, Sum = 0;
    for (int32 I = 0; I < Good.Desk.Receipts.Num() && !GoodAt; ++I)
        if ((Sum += Good.Desk.Receipts[I].Stars) >= G::StarsFor(3)) GoodAt = I + 1;
    Sum = 0;
    for (int32 I = 0; I < Greedy.Desk.Receipts.Num() && !GreedyAt; ++I)
        if ((Sum += Greedy.Desk.Receipts[I].Stars) >= G::StarsFor(3)) GreedyAt = I + 1;
    std::printf("        (level 3 after %d guests at usual rates, %d guests at $20 over)\n", GoodAt, GreedyAt);
    CHECK(GoodAt > 0 && GreedyAt > GoodAt && Greedy.NeverDrops, "Overcharging slows the climb but never takes a level away");
    // Something sent back from the lost and found adds a star to an old review, and that star counts too.
    FReception Near;
    for (int32 I = 0; I < G::StarsFor(2) / 4; ++I) Near.Receipts.Add(FReceipt{0, 0, 65, 1, 4});
    Near.Receipts.Last().Stars = 3;
    const bool Short = Near.LifetimeStars() == G::StarsFor(2) - 1 && Near.Level() == 1;
    ++Near.Receipts.Last().Stars;
    CHECK(Short && Near.Level() == 2 && Near.Pool() == G::FirstGuests + 1, "One more star on an old review can be the star that reaches a level");

    // Levels come from the saved reviews, so a save carries the level and the travelers it brings.
    FMotelSnapshot Before;
    Before.Desk = Good.Desk;
    for (int32 I = 0; I < 4; ++I) Before.Rooms[I] = Good.Rooms[I];
    FMotelSnapshot After;
    CHECK(After.Read(Before.Write()) && After.Desk.LifetimeStars() == Good.Desk.LifetimeStars() && After.Desk.Level() == Good.Desk.Level() &&
        After.Desk.Pool() == Good.Desk.Pool() && After.Desk.Next == Good.Desk.Next, "A saved motel loads at the same level with the same next guest");
    // A level 1 save that names a later traveler as the next walk-in gets one of the first six instead.
    FMotelSnapshot Young;
    Young.Desk.Next = FReception::Count - 1;
    FMotelSnapshot Fixed;
    CHECK(Fixed.Read(Young.Write()) && Fixed.Desk.Level() == 1 && Fixed.Desk.Next < G::FirstGuests,
        "A damaged save can't bring a guest before their level");
}

// A motel that has earned the wing: enough five-star reviews for the wing's level, and Cash in the till.
static FReception EarnedWing(int32 Cash)
{
    FReception Desk;
    for (int32 I = 0; I * 5 < FMotelGrowth::StarsFor(MotelPlan::WingLevel); ++I) Desk.Receipts.Add(FReceipt{I % 6, I % 4, 70, 1, 5});
    Desk.Books.Record(1, ELedger::RoomPayment, Cash - Desk.Books.Cash);
    return Desk;
}

// The closed wing: Rooms 105 and 106, opened once for a price when the motel has the level and the rating.
static void WingChecks()
{
    Section("The closed wing (Rooms 105 and 106)");
    using R = FReception;
    namespace P = MotelPlan;
    CHECK(P::MaxRooms == 6 && R::MaxRooms == 6 && P::RoomY(0) == 0 && P::RoomY(3) == 3 * P::RoomPitch && P::RoomY(4) == 4 * P::RoomPitch + P::WingGap &&
        P::RoomY(5) == P::RoomY(4) + P::RoomPitch && P::DoorY(2) == P::RoomY(2) + 100,
        "Rooms 101 to 104 stand in a row and the wing's two rooms stand past a gap for the drinks corner");
    bool Mapped = true;
    for (int32 I = 0; I < P::MaxRooms; ++I)
        Mapped &= P::RoomAtY(P::RoomY(I)) == I && P::RoomAtY(P::DoorY(I)) == I && P::RoomAtY(P::RoomY(I) + P::RoomPitch - 1) == I;
    CHECK(Mapped && P::RoomAtY(-1) == INDEX_NONE && P::RoomAtY(P::RoomY(3) + P::RoomPitch + P::WingGap / 2) == INDEX_NONE && P::RoomAtY(P::NorthEnd + 1) == INDEX_NONE,
        "Every spot in a room maps to that room, and the lobby and the drinks corner map to none");
    CHECK(R::Rate(4) == 85 && R::Rate(5) == 90 && R::Rate(5) <= R::MaxRate, "Rooms 105 and 106 usually cost $85 and $90");

    // Closed: the wing's rooms can't be sold, priced or picked, and nothing about the desk changes.
    FReception New;
    FRoomTurnover NewRooms[R::MaxRooms];
    CHECK(!New.Wing && New.Rooms() == 4 && !New.IsOpen(4) && New.Price(4) == 0 && !New.SetRate(4, 1) && !New.CheckIn(4, NewRooms[4]) &&
        New.Advice(4).IsEmpty() && !New.TooDear(4), "While the wing is closed, Rooms 105 and 106 can't be sold or priced");
    bool NoWingButtons = true;
    for (double Y = -200; Y <= 260; Y += 1)
        for (double X : {R::PanelX - 200, R::MinusX, R::PlusX})
            NoWingButtons &= R::Button({X, Y}) < R::FirstWingRow && R::Button({X, Y}, 4) == R::Button({X, Y});
    CHECK(NoWingButtons, "While the wing is closed, the desk has no buttons for its rooms");

    // Earning it: the level, the rating and the cash are each needed, and a refusal costs nothing.
    // An empty motel also keeps a case of each product ($48) in the till, so it can clean a room and sell it.
    const int32 Kit = 4 * R::RoomSupplies;
    FReception Poor = EarnedWing(P::WingPrice + R::NightlyCost + Kit - 1);
    FReception Low;
    Low.Books.Record(1, ELedger::RoomPayment, 5000);
    FReception Rough = EarnedWing(5000);
    for (int32 I = 0; I < R::ReviewWindow; ++I) Rough.Receipts.Add(FReceipt{0, 0, 70, 1, 3});
    FRoomTurnover Spare[R::MaxRooms];
    const int32 PoorCash = Poor.Books.Cash, LowCash = Low.Books.Cash, RoughCash = Rough.Books.Cash;
    CHECK(Poor.WingEarned() && !Poor.OpenWing(Spare) && Poor.Books.Cash == PoorCash && !Poor.Wing,
        "An empty motel can't open the wing without its price on top of tonight's power and a case of each product");
    // With a guest staying the morning's bill is coming, so only power and wages are kept back.
    FReception Busy = EarnedWing(P::WingPrice + R::NightlyCost + FHousekeeper::Wage - 1);
    FRoomTurnover BusyRooms[R::MaxRooms];
    const bool Sold = Busy.CheckIn(0, BusyRooms[0]) && Busy.Employ(Crew::Housekeeper);
    const bool Refused = !Busy.OpenWing(BusyRooms);
    Busy.Books.Record(Busy.Day, ELedger::RoomPayment, 1);
    CHECK(Sold && Refused && Kit == 48 && Busy.ProjectBudget() == P::WingPrice && Busy.OpenWing(BusyRooms) && Busy.Books.Cash == R::NightlyCost + FHousekeeper::Wage &&
        Busy.Arrivals() == 6 && Busy.Customer() != INDEX_NONE,
        "With a guest staying, the wing leaves tonight's power and the housekeeper's wage in the till, and more guests can walk in the same day");
    CHECK(Low.Level() < P::WingLevel && !Low.WingEarned() && !Low.OpenWing(Spare) && Low.Books.Cash == LowCash,
        "Money alone can't open the wing: the motel needs the level");
    CHECK(Rough.Level() >= P::WingLevel && Rough.Rating() < P::WingRating && !Rough.OpenWing(Spare) && Rough.Books.Cash == RoughCash,
        "A motel with the level but a poor rating can't open the wing either");
    CHECK(Spare[4].Available() && Spare[5].Available() && !Poor.OpenWing(nullptr), "A refused opening leaves the wing's rooms untouched");

    // Opening it.
    FReception Desk = EarnedWing(P::WingPrice + R::NightlyCost + Kit);
    FRoomTurnover Rooms[R::MaxRooms];
    const int32 Entries = Desk.Books.Entries.Num();
    const bool Opened = Desk.OpenWing(Rooms);
    CHECK(Opened && Desk.Wing && Desk.Rooms() == 6 && Desk.Books.Cash == R::NightlyCost + Kit && Desk.Books.Entries.Num() == Entries + 1 &&
        Desk.Books.Entries.Last().Kind == ELedger::Upgrades && Desk.Books.Entries.Last().Amount == -P::WingPrice && !Desk.OpenWing(Rooms) &&
        Desk.Books.Cash == R::NightlyCost + Kit && Desk.Budget(ELedger::Supplies) >= Kit,
        "Opening the wing is paid once, as an upgrade, and leaves enough to clean a room");
    CHECK(Rooms[4].State() == ERoomState::Dirty && Rooms[5].State() == ERoomState::Dirty && Rooms[4].Left() == Chore::Full && Rooms[5].Left() == Chore::Full &&
        Rooms[0].Available() && !Desk.CheckIn(4, Rooms[4]), "The wing's rooms open dusty: each needs a full clean and an inspection before a guest");
    CleanAndInspect(Rooms[4]);
    CleanAndInspect(Rooms[5]);
    CHECK(Desk.Price(4) == 85 && Desk.Price(5) == 90 && !Desk.Noisy(4) && !Desk.Noisy(5) && !Desk.Refurbish(4) && Desk.SetRate(5, 1) && Desk.Price(5) == 95 &&
        Desk.SetRate(5, -1), "The wing's rooms are quiet, take their own rates and can't be refurbished yet");

    // More rooms bring more walk-ins, if the rating earns them. A wing stays open if the rating later falls.
    FReception Mid = Desk, Bad = Desk;
    for (int32 I = 0; I < R::ReviewWindow; ++I) { Mid.Receipts.Add(FReceipt{0, 0, 70, 1, 4}); Bad.Receipts.Add(FReceipt{0, 0, 70, 1, 2}); }
    CHECK(R::WingArrivalsAt(50) == 2 && R::WingArrivalsAt(44) == 2 && R::WingArrivalsAt(43) == 1 && R::WingArrivalsAt(38) == 1 && R::WingArrivalsAt(37) == 0 &&
        Desk.Rating() == 50 && Desk.Arrivals() == 6 && New.Arrivals() == 4 && Mid.Rating() == 40 && Mid.Arrivals() == 5 && Bad.Rating() < 38 && Bad.Wing &&
        Bad.Arrivals() == R::ArrivalsAt(Bad.Rating()), "With the wing open, a motel rated 4.4 or better gets six walk-ins a day, and 3.8 gets five");
    bool Distinct = true;
    int32 In = 0;
    for (int32 I = 0; I < R::MaxRooms; ++I) In += Desk.CheckIn(I, Rooms[I]);
    for (int32 I = 0; I < R::MaxRooms; ++I)
        for (int32 J = I + 1; J < R::MaxRooms; ++J) Distinct &= Desk.Stays[I].Visitor != Desk.Stays[J].Visitor;
    CHECK(In == 6 && Desk.Staying() == 6 && Distinct && Desk.Customer() == INDEX_NONE && Desk.Sold(Desk.Day) == 6,
        "All six rooms can be sold on one day to six different guests, and then there is no vacancy");

    // The desk's six rows.
    bool Rows = true;
    for (int32 I = 0; I < R::MaxRooms; ++I)
    {
        const double Y = R::RowY(I, 6);
        Rows &= R::Button({R::PanelX, Y}, 6) == R::RowButton(I) && R::Button({R::MinusX, Y}, 6) == R::MinusButton(I) && R::Button({R::PlusX, Y}, 6) == R::PlusButton(I) &&
            R::RowOf(R::RowButton(I)) == I && R::MinusOf(R::MinusButton(I)) == I && R::PlusOf(R::PlusButton(I)) == I &&
            R::MinusOf(R::RowButton(I)) == INDEX_NONE && R::PlusOf(R::MinusButton(I)) == INDEX_NONE && R::RowOf(R::PlusButton(I)) == INDEX_NONE &&
            R::RowButton(I) != 4 && R::RowButton(I) != 5 && R::PlusButton(I) <= R::LastButton;
        if (I) Rows &= R::RowY(I, 6) - R::RowY(I - 1, 6) >= 2 * R::RowHalf(6);
    }
    CHECK(Rows && R::RowOf(4) == INDEX_NONE && R::RowOf(5) == INDEX_NONE && R::Button({R::PanelX, R::AcceptY}, 6) == 4 && R::Button({R::PanelX, R::MorningY}, 6) == 5 &&
        R::RowY(5, 6) + R::RowHalf(6) < 101 && R::RowY(0, 6) - R::RowHalf(6) > -144 && R::RowY(2, 4) == R::RowTop + 2 * R::RowStep && R::RowHalf(4) == 25,
        "With the wing open the desk draws six rows that don't overlap, each with its own - and +, between the headings and the hint line");

    // Saves.
    FMotelSnapshot Before;
    Before.Desk = Desk;
    Before.Desk.Prices[5] = 100;
    for (int32 I = 0; I < R::MaxRooms; ++I) Before.Rooms[I] = Rooms[I];
    FMotelSnapshot After;
    CHECK(After.Read(Before.Write()) && After.Desk.Wing && After.Desk.Rooms() == 6 && After.Desk.Stays[5].Visitor == Desk.Stays[5].Visitor &&
        After.Desk.Stays[4].Rate == 85 && After.Desk.Prices[5] == 100 && After.Rooms[4].State() == ERoomState::Occupied && After.Desk.Walkins == 6 &&
        After.Write() == Before.Write(), "An open wing, its guests, its rates and the day's six walk-ins survive a save");
    FMotelSnapshot Old;
    CHECK(Old.Read(TEXT("version=1\nday=3\nstay.4.visitor=2\nstay.4.night=3\nroom.5.state=2\nroom.5.left=15\nwalkins=6\n")) && !Old.Desk.Wing &&
        Old.Desk.Stays[4].Visitor == INDEX_NONE && Old.Rooms[4].Available() && Old.Rooms[5].Available() && Old.Desk.Walkins == 4 && Old.Desk.Staying() == 0,
        "A save without the wing loads with it closed, its rooms empty, whatever else the save says");

    FMotelSnapshot Cheat;
    CHECK(Cheat.Read(TEXT("version=1\nday=1\nwing=1\nwalkins=6\n")) && !Cheat.Desk.Wing && Cheat.Desk.Rooms() == 4 && Cheat.Desk.Walkins == 4,
        "An edited save can't open the wing below its level");

    // Guests in the wing call the desk, pay and leave things behind like anyone else.
    FLostAndFound Lost;
    const bool Called = Desk.Raise(5) && Desk.Asking(5, Desk.Stays[5].Ask) && Desk.FirstAsk() == 5 && Desk.Answer(5, Desk.Stays[5].Ask);
    const int32 Thirst = FVending::Demand(Desk, 1);
    Desk.EndDay();
    const int32 WingGuest = Desk.Stays[5].Visitor;
    bool Paid = true;
    for (int32 I = 0; I < R::MaxRooms; ++I) Paid &= Desk.Due() == I && Desk.Collect(I, Rooms[I]);
    Paid &= Desk.Receipts.Last().Room == 5 && Desk.Receipts.Last().Tip == R::ThankYouTip;
    bool Left = false;
    for (int32 Try = 0; Try < 40 && !Left; ++Try) Left = Lost.Leave(5, WingGuest, Desk.Receipts.Num() - 1, Desk.Day, Rooms[5].Left()) != INDEX_NONE;
    CHECK(Called && Thirst >= 6 && Paid && Left && Lost.HiddenIn(5) != INDEX_NONE && Lost.Leave(6, 0, 0, 1, Chore::Full) == INDEX_NONE,
        "A guest in Room 106 can call the desk, tip, pay at checkout and leave something behind");

    // Room themes follow the wing: nothing can go up behind the boards, and anything can once it is open.
    {
        FReception Shut = EarnedWing(5000), Wide = EarnedWing(5000);
        FRoomTurnover WideRooms[R::MaxRooms];
        FRoomThemes Plain, Decor;
        Wide.OpenWing(WideRooms);
        CleanAndInspect(WideRooms[4]);
        const int32 ShutCash = Shut.Books.Cash, WideCash = Wide.Books.Cash;
        CHECK(Plain.Buy(4, RoomTheme::Flamingo, Shut) == EThemeSale::Unknown && Shut.Books.Cash == ShutCash && Plain.In(4) == RoomTheme::None &&
            Decor.Buy(4, RoomTheme::Flamingo, Wide) == EThemeSale::Done && Decor.In(4) == RoomTheme::Flamingo && Decor.Themed() == 1 &&
            Wide.Books.Cash == WideCash - FRoomThemes::Kit(RoomTheme::Flamingo).Price && Decor.Buy(6, RoomTheme::Flamingo, Wide) == EThemeSale::Unknown,
            "A theme can't go up in a boarded room, and can in Room 105 once the wing is open");
        // June Ellis, the first walk-in, loves flamingos.
        const bool Fan = Wide.Customer() == 0 && Decor.Loves(0, 4) && Wide.CheckIn(4, WideRooms[4]) && Decor.Buy(4, RoomTheme::Atomic, Wide) == EThemeSale::Occupied;
        Wide.EndDay();
        const int32 Tip = FRoomThemes::Kit(RoomTheme::Flamingo).Tip;
        FThemeThanks Thanks;
        const bool Told = Decor.TipDue(Wide, 4) == Tip && Decor.Owed(Wide) == Wide.Owed() + Tip;
        CHECK(Fan && Told && Decor.Collect(Wide, 4, WideRooms[4], &Thanks) && Thanks.Tip == Tip && Wide.Receipts.Last().Room == 4 && Wide.Receipts.Last().Tip == Tip,
            "A guest who loves Room 105's theme tips for it, and the morning's bills say so beforehand");
        FMotelSnapshot Kept, Back;
        Kept.Desk = Wide;
        Kept.Themes = Decor;
        for (int32 I = 0; I < R::MaxRooms; ++I) Kept.Rooms[I] = WideRooms[I];
        CHECK(Back.Read(Kept.Write()) && Back.Themes.In(4) == RoomTheme::Flamingo && Back.Themes.In(5) == RoomTheme::None, "A theme in the wing survives a save");
        FSupplier Shop;
        Shop.ThemesPage = true;
        bool Four = true, Six = true;
        for (int32 I = 0; I < 4; ++I) Four &= Shop.Button({FSupplier::PickX(I, 4), FSupplier::PickY}) == FSupplier::FirstThemeRoom + I && FSupplier::PickX(I, 4) == FSupplier::PickLeft + I * FSupplier::PickStep;
        for (double X = -540; X <= 540; X += 1) Four &= Shop.Button({X, FSupplier::PickY}) < FSupplier::FirstWingThemeRoom;
        Shop.ThemeRooms = 6;
        for (int32 I = 0; I < 6; ++I)
            Six &= Shop.Button({FSupplier::PickX(I, 6), FSupplier::PickY}) == FSupplier::PickButton(I) && FSupplier::PickOf(FSupplier::PickButton(I)) == I &&
                (FSupplier::PickButton(I) < FSupplier::FirstTheme || FSupplier::PickButton(I) >= FSupplier::FirstTheme + FRoomThemes::Count);
        CHECK(Four && Six && FSupplier::WidePickStep >= 2 * FSupplier::WidePickHalfWidth && FSupplier::PickX(5, 6) + FSupplier::PickHalf(6) < 430 &&
            FSupplier::PickOf(FSupplier::FirstTheme) == INDEX_NONE && FSupplier::PickOf(FSupplier::ThemesTab) == INDEX_NONE,
            "The Themes page offers four rooms, or six that fit the page once the wing is open, each with its own button");
    }

    // The housekeeper turns the wing's rooms over like any other.
    FReception Fresh = EarnedWing(5000);
    FRoomTurnover Six[R::MaxRooms];
    Fresh.OpenWing(Six);
    FSupplyStock Shelf;
    for (int32 I = 0; I < 3; ++I) Shelf.Rack[I] = Shelf.Cases[I] = FSupplyStock::Limit;
    FHousekeeper Keeper;
    Keeper.Hire();
    CHECK(FHousekeeper::PickRoom(Six, Fresh.Rooms(), INDEX_NONE, Shelf) == 4 && FHousekeeper::PickRoom(Six, 4, INDEX_NONE, Shelf) == INDEX_NONE,
        "The housekeeper heads for the wing once it is open, and never before");
    for (int32 Step = 0; Step < 400 && !(Six[4].Available() && Six[5].Available()); ++Step)
        Keeper.Work(1.f, Six, Fresh.Rooms(), Shelf, INDEX_NONE, 0, true);
    CHECK(Six[4].Available() && Six[5].Available() && Keeper.Turned == 2, "The housekeeper gives both wing rooms their first clean");

    // Sixty days with the wing open: the books still balance and nobody is double booked.
    FReception Run = EarnedWing(P::WingPrice + R::NightlyCost + Kit);
    FRoomTurnover Beds[R::MaxRooms];
    Run.OpenWing(Beds);
    bool NeverNegative = true, NoDouble = true, AlwaysEnds = true;
    int32 CheckIns = 0, FullHouses = 0;
    const int32 Reviews = Run.Receipts.Num(), Start = Run.Day;
    for (int32 Day = 0; Day < 60; ++Day)
    {
        while (Run.Due() != INDEX_NONE)
        {
            const int32 I = Run.Due();
            if (!Run.Collect(I, Beds[I])) break;
        }
        // Every turnover uses a set of supplies, bought when the till allows; a room without them stays dirty.
        for (FRoomTurnover& Room : Beds)
            if (Room.State() == ERoomState::Dirty && Run.Buy(ELedger::Supplies, R::RoomSupplies)) CleanAndInspect(Room);
        for (int32 I = R::MaxRooms - 1; I >= 0; --I)
            if (Run.CheckIn(I, Beds[I])) ++CheckIns;
        for (int32 I = 0; I < R::MaxRooms; ++I)
            for (int32 J = I + 1; J < R::MaxRooms; ++J)
                NoDouble &= Run.Stays[I].Visitor == INDEX_NONE || Run.Stays[I].Visitor != Run.Stays[J].Visitor;
        FullHouses += Run.Staying() == 6;
        AlwaysEnds &= Run.EndDay();
        NeverNegative &= Run.Books.Cash >= 0;
    }
    int32 Sum = FLedger::StartingCash;
    for (const FLedgerEntry& E : Run.Books.Entries) Sum += E.Amount;
    std::printf("        (60 days with the wing: %d check-ins, %d full houses, $%d in the till)\n", CheckIns, FullHouses, Run.Books.Cash);
    CHECK(AlwaysEnds && Run.Day == Start + 60 && NeverNegative && NoDouble && Sum == Run.Books.Cash && Run.Receipts.Num() - Reviews + Run.Staying() == CheckIns,
        "Sixty days with six rooms: every night ends, cash matches the ledger and every guest pays once");
    CHECK(FullHouses > 30 && CheckIns > 300, "A well-run motel with the wing open fills all six rooms on most days");
    // The road report and the regulars, with six rooms.
    {
        using R = FReception;
        using G = FRegulars;
        FReception Four = EarnedWing(5000), Wide = EarnedWing(5000);
        FRoomTurnover Six[R::MaxRooms];
        Wide.OpenWing(Six);
        for (int32 I = 0; I < R::ReviewWindow; ++I) { Four.Receipts.Add(FReceipt{0, 0, 70, 1, 4}); Wide.Receipts.Add(FReceipt{0, 0, 70, 1, 4}); }
        int32 Busy = 0, Slow = 0;
        for (int32 Day = 1; Day < 200 && !(Busy && Slow); ++Day)
        {
            if (!Busy && FRoadReport::For(Day).Guests > 0) Busy = Day;
            if (!Slow && FRoadReport::For(Day).Guests < 0) Slow = Day;
        }
        bool Roads = Busy && Slow && Wide.Rating() == 40 && Wide.UsualArrivals() == 5 && Four.UsualArrivals() == 4;
        Wide.Day = Four.Day = Busy;
        Roads &= Wide.Arrivals() == 6 && Four.Arrivals() == 4 && Wide.RoadEffect().Contains("One more guest") && !Four.RoadEffect().Contains("One more guest");
        Wide.Day = Four.Day = Slow;
        Roads &= Wide.Arrivals() == 4 && Four.Arrivals() == 3 && FString(Wide.NoMoreWhy()).Contains("Slow roads");
        CHECK(Roads, "A busy road brings a sixth guest to six rooms but no fifth to four, and a slow road takes one from either");
        CHECK(Four.QuietRooms() == 2 && Wide.QuietRooms() == 4 && Wide.Cheapest() == Wide.Lowest(0), "The wing's two rooms are quiet rooms for the road report, and the cheapest room is found among all six");

        G Book;
        const int32 Dale = G::Visitor(G::Dale), Vern = G::Visitor(G::Vern);
        (void)Dale;
        CHECK(!Book.Grants(Wide, G::Dale, 4, Wide.Price(4)) && !Book.Grants(Wide, G::Dale, 5, Wide.Price(5)) && Book.Grants(Wide, G::Dale, G::FavoriteRoom, Wide.Price(3)),
            "Rooms 105 and 106 are not Dale's room: only 104 grants his wish");
        Book.Memory[G::Vern].Rooms = 15;
        CHECK(Book.Grants(Wide, G::Vern, 4, Wide.Price(4)) && Book.Grants(Wide, G::Vern, 5, Wide.Price(5)) && !Book.Grants(Wide, G::Vern, 0, Wide.Price(0)) &&
            Book.RoomsLeft(Wide) == FString("105, 106") && Book.Arrival(G::Vern, Wide).Contains("105, 106"), "With the wing open Vern still has 105 and 106 to investigate after the first four");
        Wide.Receipts.Add(FReceipt{Vern, 4, 70, 1, 5});
        Book.Memory[G::Vern].Seated = 1;
        Book.Remember(Wide);
        const bool NotYet = Book.Memory[G::Vern].Rooms == 31 && Book.Verdicts == 0;
        Wide.Receipts.Add(FReceipt{Vern, 5, 70, 1, 5});
        Book.Memory[G::Vern].Seated = 1;
        Book.Remember(Wide);
        G Small;
        Small.Memory[G::Vern].Rooms = 7;
        Small.Memory[G::Vern].Seated = 1;
        Four.Receipts.Add(FReceipt{Vern, 3, 70, 1, 5});
        Small.Remember(Four);
        CHECK(NotYet && Book.Memory[G::Vern].Rooms == 0 && Book.Verdicts == 1 && Small.Memory[G::Vern].Rooms == 0 && Small.Verdicts == 1,
            "Vern's verdict comes after all six rooms with the wing open, and after four without it");
        FMotelSnapshot Keep, Open6, Shut;
        Keep.Desk = Wide;
        for (int32 I = 0; I < R::MaxRooms; ++I) Keep.Rooms[I] = Six[I];
        Keep.Regulars.Memory[G::Vern].Rooms = 15 | 16;
        const bool Read6 = Open6.Read(Keep.Write());
        Keep.Desk = Four;
        Keep.Regulars.Memory[G::Vern].Rooms = 5 | 32;
        const bool Read4 = Shut.Read(Keep.Write());
        Keep.Regulars.Memory[G::Vern].Rooms = 15;
        FMotelSnapshot Done4;
        CHECK(Read6 && Open6.Desk.Wing && Open6.Regulars.Memory[G::Vern].Rooms == 31 && Read4 && !Shut.Desk.Wing && Shut.Regulars.Memory[G::Vern].Rooms == 5 &&
            Done4.Read(Keep.Write()) && Done4.Regulars.Memory[G::Vern].Rooms == 0, "A save keeps Vern's notes on the wing's rooms only while the wing is open, and never notes with every room done");
    }

    // The front desk clerk, with six rooms.
    {
        using R = FReception;
        FReception Shut = EarnedWing(5000), Wide = EarnedWing(5000);
        FRoomTurnover Four[R::MaxRooms], Six[R::MaxRooms];
        Wide.OpenWing(Six);
        for (int32 I = 0; I < R::FirstRooms; ++I) { Six[I].Occupy(); Four[I].Occupy(); }
        CleanAndInspect(Six[4]);
        Wide.Prices[4] = Wide.Lowest(4);
        const bool Offers = !FDeskClerk::Suits(Shut, Four, 4) && FDeskClerk::Suits(Wide, Six, 4) && !FDeskClerk::Suits(Wide, Six, 5) &&
            FDeskClerk::BestRoom(Wide, Six, INDEX_NONE) == 4 && FDeskClerk::BestRoom(Wide, Six, 4) == INDEX_NONE && FDeskClerk::Next(Wide, Six, INDEX_NONE).Room == 4;
        const int32 Guest = Wide.Customer();
        const bool In = FDeskClerk::CheckIn(Wide, 4, Six) && Wide.Stays[4].Visitor == Guest && !FDeskClerk::CheckIn(Shut, 4, Four);
        Wide.EndDay();
        // The owner has read the day summary, so the desk is the clerk's again.
        Wide.Report = 0;
        const bool Billed = Wide.Due() == 4 && FDeskClerk::Next(Wide, Six, INDEX_NONE).Job == EClerkJob::Bill && FDeskClerk::Collect(Wide, 4, Six) && Wide.Stays[4].Visitor == INDEX_NONE;
        CHECK(Offers && In && Billed, "The clerk gives a ready wing room to a guest and collects its bill once the wing is open, and never while it is closed");
    }

    // Breakdowns, with six rooms.
    {
        using R = FReception;
        FReception Shut = EarnedWing(5000), Wide = EarnedWing(5000);
        FRoomTurnover Six[R::MaxRooms];
        Wide.OpenWing(Six);
        FVending Machines;
        Machines.Owned = 3;
        bool Taps = FRepairs::TapOf(0) == 0 && FRepairs::TapOf(3) == 3 && FRepairs::TapOf(4) == Fault::WingTap && FRepairs::TapOf(5) == Fault::WingTap + 1 &&
            Fault::IceMachine == 4 && Fault::DrinksMachine == 5 && Fault::Sign == 6;
        for (int32 I = 0; I < R::MaxRooms; ++I) Taps &= FRepairs::IsTap(FRepairs::TapOf(I)) && FRepairs::TapRoom(FRepairs::TapOf(I)) == I;
        Taps &= !FRepairs::IsTap(Fault::IceMachine) && !FRepairs::IsTap(Fault::DrinksMachine) && !FRepairs::IsTap(Fault::Sign) && !FRepairs::IsTap(Fault::Count);
        CHECK(Taps && FRepairs::Name(Fault::WingTap + 1) == FString("Room 106's tap") && FRepairs::Broke(Fault::WingTap).Contains("Room 105"),
            "Each of the six rooms has its own tap, and the machines and the sign keep the numbers old saves gave them");
        FRepairs None, Fix;
        const bool ClosedTap = !None.Break(Fault::WingTap, Shut, Machines) && !FRepairs::Exists(Fault::WingTap + 1, Shut, Machines) && None.Broken == 0;
        const bool Broke = Fix.Break(Fault::WingTap + 1, Wide, Machines) && Fix.Break(FRepairs::TapOf(0), Wide, Machines) && Fix.IsBroken(Fault::WingTap + 1) && Fix.Drips() == 2 &&
            !Wide.SignOut && Machines.Down == 0;
        const int32 Cash = Wide.Books.Cash;
        const bool Paid = Fix.PayDrips(Wide) == 2 * FRepairs::DripCost && Wide.Books.Cash == Cash - 2 * FRepairs::DripCost;
        FMotelSnapshot Keep, Back, Old;
        Keep.Desk = Wide;
        Keep.Vending = Machines;
        Keep.Repairs = Fix;
        for (int32 I = 0; I < R::MaxRooms; ++I) Keep.Rooms[I] = Six[I];
        const bool Saved = Back.Read(Keep.Write()) && Back.Repairs.IsBroken(Fault::WingTap + 1) && Back.Repairs.IsBroken(0) && Back.Repairs.Drips() == 2 && Back.Write() == Keep.Write();
        Keep.Desk = Shut;
        const bool Dropped = Old.Read(Keep.Write()) && !Old.Desk.Wing && !Old.Repairs.IsBroken(Fault::WingTap + 1) && Old.Repairs.IsBroken(0);
        int32 Mends = 0;
        while (Fix.IsBroken(Fault::WingTap + 1) && Mends < 9) { Fix.Fix(Fault::WingTap + 1, Wide, Machines); ++Mends; }
        CHECK(ClosedTap && Broke && Paid && Saved && Dropped && Mends == FRepairs::Steps && Fix.Drips() == 1,
            "A wing tap can drip only once the wing is open: it costs like any other, is mended in three goes, survives a save, and is dropped by a save whose wing is closed");
        int32 Kinds = 0;
        FRepairs Long;
        for (int32 Night = 0; Night < 900; ++Night)
        {
            ++Wide.Day;
            const int32 Thing = Long.Night(Wide, Machines);
            if (Thing != INDEX_NONE) Kinds |= 1 << Thing;
            for (int32 I = 0; I < Fault::Count; ++I)
                while (Long.IsBroken(I)) { Wide.Books.Cash = 500; Long.Fix(I, Wide, Machines); }
        }
        CHECK(Kinds == (1 << Fault::Count) - 1, "With the wing open, all six taps, both machines and the sign take their turn to break");
    }

}

// A motel at a given level with five-star reviews and Cash in the till.
static FReception AtLevel(int32 Level, int32 Cash)
{
    FReception Desk;
    for (int32 I = 0; I * 5 < FMotelGrowth::StarsFor(Level); ++I) Desk.Receipts.Add(FReceipt{I % 6, I % 4, 70, 1, 5});
    Desk.Books.Record(1, ELedger::RoomPayment, Cash - Desk.Books.Cash);
    return Desk;
}

// Fixing up the place: the repaved parking lot and the neon sign.
static void WorksChecks()
{
    Section("Fixing up: parking lot and neon sign");
    using R = FReception;
    bool Plans = true;
    for (int32 I = 0; I < SiteWork::Count; ++I)
    {
        const FSiteWorkPlan& P = FSiteWorks::Plan(I);
        Plans &= P.Title && *P.Title && *P.Board && *P.Effect && *P.Done && P.Price > 0 && P.Level >= 1 && P.Level <= FMotelGrowth::Levels && P.Rating >= 10 && P.Rating <= 50;
    }
    CHECK(Plans && FSiteWorks::Plan(SiteWork::Lot).Level <= FSiteWorks::Plan(SiteWork::Sign).Level && FSiteWorks::Plan(SiteWork::Lot).Price < FSiteWorks::Plan(SiteWork::Sign).Price &&
        FSiteWorks::Plan(SiteWork::Sign).Price < MotelPlan::WingPrice, "Each work has a board, a price, a level it can reach and a rating; the lot comes before the sign, and both cost less than the wing");

    const int32 LotPrice = FSiteWorks::Plan(SiteWork::Lot).Price, SignPrice = FSiteWorks::Plan(SiteWork::Sign).Price, Kit = 4 * R::RoomSupplies;
    FReception New;
    New.Books.Record(1, ELedger::RoomPayment, 5000);
    const int32 NewCash = New.Books.Cash;
    CHECK(!New.HasWork(SiteWork::Lot) && !New.WorkEarned(SiteWork::Lot) && !New.BuyWork(SiteWork::Lot) && !New.BuyWork(SiteWork::Sign) && !New.BuyWork(-1) &&
        !New.BuyWork(SiteWork::Count) && New.Books.Cash == NewCash && New.Works == 0, "Money alone can't buy a building work: a level 1 motel is refused and pays nothing");
    FReception Rough = AtLevel(3, 5000);
    for (int32 I = 0; I < R::ReviewWindow; ++I) Rough.Receipts.Add(FReceipt{0, 0, 70, 1, 3});
    CHECK(Rough.Level() >= 3 && Rough.Rating() == 30 && !Rough.BuyWork(SiteWork::Lot) && !Rough.BuyWork(SiteWork::Sign) && Rough.Works == 0,
        "A motel with the level but a poor rating can't buy one either");
    FReception Poor = AtLevel(2, LotPrice + R::NightlyCost + Kit - 1);
    CHECK(Poor.WorkEarned(SiteWork::Lot) && !Poor.BuyWork(SiteWork::Lot) && Poor.Works == 0, "An empty motel keeps tonight's power and a case of each product back from a work's price");

    // The lot: every guest hopes to pay $5 more.
    FReception Lot = AtLevel(2, LotPrice + R::NightlyCost + Kit);
    const int32 Before = Lot.WillPay(0), Guests = Lot.Arrivals();
    const bool Paved = Lot.BuyWork(SiteWork::Lot);
    CHECK(Paved && Lot.HasWork(SiteWork::Lot) && !Lot.HasWork(SiteWork::Sign) && Lot.Books.Cash == R::NightlyCost + Kit && Lot.Books.Entries.Last().Kind == ELedger::Upgrades &&
        Lot.Books.Entries.Last().Amount == -LotPrice && !Lot.BuyWork(SiteWork::Lot) && Lot.Books.Cash == R::NightlyCost + Kit, "The lot is paid for once, as an upgrade");
    CHECK(Lot.WillPay(0) == Before + FSiteWorks::LotBudget && Lot.WillPay(8) == R::Profile(8).Budget + R::BudgetShift(Lot.Rating()) + 5 && Lot.Arrivals() == Guests,
        "With the lot repaved every guest hopes to pay $5 more, and no more guests come for it");
    FRoomTurnover Rooms[R::MaxRooms];
    Lot.Prices[0] = Before + 5;
    const bool In = Lot.CheckIn(0, Rooms[0]) && Lot.Stays[0].Budget == Before + 5;
    Lot.EndDay();
    CHECK(In && Lot.Collect(0, Rooms[0]) && Lot.Receipts.Last().Stars == 5 && Lot.Receipts.Last().Over == 0, "A guest charged that $5 more still leaves five stars");
    CHECK(!Lot.WorkEarned(SiteWork::Sign) && !Lot.BuyWork(SiteWork::Sign), "The neon sign waits for a higher level than the lot");

    // The rating gates, at their edges. Eight reviews set the rating: their stars add up to ten times it.
    auto Rated = [](FReception Desk, int32 Tenths)
    {
        for (int32 I = 0; I < R::ReviewWindow; ++I) Desk.Receipts.Add(FReceipt{0, 0, 70, 1, Tenths * R::ReviewWindow / 10 / R::ReviewWindow + (I < Tenths * R::ReviewWindow / 10 % R::ReviewWindow)});
        return Desk;
    };
    FVending Machines;
    Machines.Owned = 1 << Machine::Vending;
    FReception Edge39 = Rated(AtLevel(3, 5000), 39), Edge40 = Rated(AtLevel(3, 5000), 40), Edge42 = Rated(AtLevel(3, 5000), 42), Edge43 = Rated(AtLevel(3, 5000), 43);
    const bool Ratings = Edge39.Rating() <= 39 && Edge39.Rating() >= 38 && Edge40.Rating() == 40 && Edge42.Rating() <= 42 && Edge42.Rating() >= 41 && Edge43.Rating() >= 43 && Edge43.Rating() <= 44;
    CHECK(Ratings && !Edge39.BuyWork(SiteWork::Lot) && Edge40.BuyWork(SiteWork::Lot) && !Machines.BuyWork(SiteWork::Sign, Edge42) && Edge42.BuyWork(SiteWork::Lot) &&
        Machines.BuyWork(SiteWork::Sign, Edge43), "The lot needs 4.0 stars and the sign 4.3: just under either is refused, and the lot is still sold between them");

    // A big purchase with a guest in the house and a housekeeper on the payroll keeps the night's bills back.
    FReception Busy = AtLevel(2, 5000);
    FRoomTurnover BusyRooms[R::MaxRooms];
    const int32 Wage = R::WageOf(Crew::Housekeeper);
    const bool Guest = Busy.Employ(Crew::Housekeeper) && Busy.CheckIn(0, BusyRooms[0]);
    Busy.Books.Record(1, ELedger::RoomPayment, LotPrice + R::NightlyCost + Wage - 1 - Busy.Books.Cash);
    const bool Refused = !Busy.BuyWork(SiteWork::Lot);
    Busy.Books.Record(1, ELedger::RoomPayment, 1);
    CHECK(Guest && Refused && Busy.BuyWork(SiteWork::Lot) && Busy.Books.Cash == R::NightlyCost + Wage && Busy.Books.Entries.Last().Kind == ELedger::Upgrades &&
        Busy.Stays[0].Budget == Busy.WillPay(Busy.Stays[0].Visitor) - FSiteWorks::LotBudget,
        "With a guest staying, a work leaves tonight's power, water and wages in the till, and that guest keeps the price they agreed to");

    // The sign: night drivers pull in for a can from the drinks machine. It needs the machine.
    FReception Sign = AtLevel(3, 5000);
    FVending Bare;
    const int32 Walkins = Sign.Arrivals();
    CHECK(Sign.Rating() == 50 && Sign.WorkEarned(SiteWork::Sign) && !Bare.WorkReady(SiteWork::Sign) && Bare.WorkReady(SiteWork::Lot) && !Bare.BuyWork(SiteWork::Sign, Sign) &&
        Sign.Books.Cash == 5000 && Sign.Works == 0, "Without the drinks machine the neon sign is refused and nothing is paid");
    FVending Cans = Machines;
    const bool Lit1 = Cans.BuyWork(SiteWork::Sign, Sign);
    CHECK(Lit1 && Sign.HasWork(SiteWork::Sign) && Sign.Books.Cash == 5000 - SignPrice && Sign.Arrivals() == Walkins && Sign.WillPay(0) == R::Profile(0).Budget + R::BudgetShift(50) &&
        !Cans.BuyWork(SiteWork::Sign, Sign), "The sign is paid for once, and brings no more guests to the desk and no higher room rates");
    CHECK(FSiteWorks::DriversAt(10) == 2 && FSiteWorks::DriversAt(37) == 2 && FSiteWorks::DriversAt(38) == 3 && FSiteWorks::DriversAt(43) == 3 && FSiteWorks::DriversAt(44) == 4 &&
        FSiteWorks::DriversAt(47) == 4 && FSiteWorks::DriversAt(48) == 5 && FSiteWorks::DriversAt(50) == 5 && FVending::Drivers(Sign) == 5 && FVending::Drivers(AtLevel(3, 5000)) == 0,
        "More night drivers stop the better the rating: two at worst, five from 4.8 stars, and none without the sign");
    FRoomTurnover SignRooms[R::MaxRooms];
    Sign.Next = 1;
    Sign.CheckIn(0, SignRooms[0]);   // Ben wants 2 and pays up to $4
    Cans.Stock = 24;
    Cans.ItemPrice = 3;
    const int32 CashBefore = Sign.Books.Cash;
    CHECK(FVending::Demand(Sign, 3) == 2 + 5 * FSiteWorks::DriverWants && FVending::Demand(Sign, 4) == 2 && FVending::Demand(Sign, 5) == 0,
        "The Machines page counts the night drivers in what a price would sell");
    FNightSales Good = Cans.Sell(Sign);
    CHECK(Good.Drivers == 5 && Good.DriverItems == 10 && Good.DroveOn == 0 && Good.Items == 12 && Good.Missed == 0 && Good.Takings == 36 && Cans.Stock == 12 &&
        Sign.Books.Cash == CashBefore + 36 && Sign.Books.Entries.Last().Kind == ELedger::Machines, "At $3 five drivers buy two cans each after the guest, and the takings go in the till");
    Cans.ItemPrice = 4;
    FNightSales Dear = Cans.Sell(Sign);
    CHECK(Dear.Drivers == 5 && Dear.DroveOn == 5 && Dear.DriverItems == 0 && Dear.Items == 2 && Dear.Missed == 0 && Cans.Stock == 10,
        "Above $3 a can the drivers drive on, and the guest who pays $4 still buys");
    Cans.ItemPrice = 2;
    Cans.Stock = 5;
    FNightSales Thin = Cans.Sell(Sign);
    CHECK(Thin.Items == 5 && Thin.DriverItems == 3 && Thin.Missed == 7 && Cans.Stock == 0, "Guests buy first: drivers get what is left, and the rest are sales lost to an empty machine");
    FReception Slipped = Rated(Sign, 38);
    Cans.Stock = 24;
    FNightSales Fewer = Cans.Sell(Slipped);
    CHECK(Slipped.Rating() <= 38 && Fewer.Drivers <= 3 && Fewer.Drivers >= 2 && Fewer.DriverItems == Fewer.Drivers * 2, "A slipping rating brings fewer drivers, not more");
    // Breakdowns: a dead roadside sign or a broken drinks machine sells the drivers nothing.
    FReception Flicker = Sign;
    FRepairs Faults;
    FVending Jam = Cans;
    Jam.Stock = 24;
    Jam.ItemPrice = 3;
    const bool Out = Faults.Break(Fault::Sign, Flicker, Jam) && Flicker.SignOut && FVending::Drivers(Flicker) == 0 && Jam.Sell(Flicker).Drivers == 0 && Jam.Last.Items == 2;
    while (Faults.IsBroken(Fault::Sign)) Faults.Fix(Fault::Sign, Flicker, Jam);
    const bool Back5 = FVending::Drivers(Flicker) == 5;
    const bool Jammed = Faults.Break(Fault::DrinksMachine, Flicker, Jam) && Jam.Sell(Flicker).Items == 0 && Jam.Last.DriverItems == 0 && Jam.Last.Missed == 0;
    CHECK(Out && Back5 && Jammed, "While the roadside sign is out no drivers stop, they come back once it is mended, and a broken drinks machine sells them nothing");
    FVending Unlit = Machines;
    Unlit.Stock = 24;
    FReception Dark = AtLevel(3, 5000);
    Dark.Next = 1;
    Dark.CheckIn(0, SignRooms[1]);
    FNightSales Quiet = Unlit.Sell(Dark);
    CHECK(Quiet.Drivers == 0 && Quiet.DriverItems == 0 && Quiet.Items == 2, "Without the sign nobody pulls in off the highway");

    // Both works and the wing together.
    FReception Wide = AtLevel(3, 5000);
    FRoomTurnover Six[R::MaxRooms];
    Wide.OpenWing(Six);
    FVending WideCans = Machines;
    const bool Lit = WideCans.BuyWork(SiteWork::Sign, Wide) && WideCans.BuyWork(SiteWork::Lot, Wide);
    CHECK(Lit && Wide.Works == 3 && Wide.Arrivals() == 6 && Wide.Books.Cash == 5000 - MotelPlan::WingPrice - SignPrice - LotPrice, "A motel can have the wing, the lot and the sign");

    // Saves.
    FMotelSnapshot Kept, Back;
    Kept.Desk = Wide;
    Kept.Vending = WideCans;
    Kept.Vending.Last = Dear;
    for (int32 I = 0; I < R::MaxRooms; ++I) Kept.Rooms[I] = Six[I];
    CHECK(Back.Read(Kept.Write()) && Back.Desk.HasWork(SiteWork::Lot) && Back.Desk.HasWork(SiteWork::Sign) && Back.Desk.WillPay(0) == Wide.WillPay(0) &&
        Back.Vending.Last.Drivers == 5 && Back.Vending.Last.DriverItems == 0 && Back.Vending.Last.DroveOn == 5 && Back.Vending.Last.Items == 2 && Back.Write() == Kept.Write(),
        "Both works and last night's drivers survive a save");
    Kept.Vending.Last = Good;
    FMotelSnapshot Back2, Bent;
    const bool Bends = Bent.Read(Kept.Write() + TEXT("vending.drivers=99\nvending.driveritems=99\nvending.droveon=99\nvending.missed=99\n"));
    CHECK(Back2.Read(Kept.Write()) && Back2.Vending.Last.DriverItems == 10 && Back2.Vending.Last.DroveOn == 0 && Bends && Bent.Vending.Last.Drivers == FSiteWorks::DriversAt(50) &&
        Bent.Vending.Last.DriverItems == Bent.Vending.Last.Items && Bent.Vending.Last.DroveOn == Bent.Vending.Last.Drivers && Bent.Vending.Last.Missed == FVending::MostMissed &&
        FVending::MostMissed >= R::MaxRooms * 3 + FSiteWorks::DriversAt(50) * FSiteWorks::DriverWants,
        "A night the drivers bought survives too, and damaged driver counts in a save are pulled back into range");
    CHECK(LotPrice == 250 && SignPrice == 350 && FSiteWorks::Plan(SiteWork::Lot).Level == 2 && FSiteWorks::Plan(SiteWork::Sign).Level == 3 && FSiteWorks::LotBudget == 5 &&
        FSiteWorks::DriverWants == 2 && FSiteWorks::DriverMost == 3, "The prices and numbers the boards and the README print are the ones in the rules");
    FMotelSnapshot Old, Cheat, Two, Odd, NoCans;
    FString Level2 = TEXT("version=1\nday=9\nmachines=3\nreceipts=13\n"), Level3 = TEXT("version=1\nday=30\nreceipts=41\n");
    for (int32 I = 0; I < 13; ++I) Level2 += FString::Printf(TEXT("receipt.%d.stars=5\nreceipt.%d.amount=70\nreceipt.%d.night=1\n"), I, I, I);
    for (int32 I = 0; I < 41; ++I) Level3 += FString::Printf(TEXT("receipt.%d.stars=5\nreceipt.%d.amount=70\nreceipt.%d.night=1\n"), I, I, I);
    const bool Loaded = Two.Read(Level2 + TEXT("works=3\n")) && Odd.Read(Level3 + TEXT("machines=3\nworks=99\n")) && NoCans.Read(Level3 + TEXT("works=3\n"));
    CHECK(Old.Read(TEXT("version=1\nday=4\n")) && Old.Desk.Works == 0 && Cheat.Read(TEXT("version=1\nday=4\nworks=3\n")) && Cheat.Desk.Works == 0,
        "A save from before has neither work, and an edited save can't add one below its level");
    CHECK(Loaded && Two.Desk.Level() == 2 && Two.Desk.Works == 1 && Odd.Desk.Level() == 3 && Odd.Desk.Works == 0 && NoCans.Desk.Level() == 3 && NoCans.Desk.Works == 1,
        "A level 2 save keeps the lot but not the sign, a damaged value counts as none, and a save without the drinks machine has no sign");

    // Forty days with both works and the wing, beside a twin motel that has only the wing. Both owners ask
    // each guest exactly what they hope to pay and keep the drinks machine full at $3 a can.
    struct FRun { int32 Gain = 0, CheckIns = 0, DriverItems = 0; bool Sound = true; };
    auto Forty = [](FReception Run, FVending Cans)
    {
        FRun Out;
        FRoomTurnover Beds[R::MaxRooms];
        for (FRoomTurnover& Bed : Beds) { Bed.Occupy(); Bed.Checkout(Chore::Full); CleanAndInspect(Bed); }
        Cans.ItemPrice = 3;
        const int32 Start = Run.Books.Cash, Reviews = Run.Receipts.Num();
        for (int32 Day = 0; Day < 40; ++Day)
        {
            while (Run.Due() != INDEX_NONE) { const int32 I = Run.Due(); if (!Run.Collect(I, Beds[I])) break; }
            for (FRoomTurnover& Room : Beds)
                if (Room.State() == ERoomState::Dirty && Run.Buy(ELedger::Supplies, R::RoomSupplies)) CleanAndInspect(Room);
            while (Cans.CanLoad() && Run.Buy(ELedger::Supplies, FVending::CasePrice)) Cans.Load();
            for (int32 I = 0; I < R::MaxRooms; ++I)
            {
                if (Run.Customer() == INDEX_NONE) break;
                Run.Prices[I] = FMath::Min(R::MaxRate, Run.WillPay(Run.Customer()));
                Out.CheckIns += Run.CheckIn(I, Beds[I]);
            }
            Out.Sound &= Cans.CloseNight(Run) && Run.Books.Cash >= 0;
            Out.DriverItems += Cans.Last.DriverItems;
        }
        int32 Sum = FLedger::StartingCash;
        for (const FLedgerEntry& E : Run.Books.Entries) Sum += E.Amount;
        Out.Sound &= Sum == Run.Books.Cash && Run.Receipts.Num() - Reviews + Run.Staying() == Out.CheckIns;
        Out.Gain = Run.Books.Cash - Start;
        return Out;
    };
    FReception Twin = AtLevel(3, 5000);
    FRoomTurnover TwinRooms[R::MaxRooms];
    Twin.OpenWing(TwinRooms);
    const FRun With = Forty(Wide, WideCans), Without = Forty(Twin, Machines);
    std::printf("    forty days: with works +$%d (%d cans to drivers), without +$%d\n", With.Gain, With.DriverItems, Without.Gain);
    CHECK(With.Sound && Without.Sound && With.CheckIns == Without.CheckIns && With.CheckIns >= 220 && With.CheckIns <= 240 && Without.DriverItems == 0 && With.DriverItems > 300,
        "Forty days with and without the works: the same guests either way (about six a day, as the road report allows), cash matches the ledger, and drivers stop only under the neon");
    CHECK(With.Gain - Without.Gain > LotPrice + SignPrice && With.Gain - Without.Gain < 6 * (LotPrice + SignPrice),
        "Over forty days the lot and the sign earn back what they cost, and not many times over");
}
