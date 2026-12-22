// Cloud logic checks for blown lamp bulbs (Source/LastStopMotel/Bulbs.h). Included by LogicChecks.cpp after
// CriticChecks.inl, whose made-up motel it borrows. A failure's line number is a line of this file.
#include "Bulbs.h"
#include "DressingData.h"
#include "ThemeData.h"
#include "SuiteData.h"

namespace BulbSim
{
    // Whether a box of scenery is in the way of a straight look or drag from A to B.
    template <typename TPiece> bool Between(const TPiece& P, FVector A, FVector B)
    {
        // Turned pieces count as a ball round their corners, which is always bigger than they are.
        const bool Turned = P.Pitch != 0 || P.Yaw != 0 || P.Roll != 0;
        const double Round = std::sqrt(double(P.SizeX) * P.SizeX + double(P.SizeY) * P.SizeY + double(P.SizeZ) * P.SizeZ) / 2;
        const double HX = Turned ? Round : P.SizeX / 2.0, HY = Turned ? Round : P.SizeY / 2.0, HZ = Turned ? Round : P.SizeZ / 2.0;
        for (int32 K = 0; K <= 100; ++K)
        {
            const FVector At = A + (B - A) * (K / 100.);
            if (std::fabs(At.X - P.X) < HX && std::fabs(At.Y - P.Y) < HY && std::fabs(At.Z - P.Z) < HZ) return true;
        }
        return false;
    }
}

static void BulbChecks()
{
    Section("Blown lamp bulbs");
    typedef FLampBulbs B;
    typedef FReception R;
    CHECK(FString(R::Profile(B::Sam).Name) == "Sam Brooks" && FString(R::Profile(B::Gus).Name) == "Gus Novak" &&
        FString(R::Profile(B::Vern).Name) == "Vern Whitlow" && FString(R::Profile(B::GhostCrew).Name) == "Ghost O'Clock",
        "The four guests who stay up late are who the rules say they are");
    int32 Late = 0;
    bool Brief = true;
    for (int32 V = 0; V < R::Everyone; ++V)
    {
        if (!B::UpLate(V)) continue;
        ++Late;
        Brief &= B::Sorry(V, 5).Len() <= 75 && B::Sorry(V, 5).Contains(TEXT("106"));
    }
    CHECK(Late == 4 && Brief, "Each owns up in one short line that names the room");

    // Who can blow one, and when.
    bool Fair = true;
    int32 Blew = 0, Asked = 0;
    for (int32 Day = 1; Day <= 200; ++Day)
        for (int32 Room = 0; Room < MotelPlan::MaxRooms; ++Room)
            for (int32 V = 0; V < R::Everyone; ++V)
            {
                B One, Two;
                const bool Went = One.CheckOut(Room, V, Day);
                Fair &= Went == Two.CheckOut(Room, V, Day) && Went == One.Dark(Room) && One.Count() == int32(Went);
                if (Went) Fair &= B::UpLate(V) && Day >= B::FirstDay && One.Last == Day;
                if (B::UpLate(V) && Day >= B::FirstDay) { ++Asked; Blew += Went; }
            }
    CHECK(Fair, "Only a late-night guest blows a bulb, never in the first two days, and loading gives the same answer");
    CHECK(Blew * B::Odds > Asked * 9 / 10 && Blew * B::Odds < Asked * 11 / 10, "The dice are fair");
    B Lamps;
    CHECK(!Lamps.Blow(-1, 5) && !Lamps.Blow(MotelPlan::MaxRooms, 5) && Lamps.Blow(2, 5) && !Lamps.Blow(2, 6) && Lamps.Since[2] == 5,
        "A bulb blows once, in a room that exists");
    CHECK(!Lamps.Overdue(2, 5) && Lamps.Overdue(2, 6) && !Lamps.Overdue(1, 6) && !Lamps.Overdue(-1, 6), "A dark lamp is overdue from the next day");
    bool Quiet = true, Capped = true;
    for (int32 Day = 6; Day < 5 + B::QuietDays; ++Day)
        for (int32 Room = 0; Room < MotelPlan::MaxRooms; ++Room) Quiet &= !Lamps.CheckOut(Room, B::Sam, Day);
    Lamps.Blow(0, 9);
    for (int32 Day = 20; Day < 80; ++Day)
        for (int32 Room = 0; Room < MotelPlan::MaxRooms; ++Room) Capped &= !Lamps.CheckOut(Room, B::Sam, Day);
    CHECK(Quiet && Capped, "Another waits a few days, and never more than two lamps are dark");

    // Fitting one.
    R Desk;
    int32 Before = Desk.Books.Cash;
    CHECK(Lamps.Fit(2, Desk) == B::Price && !Lamps.Dark(2) && Desk.Books.Cash == Before - 4 && Desk.Books.Total(ELedger::Upgrades) == -4 &&
        Lamps.Fitted == 1 && Lamps.Fit(2, Desk) == INDEX_NONE && Desk.Books.Cash == Before - 4, "A new bulb costs $4, once");
    bool Never = true;
    for (int32 Cash = 0; Cash <= 90; ++Cash)
        for (int32 Wage : {0, 35})
        {
            R Poor;
            Poor.Books.Cash = Cash;
            Poor.WagesDue = Wage;
            const int32 Spare = Poor.ProjectBudget();
            B Dim;
            Dim.Blow(1, 4);
            const int32 Paid = Dim.Fit(1, Poor);
            Never &= Paid == FMath::Min(4, Spare) && !Dim.Dark(1) && Poor.Books.Cash == Cash - Paid && Poor.ProjectBudget() == Spare - Paid && Poor.Books.Cash >= 0;
        }
    CHECK(Never, "Whatever is in the till, the bulb is fitted, and it never touches the money kept for tonight");
    Desk.Books.Cash = 0;
    CHECK(B::CostText(Desk) == "Free, the till is short" && B::CostText(R{}) == "$4", "The prompt says what it will cost");

    // It holds nothing up.
    FRoomTurnover Rooms[R::MaxRooms];
    B Dim;
    Dim.Blow(1, 4);
    CHECK(Dim.ToFit(Desk, Rooms) == 1, "The to-do line points at a dark lamp in an empty, clean room");
    Rooms[1].Occupy();
    CHECK(Dim.ToFit(Desk, Rooms) == INDEX_NONE, "It leaves a guest alone");
    Rooms[1].Checkout(Chore::Full);
    CHECK(Dim.ToFit(Desk, Rooms) == INDEX_NONE, "And lets the cleaning come first");
    CleanAndInspect(Rooms[1]);
    CHECK(Rooms[1].Available() && Dim.Dark(1) && Dim.ToFit(Desk, Rooms) == 1, "A room passes inspection and can be sold with its lamp dark");
    CHECK((Chore::Bulb & Chore::Full) == 0 && Chore::Bulb > 255, "Fitting a bulb is never mistaken for a chore a room keeps");

    // The critic.
    auto Visit = [](bool Old, bool AlsoTap)
    {
        R D;
        D.Day = 12;
        FRepairs Fix;
        FVending None;
        FCritics C;
        if (AlsoTap) { Fix.Break(FRepairs::TapOf(2), D, None); C.Old = Fix.Broken; }
        FRoomTurnover Room;
        C.Pick = 0;
        D.CheckIn(2, Room);
        D.Stays[2].Ask = GuestAsk::None;
        C.Seat(D, 2, Fix, Old);
        D.EndDay();
        D.Collect(2, Room);
        C.Review(D, 2);
        return D.Receipts.Last();
    };
    const FReceipt Good = Visit(false, false), Dark = Visit(true, false), Both = Visit(true, true);
    CHECK(Good.Stars == 5 && R::Glowing(Good) && Dark.Stars == 4 && !R::Glowing(Dark) && R::Reasons(Dark) == "Dark lamp" && FCritics::Complaints(Dark)[0] == "Dark lamp",
        "A critic takes one star for a lamp left dark, says why, and none for one that blew today");
    CHECK(Both.Stars == 4 && (Both.Critic & CriticNote::Tap) && (Both.Critic & CriticNote::Lamp), "It shares that star with anything else left broken");
    bool Fits = true;
    for (int32 Notes = 0; Notes <= CriticNote::All; ++Notes)
        for (int32 Other = 0; Other < 8; ++Other)
        {
            FReceipt Bill = Good;
            Bill.Noisy = Other & 1;
            Bill.Over = Other & 2 ? 15 : 0;
            Bill.Missed = Other & 4 ? GuestAsk::WakeUp : GuestAsk::None;
            Bill.Critic = uint8(CriticNote::Seen | Notes);
            FReceipt Full = Bill;
            Full.Critic = CriticNote::All & ~CriticNote::Lamp;
            Fits &= FCritics::Complaints(Bill).Num() <= FMath::Max(3, FCritics::Complaints(Full).Num());
        }
    CHECK(Fits, "A dark lamp never makes a critic's list longer than it could already be");

    // How often it happens, with every lamp fixed the next time its room is free.
    int32 Fewest = 999, Most = 0, Early = 0, Total = 0;
    bool Works = true;
    constexpr int32 Runs = 6, Span = 120;
    for (int32 Run = 0; Run < Runs; ++Run)
    {
        CriticSim::FMotel M;
        // A different start each time.
        M.Desk.Next = Run;
        M.Fix.Seed += Run * 977;
        B Bulbs;
        int32 Blown = 0;
        for (int32 K = 0; K < Span; ++K)
        {
            for (int32 I = 0; I < M.Desk.Rooms(); ++I)
                if (M.Desk.Stays[I].Visitor != INDEX_NONE && M.Desk.Stays[I].Night < M.Desk.Day && Bulbs.CheckOut(I, M.Desk.Stays[I].Visitor, M.Desk.Day))
                {
                    ++Blown;
                    Early += K < 15;
                    // The bill isn't paid yet, so this is the poorest the till can be.
                    Works &= Bulbs.Fit(I, M.Desk) >= 0;
                }
            Works &= M.Day();
        }
        Works &= M.NeverNegative && M.AlwaysSells && Bulbs.Fitted == Blown;
        Fewest = FMath::Min(Fewest, Blown);
        Most = FMath::Max(Most, Blown);
        Total += Blown;
    }
    std::printf("        (%d to %d bulbs in %d days, one every %.1f days; %.1f in the first 15)\n", Fewest, Most, Span, double(Runs * Span) / Total, double(Early) / Runs);
    CHECK(Works, "Bulbs never leave a motel short: the night always ends, cash never goes negative and rooms always sell");
    CHECK(Total * 5 <= Runs * Span && Total * 14 >= Runs * Span, "A bulb blows every 5 to 14 days or so: now and then, not a chore");

    // Saving.
    FMotelSnapshot S, Back;
    S.Desk.Day = 9;
    S.Bulbs.Blow(3, 7);
    S.Bulbs.Fitted = 4;
    CHECK(Back.Read(S.Write()) && Back.Bulbs.Since[3] == 7 && Back.Bulbs.Count() == 1 && Back.Bulbs.Last == 7 && Back.Bulbs.Fitted == 4,
        "A dark lamp, the last blown bulb and the bulbs fitted come back from a save");
    FSaveText Text = FSaveText::Parse(S.Write()), Old;
    for (int32 I = 0; I < Text.Keys.Num(); ++I)
        if (!Text.Keys[I].StartsWith(TEXT("bulb"))) Old.Set(Text.Keys[I], Text.Values[I]);
    CHECK(Old.Keys.Num() == Text.Keys.Num() - MotelPlan::MaxRooms - 2 && Back.Read(Old.ToText()) && !Back.Bulbs.Count() && !Back.Bulbs.Last && Back.Desk.Day == 9,
        "A save from before bulbs loads with every lamp working");
    for (int32 I = 0; I < MotelPlan::MaxRooms; ++I) Text.Set(FString::Printf(TEXT("bulb.%d.since"), I), 500 - I);
    CHECK(Back.Read(Text.ToText()) && Back.Bulbs.Count() == B::MostDark && Back.Bulbs.Since[0] == 9 && !Back.Bulbs.Dark(4) && !Back.Bulbs.Dark(5),
        "A tampered save can't darken more lamps than the rules allow, nor one in the closed wing");

    // The close-up, from the same numbers as HandWork.cpp.
    const FVector Spare(440, 145, 81.5), Socket(457, 173, 120);
    FHandWork Hands;
    Hands.Frame({318, 128, 168}, {452, 166, 104}, 760);
    const FVector2D From = Hands.Project(Spare), To = Hands.Project(Socket);
    std::printf("        (the bulb starts at %.0f, %.0f and goes to %.0f, %.0f)\n", From.X, From.Y, To.X, To.Y);
    auto Shown = [](FVector2D P) { return std::fabs(P.X) < 500 && P.Y > -240 && P.Y < 240; };
    CHECK(Shown(From) && Shown(To) && (To - From).Size() > 130 && (To - From).Size() * .45 > 50, "The bulb and the lamp are well inside the view, and a half-done drag isn't a finished one");
    CHECK((Hands.AtDepth(From, Spare) - Spare).Size() < .01 && (Hands.AtDepth(To, Socket) - Socket).Size() < .01, "The bulb starts on the nightstand and ends in the socket");
    bool Clear = true;
    auto Look = [&](const auto& P) { for (const FVector& End : {Spare, Socket + FVector(-21, 0, 0)}) Clear &= !BulbSim::Between(P, Hands.Eye, End); Clear &= !BulbSim::Between(P, Spare, Socket); };
    for (const auto& P : MotelDressing::RoomPieces) if (P.Parent == 0) Look(P);
    for (const auto& P : MotelThemes::Pieces) Look(P);
    for (const auto& P : MotelSuites::Pieces) Look(P);
    CHECK(Clear, "No room dressing, theme or suite is in the way of the bulb close-up");
}
