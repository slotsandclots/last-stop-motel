// Checks for what a gameplay review found: a new motel could spend its way into a dead end (Reception.h, Rescue.h),
// matching each guest's budget by hand was the best way to play and a chore (Offer.h, Clerk.h), and the clerk could
// sell the room the owner was standing in. Included after PacingChecks.inl, whose made-up owners it borrows.
#include "Offer.h"
#include "Rescue.h"

namespace ReviewSim
{
    using R = FReception;

    // An owner on their first days who presses whatever they like. No two are alike.
    struct FCareless
    {
        PacingSim::FRun Run;
        FSupplyBag Bag;
        FSupplyStock Store;
        uint32 Seed;
        // The rule before this change: small things only left $20 in the till, whoever was staying.
        bool Before;
        // Whether they also order supplies at random, rather than what the next room needs.
        bool Wild;
        int32 Rescues = 0;
        bool Stuck = false;

        FCareless(uint32 Luck, bool Old, bool Any) : Run(PacingSim::Sloppy, PacingSim::ETaste::Cheapest, 0), Seed(Luck * 2654435761u + 12345u), Before(Old), Wild(Any)
        {
            // Some of the opening stock is already gone when the trouble starts.
            for (int32 I = 0; I < 3; ++I) { Store.Rack[I] = Roll(4); Store.Cases[I] = Roll(3); }
        }
        int32 Roll(int32 N) { Seed ^= Seed << 13; Seed ^= Seed >> 17; Seed ^= Seed << 5; return int32((Seed >> 7) % uint32(N)); }
        R& Desk() { return Run.M.Desk; }
        void Box(int32 I) { Store.Cases[I] += FSupplyStock::Limit; }
        bool Order(int32 I)
        {
            if (!Desk().Buy(ELedger::Supplies, FSupplier::Price(I))) return false;
            Box(I);
            return true;
        }
        void Unpack() { for (int32 I = 0; I < 3; ++I) FSupplyStock::Transfer(Store.Cases[I], Store.Rack[I], FSupplyStock::Limit, FSupplyStock::Limit); }
        bool Clean(int32 I)
        {
            const int32 Empty[3] = {};
            FRoomTurnover& Room = Run.M.Rooms[I];
            Unpack();
            if (Room.State() != ERoomState::Dirty || FSupplyRescue::Missing(Room, Bag, Store, Empty)) return false;
            for (int32 P = 0; P < 3; ++P) if (Room.Needs(FSupplyRescue::ChoreOf(P))) --Store.Rack[P];
            CleanAndInspect(Room);
            return true;
        }
        void Fiddle()
        {
            R& D = Desk();
            switch (Roll(Wild ? 7 : 6))
            {
            case 0: case 1:
            {
                const int32 G = Roll(PacingSim::Goals);
                if (Run.BoughtOn[G] || !Run.IsEarned(G)) break;
                // Under the old rule only the wing, the works and the suites left the supply money alone.
                const bool Loose = Before && G < PacingSim::Lot && !D.Staying();
                if (Loose) D.Stays[R::MaxRooms - 1].Visitor = 0;
                Run.Buy(G);
                if (Loose) D.Stays[R::MaxRooms - 1].Visitor = INDEX_NONE;
                break;
            }
            case 2:
                if (!Run.M.Corner.CanLoad()) break;
                if (Before ? D.Buy(ELedger::Supplies, FVending::CasePrice) : FVending::OrderCase(D)) Run.M.Corner.Load();
                break;
            case 3: if (Roll(2)) D.Employ(Roll(Crew::Count)); else D.Dismiss(Roll(Crew::Count)); break;
            case 4: Clean(Roll(D.Rooms())); break;
            case 5: D.SetRate(Roll(D.Rooms()), Roll(2) ? 1 : -1); break;
            default: Order(Roll(3)); break;
            }
        }
        // Someone to stay tonight, or Stuck when nothing the owner can do would bring one.
        void Seat()
        {
            R& D = Desk();
            FRoomTurnover* Rooms = Run.M.Rooms;
            const int32 Empty[3] = {};
            for (int32 Go = 0; Go < 40; ++Go)
            {
                for (int32 I = 0; I < D.Rooms(); ++I)
                {
                    if (!Rooms[I].Available() || D.Customer() == INDEX_NONE) continue;
                    // They ask too much, and only lower it when the guest won't have it.
                    const int32 Least = D.Lowest(I);
                    if (D.TooDear(I)) { if (Roll(2)) Run.M.Book.CheckIn(D, I, Rooms[I], Least); }
                    else Run.M.Book.CheckIn(D, I, Rooms[I]);
                }
                if (D.Staying()) return;
                for (int32 I = 0; I < D.Rooms(); ++I) if (Clean(I)) break;
                bool Any = false;
                for (int32 I = 0; I < D.Rooms(); ++I) Any |= Rooms[I].Available();
                if (Any) continue;
                // Order for the room that needs the least.
                uint8 Least = 0;
                for (int32 I = 0; I < D.Rooms(); ++I)
                {
                    const uint8 Mask = FSupplyRescue::Missing(Rooms[I], Bag, Store, Empty);
                    if (!Least || FSupplyRescue::Cost(Mask) < FSupplyRescue::Cost(Least)) Least = Mask;
                }
                if (FSupplyRescue::Cost(Least) <= D.Budget(ELedger::Supplies))
                {
                    for (int32 P = 0; P < 3; ++P) if ((Least >> P) & 1) Order(P);
                    continue;
                }
                const uint8 Sent = Before ? uint8(0) : FSupplyRescue::Needed(D, Rooms, Bag, Store, Empty);
                if (!Sent) break;
                ++Rescues;
                for (int32 P = 0; P < 3; ++P) if ((Sent >> P) & 1) Box(P);
            }
            Stuck = true;
        }
        void Day()
        {
            R& D = Desk();
            while (D.Due() != INDEX_NONE && Run.M.Collect(D.Due())) {}
            for (int32 Go = Roll(12); Go > 0; --Go) Fiddle();
            Seat();
            for (int32 Go = Roll(8); Go > 0 && !Stuck; --Go) Fiddle();
            if (!Stuck && !Run.M.Night()) Stuck = true;
        }
        FCareless& Play(int32 Days) { for (int32 I = 0; I < Days && !Stuck; ++I) Day(); return *this; }
    };

    // How the owner sets rates: as the motel opens, by hand for each guest, with the Match button, or by the clerk.
    enum class EDesk : uint8 { Untouched, ByHand, Button, Clerk };

    // Average takings a day for rooms and tips once the motel is known, and the rating it keeps.
    struct FTill { double ADay = 0; int32 Stars = 0; int32 Guests = 0; };
    static FTill Earn(EDesk How, int32 Days, int32 Rooms, int32 Reviews)
    {
        VipSim::FMotel M(Reviews);
        R& D = M.Desk;
        D.Wing = Rooms > R::FirstRooms;
        for (int32 I = 0; I < 2; ++I) D.Refurbished |= uint8(1 << I);
        const int32 From = D.Books.Total(ELedger::RoomPayment);
        FTill Out;
        for (int32 Day = 0; Day < Days; ++Day)
        {
            M.Checkouts();
            while (D.Customer() != INDEX_NONE)
            {
                // The same choice of room for everyone, so only the rates differ.
                const int32 Room = FDeskClerk::BestRoom(D, M.Rooms, INDEX_NONE, &M.Book, &M.Themes);
                if (Room == INDEX_NONE) break;
                bool In = false;
                if (How == EDesk::Clerk) In = FDeskClerk::CheckIn(D, Room, M.Rooms, &M.Book);
                else if (How == EDesk::Untouched) In = M.Book.CheckIn(D, Room, M.Rooms[Room]) || M.Book.CheckIn(D, Room, M.Rooms[Room], D.Lowest(Room));
                else if (How == EDesk::Button) In = M.Book.CheckIn(D, Room, M.Rooms[Room], FDeskOffer::Rate(D, Room, &M.Book));
                else
                {
                    // Every $5 step with - and +, keeping the best that costs no star.
                    const int32 Was = D.Prices[Room];
                    int32 Top = D.Floor();
                    for (int32 Try = D.Floor(); Try <= D.TopRate(Room); Try += R::RateStep)
                    {
                        D.Prices[Room] = Try;
                        if (D.Price(Room) <= D.WillPayIn(D.Customer(), Room) && M.Book.Grants(D, FRegulars::Waiting(D), Room, D.Price(Room)) && FVips::Suits(D, Room)) Top = Try;
                    }
                    D.Prices[Room] = Top;
                    In = M.Book.CheckIn(D, Room, M.Rooms[Room]);
                    D.Prices[Room] = Was;
                }
                if (!In) break;
                M.Vips.Seat(D, Room);
                ++Out.Guests;
                if (D.Stays[Room].Ask != GuestAsk::None) { D.Stays[Room].AskState = EAskState::Waiting; D.Answer(Room, D.Stays[Room].Ask); }
            }
            if (!M.Night()) break;
        }
        M.Checkouts();
        Out.ADay = double(D.Books.Total(ELedger::RoomPayment) - From) / Days;
        Out.Stars = D.Rating();
        return Out;
    }
}

static void DeadEndChecks()
{
    using R = FReception;
    using namespace ReviewSim;
    Section("No purchase can strand a new motel");
    const int32 None[3] = {};
    {
        // The review's own example: morning, every room dirty, nothing on the shelf, $110 in the till.
        FReception Desk;
        FRoomTurnover Rooms[R::MaxRooms];
        for (FRoomTurnover& Room : Rooms) Room.Restore(int32(ERoomState::Dirty), Chore::Full);
        FSupplyBag Bag;
        FSupplyStock Store{{0, 0, 0}, {0, 0, 0}};
        Desk.Books.Cash = 110;
        CHECK(Desk.Spendable() == 90 && Desk.ProjectBudget() == 42 && !Desk.Refurbish(0) && Desk.Books.Cash == 110 && Desk.ReserveNote().Contains("$48"),
            "With $110 and nobody staying, refurbishing for $90 is refused and the page says $48 is for supplies");
        CHECK(!FSupplyRescue::Needed(Desk, Rooms, Bag, Store, None) && Desk.Budget(ELedger::Supplies) == 110, "All of it is there for supplies, so no help comes");
        // The same motel after the old rule let the purchase through.
        Desk.Books.Cash = 20;
        const uint8 Sent = FSupplyRescue::Needed(Desk, Rooms, Bag, Store, None);
        const FString News = FSupplyRescue::News(Sent);
        CHECK(Sent == 7 && News.Contains("3 cases") && News.Contains("on the house"), "A save already stuck with $20 is sent a case of each, for nothing");
        for (int32 I = 0; I < 3; ++I) if ((Sent >> I) & 1) Store.Cases[I] = 4;
        CHECK(!FSupplyRescue::Needed(Desk, Rooms, Bag, Store, None), "Once, not every time it is asked");
        Store = FSupplyStock{{0, 0, 0}, {0, 0, 0}};
        const int32 Coming[3] = {1, 1, 1};
        FRoomTurnover One[R::MaxRooms];
        for (int32 I = 1; I < R::MaxRooms; ++I) One[I].Restore(int32(ERoomState::Dirty), Chore::Full);
        FReception Busy = Desk, Able = Desk;
        Busy.Stays[2].Visitor = 0;
        Able.Books.Cash = 48;
        CHECK(!FSupplyRescue::Needed(Desk, Rooms, Bag, Store, Coming) && !FSupplyRescue::Needed(Desk, One, Bag, Store, None) &&
            !FSupplyRescue::Needed(Busy, Rooms, Bag, Store, None) && !FSupplyRescue::Needed(Able, Rooms, Bag, Store, None),
            "No help while boxes are coming, a room is ready, a guest is staying or the till can pay for them");
        // Only what the easiest room lacks.
        Store = FSupplyStock{{1, 0, 0}, {0, 0, 0}};
        Desk.Books.Cash = 11;
        Rooms[1].Restore(int32(ERoomState::Dirty), Chore::Sink);
        CHECK(FSupplyRescue::Needed(Desk, Rooms, Bag, Store, None) == 2 && FSupplyRescue::News(2).Contains("A case"), "It sends only what the easiest room lacks");
        Rooms[1].Restore(int32(ERoomState::Dirty), Chore::Trash);
        CHECK(!FSupplyRescue::Needed(Desk, Rooms, Bag, Store, None), "A room that needs no supplies is the way out by itself");
        // Back pay is money spent today, unlike a wage kept for tonight.
        FReception Owing;
        Owing.OnBooks = 1;
        Owing.BackPay = 60;
        Owing.Books.Cash = 60 + R::WageOf(Crew::Clerk) + R::NightlyCost;
        const bool Held = !Owing.Employ(Crew::Clerk) && Owing.Books.Cash == 60 + R::WageOf(Crew::Clerk) + R::NightlyCost;
        Owing.Stays[0].Visitor = 0;
        CHECK(Held && Owing.Employ(Crew::Clerk), "Back pay never takes an empty motel's supply money either");
    }
    // Thousands of new owners pressing whatever they like.
    constexpr int32 Owners = 4000, Days = 20;
    int32 Stuck = 0, Helped = 0, Wrong = 0, Leaned = 0, Old = 0, Short = 0;
    for (int32 I = 0; I < Owners; ++I)
    {
        FCareless Any(uint32(I), false, true), Tidy(uint32(I), false, false), Then(uint32(I), true, false);
        Any.Play(Days);
        Stuck += Any.Stuck;
        Helped += Any.Rescues > 0;
        Short += Any.Desk().Books.Cash < 0;
        Tidy.Play(Days);
        Wrong += Tidy.Stuck;
        Leaned += Tidy.Rescues > 0;
        Then.Play(Days);
        Old += Then.Stuck;
    }
    std::printf("        (%d careless owners, %d days each: %d stuck, %d of them helped; ordering supplies sensibly: %d stuck, %d helped; under the old rule %d stuck)\n",
        Owners, Days, Stuck, Helped, Wrong, Leaned, Old);
    CHECK(!Stuck && !Short, "Of thousands of owners who buy, hire and order at random, none is ever stuck");
    CHECK(!Wrong, "Nor is one who spends on everything but orders what the next room needs");
    CHECK(Old > 0, "The old rule did strand some of the very same owners");
}

static void OfferChecks()
{
    using R = FReception;
    using namespace ReviewSim;
    Section("One button to match a guest");
    {
        FReception Desk;
        FRoomTurnover Rooms[R::MaxRooms];
        FRegulars Book;
        // June hopes to pay $79.
        Desk.Selected = 0;
        const int32 Board = Desk.Price(0), Ask = FDeskOffer::Shown(Desk, &Book);
        CHECK(Ask == 75 && FDeskOffer::Label(Desk, Ask) == FString("Match  $75") && Book.CheckIn(Desk, 0, Rooms[0], Ask) && Desk.Stays[0].Rate == 75 && Desk.Price(0) == Board,
            "June is offered the room at $75, and its own rate stays as it was");
        CHECK(!Desk.CheckIn(1, Rooms[1], Desk.Lowest(1) - 5) && !Desk.CheckIn(1, Rooms[1], R::MaxRate + 5) && Rooms[1].Available(), "No rate for one stay goes under the lowest or over the top");
        // The buttons side by side.
        const double Y = R::AcceptY;
        CHECK(R::Button({R::PanelX, Y}, 4, true) == 4 && R::Button({R::PanelX, Y}, 4, false) == 4 && R::Button({R::MatchLeft + 20, Y}, 4, true) == R::MatchButton &&
            R::Button({R::MatchLeft + 20, Y}, 4, false) == 4 && R::Button({R::AcceptLeft + R::AcceptShort + 4, Y}, 4, true) == INDEX_NONE &&
            R::MatchLeft + R::MatchWide == R::AcceptLeft + R::AcceptWide && R::MatchWide > 150, "It has its own place at the end of the check-in button, and only when it shows");
    }
    // For every guest, room, rating and board rate the button asks what the best owner would.
    bool Best = true, NoStar = true, Board = true, Wishes = true;
    int32 Tried = 0;
    for (int32 Stars = 1; Stars <= 5; ++Stars)
        for (int32 Who = 0; Who < R::Everyone; ++Who)
            for (int32 Room = 0; Room < R::MaxRooms; ++Room)
                for (int32 Mix = 0; Mix < 4; ++Mix)
                {
                    FReception D;
                    FRegulars Book;
                    D.Wing = true;
                    D.Day = 30;
                    for (int32 K = 0; K < R::ReviewWindow; ++K) D.Receipts.Add({0, 0, 65, 1, Stars});
                    if (Mix & 1) D.Refurbished = uint8(1 << Room);
                    if (Mix & 2) { D.Employ(Crew::Housekeeper); Book.Memory[2].LastRate = R::MinRate; Book.Memory[2].Visits = 1; }
                    if (FVips::Of(Who) != INDEX_NONE) D.Vip = Who;
                    else if (FRegulars::Of(Who) != INDEX_NONE) D.Caller = Who;
                    else D.Next = Who;
                    if (D.Customer() != Who) continue;
                    ++Tried;
                    const int32 Ask = FDeskOffer::Rate(D, Room, &Book), Hope = D.WillPayIn(Who, Room), Least = D.Lowest(Room);
                    const int32 Reg = FRegulars::Of(Who), Vip = FVips::Of(Who);
                    const bool Penny = (Reg != INDEX_NONE && FRegulars::Wish(Reg) == EWish::SamePrice) || (Vip != INDEX_NONE && FVips::Card(Vip).Wish == EVipWish::Rate);
                    Board &= Ask >= Least && Ask <= D.TopRate(Room) + R::RefurbBonus && !D.TooDear(Room, Ask);
                    NoStar &= Ask <= Hope || Ask == Least;
                    if (!Penny) Best &= Ask + R::RateStep > Hope || Ask + R::RateStep > D.TopRate(Room) + (D.IsRefurbished(Room) ? R::RefurbBonus : 0);
                    else Wishes &= Book.Grants(D, Reg, Room, Ask) && FVips::Grants(D, Vip, Room, Ask);
                }
    CHECK(Tried > 1500 && Board, "Every offer is within the room's range and is one the guest accepts");
    CHECK(NoStar && Best, "It is the highest $5 step that costs no star, or the lowest rate when even that is over their budget");
    CHECK(Wishes, "Dot's book and the pie champion's prize money are always respected");

    // What it does to the takings.
    for (int32 Rooms : {4, 6})
    {
        const FTill Plain = Earn(EDesk::Untouched, 120, Rooms, 100), Hand = Earn(EDesk::ByHand, 120, Rooms, 100), Button = Earn(EDesk::Button, 120, Rooms, 100), Clerk = Earn(EDesk::Clerk, 120, Rooms, 100);
        std::printf("        (%d rooms, rooms and tips a day: untouched $%.0f, by hand $%.0f, the button $%.0f, the clerk $%.0f before a $%d wage; ratings %d %d %d %d)\n", Rooms,
            Plain.ADay, Hand.ADay, Button.ADay, Clerk.ADay, R::WageOf(Crew::Clerk), Plain.Stars, Hand.Stars, Button.Stars, Clerk.Stars);
        CHECK(Button.ADay == Hand.ADay && Button.Guests == Hand.Guests, "The button earns exactly what setting every rate by hand does, and not a dollar more");
        CHECK(Clerk.ADay >= Hand.ADay && Clerk.ADay <= Hand.ADay * 1.1, "A clerk loses nothing against the most careful owner, and their charm adds less than a tenth");
    }
}

static void ClerkEyeChecks()
{
    using R = FReception;
    Section("The clerk's eye for a room");
    {
        // June loves one kit; it goes up in a quiet room, with another quiet room free.
        FReception Desk;
        FRoomTurnover Rooms[R::MaxRooms];
        FRoomThemes Decor;
        Decor.Rooms[2] = FRoomThemes::Favourite(0);
        const bool Loved = Decor.Loves(0, 2);
        const int32 Seen = FDeskClerk::BestRoom(Desk, Rooms, INDEX_NONE, nullptr, &Decor), Blind = FDeskClerk::BestRoom(Desk, Rooms, INDEX_NONE);
        CHECK(Loved && Seen == 2 && Blind != 2, "The clerk gives a guest the room whose theme they love");
        Rooms[3].Occupy();
        Desk.Stays[3] = FStay{4, 80, Desk.Day};
        const int32 Last = FDeskClerk::BestRoom(Desk, Rooms, INDEX_NONE, nullptr, &Decor);
        CHECK(Last == 0 || Last == 1, "But never the last quiet room to someone who doesn't need quiet");
        Decor.Rooms[0] = FRoomThemes::Favourite(0);
        CHECK(FDeskClerk::BestRoom(Desk, Rooms, INDEX_NONE, nullptr, &Decor) == 0, "A loved room beside the office is theirs either way");
        // Ben wants quiet, and loving a noisy room doesn't change that.
        FReception Noise;
        FRoomTurnover NR[R::MaxRooms];
        FRoomThemes Loud;
        Noise.Next = 1;
        Loud.Rooms[0] = FRoomThemes::Favourite(1);
        CHECK(FDeskClerk::BestRoom(Noise, NR, INDEX_NONE, nullptr, &Loud) >= 2, "A guest who wants quiet is never put beside the office for the wallpaper");
    }
    {
        // Which room the owner is in or in the doorway of.
        bool In = true, Door = true, Walk = true, Out = true;
        for (int32 I = 0; I < R::MaxRooms; ++I)
        {
            const double Y = MotelPlan::RoomY(I), D = MotelPlan::DoorY(I);
            In &= MotelPlan::RoomAtY(Y + 230) == I && FDeskClerk::RoomHolding(200, Y + 230) == I && FDeskClerk::RoomHolding(500, Y + 40) == I;
            Door &= FDeskClerk::RoomHolding(-40, D) == I && FDeskClerk::RoomHolding(-40, D + 90) == I;
            Walk &= FDeskClerk::RoomHolding(-40, D + 130) == INDEX_NONE && FDeskClerk::RoomHolding(-100, D) == INDEX_NONE;
        }
        Out &= FDeskClerk::RoomHolding(200, -300) == INDEX_NONE && FDeskClerk::RoomHolding(200, MotelPlan::RoomY(4) - 20) == INDEX_NONE;
        CHECK(In && Door && Walk && Out, "The clerk knows which of the six rooms the owner is in, doorway included, and that the walkway and the lobby are neither");
        // So Room 105 is never sold around them.
        FReception Desk;
        FRoomTurnover Rooms[R::MaxRooms];
        FDeskClerk Clerk;
        Clerk.Hire();
        Desk.Wing = true;
        Desk.Next = 1;
        for (int32 I = 0; I < 4; ++I) Rooms[I].Occupy();
        Rooms[5].Occupy();
        const int32 Here = FDeskClerk::RoomHolding(200, MotelPlan::RoomY(4) + 200);
        CHECK(RunClerk(Clerk, Desk, Rooms, 20, Here) == 0 && Clerk.Hold == EClerkHold::OwnerInRoom && RunClerk(Clerk, Desk, Rooms, 20) == 1 && Desk.Stays[4].Visitor == 1,
            "The clerk waits for the owner to leave Room 105 before selling it");
    }
}

static void PlayReviewChecks()
{
    DeadEndChecks();
    OfferChecks();
    ClerkEyeChecks();
}
