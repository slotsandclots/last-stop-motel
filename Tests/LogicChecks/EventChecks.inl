// Weekend events (Events.h). Included after GrowthChecks.h, whose AtLevel it uses.

// A motel the events' rules can look at: everything clean, stocked and mended unless a check changes it.
struct FEventWorld
{
    FReception Desk;
    FRoomTurnover Rooms[FReception::MaxRooms];
    FVending Machines;
    FRepairs Faults;
    FSupplyStock Shelf;
    FMotelEvents Events;
    TArray<FString> News;
    FEventWorld(int32 Cash = 2000)
    {
        Desk = AtLevel(3, Cash);
        Desk.Day = 20;
        Desk.Works = 1 << SiteWork::Lot;
        Desk.Employ(Crew::Housekeeper);
        Desk.Employ(Crew::Clerk);
        Machines.Owned = 1 << Machine::Vending;
        Machines.Stock = FVending::Capacity;
    }
    FMotelEventView View() const { return FMotelEventView{Desk, Rooms, Machines, Faults, Shelf}; }
    // Books an event of one kind for today, paid for, with nothing set up.
    void Book(int32 Kind)
    {
        Events.Stage = EMotelEventStage::Offered;
        Events.Which = Kind;
        Events.Accept(Desk);
        Events.Date = Desk.Day;
    }
    bool Dusk() { return Events.Dusk(Desk, Rooms, Machines, Faults, Shelf); }
};

struct FEventRun
{
    int32 Gain = 0, Held = 0, Great = 0, Declined = 0, Up = 0, Net = 0, Rooms = 0, Reviews = 0;
    bool Sound = true;
    int32 Least = 1000000;
};

// Plays days with the money rules only. Care is how the owner treats events: 0 says no, 1 accepts and never lifts
// a finger, 2 does the whole list, 3 leaves the board unanswered.
static FEventRun EventDays(FReception Run, int32 Days, int32 Care, bool Collects, bool Machine24 = true, int32 Over = 0)
{
    using R = FReception;
    FEventRun Out;
    FRoomTurnover Beds[R::MaxRooms];
    FVending Machines;
    FRepairs Faults;
    FSupplyStock Shelf;
    FMotelEvents Events;
    TArray<FString> News;
    if (Machine24) Machines.Owned = 1 << Machine::Vending;
    for (int32 I = 0; I < Run.Rooms(); ++I) Beds[I].Restore(int32(ERoomState::Dirty), Chore::Full);
    const int32 Start = Run.Books.Cash, Reviews = Run.Receipts.Num();
    for (int32 D = 0; D < Days; ++D)
    {
        while (Run.Due() != INDEX_NONE)
        {
            const int32 I = Run.Due();
            if (!Run.Collect(I, Beds[I])) { Out.Sound = false; return Out; }
        }
        Run.Employ(Crew::Housekeeper);
        Run.Employ(Crew::Clerk);
        if (Collects) for (int32 I = 0; I < FMotelEvents::Spots; ++I) Events.ClearHeap(I, Run);
        const int32 Kept = Run.Books.Cash - Run.Spendable();
        if (Events.Offered())
        {
            // The greediest order there is: the event comes before the day's supplies.
            const int32 Before = Run.Books.Cash;
            if (Care == 0) { Out.Declined += Events.Decline(Run); Out.Sound &= Run.Books.Cash == Before; }
            else if (Care < 3 && Events.Accept(Run)) { Out.Up += Before - Run.Books.Cash; Out.Sound &= Run.Books.Cash >= Kept; }
        }
        for (int32 I = 0; I < Run.Rooms(); ++I)
            if (Beds[I].State() == ERoomState::Dirty && Run.Buy(ELedger::Supplies, R::RoomSupplies)) CleanAndInspect(Beds[I]);
        if (Machines.CanLoad() && Run.Buy(ELedger::Supplies, FVending::CasePrice)) Machines.Load();
        if (Care == 2) for (int32 I = 0; I < FMotelEvents::Spots; ++I) Events.SetUp(I);
        for (int32 I = Run.Rooms() - 1; I >= 0 && Run.Customer() != INDEX_NONE; --I)
        {
            if (!Beds[I].Available()) continue;
            Run.Prices[I] = FMath::Max(Run.Lowest(I) - (Run.IsRefurbished(I) ? R::RefurbBonus : 0), FMath::Min(R::MaxRate, Run.WillPay(Run.Customer()) + Over));
            Out.Rooms += Run.CheckIn(I, Beds[I]);
        }
        if (!Run.Staying()) { Out.Sound = false; return Out; }
        if (Care == 1) for (FRoomTurnover& Bed : Beds) if (Bed.Available()) Bed.Restore(int32(ERoomState::Dirty), Chore::Full);
        if (Events.Dusk(Run, Beds, Machines, Faults, Shelf)) { ++Out.Held; Out.Great += Events.Last.Grade == 2; }
        if (!Machines.CloseNight(Run)) { Out.Sound = false; return Out; }
        Out.Sound &= Run.Books.Cash >= 0;
        Out.Least = FMath::Min(Out.Least, Run.Books.Cash);
        Events.Morning(Run, Machines, News);
    }
    int32 Sum = FLedger::StartingCash;
    for (const FLedgerEntry& E : Run.Books.Entries) Sum += E.Amount;
    Out.Sound &= Sum == Run.Books.Cash;
    Out.Net = Run.Books.Total(ELedger::Events);
    Out.Gain = Run.Books.Cash - Start;
    Out.Reviews = Run.Receipts.Num() - Reviews;
    return Out;
}

static void EventChecks()
{
    using R = FReception;
    using E = FMotelEvents;
    Section("Weekend events: offers");
    {
        bool Plans = true;
        int32 LongLine = 0, LongPitch = 0, LongReview = 0, LongToDo = 0;
        for (int32 K = 0; K < E::Count; ++K)
        {
            const FMotelEventPlan& P = E::Plan(K);
            Plans &= P.Short && P.Organiser && P.Needs >= 1 && P.Needs <= 5 && P.Rooms <= R::FirstRooms && P.Cans <= FVending::Capacity &&
                P.Fee[0] < P.UpFront && P.UpFront - P.Fee[0] <= 60 && P.Fee[1] > P.UpFront && P.Fee[2] > P.Fee[1] && P.List[P.Needs - 1] == EMotelEventNeed::SetUp;
            for (int32 I = 0; I < 3; ++I) Plans &= P.Shelf[I] <= 2 * FSupplyStock::Limit && P.Spots[I] && *P.Spots[I];
            for (int32 I = 0; I < P.Needs; ++I) for (int32 J = 0; J < I; ++J) Plans &= P.List[I] != P.List[J];
            LongPitch = FMath::Max(LongPitch, FString(P.Pitch).Len());
            for (const TCHAR* Said : P.Review) LongReview = FMath::Max(LongReview, FString(Said).Len());
            FEventWorld W;
            W.Desk.Wing = true;
            W.Book(K);
            for (int32 Broken = 0; Broken < 2; ++Broken)
            {
                for (int32 I = 0; I < P.Needs; ++I) LongLine = FMath::Max(LongLine, W.Events.Line(I, W.View()).Len());
                LongLine = FMath::Max(LongLine, W.Events.Terms(W.Desk).Len());
                LongToDo = FMath::Max(LongToDo, W.Events.ToDo(W.View()).Len());
                W.Faults.Break(Fault::DrinksMachine, W.Desk, W.Machines);
                W.Shelf = FSupplyStock{{0, 0, 0}, {0, 0, 0}};
            }
        }
        CHECK(Plans, "Every event has a list without repeats that the motel can manage, costs more than a poor one pays back, and less than a fair one does");
        if (LongToDo > 44 || LongLine > 50 || LongPitch > 50 || LongReview > 60) std::printf("        (longest %d, %d, %d, %d)\n", LongToDo, LongLine, LongPitch, LongReview);
        CHECK(LongToDo <= 44 && LongLine <= 50 && LongPitch <= 50 && LongReview <= 60, "Every line fits its panel");

        // The gate, each part just missed.
        FEventWorld W;
        auto Offers = [&](FReception Desk) { E Book; TArray<FString> News; Book.Morning(Desk, W.Machines, News); return Book.Offered() && News.Num() == 1; };
        FReception Early = W.Desk, Alone = W.Desk, Wing = W.Desk, Low = W.Desk;
        Early.Day = E::FirstDay - 1;
        Alone.Dismiss(Crew::Clerk);
        Wing.Dismiss(Crew::Clerk);
        Wing.Dismiss(Crew::Housekeeper);
        Wing.Wing = true;
        for (int32 I = 0; I < R::ReviewWindow; ++I) Low.Receipts.Add(FReceipt{0, 0, 70, 1, 3});
        FReception Two = AtLevel(2, 2000);
        Two.Day = 20;
        Two.Wing = true;
        CHECK(Offers(W.Desk) && Offers(Wing) && !Offers(Early) && !Offers(Alone) && !Offers(Low) && !Offers(Two), "Offers need day 10, level 3, 4.0 stars, and two staff or the wing");
        CHECK(E::Missing(W.Desk).IsEmpty() && E::Missing(Two).Contains("level 3") && E::Missing(Low).Contains("4.0 stars") && E::Missing(Alone).Contains("2 staff") && E::Missing(Wing).IsEmpty(),
            "The board says the one thing still missing");
        FReception Fresh;
        Fresh.Day = 40;
        CHECK(!Offers(Fresh), "A motel with no name for itself gets none, however long it waits");

        // What a motel can't host never comes, and the kinds take turns.
        bool Fits = true, Turns = true, Same = true;
        for (int32 Day = E::FirstDay; Day < 400; ++Day)
        {
            for (int32 Has = 0; Has < 4; ++Has)
            {
                FReception Desk = W.Desk;
                FVending Machines;
                Desk.Day = Day;
                Desk.Works = Has & 1 ? 1 << SiteWork::Lot : 0;
                Machines.Owned = Has & 2 ? 1 << Machine::Vending : 0;
                E A, B;
                TArray<FString> News;
                A.Held[Day % 3] = B.Held[Day % 3] = 1;
                A.Morning(Desk, Machines, News);
                B.Morning(Desk, Machines, News);
                Same &= A.Which == B.Which && A.Date == B.Date && A.Date == Day + E::Lead && A.Until == Day + 1;
                Fits &= A.Offered() && E::Suits(A.Which, Desk, Machines);
                Turns &= Has != 3 || A.Which != Day % 3;
            }
        }
        CHECK(Fits && Turns, "A convention needs the drinks machine and a car show the repaved lot, and whichever was hosted least comes next");
        CHECK(Same, "The same day and save always bring the same offer, three days ahead");
    }
    {
        // Answering.
        FEventWorld W;
        W.Events.Morning(W.Desk, W.Machines, W.News);
        const int32 Cash = W.Desk.Books.Cash, Up = E::Plan(W.Events.Which).UpFront;
        E Said = W.Events;
        CHECK(Said.Decline(W.Desk) && W.Desk.Books.Cash == Cash && !Said.Offered() && !Said.Decline(W.Desk) && !Said.Accept(W.Desk) && Said.Next == 20 + E::RefusedGap,
            "Saying no costs nothing, and they ask again in a week");
        E Late = W.Events;
        FReception Desk = W.Desk;
        ++Desk.Day;
        Late.Morning(Desk, W.Machines, W.News);
        const bool Still = Late.Offered();
        ++Desk.Day;
        Late.Morning(Desk, W.Machines, W.News);
        CHECK(Still && !Late.Offered() && !Late.Booked() && Desk.Books.Cash == Cash && Late.Next == 20 + E::OfferDays + E::RefusedGap - 1, "An unanswered offer stands for two days, then goes away for free");
        CHECK(W.Events.Accept(W.Desk) && W.Desk.Books.Cash == Cash - Up && W.Desk.Books.Entries.Last().Kind == ELedger::Events && !W.Events.Accept(W.Desk) && W.Desk.Books.Cash == Cash - Up,
            "Saying yes is paid for once");

        bool Kept = true;
        for (int32 K = 0; K < E::Count; ++K)
        {
            FEventWorld Thin(0);
            const int32 Hold = R::NightlyCost + Thin.Desk.WagesDue + 4 * R::RoomSupplies;
            FReception Poor = AtLevel(3, Hold + 80 + E::Plan(K).UpFront - 1);
            Poor.Employ(Crew::Housekeeper);
            Poor.Employ(Crew::Clerk);
            Poor.Books.Cash = R::NightlyCost + Poor.WagesDue + 4 * R::RoomSupplies + E::Plan(K).UpFront - 1;
            E Offer;
            Offer.Stage = EMotelEventStage::Offered;
            Offer.Which = K;
            Kept &= !Offer.CanPay(Poor) && !Offer.Accept(Poor) && Offer.Offered();
            ++Poor.Books.Cash;
            Kept &= Offer.Accept(Poor) && Poor.Books.Cash == R::NightlyCost + Poor.WagesDue + 4 * R::RoomSupplies;
        }
        CHECK(Kept, "Money up front never touches tonight's power, water and wages, or an empty motel's next case of supplies");
    }

    Section("Weekend events: the day");
    {
        bool Lists = true, Steps = true, Graded = true;
        for (int32 K = 0; K < E::Count; ++K)
        {
            FEventWorld W;
            W.Book(K);
            const FMotelEventPlan& P = E::Plan(K);
            const int32 All = (1 << P.Needs) - 1, SetUpBit = 1 << (P.Needs - 1);
            Lists &= W.Events.MetMask(W.View()) == All - SetUpBit;
            for (int32 I = 0; I < E::Spots; ++I)
            {
                Lists &= !W.Events.Met(P.Needs - 1, W.View()) && !W.Events.ToDo(W.View()).IsEmpty() && W.Events.SetUp(I) && !W.Events.SetUp(I);
            }
            Lists &= W.Events.MetMask(W.View()) == All && W.Events.ToDo(W.View()).StartsWith("All set") && !W.Events.SetUp(-1) && !W.Events.SetUp(3);
            // Each line fails on its own cause, and only that one.
            for (int32 I = 0; I < P.Needs - 1; ++I)
            {
                FEventWorld Bad = W;
                switch (P.List[I])
                {
                case EMotelEventNeed::Rooms: for (FRoomTurnover& Room : Bad.Rooms) Room.Restore(int32(ERoomState::Dirty), Chore::Bed); break;
                case EMotelEventNeed::Calls:
                    Bad.Desk.Next = 0;
                    Bad.Desk.CheckIn(0, Bad.Rooms[0]);
                    Bad.Desk.Raise(0);
                    break;
                case EMotelEventNeed::Mended: Bad.Faults.Break(Fault::Sign, Bad.Desk, Bad.Machines); break;
                case EMotelEventNeed::Shelf: for (int32 J = 0; J < 3; ++J) Bad.Shelf.Rack[J] = Bad.Shelf.Cases[J] = 0; break;
                default: Bad.Machines.Stock = P.Cans - 1; break;
                }
                Steps &= Bad.Events.MetMask(Bad.View()) == All - (1 << I) && !Bad.Events.ToDo(Bad.View()).StartsWith("All set");
            }
            // The grade counts what is missing, less what the crowd forgives.
            for (int32 Marks = 0; Marks <= All; ++Marks)
            for (int32 Crates = 0; Crates <= E::Spots; ++Crates)
            {
                if ((Crates == E::Spots) != ((Marks & SetUpBit) != 0)) continue;
                int32 Short = 0;
                for (int32 I = 0; I < P.Needs - 1; ++I) Short += !((Marks >> I) & 1);
                Graded &= E::GradeOf(K, Marks, Crates) == FMath::Clamp(2 - FMath::Max(0, Short - P.Forgives) - (E::Spots - Crates), 0, 2);
            }
        }
        CHECK(Lists && Steps, "Every line of every list can be done, fails only for its own reason, and the objective line says what is missing");
        CHECK(Graded, "One thing missing is a fair day and two or more a poor one, each crate left shut is one of them, and the convention lets one thing pass, but never a crate");
        FEventWorld W;
        W.Book(MotelEvent::Wedding);
        W.Desk.CheckIn(0, W.Rooms[0]);
        W.Faults.Break(FRepairs::TapOf(0), W.Desk, W.Machines);
        const bool Hidden = E::BrokenThing(W.View()) == INDEX_NONE;
        W.Rooms[0].Checkout(Chore::Light);
        CHECK(Hidden && E::BrokenThing(W.View()) == FRepairs::TapOf(0), "A tap behind a guest's door is never held against the motel");
    }
    {
        // Payment, at the night's close.
        bool Pays = true, Once = true, NoStars = true;
        for (int32 K = 0; K < E::Count; ++K)
            for (int32 Grade = 0; Grade < 3; ++Grade)
            {
                FEventWorld W;
                W.Machines.ItemPrice = 2;
                W.Book(K);
                W.Desk.CheckIn(0, W.Rooms[0]);
                const FMotelEventPlan& P = E::Plan(K);
                // One crate left shut with everything else done is a fair day. One crate opened is a poor one.
                for (int32 I = 0; I < Grade + 1; ++I) W.Events.SetUp(I);
                if (Grade < 2 && P.Forgives) W.Shelf = FSupplyStock{{0, 0, 0}, {0, 0, 0}};
                if (Grade == 0) for (int32 I = 1; I < R::MaxRooms; ++I) W.Rooms[I].Restore(int32(ERoomState::Dirty), Chore::Full);
                if (Grade == 0 && !P.Forgives) W.Shelf = FSupplyStock{{0, 0, 0}, {0, 0, 0}};
                const int32 Cash = W.Desk.Books.Cash, Rated = W.Desk.Rating(), Stock = W.Machines.Stock, Wants = FVending::Demand(W.Desk, 2);
                const int32 Reviews = W.Desk.Receipts.Num(), Walkins = W.Desk.Walkins, Arrive = W.Desk.Arrivals();
                Pays &= W.Dusk() && W.Events.Last.Grade == Grade && W.Events.Last.Total() == W.Desk.Books.Cash - Cash && W.Events.Last.Total() == W.Desk.Books.DayTotal(20, ELedger::Events) + P.UpFront &&
                    W.Events.Last.Fee == P.Fee[Grade] && W.Events.Last.Tips == (Grade == 2 ? P.Tips : 0) && (Grade == 2) == (W.Events.GlowUntil == 23);
                if (Grade == 2 && K != MotelEvent::Bigfoot) Pays &= W.Events.Last.Total() == E::Best(K, W.Desk);
                Pays &= K == MotelEvent::Bigfoot ? W.Events.Last.Cans == 12 && W.Machines.Stock == Stock - 12 && W.Machines.Stock >= Wants : W.Machines.Stock == Stock;
                Once &= !W.Dusk() && !W.Events.Booked() && W.Events.Held[K] == 1 && W.Events.Next >= 20 + E::MinGap && W.Events.Next < 20 + E::MinGap + E::GapSpread;
                NoStars &= W.Desk.Rating() == Rated && W.Desk.Receipts.Num() == Reviews && W.Desk.Walkins == Walkins && W.Desk.Arrivals() == Arrive;
                Once &= FString(E::Money(W.Events.Last)).Len() <= 60 && E::After(W.Events.Last).Len() <= 66;
            }
        CHECK(Pays, "A poor, fair and great day each pay what the README says, with tips and a glow only for a great one");
        CHECK(Once, "An event is paid for once, and the next offer is a week and a half off");
        CHECK(NoStars, "Even the worst event costs no stars and no guest at the desk");

        // Saying yes and leaving the lot empty is never worth it, at any rating or can price, and never costs much, even
        // when everything else is spotless.
        int32 Best = -1000, Worst = 1000;
        bool Shambles = true;
        for (int32 K = 0; K < E::Count; ++K)
            for (int32 Stars = 2; Stars <= 5; ++Stars)
                for (int32 Price = 1; Price <= FVending::HighestPrice; ++Price)
                {
                    FEventWorld W;
                    for (int32 I = 0; I < R::ReviewWindow; ++I) W.Desk.Receipts.Add(FReceipt{0, 0, 70, 1, Stars});
                    W.Machines.ItemPrice = Price;
                    W.Book(K);
                    W.Desk.CheckIn(0, W.Rooms[0]);
                    Shambles &= W.Dusk() && W.Events.Last.Grade == 0 && W.Events.Last.Bare && !W.Events.GlowUntil && E::After(W.Events.Last).Len() <= 66;
                    // The cans cost the motel a dollar each. Whatever is left in the lot to clear the next day counts too.
                    int32 Net = W.Events.Last.Total() - E::Plan(K).UpFront - W.Events.Last.Cans;
                    for (int32 I = 0; I < E::Spots; ++I) Net += W.Events.HeapAt(I) ? E::HeapPays : 0;
                    Best = FMath::Max(Best, Net);
                    Worst = FMath::Min(Worst, Net);
                }
        std::printf("        (an event accepted and ignored: $%d at best, $%d at worst)\n", Best, Worst);
        int32 Press = -1000;
        for (int32 K = 0; K < E::Count; ++K)
        {
            FEventWorld W;
            for (int32 I = 0; I < R::ReviewWindow; ++I) W.Desk.Receipts.Add(FReceipt{0, 0, 70, 1, 5});
            W.Machines.ItemPrice = 3;
            W.Book(K);
            W.Desk.CheckIn(0, W.Rooms[0]);
            W.Events.SetUp(0);
            Shambles &= W.Dusk() && W.Events.Last.Grade == 0;
            int32 Net = W.Events.Last.Total() - E::Plan(K).UpFront - W.Events.Last.Cans;
            for (int32 I = 0; I < E::Spots; ++I) Net += W.Events.HeapAt(I) ? E::HeapPays : 0;
            Press = FMath::Max(Press, Net);
        }
        CHECK(Press < 0, "Nor does one press on one crate, with everything else done, pay back the money up front");
        CHECK(Shambles && Best < 0 && Worst >= -40, "An event accepted and ignored is always a shambles, never makes money and loses $40 at most");

        // The convention leaves enough cans for the night's guests, and buys none too dear or out of order.
        FEventWorld W;
        W.Book(MotelEvent::Bigfoot);
        W.Desk.Next = 0;
        W.Desk.CheckIn(0, W.Rooms[0]);
        for (int32 I = 0; I < E::Spots; ++I) W.Events.SetUp(I);
        FEventWorld Bare = W;
        Bare.Events.Done = 0;
        Bare.Dusk();
        FEventWorld Pair = W;
        Pair.Events.Done = 5;
        Pair.Dusk();
        CHECK(!Bare.Events.Heaps && Pair.Events.Heaps == 5, "A heap of cans is only left at what was set up");
        FEventWorld Few = W, Dear = W, Jam = W;
        Few.Machines.Stock = 5;
        Few.Dusk();
        Dear.Machines.ItemPrice = 4;
        Dear.Dusk();
        Jam.Faults.Break(Fault::DrinksMachine, Jam.Desk, Jam.Machines);
        Jam.Dusk();
        CHECK(Few.Events.Last.Cans == 3 && Few.Machines.Sell(Few.Desk).Missed == 0 && !Dear.Events.Last.Cans && !Jam.Events.Last.Cans, "The crowd only buys cans tonight's guests don't want, at $3 or less, from a machine that works");
        // It leaves three heaps for one day.
        E& Left = Few.Events;
        Few.Desk.EndDay();
        Left.Morning(Few.Desk, Few.Machines, Few.News);
        const int32 Cash = Few.Desk.Books.Cash;
        const bool Cleared = Left.Heaps == 7 && Left.ClearHeap(1, Few.Desk) && !Left.ClearHeap(1, Few.Desk) && !Left.ClearHeap(5, Few.Desk) && Few.Desk.Books.Cash == Cash + E::HeapPays;
        // The glow is on Tab with its last day, then gone.
        FReception Glow;
        E Word;
        Word.GlowUntil = 23;
        bool Told = true;
        for (int32 Day = 20; Day < 27; ++Day)
        {
            Glow.Day = Day;
            Word.Tell(Glow);
            Told &= Word.GlowLine(Glow) == (Day <= 23 ? FString("Guests hope to pay $5 more through day 23") : FString());
        }
        CHECK(Told, "While a great event is still talked about, Tab says what it is worth and when it ends");
        ++Few.Desk.Day;
        Left.Morning(Few.Desk, Few.Machines, Few.News);
        CHECK(Cleared && !Left.Heaps && !Left.ClearHeap(0, Few.Desk), "Its heaps of cans pay $5 each the next day, once, and are gone the day after");
        CHECK(E::ViewersAt(37) == 12 && E::ViewersAt(38) == 16 && E::ViewersAt(44) == 20 && E::ViewersAt(48) == 24, "More people come to look at a car show the better the motel's name");

        // No day without a guest can end, so none can be judged.
        FEventWorld Empty;
        Empty.Book(MotelEvent::Wedding);
        CHECK(!Empty.Dusk() && Empty.Events.Booked(), "An event isn't judged on a night that can't close");
    }
    {
        // The glow: exactly three days of $5.
        FEventWorld W;
        W.Book(MotelEvent::Wedding);
        for (int32 I = 0; I < E::Spots; ++I) W.Events.SetUp(I);
        W.Desk.CheckIn(0, W.Rooms[0]);
        W.Dusk();
        bool Glows = W.Desk.Acclaim == 0;
        FReception Plain = W.Desk;
        for (int32 Day = 21; Day <= 26; ++Day)
        {
            W.Desk.Day = Plain.Day = Day;
            W.Events.Tell(W.Desk);
            Glows &= W.Desk.WillPay(4) - Plain.WillPay(4) == (Day <= 23 ? E::GlowPay : 0);
        }
        CHECK(Glows, "After a great day every guest hopes to pay $5 more for three days, then the usual");
    }

    Section("Weekend events: saves");
    {
        FMotelSnapshot Before, After;
        FEventWorld W;
        W.Events.Morning(W.Desk, W.Machines, W.News);
        W.Events.Which = MotelEvent::CarShow;
        W.Events.Held[1] = 4;
        Before.Desk = W.Desk;
        Before.Hired = true;
        Before.Vending = W.Machines;
        Before.Events = W.Events;
        CHECK(After.Read(Before.Write()) && After.Events.Offered() && After.Events.Which == MotelEvent::CarShow && After.Events.Date == 23 && After.Events.Until == 21 && After.Write() == Before.Write(),
            "An offer comes back from a save as it was");
        Before.Events.Accept(Before.Desk);
        Before.Events.SetUp(0);
        Before.Events.SetUp(2);
        const int32 Cash = Before.Desk.Books.Cash;
        CHECK(After.Read(Before.Write()) && After.Events.Booked() && After.Events.Done == 5 && After.Events.Held[1] == 4 && After.Desk.Books.Cash == Cash && After.Write() == Before.Write(),
            "A booking, its set-up and the money paid survive a save");
        Before.Events = E{};
        Before.Events.GlowUntil = 22;
        Before.Events.Heaps = 5;
        Before.Events.HeapDay = 20;
        Before.Events.Next = 27;
        CHECK(After.Read(Before.Write()) && After.Desk.Acclaim == E::GlowPay && After.Events.Heaps == 5 && After.Events.Next == 27 && After.Write() == Before.Write(), "So do a great day's glow and the heaps still to clear");
        CHECK(After.Read("version=1\nday=60\n") && !After.Events.Offered() && !After.Events.Booked() && After.Events.Next == E::FirstDay && !After.Desk.Acclaim, "A save from before events loads with none");
        CHECK(After.Read("version=1\nday=60\nevent.stage=2\nevent.which=9\nevent.date=1\nevent.done=99\nevent.glow=900\nevent.heaps=77\nevent.heapday=60\nevent.0.held=-4\n") &&
            !After.Events.Booked() && !After.Events.Done && After.Events.GlowUntil <= 62 && After.Events.Heaps <= 7 && After.Events.Held[0] == 0, "An edited save can't give a new motel an event, or break one");
        // Playing on from a save and playing on without loading go the same way.
        bool Same = true;
        FEventWorld Live;
        for (int32 Day = 0; Day < 120; ++Day)
        {
            Live.Events.Morning(Live.Desk, Live.Machines, Live.News);
            FMotelSnapshot Keep, Back;
            Keep.Desk = Live.Desk;
            Keep.Hired = true;
            Keep.Vending = Live.Machines;
            Keep.Events = Live.Events;
            Same &= Back.Read(Keep.Write()) && Back.Write() == Keep.Write();
            Live.Events = Back.Events;
            if (Live.Events.Offered() && Day % 4) Live.Events.Accept(Live.Desk);
            for (int32 I = 0; I < Day % 4; ++I) Live.Events.SetUp(I);
            Live.Desk.Stays[0] = FStay{0, 70, Live.Desk.Day};
            Live.Machines.Stock = FVending::Capacity;
            Live.Dusk();
            Live.Desk.Stays[0] = FStay{};
            ++Live.Desk.Day;
        }
        CHECK(Same && Live.Events.Held[0] >= 2 && Live.Events.Held[1] >= 2 && Live.Events.Held[2] >= 2, "Saving and loading every morning for 120 days changes nothing, and all three kinds come round");
    }

    Section("Weekend events: the long run");
    {
        FReception Rich = AtLevel(3, 800);
        Rich.Works = 1 << SiteWork::Lot;
        Rich.Day = 12;
        for (int32 Wing = 0; Wing < 2; ++Wing)
        {
            Rich.Wing = Wing != 0;
            constexpr int32 Days = 140;
            const FEventRun None = EventDays(Rich, Days, 0, true), Lazy = EventDays(Rich, Days, 1, false), Keen = EventDays(Rich, Days, 2, true);
            std::printf("        (%d rooms, %d days: $%d with no events; %d events done well add $%d, %d great; %d never set up add $%d)\n",
                Rich.Rooms(), Days, None.Gain, Keen.Held, Keen.Gain - None.Gain, Keen.Great, Lazy.Held, Lazy.Gain - None.Gain);
            CHECK(None.Sound && Lazy.Sound && Keen.Sound && None.Net == 0 && None.Declined > 0 && Keen.Held >= 8 && Keen.Held <= 11 && Keen.Great == Keen.Held && !Lazy.Great,
                "A motel hosts one about every two weeks, and the books add up either way");
            CHECK(Keen.Gain > None.Gain + 80 * Keen.Held && Keen.Gain - None.Gain < None.Gain / 6, "Done well they are worth having, and rooms are still where the money is");
            CHECK(Lazy.Net > -40 * Lazy.Held && Lazy.Gain < Keen.Gain && Keen.Rooms == None.Rooms, "Never setting anything up costs a little at worst, and no guest is lost to an event");
        }
        // The least money allowed, kept up by an owner who accepts everything, prepares nothing and overcharges.
        bool Safe = true;
        for (int32 Care : {1, 2, 3})
            for (int32 Over : {0, 10, 20})
                for (int32 Cash : {60, 100, 150, 300})
                {
                    FReception Thin = AtLevel(3, Cash);
                    Thin.Wing = true;
                    Thin.Works = 1 << SiteWork::Lot;
                    Thin.Day = 10;
                    const FEventRun Run = EventDays(Thin, 200, Care, false, true, Over);
                    Safe &= Run.Sound && Run.Least >= 0;
                }
        CHECK(Safe, "Accepting every event on the last dollar, prepared or not, never leaves the motel stuck or below zero");
    }
}
