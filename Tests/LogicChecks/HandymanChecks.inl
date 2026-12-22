// Cloud checks for the handyman (Source/LastStopMotel/Handyman.h) and their place on the payroll.
// Included by LogicChecks.cpp, which provides CHECK, Section, CleanAndInspect and RunClerk.

// Runs the handyman for Seconds, standing at the job after WalkSeconds of walking. Returns things mended.
static int32 RunHandyman(FHandyman& Fixer, FReception& Desk, FVending& Machines, FRepairs& Fix, const FRoomTurnover* Rooms, int32 Seconds,
    int32 Avoid = INDEX_NONE, int32 WalkSeconds = 10)
{
    int32 Done = 0, Walked = 0, Goal = INDEX_NONE;
    for (int32 I = 0; I < Seconds; ++I)
    {
        const bool There = Fixer.Thing == Goal && Walked >= WalkSeconds;
        Done += Fixer.Work(1.f, Desk, Machines, Fix, Rooms, Avoid, There).Mended != INDEX_NONE;
        if (Fixer.Thing != Goal) { Goal = Fixer.Thing; Walked = 0; }
        else ++Walked;
    }
    return Done;
}

// Whether a point on the ground is inside something solid that the handyman could walk through by mistake.
static bool InWall(const FVector& P)
{
    const double Half = 14;
    const auto Near = [&](double A, double B, double Reach) { return std::fabs(A - B) < Reach; };
    const bool Corner = P.Y > FHandyman::CornerFrom && P.Y < FHandyman::CornerTo;
    // The front wall, except the rooms' doorways and the open drinks corner.
    if (Near(P.X, 0, 10 + Half) && P.Y > -820 && !Corner)
    {
        bool Doorway = false;
        for (int32 R = 0; R < MotelPlan::MaxRooms; ++R) Doorway |= Near(P.Y, MotelPlan::DoorY(R), 60 - Half);
        if (!Doorway) return true;
    }
    // The cross walls, and the posts that stand in line with them along the walkway.
    for (double Y : {-827., 0., 460., 920., 1380., 1840., MotelPlan::RoomY(4), MotelPlan::RoomY(5), MotelPlan::NorthEnd})
        if (Near(P.Y, Y, 7 + Half) && (P.X > -8 || Near(P.X, -190, 16 + Half))) return true;
    if (P.X > 510) return true;
    // The sign's two posts and its service box, the machines, the bin, and each room's bed and vanity.
    for (double Y : {-572., -414.}) if (Near(P.X, -264, 10 + Half) && Near(P.Y, Y, 10 + Half)) return true;
    if (Near(P.X, 95, 43 + Half) && Near(P.Y, 1885, 37 + Half)) return true;
    if (Near(P.X, 205, 42 + Half) && Near(P.Y, 1883, 35 + Half)) return true;
    if (Near(P.X, 290, 22 + Half) && Near(P.Y, 1880, 22 + Half)) return true;
    for (int32 R = 0; R < MotelPlan::MaxRooms; ++R)
    {
        if (Near(P.X, 368, 114 + Half) && Near(P.Y, MotelPlan::RoomY(R) + 317, 90 + Half)) return true;
        if (Near(P.X, 460, 34 + Half) && Near(P.Y, MotelPlan::RoomY(R) + 68, 61 + Half)) return true;
    }
    return false;
}

static void HandymanChecks()
{
    using R = FReception;
    Section("The handyman's wage");
    {
        FReception Desk;
        CHECK(R::WageOf(Crew::Handyman) == 30 && FHandyman::Wage == 30 && Crew::Handyman == 2, "The handyman is paid $30 a night");
        Desk.Books.Cash = 300;
        CHECK(Desk.Employ(Crew::Housekeeper) && Desk.Employ(Crew::Clerk) && Desk.Employ(Crew::Handyman) && Desk.Payroll == 110 && Desk.WagesDue == 110 &&
            Desk.Spendable() == 300 - R::NightlyCost - 110 && Desk.Books.Cash == 300, "Today's wage for all three is held back from spending, and nothing is paid yet");
        CHECK(Desk.Floor() == 70, "With all three on staff the lowest room rate is still $70: a handyman never raises it");
        Desk.Dismiss(Crew::Handyman);
        CHECK(Desk.Payroll == 80 && Desk.WagesDue == 110 && Desk.Employ(Crew::Handyman) && Desk.WagesDue == 110, "Letting them go still pays for today, and hiring them back today costs nothing more");
        FRoomTurnover Rooms[R::MaxRooms];
        CHECK(Desk.CheckIn(0, Rooms[0]) && Desk.EndDay() && Desk.Books.DayTotal(1, ELedger::Wages) == -110 && !Desk.WalkedOut && Desk.WagesDue == 110,
            "The night pays all three once");
        FSupplier Shop;
        Shop.StaffPage = true;
        bool Buttons = true;
        for (int32 J = 0; J <= Crew::Handyman; ++J)
        {
            Buttons &= Shop.Button({FSupplier::BuyX, FSupplier::StaffRowY(J)}) == FSupplier::StaffButtonOf(J);
            Buttons &= Shop.Button({FSupplier::BuyX, FSupplier::StaffRowY(J) + FSupplier::StaffStep / 2}) == INDEX_NONE;
        }
        // Rows are 80 tall and the page's notice starts 150 below the middle.
        CHECK(Buttons && FSupplier::StaffButtonOf(Crew::Handyman) == FSupplier::HandymanButton && FSupplier::StaffRowY(Crew::Handyman) + 40 <= 146,
            "The Staff page has a Hire button for the handyman");
        CHECK(Crew::Names(1 << Crew::Handyman) == FString("handyman") && Crew::Names(1 << Crew::Clerk | 1 << Crew::Handyman) == FString("clerk and handyman") &&
            Crew::Names(0).IsEmpty(), "The summary can name everyone who went home");
    }
    {
        // One cheap room a night with the whole crew on the books: the motel keeps going, without the two it can't pay.
        FReception Desk;
        FRoomTurnover Rooms[R::MaxRooms];
        Desk.Books.Cash = R::NightlyCost + 110;
        for (int32 J = 0; J < Crew::Count; ++J) Desk.Employ(J);
        Desk.Buy(ELedger::Supplies, 60);
        while (Desk.SetRate(0, -1)) {}
        // Cash 70: power 20, housekeeper 35, then 15 of the clerk's 45 and nothing for the handyman.
        CHECK(Desk.Books.Cash == 70 && Desk.Price(0) == 70 && Desk.CheckIn(0, Rooms[0]) && Desk.EndDay() && Desk.Books.Cash == 0 && !Desk.OwedPower && !Desk.OwedWages &&
            Desk.WalkedOut == (1 << Crew::Clerk | 1 << Crew::Handyman) && Desk.BackPay == 30 && Desk.HandymanBackPay == 30 && Desk.Payroll == 35,
            "A short till pays in ladder order; the clerk and the handyman go home, each owed their own back pay");
        CHECK(Desk.Collect(0, Rooms[0]) && Desk.Books.Cash == 70, "Neither back pay comes out of the morning's bill");
        Desk.Books.Record(Desk.Day, ELedger::RoomPayment, 100);
        const int32 Cash = Desk.Books.Cash;
        CHECK(Desk.BackPayOf(Crew::Handyman) == 30 && Desk.Employ(Crew::Handyman) && Desk.Books.Cash == Cash - 30 && !Desk.HandymanBackPay && Desk.BackPay == 30 &&
            Desk.WagesDue == 65, "Hiring the handyman back settles what they are owed and leaves the clerk's back pay alone");
        FReception Part;
        FRoomTurnover PR[R::MaxRooms];
        Part.Employ(Crew::Handyman);
        Part.Buy(ELedger::Supplies, 100);
        Part.Books.Cash = 32;
        CHECK(Part.CheckIn(0, PR[0]) && Part.EndDay() && Part.Books.DayTotal(1, ELedger::Wages) == -12 && Part.HandymanBackPay == 18 && Part.Books.Cash == 0,
            "Paid $12 of $30, the handyman is owed the other $18");
        CHECK(Part.Collect(0, PR[0]) && !Part.Employs(Crew::Handyman) && (Part.Stays[3].Visitor = 0, Part.Books.Cash = R::NightlyCost + 47, !Part.Employ(Crew::Handyman)) &&
            (Part.Books.Cash = R::NightlyCost + 48, Part.Employ(Crew::Handyman)), "They come back only when the back pay and today's wage both fit");
    }
    {
        // Selling a single room at the lowest rate, for a year, always hiring back whoever can be afforded.
        int32 Stuck = 0, Negative = 0, Homes = 0, OwedMost = 0;
        FReception Desk;
        FRoomTurnover Rooms[R::MaxRooms];
        FRepairs Fix;
        FVending Machines;
        FHandyman Fixer;
        int32 Units[3] = {0, 0, 0};
        for (int32 Night = 0; Night < 365; ++Night)
        {
            while (Desk.Due() != INDEX_NONE) { const int32 I = Desk.Due(); Desk.Collect(I, Rooms[I]); }
            Negative += Desk.Books.Cash < 0;
            for (int32 J = 0; J < Crew::Count; ++J) Desk.Employ(J);
            if (Desk.Employs(Crew::Handyman)) Fixer.Hire(); else Fixer.LetGo();
            while (Desk.SetRate(0, -1)) {}
            RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 90);
            if (Rooms[0].State() == ERoomState::Dirty)
            {
                for (int32 P = 0; P < 3; ++P) if (!Units[P] && Desk.Buy(ELedger::Supplies, FSupplier::Price(P))) Units[P] += 4;
                if (Units[0] && Units[1] && Units[2]) { for (int32& U : Units) --U; CleanAndInspect(Rooms[0]); }
            }
            if (!Rooms[0].Available() || !Desk.CheckIn(0, Rooms[0])) { ++Stuck; break; }
            Fix.PayDrips(Desk);
            Machines.CloseNight(Desk);
            Homes += (Desk.WalkedOut >> Crew::Handyman) & 1;
            OwedMost = FMath::Max(OwedMost, Desk.HandymanBackPay);
            Fix.Night(Desk, Machines);
            Negative += Desk.Books.Cash < 0;
        }
        CHECK(!Stuck && !Negative && Desk.Day == 366 && OwedMost <= FHandyman::Wage, "One room a night at the lowest rate keeps the motel going for a year with a handyman on and off the books");
        std::printf("        (the handyman went home unpaid %d times in the year, $%d in the till at the end)\n", Homes, Desk.Books.Cash);
    }

    Section("The handyman's repairs");
    {
        FReception Desk;
        FVending Machines;
        FRepairs Fix;
        FRoomTurnover Rooms[R::MaxRooms];
        FHandyman Fixer;
        Fix.Break(1, Desk, Machines);
        CHECK(!Fixer.Hired() && RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 200) == 0 && Fix.IsBroken(1) && Desk.Books.Cash == 150 && Fixer.Status(Fix, false) == FString("Not hired"),
            "Nobody mends anything until a handyman is hired");
        Fixer.Hire();
        Fixer.Work(1, Desk, Machines, Fix, Rooms, INDEX_NONE, true);
        CHECK(Fixer.Thing == 1 && Fixer.State == EHandyState::Walking && Fixer.Status(Fix, false) == FString("Walking to Room 102's tap") && Desk.Books.Cash == 150,
            "They set off for the dripping tap, and nothing is paid while they walk");
        FHandyDeed Deed;
        int32 Took = 0, Halfway = 0;
        while (Deed.Mended == INDEX_NONE && Took < 100)
        {
            Deed = Fixer.Work(1, Desk, Machines, Fix, Rooms, INDEX_NONE, true);
            if (++Took == 12) Halfway = Fixer.Status(Fix, false) == FString("Mending Room 102's tap  /  2 of 3") && Fix.NextStep(1) == 1 && Desk.Books.Cash == 140;
        }
        CHECK(Halfway && Took == 24 && Deed.Mended == 1 && Deed.Bought == 10 && !Deed.Improved && !Fix.Count() && Desk.Books.Cash == 140 &&
            Desk.Books.DayTotal(1, ELedger::Upgrades) == -10 && Desk.StaffMends == 1 && Fixer.Mends == 1 && Fix.Mended == 1,
            "Three goes of eight seconds mend it, for the price of the parts");
        CHECK(FHandyman::News(Deed) == FString("Handyman mended Room 102's tap  /  $10 parts"), "A notice says what was mended and what the parts cost");
        Fixer.Work(1, Desk, Machines, Fix, Rooms, INDEX_NONE, true);
        CHECK(Fixer.State == EHandyState::Idle && Fixer.Status(Fix, true) == FString("Walking back to the machines") && Fixer.Status(Fix, false) == FString("Nothing to mend"),
            "Then they head back to the drinks corner");
        Desk.CheckIn(0, Rooms[0]);
        CHECK(Desk.EndDay() && Desk.StaffMendsClosed == 1 && !Desk.StaffMends, "The day's summary knows how many things they mended");
    }
    {
        // Sharing a job with the owner, at every point: the parts are bought once and it always gets mended.
        bool Once = true, Always = true, Honest = true;
        for (int32 Press = 0; Press < 26; ++Press)
            for (int32 Presses = 1; Presses <= 3; ++Presses)
            {
                FReception Desk;
                FVending Machines;
                FRepairs Fix;
                FRoomTurnover Rooms[R::MaxRooms];
                FHandyman Fixer;
                Fixer.Hire();
                Fix.Break(Fault::Sign, Desk, Machines);
                FHandyDeed Deed;
                for (int32 T = 0; T < 60 && Fix.Count(); ++T)
                {
                    if (T == Press) for (int32 K = 0; K < Presses; ++K) Fix.Fix(Fault::Sign, Desk, Machines);
                    const FHandyDeed Now = Fixer.Work(1, Desk, Machines, Fix, Rooms, INDEX_NONE, T > 0);
                    if (Now.Mended != INDEX_NONE) Deed = Now;
                }
                Fixer.Work(1, Desk, Machines, Fix, Rooms, INDEX_NONE, true);
                Once &= Desk.Books.Cash == 150 - 15;
                Always &= !Fix.Count() && !Desk.SignOut && Fixer.Thing == INDEX_NONE && Fixer.State == EHandyState::Idle;
                // The notice only claims the parts when the handyman bought them.
                Honest &= Deed.Mended == INDEX_NONE || Deed.Bought == (Press <= 8 ? 0 : 15);
            }
        CHECK(Once && Always, "However the owner lends a hand, parts are paid for once and the job gets done");
        CHECK(Honest, "The notice only claims the parts when the handyman bought them");
    }
    {
        // What makes them wait, and what the line says.
        FReception Desk;
        FVending Machines;
        FRepairs Fix;
        FRoomTurnover Rooms[R::MaxRooms];
        FHandyman Fixer;
        Fixer.Hire();
        Rooms[2].Occupy();
        Fix.Break(2, Desk, Machines);
        CHECK(RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 60) == 0 && Fixer.State == EHandyState::Blocked && Fixer.Status(Fix, false) == FString("Room 103's tap  /  Guest staying") &&
            !Fixer.NeedsOwner() && Desk.Books.Cash == 150, "A tap in a guest's room waits, and the line says so");
        Rooms[2].Checkout(Chore::Full);
        CHECK(RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 60) == 0 && Fixer.Status(Fix, false) == FString("Room 103's tap  /  Scrub the vanity"), "A tap over a dirty vanity waits for the cleaning");
        Rooms[2].Complete(Chore::Sink);
        CHECK(RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 60, 2) == 0 && Fixer.Status(Fix, false) == FString("Waiting for you to leave Room 103"),
            "They don't walk into the room the owner is in");
        CHECK(RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 20) == 0 && Fixer.State == EHandyState::Mending && RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 60) == 1,
            "Once the vanity is clean and the owner has left, the tap is mended with the other chores still to do");
        // A guest is given the room halfway through: they step out, and carry on later without buying parts again.
        Fix.Break(0, Desk, Machines);
        RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 22);
        const int32 Paid = Desk.Books.Cash;
        const bool Started = Fix.NextStep(0) == 1 && Fixer.State == EHandyState::Mending;
        Rooms[0].Occupy();
        const bool Out = RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 40) == 0 && Fixer.State == EHandyState::Blocked && Fixer.Thing == INDEX_NONE && Fix.NextStep(0) == 1;
        Rooms[0].Checkout(Chore::Bed);
        CHECK(Started && Out && RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 60) == 1 && Desk.Books.Cash == Paid, "Interrupted by a guest, they finish the job later and never pay for its parts twice");
        // Money: only what can be spent, never what is kept back.
        FReception Poor;
        FRepairs Dark;
        FHandyman Thrifty;
        FRoomTurnover PR[R::MaxRooms];
        Poor.Employ(Crew::Housekeeper);
        Poor.Employ(Crew::Handyman);
        Thrifty.Hire();
        // Somebody is staying, so nothing is kept back for supplies.
        Poor.Stays[3].Visitor = 0;
        PR[3].Occupy();
        Poor.Books.Cash = R::NightlyCost + 65 + 14;
        Dark.Break(Fault::Sign, Poor, Machines);
        CHECK(RunHandyman(Thrifty, Poor, Machines, Dark, PR, 60) == 0 && Poor.Books.Cash == R::NightlyCost + 79 && Thrifty.NeedsOwner() &&
            Thrifty.Status(Dark, false) == FString("Needs $15 to mend the sign"), "With $14 to spare the sign waits, the line says what it needs, and nothing is spent");
        Dark.Break(1, Poor, Machines);
        CHECK(RunHandyman(Thrifty, Poor, Machines, Dark, PR, 60) == 1 && !Dark.IsBroken(1) && Dark.IsBroken(Fault::Sign) && Poor.Books.Cash == R::NightlyCost + 69,
            "They mend the $10 tap they can afford in the meantime");
        Poor.Books.Cash = R::NightlyCost + 65 + 15;
        CHECK(RunHandyman(Thrifty, Poor, Machines, Dark, PR, 60) == 1 && Poor.Spendable() == 0 && Poor.Books.Cash == R::NightlyCost + 65,
            "With $15 to spare the sign is mended, and tonight's power and wages are still in the till");
        Poor.Stays[3].Visitor = INDEX_NONE;
        CHECK(Poor.CheckIn(0, PR[0]) && Poor.EndDay() && !Poor.WalkedOut && !Poor.OwedWages && Poor.Books.Cash == 0, "So buying parts never costs anyone their wage");
        // An empty motel with nobody staying can still buy a case of everything after paying for parts.
        FReception Empty;
        FRepairs Drip;
        FHandyman Alone;
        FRoomTurnover ER[R::MaxRooms];
        Empty.Employ(Crew::Handyman);
        Alone.Hire();
        Empty.Books.Cash = R::NightlyCost + FHandyman::Wage + R::SupplyReserve + 10;
        Drip.Break(0, Empty, Machines);
        CHECK(RunHandyman(Alone, Empty, Machines, Drip, ER, 60) == 1 && Empty.ProjectBudget() == 0 && Empty.Budget(ELedger::Supplies) >= FSupplier::Price(0) + FSupplier::Price(1) + FSupplier::Price(2),
            "Parts never take the last of an empty motel's supply money");
    }
    {
        // The most expensive to leave comes first, and a closed wing or an unbought machine never comes up.
        FReception Desk;
        FVending Machines;
        FRepairs Fix;
        FRoomTurnover Rooms[R::MaxRooms];
        FHandyman Fixer;
        Desk.Books.Cash = 500;
        Machines.Owned = 3;
        Desk.Wing = true;
        for (int32 I = 0; I < Fault::Count; ++I) Fix.Break(I, Desk, Machines);
        Fixer.Hire();
        int32 Last = -1;
        bool Sorted = true, Named = true;
        for (int32 I = 0; I < Fault::Count; ++I)
        {
            const int32 First = Fix.First();
            Fixer.Work(1, Desk, Machines, Fix, Rooms, INDEX_NONE, false);
            Sorted &= Fixer.Thing == First && First != Last;
            Named &= Fixer.Status(Fix, false).Len() <= 38;
            Last = Fixer.Thing;
            RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 40);
        }
        CHECK(Sorted && !Fix.Count() && Machines.Down == 0 && !Desk.SignOut, "They take the sign first, then the machines, then the taps, wing included");
        bool Fits = Named;
        for (int32 I = 0; I < Fault::Count; ++I)
        {
            FHandyDeed Deed;
            Deed.Mended = I;
            Deed.Bought = FRepairs::Parts(I);
            Fits &= FHandyman::News(Deed).Len() <= 58;
            Deed.Improved = true;
            Fits &= FHandyman::News(Deed).Len() <= 58 && FHandyman::News(Deed).Contains(FHandyman::Extra(I));
            for (int32 J = 0; J < I; ++J) Fits &= FString(FHandyman::Extra(I)) != FString(FHandyman::Extra(J));
        }
        CHECK(Fits, "The status lines and notices stay short, and every thing has an improvement of its own");
    }

    Section("The handyman's improvements");
    {
        int32 FirstOnes = 0, MostEarly = 0, FewestEarly = 99, All = 0;
        bool Bought = true, Unique = true;
        for (int32 Motel = 0; Motel < 200; ++Motel)
        {
            FReception Desk;
            FVending Machines;
            FRepairs Fix;
            FRoomTurnover Rooms[R::MaxRooms];
            FHandyman Fixer;
            Machines.Owned = 3;
            Fixer.Hire();
            Fixer.Seed += Motel * 104729u;
            int32 Early = 0;
            uint16 Seen = 0;
            for (int32 Job = 0; Job < 400; ++Job)
            {
                const int32 Thing = Fix.Roll(Fault::WingTap);
                Desk.Books.Cash = 500;
                Fix.Break(Thing, Desk, Machines);
                FHandyDeed Deed;
                for (int32 T = 0; T < 40 && Deed.Mended == INDEX_NONE; ++T) Deed = Fixer.Work(1, Desk, Machines, Fix, Rooms, INDEX_NONE, T > 0);
                Bought &= Desk.Books.Cash == 500 - FRepairs::Parts(Thing);
                if (!Deed.Improved) continue;
                Unique &= !((Seen >> Thing) & 1);
                Seen = uint16(Seen | (1 << Thing));
                FirstOnes += Job == 0;
                Early += Job < 12;
            }
            Unique &= Seen == Fixer.Improved;
            MostEarly = FMath::Max(MostEarly, Early);
            FewestEarly = FMath::Min(FewestEarly, Early);
            All += Fixer.Improved == (1 << Fault::WingTap) - 1;
        }
        CHECK(FirstOnes == 0 && MostEarly <= 3 && FewestEarly >= 0 && Unique, "One repair in four at most is improved, never the first, and nothing is improved twice");
        CHECK(Bought, "An improvement never costs anything: only the parts are paid for");
        CHECK(All > 190, "In the long run every thing around the motel gets its improvement");
        std::printf("        (%d to %d improvements in the first 12 repairs; %d of 200 motels had them all after 400)\n", FewestEarly, MostEarly, All);
        FHandyman Fixer;
        Fixer.Hire();
        Fixer.Mends = 5;
        Fixer.Improved = 1 << Fault::Sign;
        Fixer.LetGo();
        CHECK(Fixer.IsImproved(Fault::Sign) && !Fixer.IsImproved(0) && !Fixer.IsImproved(-1) && !Fixer.IsImproved(99), "The weathervane stays up after the handyman has gone");
        Fixer.Hire();
        CHECK(Fixer.Mends == 5 && Fixer.State == EHandyState::Idle, "Hired back, they remember what they have mended");
    }

    Section("The handyman's walk");
    {
        // From every spot to every other, and turned round at any moment: always through doorways, never through walls.
        bool Clear = true, Arrives = true;
        double Longest = 0;
        unsigned Seed = 8642;
        auto Roll = [&](int32 N) { Seed = Seed * 1103515245u + 12345u; return int32((Seed >> 16) % unsigned(N)); };
        FVector At = FHandyman::Home();
        TArray<FVector> Route;
        for (int32 Trip = 0; Trip < 20000; ++Trip)
        {
            // Half the trips run to the end; the others are cut short wherever they have got to.
            const int32 Goal = Roll(Fault::Count + 1) - 1;
            FHandyman::Path(At, Goal, Route);
            double Budget = Trip % 2 ? Roll(4000) : 1e9, Walked = 0;
            while (Route.Num() && Budget > 0)
            {
                const FVector Dir = Route[0] - At;
                const double Left = Dir.Size();
                if (Left < 5) { At = Route[0]; Route.RemoveAt(0); continue; }
                At += Dir * (5 / Left);
                Walked += 5;
                Budget -= 5;
                Clear &= !InWall(At);
            }
            if (!Route.Num()) Arrives &= At == FHandyman::Spot(Goal);
            Longest = FMath::Max(Longest, Walked);
        }
        CHECK(Clear, "Wherever they are sent, and wherever they turn round, the handyman never walks through a wall, a post or the furniture");
        CHECK(Arrives && Longest < 5500, "Every walk ends at the job or back in the drinks corner");
        std::printf("        (the longest walk is %.0f m, about %.0f seconds)\n", Longest / 100, Longest / 210);
    }

    Section("The handyman, saved and over the long run");
    {
        FMotelSnapshot Before;
        Before.Desk.Books.Record(1, ELedger::RoomPayment, 400);
        Before.Vending.Owned = 1 << Machine::Ice;
        for (int32 J = 0; J <= Crew::Handyman; ++J) Before.Desk.Employ(J);
        Before.Hired = true;
        Before.Desk.HandymanBackPay = 12;
        Before.Desk.StaffMends = 2;
        Before.Desk.StaffMendsClosed = 1;
        Before.Handyman.Hire();
        Before.Handyman.Mends = 9;
        Before.Handyman.Slot = 3;
        Before.Handyman.Improved = 1 << Fault::Sign | 1 << 2 | 1 << Fault::DrinksMachine | 1 << Fault::WingTap;
        Before.Handyman.Seed = 0xFEDC1234u;
        Before.Repairs.Break(3, Before.Desk, Before.Vending);
        // Halfway through a tap when the game is saved.
        for (int32 I = 0; I < 10; ++I) Before.Handyman.Work(1, Before.Desk, Before.Vending, Before.Repairs, Before.Rooms, INDEX_NONE, I > 0);
        const int32 Cash = Before.Desk.Books.Cash;
        FMotelSnapshot After;
        CHECK(Before.Repairs.NextStep(3) == 1 && After.Read(Before.Write()) && After.Desk.Employs(Crew::Handyman) && After.Handyman.State == EHandyState::Idle &&
            After.Handyman.Thing == INDEX_NONE && After.Desk.Payroll == 110 && After.Desk.WagesDue == 110 && After.Desk.HandymanBackPay == 12 && After.Desk.BackPay == 0 &&
            After.Desk.StaffMends == 2 && After.Desk.StaffMendsClosed == 1 && After.Handyman.Mends == 9 && After.Handyman.Slot == 3 && After.Handyman.Seed == 0xFEDC1234u,
            "A save keeps the handyman, their back pay and where their dice left off");
        CHECK(After.Handyman.Improved == (1 << Fault::Sign | 1 << 2), "Improvements are kept, but only on things the motel has");
        CHECK(RunHandyman(After.Handyman, After.Desk, After.Vending, After.Repairs, After.Rooms, 40) == 1 && After.Desk.Books.Cash == Cash, "A repair saved halfway is finished after loading without buying parts again");
        FMotelSnapshot Old;
        CHECK(Old.Read(TEXT("version=1\nday=9\ncrew=3\nworked=3\nhired=1\nbackpay=0\n")) && Old.Desk.OnBooks == 3 && !Old.Handyman.Hired() && !Old.Desk.Employs(Crew::Handyman) &&
            !Old.Handyman.Improved && !Old.Desk.HandymanBackPay && Old.Desk.Payroll == 80 && Old.Handyman.Seed == FHandyman{}.Seed, "A save from before the handyman loads with none, and the rest of the crew still there");
        CHECK(Old.Read(TEXT("version=1\nday=9\ncrew=999\nworked=-4\nhired=1\nhandyman.improved=99999\nhandyman.slot=77\nhandyman.mends=-3\nhandyman.backpay=-50\n")) &&
            Old.Handyman.Hired() == Old.Desk.Employs(Crew::Handyman) && Old.Handyman.Slot < FHandyman::ImproveOdds && Old.Handyman.Mends == 0 && !Old.Desk.HandymanBackPay &&
            !Old.Handyman.IsImproved(Fault::IceMachine) && !Old.Handyman.IsImproved(Fault::WingTap), "A damaged save can't break the handyman");
    }
    {
        // 200 nights a run with the whole crew, a mix of careful and careless owners: never stuck, never below
        // zero, the kept-back money never spent on parts, and what breaks gets mended.
        unsigned Seed = 13579;
        auto Roll = [&](int32 N) { Seed = Seed * 1103515245u + 12345u; return int32((Seed >> 16) % unsigned(N)); };
        int32 Stuck = 0, Negative = 0, Nights = 0, Raided = 0, Walked = 0, Broke = 0, Fixed = 0, Mismatch = 0, RichLeft = 0;
        for (int32 Run = 0; Run < 120; ++Run)
        {
            FReception Desk;
            FRoomTurnover Rooms[R::MaxRooms];
            FDeskClerk Clerk;
            FHandyman Fixer;
            FRepairs Fix;
            FVending Machines;
            Fix.Seed += Run * 7919u;
            int32 Units[3] = {Roll(5), Roll(5), Roll(5)};
            // A third of the runs start with a terrible reputation and one room sold a night.
            const bool Hard = Run % 3 == 2;
            if (Hard) for (int32 I = 0; I < R::ReviewWindow; ++I) Desk.Receipts.Add({0, 0, 65, 1, 1});
            for (int32 Night = 0; Night < 200; ++Night)
            {
                Desk.Report = 0;
                while (Desk.Due() != INDEX_NONE) { const int32 I = Desk.Due(); Desk.Collect(I, Rooms[I]); }
                Desk.Employ(Crew::Housekeeper);
                if (Desk.Employ(Crew::Clerk)) Clerk.Hire();
                if (Desk.Employs(Crew::Clerk) && Desk.Employ(Crew::Handyman)) Fixer.Hire();
                if (Run % 3 == 1 && Desk.Spendable() > 150) for (int32 I = 0; I < 2; ++I) Machines.Buy(I, Desk);
                const int32 Kept = Desk.Books.Cash - Desk.Spendable(), Parts = Desk.Books.Total(ELedger::Upgrades);
                Fixed += RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 40 + Roll(60));
                Raided += Desk.Books.Total(ELedger::Upgrades) != Parts && Desk.Books.Cash < Kept;
                for (FRoomTurnover& Room : Rooms)
                {
                    if (Room.State() != ERoomState::Dirty) continue;
                    for (int32 P = 0; P < 3; ++P)
                        if (!Units[P] && Desk.Buy(ELedger::Supplies, FSupplier::Price(P))) Units[P] += 4;
                    if (Units[0] && Units[1] && Units[2]) { for (int32& U : Units) --U; CleanAndInspect(Room); }
                }
                Fixed += RunHandyman(Fixer, Desk, Machines, Fix, Rooms, 40 + Roll(60));
                if (Clerk.Hired() && !Hard) RunClerk(Clerk, Desk, Rooms, 40);
                for (int32 Tries = 0; Tries < 40 && Desk.Customer() != INDEX_NONE; ++Tries)
                {
                    int32 Pick = INDEX_NONE;
                    for (int32 I = 0; I < Desk.Rooms(); ++I) if (Rooms[I].Available() && !Desk.TooDear(I)) Pick = I;
                    if (Pick != INDEX_NONE) { Desk.CheckIn(Pick, Rooms[Pick]); if (Hard) break; continue; }
                    bool Lowered = false;
                    for (int32 I = 0; I < Desk.Rooms(); ++I) if (Rooms[I].Available()) Lowered |= Desk.SetRate(I, -1);
                    if (!Lowered) break;
                }
                // Now and then the night ends while they are still at it, or an owner on a whim lets them go.
                Fixed += RunHandyman(Fixer, Desk, Machines, Fix, Rooms, Roll(40));
                if (Run % 5 == 4 && !Roll(12)) { Fixer.LetGo(); Desk.Dismiss(Crew::Handyman); }
                if (!Desk.Staying()) { ++Stuck; break; }
                Clerk.CloseUp(Desk);
                Fix.PayDrips(Desk);
                Machines.CloseNight(Desk);
                Negative += Desk.Books.Cash < 0;
                if ((Desk.WalkedOut >> Crew::Clerk) & 1) Clerk.LetGo();
                if ((Desk.WalkedOut >> Crew::Handyman) & 1) { Fixer.LetGo(); ++Walked; }
                Mismatch += Fixer.Hired() != Desk.Employs(Crew::Handyman);
                Clerk.NewDay();
                Broke += Fix.Night(Desk, Machines) != INDEX_NONE;
                ++Nights;
            }
            // A run that did well never ends with anything but last night's breakage and one behind a guest's door.
            RichLeft += !Hard && Desk.Books.Cash > 500 && Fix.Count() > 2;
        }
        CHECK(!Stuck && !Negative && Nights == 120 * 200, "With the whole crew on and off the books, no run gets stuck and cash never drops below zero");
        CHECK(!Raided && !Mismatch, "Parts never come out of the money kept back for the night, and the figure is only there while on the books");
        CHECK(Fixed > Broke * 9 / 10 && !RichLeft, "What breaks gets mended without the owner lifting a wrench");
        std::printf("        (%d nights: %d breakdowns, %d mended, %d nights the handyman went home unpaid)\n", Nights, Broke, Fixed, Walked);
    }
}
