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
            // The desk's own line can add a note about quiet rooms.
            for (int32 Stars = 1; Stars <= 5; ++Stars)
            {
                const int32 AtDesk = RoadDesk(RoadDay(I), Stars).RoadEffect().Len();
                Fits &= AtDesk > 0 && AtDesk <= 72;
            }
        }
        CHECK(Small && Slow == 1 && Guests >= 0 && Pay >= 0 && Pay <= N::MostPay && Ordinary >= 2 && Changes >= 6,
            "Ten stories: only one costs a guest, busy days outnumber it, budgets don't drift down, and some days are ordinary");
        CHECK(Fits && Indexed, "Every title, headline and effect line is short enough for the desk screen");
        // The stories the README names do what it says.
        auto Is = [](const TCHAR* Title, int32 Guests, ERoadCrowd Crowd, int32 Pay)
        {
            for (int32 I = 0; I < N::Count; ++I)
                if (FString(N::Story(I).Title) == FString(Title))
                    return N::Story(I).Guests == Guests && N::Story(I).Crowd == Crowd && N::Story(I).Pay == Pay;
            return false;
        };
        CHECK(Is(TEXT("Interstate detour"), 1, ERoadCrowd::Anyone, 0) && Is(TEXT("Long weekend"), 1, ERoadCrowd::Easygoing, 0) &&
            Is(TEXT("Cows on the highway"), -1, ERoadCrowd::Anyone, N::MostPay) && Is(TEXT("Stapler Expo"), 0, ERoadCrowd::Quiet, N::MostPay) &&
            Is(TEXT("Rare bird sighting"), 0, ERoadCrowd::Quiet, 0) && Is(TEXT("Rubber duck spill"), 0, ERoadCrowd::Easygoing, 0) &&
            Is(TEXT("Gas prices up"), 0, ERoadCrowd::Anyone, -N::MostPay) && Is(TEXT("Clear roads"), 0, ERoadCrowd::Anyone, 0) &&
            Is(TEXT("Slow news day"), 0, ERoadCrowd::Anyone, 0) && Is(TEXT("Free pancake day"), 0, ERoadCrowd::Anyone, 0),
            "Each story does what the README says: detour and long weekend add a guest, cows cost one, and so on");
        CHECK(N::MostPay < R::Stretch && N::Story(-1).Ordinary() && N::Story(N::Count).Ordinary() && N::Story(0).Ordinary(),
            "A report moves budgets by less than a guest's $20 stretch, and an unknown story is an ordinary day");
    }
    {
        // The schedule: ordinary opening days, then each story once every ten days, never twice running.
        bool Opening = true;
        for (int32 Day = -5; Day <= N::OrdinaryDays; ++Day) Opening &= N::IndexFor(Day) == 0 && N::For(Day).Ordinary();
        CHECK(Opening && N::OrdinaryDays == 3, "The first three mornings are ordinary, so the first shifts play by the usual rules");
        bool Dealt = true, NoRepeat = true, Same = true;
        int32 Reshuffled = 0;
        TSet<int64> Orders;
        int32 LastDeck[N::Count] = {};
        for (int32 Deck = 0; Deck < 400; ++Deck)
        {
            int32 Seen = 0;
            bool Differs = false;
            for (int32 Card = 0; Card < N::Count; ++Card)
            {
                const int32 Day = N::OrdinaryDays + 1 + Deck * N::Count + Card;
                const int32 Story = N::IndexFor(Day);
                Dealt &= Story >= 0 && Story < N::Count;
                Seen |= 1 << Story;
                NoRepeat &= Story != N::IndexFor(Day - 1);
                Same &= Story == N::IndexFor(Day);
                Differs |= Deck > 0 && Story != LastDeck[Card];
                LastDeck[Card] = Story;
            }
            Reshuffled += Differs;
            // Remember each stretch's order as one number, to count how many different orders come up.
            int64 Order = 0;
            for (int32 Card = 0; Card < N::Count; ++Card) Order = Order * N::Count + LastDeck[Card];
            Orders.Add(Order);
            Dealt &= Seen == (1 << N::Count) - 1;
        }
        CHECK(Dealt && Same, "Every ten days each story runs exactly once, and a day's news never changes");
        CHECK(NoRepeat, "No story runs two mornings in a row, even from one ten-day stretch to the next");
        CHECK(Reshuffled == 399 && Orders.Num() >= 390, "Every ten-day stretch runs the stories in a different order, with no short cycle");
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
            FString(Top.NoMoreWhy()).Contains(TEXT("Slow roads")) && FString(Low.NoMoreWhy()).Contains(TEXT("reviews")),
            "The desk says a guest was lost to the road only when one really was");
        const FReception Full = RoadDesk(BusyDay, 5), Room = RoadDesk(BusyDay, 3), Poor = RoadDesk(BusyDay, 1);
        CHECK(Full.Arrivals() == 4 && Room.Arrivals() == 4 && Poor.Arrivals() == 2,
            "A busy road brings one more guest, up to the motel's four rooms");
        CHECK(Full.RoadEffect().Contains(TEXT("a guest for every room")) && Room.RoadEffect().Contains(TEXT("One more guest")) &&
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
            Flush.RoadEffect().Contains(TEXT("$5 higher")) && Lean.RoadEffect().Contains(TEXT("up to $5 lower")),
            "Some news adds $5 to every budget and some takes $5 off, and the desk says which");
        // The budget a guest checked in with is the one their review uses, whatever tomorrow's news is.
        FRoomTurnover Rooms[4];
        Lean.Next = 2;
        Lean.Prices[0] = R::Profile(2).Budget;
        const bool In = Lean.CheckIn(0, Rooms[0]);
        CHECK(In && Lean.Stays[0].Visitor == 2 && Lean.Stays[0].Budget == R::Profile(2).Budget - N::MostPay && Lean.EndDay() &&
            Lean.Collect(0, Rooms[0]) && Lean.Receipts.Last().Over == N::MostPay && Lean.Receipts.Last().Stars == 4,
            "On a tight-budget day the usual price is $5 over, and the review says so");
        {
            // QA's case: the housekeeper lifts the lowest rate to $70, the rating is 4.0 and gas prices are up.
            // Maya hopes to pay $70 on an ordinary day, so the news must not make the $70 room cost a star.
            FReception Hired = RoadDesk(RoadDay(Tight), 4);
            FRoomTurnover Doors[4];
            const bool OnBooks = Hired.Employ(Crew::Housekeeper);
            Hired.Next = 2;
            while (Hired.SetRate(0, -1)) {}
            CHECK(OnBooks && Hired.Floor() == 70 && R::Profile(2).Budget == 70 && Hired.WillPay(2) == 70 && Hired.Price(0) == 70 &&
                !Hired.Advice(0).Contains(TEXT("over")) && Hired.CheckIn(0, Doors[0]) && Hired.EndDay() && Hired.Collect(0, Doors[0]) &&
                Hired.Receipts.Last().Over == 0 && Hired.Receipts.Last().Stars == 5,
                "With the housekeeper hired, a gas-price day never drops a budget under the $70 lowest rate: no star is lost");
            FReception Spare = RoadDesk(RoadDay(Tight), 4);
            CHECK(Spare.Employ(Crew::Housekeeper) && Spare.WillPay(1) == R::Profile(1).Budget - N::MostPay && Spare.WillPay(0) == R::Profile(0).Budget - N::MostPay,
                "Guests with room to spare still hope to pay $5 less that day");
            // In between: Ria usually hopes for $75, so the news takes her to the $70 lowest rate and no further.
            CHECK(R::Profile(4).Budget == 75 && Spare.WillPay(4) == 70 && Spare.Cheapest() == 70, "A budget $5 over the lowest rate stops exactly at it");
            // Every room refurbished: the cheapest room is $10 dearer, and the news stops there instead.
            FReception Deluxe = RoadDesk(RoadDay(Tight), 5), DeluxePlain = RoadDesk(1, 5);
            Deluxe.Refurbished = DeluxePlain.Refurbished = 15;
            const bool Staffed = Deluxe.Employ(Crew::Housekeeper) && DeluxePlain.Employ(Crew::Housekeeper);
            CHECK(Staffed && Deluxe.Cheapest() == 80 && DeluxePlain.WillPay(2) == 80 && Deluxe.WillPay(2) == 80 && Deluxe.WillPay(1) == DeluxePlain.WillPay(1) - N::MostPay,
                "With every room refurbished, the news stops at the cheapest room's $80 instead");
            // At every rating, with and without the housekeeper: tight-budget news never costs a star at the
            // lowest rate that an ordinary day wouldn't, and never raises a budget.
            bool Fair = true, Lower = true;
            for (int32 Staff = 0; Staff < 2; ++Staff)
              for (int32 Curtains = 0; Curtains < 16; ++Curtains)
                for (int32 Stars = 1; Stars <= 5; ++Stars)
                    for (int32 Mixed = 0; Mixed < 8; ++Mixed)
                        for (int32 Guest = 0; Guest < R::Count; ++Guest)
                        {
                            FReception Gas = RoadDesk(RoadDay(Tight), Stars), Plain = RoadDesk(1, Stars);
                            // Mix in some lower reviews to visit the ratings in between.
                            for (int32 I = 0; I < Mixed; ++I) { Gas.Receipts.Add({0, 0, 70, 1, FMath::Max(1, Stars - 1)}); Plain.Receipts.Add({0, 0, 70, 1, FMath::Max(1, Stars - 1)}); }
                            if (Staff) { Gas.Employ(Crew::Housekeeper); Plain.Employ(Crew::Housekeeper); }
                            Gas.Refurbished = Plain.Refurbished = uint8(Curtains);
                            Fair &= Gas.Rating() == Plain.Rating() && Gas.Cheapest() == Plain.Cheapest();
                            Fair &= R::PriceStars(Gas.Cheapest() - Gas.WillPay(Guest)) == R::PriceStars(Plain.Cheapest() - Plain.WillPay(Guest));
                            Lower &= Gas.WillPay(Guest) <= Plain.WillPay(Guest) && Gas.WillPay(Guest) >= Plain.WillPay(Guest) - N::MostPay;
                        }
            CHECK(Fair, "At any rating, staffed or not, whichever rooms are refurbished, tight-budget news never costs a star in the cheapest room that an ordinary day wouldn't");
            CHECK(Lower, "Tight-budget news only ever lowers a budget, by $5 at most");
        }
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
        CHECK(QuietGuests >= 2 && FMotelGrowth::FirstGuests - QuietGuests >= 2, "Both crowds have at least two guests to send");
        // Fills an empty motel on a story's day, starting from each guest in turn. Returns whether the
        // favored guests all came before anyone else and nobody came twice.
        auto FrontOfLine = [&](int32 Story, bool WantQuiet)
        {
            bool Ok = true;
            for (int32 Start = 0; Start < FMotelGrowth::FirstGuests; ++Start)
            {
                FReception Desk = RoadDesk(RoadDay(Story) - 1, 5);
                FRoomTurnover Rooms[4];
                // Close the night before with one guest, so the new day begins the way the game does.
                Desk.Next = Start;
                Ok &= Desk.CheckIn(0, Rooms[0]) && Desk.EndDay();
                const int32 Stayed = Desk.Stays[0].Visitor;
                for (const FStay& Stay : Desk.Stays) Ok &= Stay.Visitor == INDEX_NONE || Stay.Visitor != Desk.Next;
                (void)Stayed;
                Ok &= Desk.Collect(0, Rooms[0]);
                CleanAndInspect(Rooms[0]);
                const int32 Favored = WantQuiet ? FMath::Min(QuietGuests, Desk.QuietRooms()) : Desk.Pool() - QuietGuests;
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
                Ok &= Came >= FMath::Min(Favored, Desk.Walkins);
            }
            return Ok;
        };
        const FReception QuietDay = RoadDesk(RoadDay(QuietStory), 5), EasyDay = RoadDesk(RoadDay(EasyStory), 5);
        CHECK(QuietDay.RoadEffect().Contains(TEXT("Quiet guests come first")) && !QuietDay.RoadEffect().Contains(TEXT("Easygoing")) &&
            EasyDay.RoadEffect().Contains(TEXT("Easygoing guests come first")) && !EasyDay.RoadEffect().Contains(TEXT("Quiet")),
            "The desk names the crowd the news really sends");
        {
            // The news never sends more quiet guests than there are quiet rooms. Curtains in 101 make room for a third.
            auto QuietFirst = [&](bool Curtains, int32 Expect)
            {
                FReception Desk = RoadDesk(RoadDay(QuietStory), 5);
                FRoomTurnover Doors[4];
                Desk.Books.Cash = 500;
                bool Ok = !Curtains || Desk.Refurbish(0);
                Ok &= Desk.QuietRooms() == Expect && Desk.Arrivals() == 4;
                int32 Quiet = 0;
                for (int32 I = 0; I < 4; ++I)
                {
                    const bool Wants = R::Profile(Desk.Customer()).Quiet;
                    // The quiet guests are the first to arrive, and then no more come.
                    Ok &= Wants == (I < Expect);
                    Quiet += Wants;
                    // Quiet guests get the quiet end first, then the room with curtains; nobody hears the office.
                    const int32 Room = Wants ? (I < 2 ? 3 - I : 0) : (Curtains ? 1 : 1 - (I - Expect));
                    Ok &= Desk.CheckIn(Room, Doors[Room]);
                }
                Ok &= Desk.EndDay();
                for (int32 I = 0; I < 4; ++I) Ok &= Desk.Collect(I, Doors[I]) && !Desk.Receipts.Last().Noisy;
                return Ok && Quiet == Expect;
            };
            CHECK(QuietFirst(false, 2), "A quiet-guest day sends two quiet guests for the two quiet rooms, then easygoing ones: no star is lost");
            CHECK(QuietFirst(true, 3), "With blackout curtains in 101, a third quiet guest comes too");
            // The desk no longer says to try a quieter room when none is free.
            FReception Desk;
            FRoomTurnover Doors[4];
            Desk.Next = 1;
            const bool First = R::Profile(Desk.Customer()).Quiet && Desk.Advice(0).Contains(TEXT("Try a quieter one"));
            const bool Two = Desk.CheckIn(3, Doors[3]) && Desk.CheckIn(2, Doors[2]);
            CHECK(First && Two && R::Profile(Desk.Customer()).Quiet && Desk.Advice(0).Contains(TEXT("No quiet room is free")) &&
                Desk.Advice(0).Contains(TEXT("lose 1 star")), "With both quiet rooms taken, the desk says a noisy room will cost a star");
        }
        {
            // Which favored guest comes: the next one in the usual order, and the usual order is left alone.
            bool Order = true;
            for (int32 Start = 0; Start < FMotelGrowth::FirstGuests; ++Start)
            {
                FReception Desk = RoadDesk(RoadDay(QuietStory), 5);
                FRoomTurnover Doors[4];
                Desk.Next = Start;
                int32 Expect = Start;
                while (!R::Profile(Expect).Quiet) Expect = (Expect + 1) % Desk.Pool();
                const int32 Hopes = Desk.WillPay(Expect);
                Order &= Desk.Customer() == Expect && Desk.CheckIn(0, Doors[0]) && Desk.Stays[0].Visitor == Expect;
                // The stay records the budget and the request of the guest who came, not of the one whose turn it was.
                Order &= Desk.Stays[0].Budget == Hopes && Desk.Stays[0].Ask == R::Profile(Expect).Ask;
                Order &= Desk.Next == (Expect == Start ? (Start + 1) % Desk.Pool() : Start);
            }
            CHECK(Order, "The favored guest nearest the front comes first, and everyone else keeps their place in line");
        }
        {
            // Two quiet-guest days running, with a full house on the first: the second still starts with quiet guests.
            int32 Pair = INDEX_NONE;
            for (int32 Day = N::OrdinaryDays + 1; Day < 4000 && Pair < 0; ++Day)
                if (N::For(Day).Crowd == ERoadCrowd::Quiet && N::For(Day + 1).Crowd == ERoadCrowd::Quiet) Pair = Day;
            FReception Desk = RoadDesk(Pair, 5);
            FRoomTurnover Doors[4];
            bool Ok = Pair > 0;
            for (int32 I = 0; I < 4; ++I) Ok &= Desk.CheckIn(3 - I, Doors[3 - I]);
            Ok &= Desk.EndDay();
            for (int32 I = 0; I < 4; ++I) { Ok &= Desk.Collect(I, Doors[I]); CleanAndInspect(Doors[I]); }
            for (int32 I = 0; I < Desk.QuietRooms(); ++I)
            {
                Ok &= Desk.Customer() != INDEX_NONE && R::Profile(Desk.Customer()).Quiet;
                Ok &= Desk.CheckIn(3 - I, Doors[3 - I]);
            }
            Ok &= !R::Profile(Desk.Customer()).Quiet;
            CHECK(Ok, "On a second quiet-guest day in a row, last night's quiet guests are back at the front of the line");
        }
        {
            // Yesterday's news doesn't choose today's guests: after a crowd day, an ordinary day runs in the usual order.
            int32 Then = INDEX_NONE;
            for (int32 Day = N::OrdinaryDays + 1; Day < 4000 && Then < 0; ++Day)
                if (N::For(Day).Crowd == ERoadCrowd::Quiet && N::For(Day + 1).Crowd == ERoadCrowd::Anyone) Then = Day;
            FReception Desk = RoadDesk(Then, 1);
            FRoomTurnover Doors[4];
            Desk.Next = 0;
            const bool One = Then > 0 && Desk.Arrivals() == 1 && Desk.CheckIn(0, Doors[0]) && Desk.Stays[0].Visitor == 1 && Desk.EndDay() &&
                Desk.Collect(0, Doors[0]);
            CHECK(One && Desk.Customer() == 0, "The morning after a crowd day, the guest whose turn it was walks in");
        }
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
        CHECK(NotInHouse, "The guest whose turn is next is never someone still in their room");
        CHECK(Kept, "Eighty saved mornings load with the same news, the same guest count and the same guest next in line");
        FMotelSnapshot Old;
        int32 QuietIndex = INDEX_NONE;
        for (int32 I = 0; I < N::Count; ++I)
            if (N::Story(I).Crowd == ERoadCrowd::Quiet) QuietIndex = I;
        const int32 CrowdDay = RoadDay(QuietIndex);
        const bool Loaded = Old.Read(FString::Printf(TEXT("version=1\nday=%d\nnext=2\n"), CrowdDay));
        CHECK(Loaded && Old.Desk.Road().Index() == N::IndexFor(CrowdDay) && Old.Desk.Next == 2 && Old.Desk.Road().Crowd == ERoadCrowd::Quiet &&
            !R::Profile(2).Quiet && R::Profile(Old.Desk.Customer()).Quiet,
            "A save from before the road report loads, gets the news for its day, and its first walk-in already follows it");
    }
    {
        // Two hundred days of fair play: the news changes the days without breaking the business.
        FReception Desk;
        FRoomTurnover Rooms[4];
        int32 Guests = 0, Quietest = 4, Busiest = 0, EmptyHanded = 0, TooMany = 0, Noise = 0, Negative = 0, OutOfTurn = 0;
        const int32 Days = N::OrdinaryDays + 20 * N::Count;
        for (int32 Day = 1; Day <= Days; ++Day)
        {
            while (Desk.Due() != INDEX_NONE) { const int32 I = Desk.Due(); Desk.Collect(I, Rooms[I]); Noise += Desk.Receipts.Last().Noisy; }
            for (FRoomTurnover& Room : Rooms)
                if (Room.State() == ERoomState::Dirty) CleanAndInspect(Room);
            EmptyHanded += Desk.Customer() == INDEX_NONE;
            int32 Today = 0;
            const N& News = Desk.Road();
            for (int32 Tries = 0; Tries < 40 && Desk.Customer() != INDEX_NONE; ++Tries)
            {
                // Quiet guests get the quiet end while it lasts; everyone else the office end.
                const bool WantsQuiet = R::Profile(Desk.Customer()).Quiet;
                // On a crowd day the first three walk-ins are all of the favored kind.
                if (News.Crowd == ERoadCrowd::Easygoing && Today < 3) OutOfTurn += WantsQuiet;
                // On a quiet-guest day the first two want quiet and the rest don't, so the quiet end is never short.
                if (News.Crowd == ERoadCrowd::Quiet) OutOfTurn += WantsQuiet != (Today < 2);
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
        CHECK(!OutOfTurn, "On every crowd day in those 203 days, the favored guests really do come first");
        CHECK(!Noise, "A careful owner never loses a star to noise because of the news");
        CHECK(Quietest >= 1 && Busiest == 4 && Guests < Days * 4 && Guests >= Days * 3,
            "Slow days thin the crowd a little; most days are still full for a well-run motel");
        std::printf("        (%d days: %d guests, %d to %d a day, %d noise complaints, rating %d.%d, room payments $%d)\n", Days, Guests,
            Quietest, Busiest, Noise, Desk.Rating() / 10, Desk.Rating() % 10, Desk.Books.Total(ELedger::RoomPayment));
    }
}
