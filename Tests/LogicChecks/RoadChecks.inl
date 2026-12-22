// Cloud logic checks for the road to five stars (Source/LastStopMotel/RoadToFive.h) and the gold star rooms
// (GoldStars.h). Included by LogicChecks.cpp, which supplies CHECK, Section and AtLevel. How long the road takes is
// checked in PacingChecks.inl.

namespace RoadTest
{
    using R = FReception;
    // A level 4 motel with the wing open, every room refurbished and plenty in the till.
    static R Grown(int32 Cash = 30000)
    {
        R Desk = AtLevel(FMotelGrowth::Levels, 40);
        Desk.Wing = true;
        Desk.Refurbished = (1 << R::FirstRooms) - 1;
        Desk.Books.Record(1, ELedger::RoomPayment, Cash);
        return Desk;
    }
}

static void GoldStarChecks()
{
    using namespace RoadTest;
    Section("Gold star rooms");
    {
        R Desk = Grown();
        FGoldStars Gold;
        int32 Paid = 0;
        bool Climbs = true;
        for (int32 I = 0; I < R::MaxRooms; ++I)
        {
            const int32 Cash = Desk.Books.Cash, Cost = Gold.Price(), Rate = Desk.Price(I);
            Climbs &= Cost == FGoldStars::FirstPrice + I * FGoldStars::PriceStep && Gold.Buy(I, Desk) == EGoldSale::Done && Desk.Books.Cash == Cash - Cost;
            Climbs &= Gold.In(I) && Gold.Count() == I + 1 && Desk.Price(I) == Rate && Gold.Buy(I, Desk) == EGoldSale::Here && Desk.Books.Cash == Cash - Cost;
            Paid += Cost;
        }
        CHECK(Climbs && Gold.All(), "Each room takes one gold star, for good, and each costs $700 more than the last. The rate doesn't change");
        std::printf("        (all six cost $%d)\n", Paid);
        CHECK(Desk.Books.Total(ELedger::Upgrades) == -Paid, "Every star is in the ledger with the other upgrades");
    }
    {
        FGoldStars Gold;
        R New, Desk = Grown();
        const EGoldSale Early = Gold.Buy(0, New);
        New = Desk;
        New.Wing = false;
        const EGoldSale Shut = Gold.Buy(4, New);
        New = Desk;
        New.Refurbished = 0b1110;
        const EGoldSale Plain = Gold.Buy(0, New), Wing = Gold.Check(4, New);
        New = Desk;
        New.Stays[1].Visitor = 0;
        const EGoldSale Guest = Gold.Buy(1, New);
        CHECK(Early == EGoldSale::Level && Shut == EGoldSale::Unknown && Plain == EGoldSale::Refurbish && Wing == EGoldSale::Done && Guest == EGoldSale::Occupied && !Gold.Count(),
            "A star needs level 4, an open room without a guest and, in Rooms 101 to 104, a refurbished one");
        CHECK(Gold.Buy(-1, Desk) == EGoldSale::Unknown && Gold.Buy(R::MaxRooms, Desk) == EGoldSale::Unknown, "A room that doesn't exist is refused");
        // One dollar short of the price and what a big purchase leaves behind, then exactly enough.
        R Tight = Grown(0);
        Tight.Books.Record(1, ELedger::RoomPayment, Gold.Price() - 1 - Tight.ProjectBudget());
        while (Tight.ProjectBudget() < Gold.Price() - 1) Tight.Books.Record(1, ELedger::RoomPayment, 1);
        const int32 Cash = Tight.Books.Cash;
        const bool Refused = Tight.ProjectBudget() == Gold.Price() - 1 && Gold.Buy(0, Tight) == EGoldSale::Short && Tight.Books.Cash == Cash;
        Tight.Books.Record(1, ELedger::RoomPayment, 1);
        CHECK(Refused && Gold.Buy(0, Tight) == EGoldSale::Done && Tight.ProjectBudget() == 0 && Tight.Books.Cash > 0, "It leaves in the till what every big purchase leaves");
        bool Says = true;
        for (EGoldSale Why : {EGoldSale::Unknown, EGoldSale::Here, EGoldSale::Level, EGoldSale::Refurbish, EGoldSale::Occupied, EGoldSale::Short})
        {
            const FString Text = Gold.Refusal(Why, 4, Desk);
            // The sheet gives a note 1,030 units at size 18: about 114 letters.
            Says &= !Text.IsEmpty() && Text.Len() <= 110 && !Text.StartsWith(TEXT("Paid"));
        }
        for (int32 I = 0; I < R::MaxRooms; ++I) Says &= FString(FGoldStars::Extra(I)).Len() <= 62 && Gold.Tag(I, Desk).Len() <= 22 && Gold.Done(I, 2000).StartsWith(TEXT("Paid"));
        CHECK(Says, "Every refusal says why and fits the sheet");
    }
    {
        // Forgiveness: a missed call only, never a price, and never a VIP's wish.
        R Desk = Grown();
        FGoldStars Gold;
        Gold.Rooms = 0b000001;
        auto After = [&](int32 Room, int32 Visitor, int32 Stars, int32 Over, uint8 Missed)
        {
            FReceipt Bill{Visitor, Room, 70, 39, Stars};
            Bill.Over = Over;
            Bill.Missed = Missed;
            Desk.Receipts.Add(Bill);
            const bool Back = Gold.Forgive(Desk);
            return Back ? Desk.Receipts.Last().Stars : -Desk.Receipts.Last().Stars;
        };
        CHECK(After(0, 1, 4, 0, GuestAsk::Towels) == 5 && Desk.Receipts.Last().Missed == GuestAsk::None, "A guest in a gold star room gives back the star for a call nobody answered");
        CHECK(After(1, 1, 4, 0, GuestAsk::Towels) == -4 && Desk.Receipts.Last().Missed == GuestAsk::Towels, "One in any other room doesn't");
        CHECK(After(0, 1, 3, 15, GuestAsk::None) == -3 && After(0, 1, 2, 15, GuestAsk::WakeUp) == 3, "A star lost to the price is never given back");
        CHECK(After(0, R::FirstVip, 4, 0, GuestAsk::WakeUp) == -4, "A VIP's missed call is still a missed wish");
        CHECK(After(0, 1, 1, 60, GuestAsk::WakeUp) == -1, "A stay at one star for its price alone stays there");
    }
}

static void RoadChecks()
{
    using namespace RoadTest;
    typedef FRoadToFive Way;
    Section("The road to five stars");
    const FReception New;
    const FRoomThemes Plain;
    const FGoldStars None;
    {
        const Way Start = Way::Of(New, Plain, None, 0);
        CHECK(Start.Done() == 0 && !Start.All() && Start.Mask() == 0, "A new motel has the whole road ahead of it");
        CHECK(Start.Line(RoadStep::Level) == FString(TEXT("Motel level 4  /  450 more review stars")) &&
            Start.Line(RoadStep::Wing) == FString(TEXT("The closed wing  /  needs level 2")) && Start.Line(RoadStep::Donut) == FString(TEXT("The giant donut  /  needs level 3")) &&
            Start.Line(RoadStep::Suites) == FString(TEXT("Themed suites  /  0 of 2, from level 3")) && Start.Line(RoadStep::Photos) == FString(TEXT("Signed VIP photos  /  0 of 5, from level 2")) &&
            Start.Line(RoadStep::Events) == FString(TEXT("Weekend events done well  /  0 of 3, from level 3")) && Start.Line(RoadStep::Stars) == FString(TEXT("Gold star rooms  /  0 of 6, from level 4")),
            "From the first day every line says the one thing it needs");
    }
    {
        // One thing at a time, from the motel's own records.
        R Desk = Grown();
        FRoomThemes Decor;
        FGoldStars Gold;
        FFame Fame;
        FSwimPool Swim;
        auto Now = [&] { return Way::Of(Desk, Decor, Gold, Fame.Hosted, Swim); };
        bool Each = Now().Mask() == (1 << RoadStep::Level | 1 << RoadStep::Wing);
        CHECK(Now().Line(RoadStep::Donut) == FString(TEXT("The giant donut  /  $2400 at its board")), "Once the level and the rating are there, a line says the price");
        Desk.Works = 1 << SiteWork::Donut;
        Each &= Now().Mask() == (1 << RoadStep::Level | 1 << RoadStep::Wing | 1 << RoadStep::Donut);
        Decor.Rooms[1] = RoomTheme::FirstSuite + Suite::Ufo;
        Each &= !Now().Met(RoadStep::Suites);
        Decor.Rooms[0] = RoomTheme::FirstSuite + Suite::Cowboy;
        Each &= Now().Met(RoadStep::Suites);
        Desk.Photos = Way::NeedPhotos - 1;
        Each &= !Now().Met(RoadStep::Photos);
        Desk.Photos = Way::NeedPhotos;
        Each &= Now().Met(RoadStep::Photos);
        FMotelEventResult Party;
        Party.Which = MotelEvent::Wedding;
        Party.Grade = 0;
        Fame.Host(Party);
        Each &= Fame.Hosted == 0;
        Party.Grade = 1;
        Fame.Host(Party);
        CHECK(Now().Events == 1 && Now().Line(RoadStep::Events) == FString(TEXT("Weekend events done well  /  1 of 3")), "An event that went badly doesn't count, and one that went fine does");
        Party.Grade = 2;
        Fame.Host(Party);
        Each &= !Now().Met(RoadStep::Events);
        Party.Which = MotelEvent::CarShow;
        Fame.Host(Party);
        Each &= Now().Met(RoadStep::Events) && !Now().All();
        Gold.Rooms = 0b011111;
        CHECK(Now().Line(RoadStep::Stars) == FString(TEXT("Gold star rooms  /  5 of 6, next $5900")), "The gold stars' line says what the next one costs");
        Each &= !Now().All() && !FFame::Reached(Desk, Now()) && !Fame.Check(Desk, Now());
        Gold.Rooms = 0b111111;
        Swim.Built = PoolStage::Count - 1;
        Each &= !Now().All() && !Now().Met(RoadStep::Pool);
        Swim.Built = PoolStage::Count;
        Each &= Now().All() && Now().Done() == RoadStep::Count;
        CHECK(Each, "Each line gets its tick from the motel's own records, and only then");
        CHECK(FFame::Rated(Desk) && Fame.Check(Desk, Now()) && Fame.Day == Desk.Day, "With 5.0 stars, the last gold star is what makes the motel famous, on the spot");
    }
    {
        // Every mix of lines fits the Tab panel's row.
        int32 Longest = 0;
        bool Says = true;
        for (int32 Level = 1; Level <= 4; ++Level)
            for (int32 Rating : {20, 41, 50})
                for (int32 Bits = 0; Bits < 256; ++Bits)
                {
                    Way At;
                    At.Level = Level;
                    At.Rating = Rating;
                    At.StarsToGo = Level < 4 ? 450 - FMotelGrowth::StarsFor(Level) : 0;
                    At.Wing = Bits & 1;
                    At.Donut = Bits & 2;
                    At.Suites = Bits >> 4 & 3;
                    At.Photos = Bits >> 5;
                    At.Golden = FMath::Min(6, Bits >> 5);
                    At.NextStar = FGoldStars::FirstPrice + At.Golden * FGoldStars::PriceStep;
                    At.Events = Bits >> 4 & 7;
                    for (int32 I = 0; I < RoadStep::Count; ++I)
                    {
                        const FString Text = At.Line(I);
                        Says &= !Text.IsEmpty() && FString(Way::Name(I)).Len() > 0;
                        Longest = FMath::Max(Longest, Text.Len());
                    }
                }
        CHECK(Says && Longest <= FRoadLayout::MostLetters, "Every line of the road fits its row");
        CHECK(FRoadLayout::Tall(RoadStep::Count) + FRoadLayout::Top + FRoadLayout::DayPanel + FRoadLayout::Gap + FRoadLayout::EventPanel <= 720 - FRoadLayout::Bag,
            "The day, the whole road and a weekend event's list fit above the supply counts");
        CHECK(FRoadLayout::Tall(0) + FRoadLayout::Top + FRoadLayout::RoomPanel + FRoadLayout::Gap + FRoadLayout::EventPanel <= 720 - FRoadLayout::Bag,
            "In a room that needs cleaning, the short road and an event's list still fit under the room's checklist");
    }
    {
        // Saves.
        FMotelSnapshot Then, Now;
        Then.Desk = Grown();
        Then.Desk.Day = 40;
        Then.Gold.Rooms = 0b100101;
        Then.Fame.Hosted = 5;
        Then.Events.Held[MotelEvent::Bigfoot] = 2;
        CHECK(Now.Read(Then.Write()) && Now.Gold.Rooms == 0b100101 && Now.Fame.Hosted == 5 && Now.Desk.Books.Cash == Then.Desk.Books.Cash,
            "Gold stars and the events that went well come back from the save, and a badly run one still doesn't count");
        // The same save as an older build would have written it.
        const FString Whole = Then.Write();
        auto Without = [&](const FString& Text, const TCHAR* Key)
        {
            FSaveText In = FSaveText::Parse(Text), Out;
            for (int32 I = 0; I < In.Keys.Num(); ++I) if (!(In.Keys[I] == FString(Key))) Out.Set(In.Keys[I], In.Values[I]);
            return Out.ToText();
        };
        const FString Old = Without(Without(Whole, TEXT("gold.rooms")), TEXT("fame.hosted"));
        CHECK(Now.Read(Old) && Now.Gold.Rooms == 0 && Now.Fame.Hosted == 2 && Now.Desk.Wing && !Now.Fame.Famous(),
            "A save from before the road loads with no gold stars, and events it already held count");
        Then.Fame.Day = 24;
        const FString Famous = Without(Without(Then.Write(), TEXT("gold.rooms")), TEXT("fame.hosted"));
        CHECK(Now.Read(Famous) && Now.Fame.Famous() && Now.Fame.Day == 24 && !Way::Of(Now.Desk, Now.Themes, Now.Gold, Now.Fame.Hosted).All() &&
            !Now.Fame.Check(Now.Desk, Way::Of(Now.Desk, Now.Themes, Now.Gold, Now.Fame.Hosted)), "A motel that was famous before the road stays famous, and doesn't celebrate again");
        FSaveText Odd;
        Odd.Set(TEXT("gold.rooms"), 64);
        FGoldStars Gold;
        Gold.Load(Odd, Then.Desk);
        const bool Junk = Gold.Rooms == 0;
        FSaveText Shut;
        Shut.Set(TEXT("gold.rooms"), 63);
        R Closed = Then.Desk;
        Closed.Wing = false;
        Gold.Load(Shut, Closed);
        CHECK(Junk && Gold.Rooms == 0b1111, "A broken number reads as no stars, and a room behind boards can't have one");
        // Retuning the level later never takes a star away: a save below it keeps them.
        R Low = AtLevel(2, 40);
        Low.Wing = true;
        Gold.Load(Shut, Low);
        CHECK(Gold.All(), "Loading never looks at the level a star needs, so changing it can't take one away");
    }
}
