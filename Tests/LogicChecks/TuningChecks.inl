// The debug menu (Tuning.h, DebugMenu.h): its numbers, its text file, what it may not break, and its layout.
#include "DebugMenu.h"

namespace TuningCheck
{
    int32 At(const char* Key) { return FTuning::Get().Find(Key); }
    bool Put(const char* Key, float To) { return FTuning::Get().Set(At(Key), To); }

    // A grown motel at the usual numbers, as text.
    FString GrownSave()
    {
        FMotelSnapshot S;
        for (int32 I = 0; I < 95; ++I) S.Desk.Receipts.Add(FReceipt{I % 6, I % 4, 80, 1, 5});
        S.Desk.Day = 40;
        S.Desk.Books.Record(1, ELedger::RoomPayment, 9000);
        S.Desk.Wing = true;
        S.Desk.Works = uint8((1 << SiteWork::Count) - 1);
        S.Vending.Owned = 3;
        S.Themes.Rooms[0] = RoomTheme::FirstSuite + Suite::Ufo;
        return S.Write();
    }
}

static void TuningChecks()
{
    using namespace TuningCheck;
    FTuning& T = FTuning::Get();
    std::printf("Debug menu\n");

    CHECK(T.Moved() == 0 && T.Write().IsEmpty(), "Nothing is changed until someone changes it");
    // What the compiler used to promise about these numbers.
    CHECK(FReception::NightlyCost + FReception::WageOf(Crew::Housekeeper) <= FReception::MinRate, "The lowest usual rate covers a night's power and the housekeeper");
    CHECK(FReception::NightlyCost + FReception::WageOf(Crew::Handyman) >= FReception::SupplyReserve, "The night's reserve with a handyman still buys a case of each product");
    CHECK(FReception::MaxRate % FReception::RateStep == 0 && FReception::Rate(FReception::MaxRooms - 1) <= FReception::MaxRate, "The usual top rate is on the desk's $5 steps, above every room");
    CHECK(FMotelGrowth::LevelAt(0) == 1 && FMotelGrowth::LevelAt(FMotelGrowth::StarsFor(FMotelGrowth::Levels)) == FMotelGrowth::Levels && !FMotelGrowth::StarsMoved(), "A new motel is level 1 and the usual stars reach the top level");
    CHECK(FReception::RoomSupplies == 12 && FReception::SupplyReserve == 48, "Working the supply costs out from the cases gives the usual numbers");

    bool Alone = true, Sane = true, Named = true;
    for (int32 I = 0; I < T.Knobs.Num(); ++I)
    {
        const FKnob& K = T.Knobs[I];
        Named &= K.Label.Len() > 0 && K.Label.Len() <= 46;
        if (!K.IsNumber()) continue;
        Sane &= K.Step > 0 && K.Low < K.High && K.Usual >= K.Low && K.Usual <= K.High;
        for (int32 J = 0; J < I; ++J) Alone &= !(T.Knobs[J].Key == K.Key) && !(K.Whole && K.Whole == T.Knobs[J].Whole) && !(K.Part && K.Part == T.Knobs[J].Part);
    }
    CHECK(Alone, "Every number has its own key and is on the menu once");
    CHECK(Sane, "Every number starts inside its range");
    CHECK(Named, "Every row has a short name");

    // Every number up to its top and down to its bottom, then home.
    bool Ends = true, Home = true;
    for (int32 I = 0; I < T.Knobs.Num(); ++I)
    {
        if (!T.Knobs[I].IsNumber()) continue;
        const float Usual = T.Knobs[I].Value();
        T.Set(I, 1e8f);
        Ends &= T.Knobs[I].Value() == T.Knobs[I].High;
        T.Set(I, -1e8f);
        Ends &= T.Knobs[I].Value() == T.Knobs[I].Low;
        T.Reset(I);
        Home &= T.Knobs[I].Value() == Usual;
        T.Nudge(I, 3);
        T.Nudge(I, -3);
    }
    CHECK(Ends, "No number leaves its range");
    CHECK(Home && T.ResetAll() + 1 > 0 && T.Moved() == 0, "Reset puts every number back exactly");
    CHECK(!T.Set(-1, 5) && !T.Set(T.Knobs.Num(), 5) && !Put("night.cost", std::nanf("")) && !Put("night.cost", 20), "A number that isn't there or isn't one changes nothing");

    // The text file.
    CHECK(Put("night.cost", 35) && Put("look.fog", .03f) && Put("guests.more", -2) && Put("sound.Step", 150), "Numbers of every kind can be set");
    CHECK(FReception::NightlyCost == 35 && FReception::MoreGuests == -2 && FSoundBook::MixNow.Percent[0] == 150, "The game's own numbers move with them");
    const FString Kept = T.Write();
    T.ResetAll();
    CHECK(FReception::NightlyCost == 20 && T.Moved() == 0, "And go back");
    T.Read(Kept);
    CHECK(T.Moved() == 4 && FReception::NightlyCost == 35 && FReception::MoreGuests == -2 && FMath::IsNearlyEqual(FFeel::Fog, .03, .0001) && T.Write() == Kept, "The text file brings back exactly what was changed");
    Put("game.speed", 3);
    CHECK(T.Write() == Kept, "The game speed is never written down");
    T.Read("# a note\nnight.cost=9999\nnonsense=4\nrate.max=\nfov=abc\ntip.call=1.2.3\n=5\nprice.wing = 1500 \r\nyou.walk=nan\nvip.gap=--3\nlook.sun=99999999999999999999");
    CHECK(FReception::NightlyCost == 200 && MotelPlan::WingPrice == 1500 && T.Moved() == 3, "A damaged file is held to the ranges and its bad lines are skipped");
    T.Read("");
    T.Reset(At("game.speed"));
    CHECK(T.Moved() == 0, "An empty file means the usual numbers");

    // Numbers held by something in the level.
    {
        float Walk = 320, Again = 320, Slow = 200;
        T.Read("you.walk=500");
        T.Bind("you.walk", &Walk);
        CHECK(Walk == 500 && Put("you.walk", 600) && Walk == 600, "A number read before its owner is there reaches it");
        T.Unbind(&Walk);
        CHECK(T.Knobs[At("you.walk")].Value() == 600, "It is remembered when its owner goes");
        T.Bind("you.walk", &Again);
        CHECK(Again == 600 && T.Reset(At("you.walk")) && Again == 320, "And reaches the next one");
        T.Unbind(&Again);
        T.Bind("you.walk", &Slow);
        CHECK(Slow == 200 && !T.Knobs[At("you.walk")].Moved(), "An owner with its own usual value keeps it");
        T.Unbind(&Slow);
        T.Bind("you.walk", &Again);
        T.Unbind(&Again);
    }

    // Levels.
    CHECK(Put("level.2", 300) && FMotelGrowth::StarsFor(3) == 300 && FMotelGrowth::LevelAt(299) == 1 && FMotelGrowth::LevelAt(300) == 3 && FMotelGrowth::ToNext(250) == 50, "A level never needs fewer stars than the one before");
    T.ResetAll();

    // A save made at the usual numbers keeps everything it owns when the levels move, and after they move back.
    {
        const FString Usual = GrownSave();
        FMotelSnapshot Loaded;
        auto Whole = [&]() { return Loaded.Desk.Wing && Loaded.Desk.Works == (1 << SiteWork::Count) - 1 && Loaded.Themes.Built(Suite::Ufo); };
        CHECK(Loaded.Read(Usual) && Whole() && !Loaded.DebugUsed && !Loaded.DebugLevels, "The grown motel loads at the usual numbers");
        Put("level.3", 2000);
        CHECK(Loaded.Read(Usual) && Loaded.Desk.Level() < 3 && Whole(), "Raising the levels takes nothing away from a save");
        CHECK(!Loaded.Desk.WorkEarned(SiteWork::Donut), "But the level still decides what can be bought");
        Put("level.3", 5);
        Put("level.2", 5);
        const FString Early = Loaded.Write();
        T.ResetAll();
        CHECK(Loaded.Read(Early) && Whole() && Loaded.DebugLevels, "A save made with moved levels keeps everything at the usual ones");
        FMotelSnapshot Cheat;
        Cheat.Desk.Wing = true;
        Cheat.DebugUsed = true;
        CHECK(Loaded.Read(Cheat.Write()) && Loaded.Desk.Wing && Loaded.DebugUsed, "A wing given by a shortcut survives saving");
        Cheat.DebugUsed = false;
        CHECK(Loaded.Read(Cheat.Write()) && !Loaded.Desk.Wing, "Without the menu's mark, a wing nobody earned is still dropped");
    }

    // The dearest nights: the till never goes below zero, nothing owed is forgotten, and the save still loads.
    {
        Put("night.cost", 200);
        for (const char* Wage : {"wage.housekeeper", "wage.clerk", "wage.handyman", "wage.runner"}) Put(Wage, 200);
        for (const char* Case : {"case.sheets", "case.cleaner", "case.towels"}) Put(Case, 100);
        FReception Desk;
        FRoomTurnover Rooms[FReception::MaxRooms];
        Desk.Employ(Crew::Housekeeper);
        Desk.OnBooks = Desk.Worked = 15;
        Desk.Payroll = Desk.WagesDue = FReception::Wages(15);
        bool Fine = true, Loads = true, Sells = true;
        for (int32 Night = 0; Night < 30; ++Night)
        {
            for (int32 I = 0; I < 1 + Night % 3; ++I)
            {
                Rooms[I].Restore(int32(ERoomState::Ready), 0);
                if (Desk.Customer() != INDEX_NONE) Sells &= Desk.CheckIn(I, Rooms[I], Desk.TooDear(I) ? Desk.Lowest(I) : 0);
            }
            Fine &= Desk.EndDay() && Desk.Books.Cash >= 0;
            FMotelSnapshot S, Back;
            S.Desk = Desk;
            for (int32 I = 0; I < FReception::MaxRooms; ++I) S.Rooms[I] = Rooms[I];
            Loads &= Back.Read(S.Write()) && Back.Desk.OwedPower == Desk.OwedPower && Back.Desk.OwedWages == Desk.OwedWages;
            while (Desk.Due() != INDEX_NONE)
            {
                const int32 Before = Desk.Books.Cash - Desk.OwedPower - Desk.OwedWages, Bill = Desk.Stays[Desk.Due()].Rate;
                const int32 Room = Desk.Due();
                Fine &= Desk.Collect(Room, Rooms[Room]);
                Fine &= Desk.Books.Cash >= 0 && Desk.OwedPower >= 0 && Desk.OwedWages >= 0 && Desk.Books.Cash - Desk.OwedPower - Desk.OwedWages >= Before + Bill;
            }
        }
        CHECK(Sells, "A guest still takes a room at the lowest rate");
        CHECK(Fine, "However dear the nights, the till never goes below zero and what is owed stays owed");
        CHECK(Loads, "And the motel can be saved and loaded every night");
        T.ResetAll();
    }

    // Prices reach what they pay for.
    {
        Put("price.wing", 100);
        Put("price.cowboy", 700);
        Put("price.donut", 300);
        Put("star.first", 1000);
        Put("star.step", 0);
        FGoldStars Gold;
        Gold.Rooms = 3;
        CHECK(FSuites::Plan(Suite::Cowboy).Price == 700 && FRoomThemes::Kit(RoomTheme::FirstSuite + Suite::Cowboy).Price == 700 && FSiteWorks::Plan(SiteWork::Donut).Price == 300 && Gold.Price() == 1000, "Changed prices are the ones the pages ask");
        Put("case.sheets", 60);
        CHECK(FReception::RoomSupplies == 22 && FReception::SupplyReserve == 88 && FStockRunner::KeptForSupplies == 88, "Dearer supplies raise what is kept back for them");
        Put("wage.clerk", 60);
        CHECK(FDeskClerk::Wage == 60 && FReception::WageOf(Crew::Clerk) == 60, "A changed wage is the one paid");
        T.ResetAll();
        FReception Desk;
        const int32 Pays = Desk.WillPay(0), Comes = Desk.Arrivals();
        Put("budget.more", 20);
        Put("guests.more", 5);
        CHECK(Desk.WillPay(0) == Pays + 20 && Desk.Arrivals() == Desk.Rooms(), "Guests can be made richer, and more numerous up to the rooms there are");
        Put("guests.more", -5);
        CHECK(Desk.Arrivals() == 1 && Comes > 1, "There is always at least one");
        T.ResetAll();
    }

    // Free things can be had, and the highest rate holds at once.
    {
        for (const char* Price : {"case.sheets", "case.cleaner", "case.towels", "case.drinks", "tool.cloth", "price.ice", "price.refurbish", "star.first", "souvenir"}) Put(Price, 0);
        FReception Desk;
        FToolkit Kit;
        FVending Machines;
        const int32 Cash = Desk.Books.Cash;
        CHECK(Kit.Buy(Upgrade::Cloth, Desk) && Machines.Buy(Machine::Ice, Desk) && Desk.Refurbish(0) && FVending::OrderCase(Desk) && Desk.Buy(ELedger::Supplies, 0) &&
            Desk.Books.Cash == Cash && Desk.Books.Entries.IsEmpty(), "A price of nothing buys the thing for nothing");
        CHECK(!Desk.Buy(ELedger::Supplies, -5), "But no price pays the owner");
        FRoomTurnover Room;
        Room.Restore(int32(ERoomState::Ready), 0);
        Desk.Works = 1 << SiteWork::Donut;
        Desk.CheckIn(0, Room);
        CHECK(Desk.EndDay() && Desk.TrippersClosed == Desk.DayTrippers() && Desk.TrippersClosed > 0 && !Desk.Books.DayTotal(1, ELedger::Souvenirs), "Free souvenirs still count their day-trippers");
        T.ResetAll();
        FReception Dear;
        Dear.Prices[1] = 120;
        Put("rate.max", 90);
        CHECK(Dear.Price(1) == 90 && Dear.SetRate(1, -1) && Dear.Price(1) == 85, "A lower top rate holds at once");
        T.ResetAll();
        CHECK(FKnob(T.Knobs[At("look.sun")]).Text() == "6.00" && T.Knobs[At("look.bloom")].Text() == "0.675", "A number shows as many decimals as its steps have");
        FMotelSnapshot S, Back;
        S.Desk.Receipts.Add(FReceipt{0, 0, 480, 1, 5, 400});
        CHECK(Back.Read(S.Write()) && Back.Desk.Receipts[0].Tip == 400, "A huge tip is saved in full");
    }

    // The menu itself.
    {
        FDebugMenu M;
        M.Open = true;
        using EHit = FDebugMenu::EHit;
        bool Tabs = true, RowsHit = true, Fits = true;
        for (int32 Page = 0; Page < int32(EDebugPage::Count); ++Page)
        {
            const FDebugMenu::FHit Tab = M.At({FDebugMenu::TabX(Page) + 40, FDebugMenu::TabY(Page) + 10});
            Tabs &= Tab.Kind == EHit::Tab && Tab.Index == Page;
            M.Show(EDebugPage(Page));
            const TArray<int32> Rows = M.Rows();
            Fits &= Rows.Num() > 0 && (Rows.Num() <= FDebugMenu::RowsShown || Page == int32(EDebugPage::Money) || Page == int32(EDebugPage::Sound));
            for (int32 I = 0; I < Rows.Num(); ++I)
            {
                M.Pick(I);
                const double Y = FDebugMenu::RowY(I - M.First) + 12;
                const FKnob& K = T.Knobs[Rows[I]];
                RowsHit &= M.Picked() == Rows[I] && Y < FDebugMenu::FootTop && M.At({FDebugMenu::Left + 30, Y}).Index == I;
                RowsHit &= M.At({FDebugMenu::MoreX + 5, Y}).Kind == (K.IsNumber() ? EHit::More : EHit::Row) && M.At({FDebugMenu::LessX + 5, Y}).Kind == (K.IsNumber() ? EHit::Less : EHit::Row);
            }
        }
        CHECK(Tabs, "Every tab answers to the pointer");
        CHECK(RowsHit, "Every row can be scrolled to, picked and pressed");
        CHECK(Fits, "Every page has rows, and only Money and Sound are longer than the panel");
        CHECK(FDebugMenu::FootTop + 66 <= FDebugMenu::Top + FDebugMenu::High && FDebugMenu::Top + FDebugMenu::High <= 720 && FDebugMenu::TabX(4) + FDebugMenu::TabWide <= FDebugMenu::Left + FDebugMenu::Wide &&
            FDebugMenu::TabY(9) + FDebugMenu::TabHigh <= FDebugMenu::RowTop && FDebugMenu::UsualX + FDebugMenu::UsualWide <= FDebugMenu::Left + FDebugMenu::Wide - 4, "The panel fits the screen and its parts don't overlap");
        M.Show(EDebugPage::Money);
        M.Turn(-1);
        CHECK(M.Page == EDebugPage::Shortcuts, "Pages turn back");
        M.Turn(-1);
        CHECK(M.Page == EDebugPage::Sound, "And round");
        M.Turn(1);
        CHECK(M.Page == EDebugPage::Shortcuts && !M.Hold(1) && !M.Tick(1), "A shortcut can't be turned up");
        M.Show(EDebugPage::Money);
        CHECK(M.At({FDebugMenu::UsualX + 5, FDebugMenu::RowY(0) + 12}).Kind == EHit::Row && M.Hold(1) && FReception::NightlyCost == 25 &&
            M.At({FDebugMenu::UsualX + 5, FDebugMenu::RowY(0) + 12}).Kind == EHit::Usual, "A press moves a number one step, and only then can it be reset");
        CHECK(!M.Tick(.05f) && FReception::NightlyCost == 25, "A short press moves it only once");
        for (int32 I = 0; I < 60; ++I) M.Tick(.05f);
        CHECK(FReception::NightlyCost == 200, "Holding it runs to the end of the range");
        M.LetGo();
        CHECK(!M.Tick(1) && T.ResetPage(EDebugPage::Money) && FReception::NightlyCost == 20 && !T.ResetPage(EDebugPage::Money), "Letting go stops it, and the page can be put back");
        M.Move({-5000, 5000});
        CHECK(M.Cursor.X >= FDebugMenu::Left && M.Cursor.Y < FDebugMenu::Top + FDebugMenu::High, "The pointer stays on the panel");
        CHECK(T.Knobs[At("night.cost")].Text() == "$20" && T.Knobs[At("budget.more")].Text() == "$0" && T.Knobs[At("vip.gap")].Text() == "3 days" && T.Knobs[At("look.fog")].Text() == "0.016" && T.Knobs[At("mouse")].Text() == "1.5", "Numbers read well");
        CHECK(FTuning::Spaced("DoorShut") == "Door shut" && FTuning::SoundOf(T.Knobs[At("sound.DoorShut")]) == EMotelSound::DoorShut && FTuning::SoundOf(T.Knobs[0]) == EMotelSound::Count, "Sound rows know their sound");
    }
    CHECK(T.Moved() == 0, "The checks leave every number as it was");
}
