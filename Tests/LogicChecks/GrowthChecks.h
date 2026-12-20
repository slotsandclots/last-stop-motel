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
    CHECK(Sold && Refused && Kit == 48 && Busy.WingBudget() == P::WingPrice && Busy.OpenWing(BusyRooms) && Busy.Books.Cash == R::NightlyCost + FHousekeeper::Wage &&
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
