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
