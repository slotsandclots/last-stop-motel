// Checks for the morning road report (Source/LastStopMotel/RoadReport.h and its hooks in Reception.h).
// Included by LogicChecks.cpp, which provides CHECK, Section and CleanAndInspect. A failure here is
// reported as a LogicChecks.cpp line, but the line number is this file's.

// The first day after the ordinary opening days on which a story runs.
static int32 RoadDay(int32 Story, int32 From = FRoadReport::OrdinaryDays + 1)
{
    for (int32 Day = From; Day < From + 2 * FRoadReport::Count; ++Day)
        if (FRoadReport::IndexFor(Day) == Story) return Day;
    return INDEX_NONE;
}

// A desk on a given day whose last eight reviews all gave the same stars.
static FReception RoadDesk(int32 Day, int32 Stars = 5)
{
    FReception Desk;
    Desk.Day = Day;
    for (int32 I = 0; I < FReception::ReviewWindow; ++I) Desk.Receipts.Add({0, 0, 70, 1, Stars});
    return Desk;
}

static void RoadReportChecks()
{
    using R = FReception;
    using N = FRoadReport;
    Section("Morning road report");
    {
        // The stories themselves: small, balanced effects and text short enough for the desk screen.
        int32 Guests = 0, Pay = 0, Ordinary = 0, Changes = 0, Slow = 0;
        bool Small = true, Fits = true, Indexed = true;
        for (int32 I = 0; I < N::Count; ++I)
        {
            const N& S = N::Story(I);
            Guests += S.Guests;
            Slow += S.Guests < 0;
            Pay += S.Pay;
            Ordinary += S.Ordinary();
            Changes += !S.Ordinary();
            Small &= S.Guests >= -1 && S.Guests <= 1 && FMath::Abs(S.Pay) <= N::MostPay;
            Indexed &= S.Index() == I;
            const int32 Title = FString(S.Title).Len(), Headline = FString(S.Headline).Len();
            Fits &= Title > 0 && Title <= 20 && Headline > 0 && Headline <= 68;
            for (int32 Usual = 1; Usual <= 4; ++Usual)
            {
                const int32 Effect = S.Effect(Usual, 4).Len();
                Fits &= Effect > 0 && Effect <= 64;
            }
        }
        CHECK(Small && Slow == 1 && Guests >= 0 && Pay >= 0 && Pay <= N::MostPay && Ordinary >= 2 && Changes >= 6,
            "Ten stories: only one costs a guest, busy days outnumber it, budgets don't drift down, and some days are ordinary");
        CHECK(Fits && Indexed, "Every title, headline and effect line is short enough for the desk screen");
        CHECK(N::MostPay < R::Stretch && N::Story(-1).Ordinary() && N::Story(N::Count).Ordinary() && N::Story(0).Ordinary(),
            "A report moves budgets by less than a guest's $20 stretch, and an unknown story is an ordinary day");
    }
    {
        // The schedule: ordinary opening days, then each story once every ten days, never twice running.
        bool Opening = true;
        for (int32 Day = -5; Day <= N::OrdinaryDays; ++Day) Opening &= N::IndexFor(Day) == 0 && N::For(Day).Ordinary();
        CHECK(Opening && N::OrdinaryDays == 3, "The first three mornings are ordinary, so the first shifts play by the usual rules");
        bool Dealt = true, NoRepeat = true, Same = true, Varied = false;
        int32 FirstDeck[N::Count];
        for (int32 Deck = 0; Deck < 400; ++Deck)
        {
            int32 Seen = 0;
            for (int32 Card = 0; Card < N::Count; ++Card)
            {
                const int32 Day = N::OrdinaryDays + 1 + Deck * N::Count + Card;
                const int32 Story = N::IndexFor(Day);
                Dealt &= Story >= 0 && Story < N::Count;
                Seen |= 1 << Story;
                NoRepeat &= Story != N::IndexFor(Day - 1);
                Same &= Story == N::IndexFor(Day);
                if (Deck == 0) FirstDeck[Card] = Story;
                else Varied |= Story != FirstDeck[Card];
            }
            Dealt &= Seen == (1 << N::Count) - 1;
        }
        CHECK(Dealt && Same, "Every ten days each story runs exactly once, and a day's news never changes");
        CHECK(NoRepeat, "No story runs two mornings in a row, even from one ten-day stretch to the next");
        CHECK(Varied, "Later ten-day stretches run the stories in a different order");
        const int32 Far = N::IndexFor(1000000), Farthest = N::IndexFor(2147483647);
        CHECK(Far >= 0 && Far < N::Count && Farthest >= 0 && Farthest < N::Count, "The report still works on day one million and beyond");
    }
    {
        // How many guests come.
        int32 Slow = INDEX_NONE, Busy = INDEX_NONE, Plain = INDEX_NONE;
        for (int32 I = 0; I < N::Count; ++I)
        {
            const N& S = N::Story(I);
            if (S.Guests < 0 && Slow < 0) Slow = I;
            if (S.Guests > 0 && S.Crowd == ERoadCrowd::Anyone && Busy < 0) Busy = I;
            if (S.Ordinary() && I > 0) Plain = I;
        }
        const int32 SlowDay = RoadDay(Slow), BusyDay = RoadDay(Busy), PlainDay = RoadDay(Plain);
        CHECK(SlowDay > N::OrdinaryDays && BusyDay > N::OrdinaryDays && PlainDay > N::OrdinaryDays, "Slow, busy and ordinary days all come up");
        const FReception Top = RoadDesk(SlowDay, 5), Mid = RoadDesk(SlowDay, 3), Low = RoadDesk(SlowDay, 1);
        CHECK(Top.Arrivals() == 3 && Mid.Rating() == 30 && Mid.Arrivals() == 2 && Low.Arrivals() == 1,
            "A slow road takes one guest away, but never the last one");
        CHECK(Top.RoadEffect().Contains(TEXT("One guest fewer")) && !Low.RoadEffect().Contains(TEXT("fewer")) && !Low.RoadEffect().IsEmpty() &&
            FString(Top.NoMoreWhy()).Contains(TEXT("road report")) && FString(Low.NoMoreWhy()).Contains(TEXT("reviews")),
            "The desk says a guest was lost to the road only when one really was");
        const FReception Full = RoadDesk(BusyDay, 5), Room = RoadDesk(BusyDay, 3), Poor = RoadDesk(BusyDay, 1);
        CHECK(Full.Arrivals() == 4 && Room.Arrivals() == 4 && Poor.Arrivals() == 2,
            "A busy road brings one more guest, up to the motel's four rooms");
        CHECK(Full.RoadEffect().Contains(TEXT("already as full")) && Room.RoadEffect().Contains(TEXT("One more guest")) &&
            FString(Room.NoMoreWhy()).Contains(TEXT("reviews")),
            "The desk promises an extra guest only when there is a room for one");
        const FReception Usual = RoadDesk(PlainDay, 3);
        CHECK(Usual.Arrivals() == 3 && Usual.WillPay(0) == R::Profile(0).Budget - 10 && Usual.RoadEffect() == FString(TEXT("An ordinary day.")),
            "An ordinary day leaves the rating's guests and budgets alone");
    }
    {
        // What guests hope to pay.
        int32 Rich = INDEX_NONE, Tight = INDEX_NONE;
        for (int32 I = 0; I < N::Count; ++I)
        {
            if (N::Story(I).Pay > 0) Rich = I;
            if (N::Story(I).Pay < 0) Tight = I;
        }
        FReception Flush = RoadDesk(RoadDay(Rich), 4), Lean = RoadDesk(RoadDay(Tight), 4);
        CHECK(Flush.Rating() == 40 && Flush.WillPay(2) == R::Profile(2).Budget + N::MostPay && Lean.WillPay(2) == R::Profile(2).Budget - N::MostPay &&
            Flush.RoadEffect().Contains(TEXT("$5 higher")) && Lean.RoadEffect().Contains(TEXT("$5 lower")),
            "Some news adds $5 to every budget and some takes $5 off, and the desk says which");
        // The budget a guest checked in with is the one their review uses, whatever tomorrow's news is.
        FRoomTurnover Rooms[4];
        Lean.Next = 2;
        Lean.Prices[0] = R::Profile(2).Budget;
        const bool In = Lean.CheckIn(0, Rooms[0]);
        CHECK(In && Lean.Stays[0].Visitor == 2 && Lean.Stays[0].Budget == R::Profile(2).Budget - N::MostPay && Lean.EndDay() &&
            Lean.Collect(0, Rooms[0]) && Lean.Receipts.Last().Over == N::MostPay && Lean.Receipts.Last().Stars == 4,
            "On a tight-budget day the usual price is $5 over, and the review says so");
        bool Sellable = true;
        for (int32 Day = 1; Day <= 60; ++Day)
            for (int32 Stars = 1; Stars <= 5; ++Stars)
                for (int32 Guest = 0; Guest < R::Count; ++Guest)
                {
                    FReception Desk = RoadDesk(Day, Stars);
                    Desk.Next = Guest;
                    for (int32 I = 0; I < 4; ++I)
                    {
                        while (Desk.SetRate(I, -1)) {}
                        Sellable &= !Desk.TooDear(I);
                    }
                }
        CHECK(Sellable, "Whatever the news and the rating, every guest still takes a room at its lowest rate");
    }
    {
        // Which guests come.
        int32 QuietStory = INDEX_NONE, EasyStory = INDEX_NONE;
        for (int32 I = 0; I < N::Count; ++I)
        {
            if (N::Story(I).Crowd == ERoadCrowd::Quiet) QuietStory = I;
            if (N::Story(I).Crowd == ERoadCrowd::Easygoing) EasyStory = I;
        }
        int32 QuietGuests = 0;
        for (int32 G = 0; G < R::Count; ++G) QuietGuests += R::Profile(G).Quiet;
        CHECK(QuietGuests >= 2 && R::Count - QuietGuests >= 2, "Both crowds have at least two guests to send");
        // Fills an empty motel on a story's day, starting from each guest in turn. Returns whether the
        // favored guests all came before anyone else and nobody came twice.
        auto FrontOfLine = [&](int32 Story, bool WantQuiet)
        {
            bool Ok = true;
            for (int32 Start = 0; Start < R::Count; ++Start)
            {
                FReception Desk = RoadDesk(RoadDay(Story) - 1, 5);
                FRoomTurnover Rooms[4];
                // Close the night before with one guest, so the new day begins the way the game does.
                Desk.Next = Start;
                Ok &= Desk.CheckIn(0, Rooms[0]) && Desk.EndDay();
                const int32 Stayed = Desk.Stays[0].Visitor;
                Ok &= Desk.Next != Stayed;
                Ok &= Desk.Collect(0, Rooms[0]);
                CleanAndInspect(Rooms[0]);
                const int32 Favored = WantQuiet ? QuietGuests : R::Count - QuietGuests;
                int32 Came = 0;
                bool Others = false;
                for (int32 I = 0; I < 4 && Desk.Customer() != INDEX_NONE; ++I)
                {
                    const int32 Guest = Desk.Customer();
                    for (int32 J = 0; J < I; ++J) Ok &= Desk.Stays[J].Visitor != Guest;
                    const bool Fits = R::Profile(Guest).Quiet == WantQuiet;
                    // A favored guest never arrives after an unfavored one while favored guests remain.
                    if (Fits) { Ok &= !Others || Came >= Favored; ++Came; }
                    else Others = true;
                    while (Desk.TooDear(I)) Desk.SetRate(I, -1);
                    Ok &= Desk.CheckIn(I, Rooms[I]);
                }
                Ok &= Came >= FMath::Min(Favored - 1, Desk.Walkins);
            }
            return Ok;
        };
        CHECK(FrontOfLine(QuietStory, true), "When the news favors guests who want quiet, they come to the desk first");
        CHECK(FrontOfLine(EasyStory, false), "When the news favors easygoing road trippers, they come to the desk first");
        // An ordinary day keeps the usual order.
        FReception Plain;
        FRoomTurnover Rooms[4];
        bool InTurn = true;
        for (int32 I = 0; I < 4; ++I) InTurn &= Plain.Customer() == I && Plain.CheckIn(I, Rooms[I]);
        CHECK(InTurn && Plain.Next == 4, "With nothing on the radio, guests arrive in their usual order");
    }
    {
        // A new day's first walk-in is never someone still in their room, and a save keeps who is next.
        bool Kept = true, NotInHouse = true;
        FMotelSnapshot A;
        FReception& D = A.Desk;
        for (int32 Day = 1; Day <= 80; ++Day)
        {
            while (D.Due() != INDEX_NONE) { const int32 I = D.Due(); D.Collect(I, A.Rooms[I]); }
            for (FRoomTurnover& Room : A.Rooms)
                if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
            for (int32 I = 0; I < 4 && D.Customer() != INDEX_NONE; ++I)
            {
                while (D.TooDear(I)) D.SetRate(I, -1);
                D.CheckIn(I, A.Rooms[I]);
            }
            if (!D.EndDay()) { Kept = false; break; }
            for (const FStay& Stay : D.Stays) NotInHouse &= Stay.Visitor != D.Next;
            FMotelSnapshot B;
            Kept &= B.Read(A.Write()) && B.Desk.Next == D.Next && B.Desk.Arrivals() == D.Arrivals() &&
                B.Desk.Road().Index() == D.Road().Index() && B.Write() == A.Write();
        }
        CHECK(NotInHouse, "Each morning's first walk-in is someone who didn't stay last night");
        CHECK(Kept, "Eighty saved mornings load with the same news, the same guest count and the same guest next in line");
        FMotelSnapshot Old;
        CHECK(Old.Read(TEXT("version=1\nday=9\nnext=2\n")) && Old.Desk.Road().Index() == N::IndexFor(9) && Old.Desk.Next == 2,
            "A save from before the road report loads and simply gets the news for its day");
    }
    {
        // Two hundred days of fair play: the news changes the days without breaking the business.
        FReception Desk;
        FRoomTurnover Rooms[4];
        int32 Guests = 0, Quietest = 4, Busiest = 0, EmptyHanded = 0, TooMany = 0, Noise = 0, Negative = 0;
        const int32 Days = N::OrdinaryDays + 20 * N::Count;
        for (int32 Day = 1; Day <= Days; ++Day)
        {
            while (Desk.Due() != INDEX_NONE) { const int32 I = Desk.Due(); Desk.Collect(I, Rooms[I]); Noise += Desk.Receipts.Last().Noisy; }
            for (FRoomTurnover& Room : Rooms)
                if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
            EmptyHanded += Desk.Customer() == INDEX_NONE;
            int32 Today = 0;
            for (int32 Tries = 0; Tries < 40 && Desk.Customer() != INDEX_NONE; ++Tries)
            {
                // Quiet guests get the quiet end while it lasts; everyone else the office end.
                const bool WantsQuiet = R::Profile(Desk.Customer()).Quiet;
                int32 Pick = INDEX_NONE;
                for (int32 I = 0; I < 4; ++I)
                {
                    const int32 Room = WantsQuiet ? 3 - I : I;
                    if (Rooms[Room].Available() && !Desk.TooDear(Room)) { Pick = Room; break; }
                }
                if (Pick == INDEX_NONE)
                {
                    for (int32 I = 0; I < 4; ++I) Desk.SetRate(I, -1);
                    continue;
                }
                if (Desk.CheckIn(Pick, Rooms[Pick])) ++Today;
            }
            TooMany += Today > Desk.Arrivals();
            Guests += Today;
            Quietest = FMath::Min(Quietest, Today);
            Busiest = FMath::Max(Busiest, Today);
            Negative += Desk.Books.Cash < 0;
            if (!Desk.EndDay()) { ++EmptyHanded; break; }
        }
        CHECK(!EmptyHanded && !TooMany && !Negative && Desk.Day == Days + 1,
            "Every morning for 203 days someone walks in, no more than the report allows, and cash never drops below zero");
        CHECK(Quietest >= 1 && Busiest == 4 && Guests < Days * 4 && Guests >= Days * 3,
            "Slow days thin the crowd a little; most days are still full for a well-run motel");
        std::printf("        (%d days: %d guests, %d to %d a day, %d noise complaints, rating %d.%d, room payments $%d)\n", Days, Guests,
            Quietest, Busiest, Noise, Desk.Rating() / 10, Desk.Rating() % 10, Desk.Books.Total(ELedger::RoomPayment));
    }
}
