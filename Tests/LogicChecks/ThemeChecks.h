// Cloud checks for room themes (Source/LastStopMotel/Themes.h and the decor in ThemeData.h).
// Included by LogicChecks.cpp, which provides CHECK, Section and CleanAndInspect.
// A failing check here is reported with this file's line number.
#pragma once
#include "Themes.h"
#include "ThemeData.h"
#include <cmath>
#include <cctype>
#include <cstring>
#include <string>

// Plays Days days at the usual rates, offering each walk-in the room whose theme they love when it is
// free. With Decorate set, buys each kit in Plan for its room as soon as it can be afforded.
// Returns false if cash ever went negative or a day's rows stopped adding up.
static bool ThemedDays(FReception& Motel, FRoomThemes& Decor, int32 Days, bool Decorate, int32& Thanked, int32& Forgiven)
{
    // The fishing room is by the office, so its quiet fans have noise to forgive.
    static const int32 Plan[4] = {RoomTheme::Fishing, RoomTheme::Flamingo, RoomTheme::Parlor, RoomTheme::Atomic};
    FRoomTurnover Doors[4];
    bool Honest = true;
    for (int32 Day = 0; Day < Days; ++Day)
    {
        while (Motel.Due() != INDEX_NONE)
        {
            const int32 Room = Motel.Due();
            FThemeThanks Thanks;
            const int32 Rate = Motel.Stays[Room].Rate, Promised = Decor.TipDue(Motel, Room);
            const int32 Today = Motel.Books.DayTotal(Motel.Day, ELedger::RoomPayment), Told = Decor.Owed(Motel);
            if (!Decor.Collect(Motel, Room, Doors[Room], &Thanks)) return false;
            // The bill and its theme tip land on the day they are collected, and match what the desk promised.
            Honest &= Motel.Books.DayTotal(Motel.Day, ELedger::RoomPayment) - Today == Rate + Thanks.Tip && Thanks.Tip == Promised &&
                Told - Decor.Owed(Motel) == Rate + Thanks.Tip;
            Thanked += Thanks.Theme != RoomTheme::None;
            Forgiven += Thanks.Star;
            CleanAndInspect(Doors[Room]);
        }
        if (Decorate)
            for (int32 I = 0; I < 4; ++I)
                if (Decor.In(I) == RoomTheme::None)
                {
                    Decor.Buy(I, Plan[I], Motel);
                    Honest &= Motel.Books.Cash >= FReception::NightlyCost;
                }
        while (Motel.Customer() != INDEX_NONE)
        {
            const int32 Guest = Motel.Customer();
            int32 Pick = INDEX_NONE;
            for (int32 I = 0; I < 4; ++I)
            {
                if (!Doors[I].Available() || Motel.TooDear(I)) continue;
                if (Pick == INDEX_NONE || (Decor.Loves(Guest, I) && !Decor.Loves(Guest, Pick))) Pick = I;
            }
            if (Pick == INDEX_NONE || !Motel.CheckIn(Pick, Doors[Pick])) break;
        }
        if (!Motel.EndDay()) return false;
        Honest &= Motel.Books.Cash >= 0 && Motel.Books.Closing(Motel.Day) == Motel.Books.Cash;
    }
    for (int32 D = 1; D < Motel.Day; ++D)
        Honest &= Motel.Books.Closing(D) - Motel.Books.Opening(D) == Motel.Books.DayTotal(D, ELedger::RoomPayment) +
            Motel.Books.DayTotal(D, ELedger::Operating) + Motel.Books.DayTotal(D, ELedger::Upgrades);
    return Honest;
}

static void ThemeChecks()
{
    Section("Room themes");

    // The catalogue.
    bool Sound = true;
    int32 TopTip = 0;
    for (int32 T = 0; T < FRoomThemes::Count; ++T)
    {
        const FThemeKit& K = FRoomThemes::Kit(T);
        Sound &= K.Name && K.Short && K.Pitch && K.Fans && K.Accent && std::strlen(K.Accent) == 6;
        Sound &= K.Price > 0 && K.Tip > 0 && K.Tip < K.Price;
        // Limits that keep the store page's lines inside their rows: the pitch, the room button and the title line.
        Sound &= std::strlen(K.Pitch) <= 76 && std::strlen(K.Short) <= 9 && std::strlen(K.Name) + std::strlen(K.Fans) <= 62;
        TopTip = FMath::Max(TopTip, K.Tip);
    }
    CHECK(Sound, "Every theme has a name, a pitch that fits the store page, a price and a smaller tip");
    for (int32 T = RoomTheme::FirstSuite; T < RoomTheme::All; ++T) TopTip = FMath::Max(TopTip, FRoomThemes::Kit(T).Tip);
    CHECK(TopTip == FRoomThemes::BestTip, "BestTip is the largest tip any theme or suite pays, so saves keep every tip");
    bool EveryThemeLoved = true, EveryTasteReal = true;
    for (int32 T = 0; T < FRoomThemes::Count; ++T)
    {
        int32 Fans = 0;
        for (int32 G = 0; G < FReception::Count; ++G) Fans += FRoomThemes::Favourite(G) == T;
        EveryThemeLoved &= Fans > 0;
    }
    for (int32 G = 0; G < FReception::Count; ++G)
        EveryTasteReal &= FRoomThemes::Favourite(G) >= RoomTheme::None && FRoomThemes::Favourite(G) < FRoomThemes::Count;
    CHECK(EveryThemeLoved && EveryTasteReal, "Every theme is loved by at least one guest, and every guest's favourite is a real theme");
    CHECK(FRoomThemes::Favourite(-1) == RoomTheme::None && FRoomThemes::Favourite(FReception::Count) == RoomTheme::None &&
        FRoomThemes::Favourite(1000) == RoomTheme::None, "A guest the themes don't know has no favourite");
    // Each guest's kind of trip, as the desk shows it, appears in the store row of the theme they love.
    bool RowsTellTheTruth = true;
    for (int32 G = 0; G < FReception::Count; ++G)
    {
        if (FRoomThemes::Favourite(G) == RoomTheme::None) continue;
        std::string Kind = FReception::Profile(G).Kind, Fans = FRoomThemes::Kit(FRoomThemes::Favourite(G)).Fans;
        for (char& C : Kind) C = char(std::tolower(static_cast<unsigned char>(C)));
        for (char& C : Fans) C = char(std::tolower(static_cast<unsigned char>(C)));
        RowsTellTheTruth &= Fans.find(Kind) != std::string::npos;
    }
    bool EveryoneHasOne = true;
    for (int32 G = 0; G < FReception::Count; ++G) EveryoneHasOne &= FRoomThemes::Favourite(G) != RoomTheme::None;
    CHECK(RowsTellTheTruth && EveryoneHasOne && FRoomThemes::Favourite(0) == RoomTheme::Flamingo && FRoomThemes::Favourite(4) == RoomTheme::Flamingo &&
        FRoomThemes::Favourite(6) == RoomTheme::Flamingo && FRoomThemes::Favourite(7) == RoomTheme::Atomic && FRoomThemes::Favourite(8) == RoomTheme::Parlor,
        "Every guest has a favourite theme, and their kind of trip is named in its store row");

    // Buying.
    {
        FReception Desk;
        FRoomThemes Decor;
        FRoomTurnover Doors[4];
        CHECK(Decor.Themed() == 0 && Decor.In(0) == RoomTheme::None && Decor.In(-1) == RoomTheme::None && Decor.In(4) == RoomTheme::None,
            "A new motel's rooms are all plain");
        CHECK(Decor.Buy(-1, 0, Desk) == EThemeSale::Unknown && Decor.Buy(4, 0, Desk) == EThemeSale::Unknown &&
            Decor.Buy(0, -1, Desk) == EThemeSale::Unknown && Decor.Buy(0, FRoomThemes::Count, Desk) == EThemeSale::Unknown &&
            Desk.Books.Cash == 150 && Desk.Books.Entries.IsEmpty(), "A room or theme that doesn't exist is refused and costs nothing");
        // $150 in the till, $20 kept for power and $48 for supplies while nobody is staying: $82 to spend.
        CHECK(Decor.Buy(1, RoomTheme::Flamingo, Desk) == EThemeSale::Short && Desk.Books.Cash == 150, "With nobody staying, a theme never takes the money for supplies");
        Desk.Stays[3].Visitor = 0;
        // With a guest it is $130.
        CHECK(Decor.Buy(1, RoomTheme::Flamingo, Desk) == EThemeSale::Done && Decor.In(1) == RoomTheme::Flamingo && Desk.Books.Cash == 60 &&
            Desk.Books.Total(ELedger::Upgrades) == -90 && Desk.Books.Entries.Num() == 1, "A theme is paid for once, as an upgrade, and goes up in its room");
        CHECK(Decor.Buy(1, RoomTheme::Flamingo, Desk) == EThemeSale::Same && Desk.Books.Cash == 60, "Buying the theme a room already wears charges nothing");
        // $60 left, $40 of it to spend: Grandma's Parlor is $70.
        CHECK(Decor.Buy(2, RoomTheme::Parlor, Desk) == EThemeSale::Short && Decor.In(2) == RoomTheme::None && Desk.Books.Cash == 60 &&
            Desk.Books.Entries.Num() == 1, "A theme that costs more than can be spent is refused and nothing changes");
        Desk.Books.Record(Desk.Day, ELedger::RoomPayment, 30);
        // $90 in the till covers the Parlor's $70 with exactly the $20 for power left.
        CHECK(Decor.Buy(2, RoomTheme::Parlor, Desk) == EThemeSale::Done && Desk.Books.Cash == FReception::NightlyCost && Decor.Themed() == 2,
            "Themes leave tonight's power and water money in the till");
        Desk.Books.Record(Desk.Day, ELedger::RoomPayment, 125);
        // With a housekeeper hired, today's $35 wage is kept back too: $145 less $20 and $35 is $90, not $120.
        Desk.Stays[3].Visitor = INDEX_NONE;
        Desk.Stays[0].Visitor = 0;
        CHECK(Desk.Employ(Crew::Housekeeper) && Decor.Buy(3, RoomTheme::Atomic, Desk) == EThemeSale::Short && Desk.Books.Cash == 145 &&
            Decor.Buy(1, RoomTheme::Fishing, Desk) == EThemeSale::Done && Decor.In(1) == RoomTheme::Fishing && Desk.Books.Cash == 55 &&
            Decor.Themed() == 2, "Themes keep the housekeeper's wage back too, and a new theme replaces the old one at full price");
        Desk.Stays[0].Visitor = INDEX_NONE;
        CHECK(Desk.CheckIn(0, Doors[0]) && Decor.Buy(0, RoomTheme::Flamingo, Desk) == EThemeSale::Occupied &&
            Decor.Check(0, RoomTheme::Flamingo, Desk) == EThemeSale::Occupied && Decor.In(0) == RoomTheme::None && Desk.Books.Cash == 55,
            "A room is not redecorated around a guest");
    }

    // Checkout.
    {
        FReception Desk;
        FRoomThemes Decor;
        FRoomTurnover Doors[4];
        Desk.Books.Record(1, ELedger::RoomPayment, 500);
        // Room 103 (quiet end) is the flamingo room, Room 101 (by the office) the fishing room.
        Decor.Buy(2, RoomTheme::Flamingo, Desk);
        Decor.Buy(0, RoomTheme::Fishing, Desk);
        const int32 Before = Desk.Books.Total(ELedger::RoomPayment);
        // June (road trip) takes the flamingo room at its usual $75, under her $79.
        CHECK(Decor.Advice(Desk, 2).Contains(TEXT("will love the Flamingo room")) && Decor.Advice(Desk, 1) == Desk.Advice(1),
            "The desk says so when the waiting guest loves a room's theme, and says nothing new about other rooms");
        CHECK(Desk.CheckIn(2, Doors[2]), "June checks in to the flamingo room");
        // Ben (field engineer, quiet) is put in the fishing room next to the office.
        CHECK(Decor.Advice(Desk, 0) == FString(TEXT("Hears the office, but they love the theme. No star lost.")),
            "The desk says a loved theme makes up for the office noise");
        CHECK(Desk.CheckIn(0, Doors[0]), "Ben checks in to the fishing room");
        // Maya (weekend traveler) takes plain Room 102; Cal (photographer, quiet) takes plain Room 104.
        CHECK(Decor.Advice(Desk, 1) == Desk.Advice(1) && Desk.CheckIn(1, Doors[1]) && Desk.CheckIn(3, Doors[3]), "Two more guests take the plain rooms");
        CHECK(Desk.EndDay() && Decor.TipDue(Desk, 0) == 5 && Decor.TipDue(Desk, 1) == 0 && Decor.TipDue(Desk, 2) == 5 && Decor.TipDue(Desk, 3) == 0 &&
            Desk.Owed() == 65 + 70 + 75 + 80 && Decor.Owed(Desk) == Desk.Owed() + 10,
            "The morning's bills to collect include the theme tips, so the summary and the Collect button tell the truth");
        FThemeThanks Thanks;
        // Bills are collected in room order: Ben (101), Maya (102), June (103), Cal (104).
        CHECK(Decor.Collect(Desk, 0, Doors[0], &Thanks) && Thanks.Theme == RoomTheme::Fishing && Thanks.Tip == 5 && Thanks.Star &&
            Desk.Receipts.Last().Stars == 5 && !Desk.Receipts.Last().Noisy && Desk.Receipts.Last().Amount == 65 + 5 && Desk.Receipts.Last().Tip == 5 &&
            FReception::Reasons(Desk.Receipts.Last()).IsEmpty() && Decor.Owed(Desk) == 70 + 75 + 80 + 5,
            "A quiet guest who loves the theme forgives the office noise and tips, and the review no longer complains about noise");
        CHECK(FRoomThemes::ThanksText(Thanks) == FString(TEXT("Fishing fan: +$5, star back")), "The checkout notice says what the theme did");
        CHECK(Decor.Collect(Desk, 1, Doors[1], &Thanks) && Thanks.Theme == RoomTheme::None && !Thanks.Tip && !Thanks.Star &&
            Desk.Receipts.Last().Amount == 70 && Desk.Receipts.Last().Stars == 5 && FRoomThemes::ThanksText(Thanks).IsEmpty(),
            "A plain room earns no theme tip");
        CHECK(Decor.Collect(Desk, 2, Doors[2], &Thanks) && Thanks.Theme == RoomTheme::Flamingo && Thanks.Tip == 5 && !Thanks.Star &&
            Desk.Receipts.Last().Stars == 5 && Desk.Receipts.Last().Amount == 75 + 5,
            "A happy guest who loves the theme tips, and five stars stay five");
        CHECK(FRoomThemes::ThanksText(Thanks) == FString(TEXT("Flamingo fan: +$5")), "With no star to win back the notice only mentions the tip");
        CHECK(!Decor.Collect(Desk, 2, Doors[2], &Thanks) && Thanks.Theme == RoomTheme::None, "A bill can't be collected twice, so neither can its thanks");
        CHECK(Decor.Collect(Desk, 3, Doors[3]) && Desk.Receipts.Last().Amount == 80, "Collecting without asking about thanks works too");
        int32 Billed = 0;
        for (const FReceipt& R : Desk.Receipts) Billed += R.Amount;
        CHECK(Desk.Books.Total(ELedger::RoomPayment) - Before == Billed && Billed == 65 + 70 + 75 + 80 + 10 && Desk.Books.DayTotal(Desk.Day, ELedger::RoomPayment) == Billed,
            "Theme tips are part of the bills, land on the day they are collected, and the ledger matches the receipts");
        CHECK(Desk.Rating() == 45, "Four five-star stays lift a new motel from 4.0 to 4.5");

        // A guest in a room whose theme they don't love gets nothing extra.
        for (int32 I = 0; I < 4; ++I) CleanAndInspect(Doors[I]);
        // Ria (road trip) is next: put her in the fishing room.
        const int32 Ria = Desk.Customer();
        CHECK(Ria == 4 && !Decor.Loves(Ria, 0) && Decor.Loves(Ria, 2) && Desk.CheckIn(0, Doors[0]) && Desk.EndDay() &&
            Decor.Collect(Desk, 0, Doors[0], &Thanks) && Thanks.Theme == RoomTheme::None && Desk.Receipts.Last().Tip == 0,
            "A guest in a themed room they don't love pays the plain bill");
    }

    // A dreadful stay: noise, a missed call and $15 over would be one star. Forgiving the noise makes it two, no higher.
    {
        FReception Desk, Twin;
        FRoomThemes Decor, Plain;
        FRoomTurnover Doors[4], TwinDoors[4];
        Desk.Books.Record(1, ELedger::RoomPayment, 500);
        Decor.Buy(0, RoomTheme::Fishing, Desk);
        FThemeThanks Thanks;
        bool Staged = true;
        for (FReception* D : {&Desk, &Twin})
        {
            FRoomTurnover* Rooms = D == &Desk ? Doors : TwinDoors;
            while (D->Price(0) < 100) D->SetRate(0, 1);
            // June takes Room 103, then Ben (quiet, hopes for $85, wants a wake-up call) takes Room 101 at $100.
            Staged &= D->CheckIn(2, Rooms[2]) && D->Customer() == 1 && D->CheckIn(0, Rooms[0]) && D->Raise(0) && D->EndDay();
        }
        CHECK(Staged && Plain.Collect(Twin, 0, TwinDoors[0]) && Twin.Receipts.Last().Stars == 1 && Twin.Receipts.Last().Noisy,
            "In a plain room, noise, a missed call and $15 over leave one star");
        CHECK(Decor.Collect(Desk, 0, Doors[0], &Thanks) && Thanks.Star && Desk.Receipts.Last().Stars == 2 && !Desk.Receipts.Last().Noisy &&
            Desk.Receipts.Last().Over == 15 && Desk.Receipts.Last().Missed == GuestAsk::WakeUp && Desk.Receipts.Last().Amount == 100 + 5,
            "In the room he loves the noise is forgiven: two stars, with the price and the missed call still counted");
    }

    // Price stars are never forgiven; a missed call is; both tips add up.
    {
        FReception Desk;
        FRoomThemes Decor;
        FRoomTurnover Doors[4];
        Desk.Books.Record(1, ELedger::RoomPayment, 500);
        Decor.Buy(3, RoomTheme::Flamingo, Desk);
        // June hopes to pay $79. At $100 she is $21 over: too dear. At $95, $16 over: two stars off.
        while (Desk.Price(3) < 100) Desk.SetRate(3, 1);
        CHECK(Desk.TooDear(3) && Decor.Advice(Desk, 3) == Desk.Advice(3), "A loved theme doesn't make a guest take a room they won't pay for");
        Desk.SetRate(3, -1);
        CHECK(!Desk.TooDear(3) && Decor.Advice(Desk, 3) == Desk.Advice(3) && Decor.Advice(Desk, 3).Contains(TEXT("Expect to lose 2 stars")),
            "Over budget in a loved room, the desk promises no star back");
        FThemeThanks Thanks;
        CHECK(Desk.CheckIn(3, Doors[3]) && Desk.Raise(3) && Desk.Answer(3, GuestAsk::Towels) && Desk.EndDay() &&
            Decor.Owed(Desk) == 95 + FReception::ThankYouTip + 5 && Decor.Collect(Desk, 3, Doors[3], &Thanks) && !Thanks.Star && Thanks.Tip == 5 &&
            Desk.Receipts.Last().Stars == 3 && Desk.Receipts.Last().Over == 16 &&
            Desk.Receipts.Last().Tip == FReception::ThankYouTip + 5 && Desk.Receipts.Last().Amount == 95 + FReception::ThankYouTip + 5,
            "A theme never forgives a star lost to the price, and its tip adds to the thank-you for an answered call");

        // Ben (quiet, wants a wake-up call) in the fishing room by the office, call ignored: noise is forgiven first.
        Decor.Buy(0, RoomTheme::Fishing, Desk);
        CleanAndInspect(Doors[3]);
        CHECK(Desk.Customer() == 1 && Desk.CheckIn(0, Doors[0]) && Desk.Raise(0) && Desk.EndDay() &&
            Decor.Collect(Desk, 0, Doors[0], &Thanks) && Thanks.Star && Desk.Receipts.Last().Stars == 4 && !Desk.Receipts.Last().Noisy &&
            Desk.Receipts.Last().Missed == GuestAsk::WakeUp, "With noise and a missed call, the theme forgives the noise and the call still costs its star");
        // Sam (quiet, wants a wake-up call) in the fishing room after it moves to the quiet end: the missed call is forgiven.
        Decor.Buy(2, RoomTheme::Fishing, Desk);
        CHECK(Desk.Customer() == 2 && Desk.CheckIn(1, Doors[1]) && Desk.Customer() == 3 && Desk.CheckIn(3, Doors[3]) && Desk.EndDay() &&
            Decor.Collect(Desk, 1, Doors[1]) && Decor.Collect(Desk, 3, Doors[3]), "Two guests come and go");
        CleanAndInspect(Doors[0]);
        CHECK(Desk.Customer() == 4 && Desk.CheckIn(0, Doors[0]) && Desk.Customer() == 5 && Desk.CheckIn(2, Doors[2]) && Desk.Raise(2) && Desk.EndDay() &&
            Decor.Collect(Desk, 0, Doors[0]) && Decor.Collect(Desk, 2, Doors[2], &Thanks) && Thanks.Theme == RoomTheme::Fishing && Thanks.Star &&
            Desk.Receipts.Last().Stars == 5 && Desk.Receipts.Last().Missed == GuestAsk::None,
            "With no noise to forgive, a loved theme forgives the call nobody answered");

        // Saving.
        FMotelSnapshot Saved;
        Saved.Desk = Desk;
        Saved.Themes = Decor;
        Saved.Desk.Books.Record(Saved.Desk.Day, ELedger::RoomPayment, 200);
        Saved.Themes.Buy(1, RoomTheme::Atomic, Saved.Desk);
        const FString Text = Saved.Write();
        FMotelSnapshot Loaded;
        CHECK(Loaded.Read(Text) && Loaded.Themes.In(1) == RoomTheme::Atomic && Loaded.Themes.In(0) == RoomTheme::Fishing &&
            Loaded.Themes.In(2) == RoomTheme::Fishing && Loaded.Themes.In(3) == RoomTheme::Flamingo && Loaded.Desk.Books.Cash == Saved.Desk.Books.Cash,
            "Each room's theme and the money paid for it survive a save");
        CHECK(Loaded.Desk.Receipts.Num() == Desk.Receipts.Num() && Loaded.Desk.Receipts[0].Tip == FReception::ThankYouTip + 5 &&
            Loaded.Desk.Receipts[0].Amount == 95 + FReception::ThankYouTip + 5 && Loaded.Desk.Receipts[0].Stars == 3,
            "A receipt with both tips loads as it was saved");
        FMotelSnapshot Old;
        CHECK(Old.Read(TEXT("version=1\nday=3\n")) && Old.Themes.Themed() == 0, "A save from before themes loads with plain rooms");
        FMotelSnapshot Odd;
        CHECK(Odd.Read(TEXT("version=1\nday=3\ntheme.0.kit=4\ntheme.1.kit=-7\ntheme.2.kit=99\ntheme.3.kit=2\n")) && Odd.Themes.In(0) == RoomTheme::None &&
            Odd.Themes.In(1) == RoomTheme::None && Odd.Themes.In(2) == RoomTheme::None && Odd.Themes.In(3) == RoomTheme::Parlor,
            "A damaged save can only give a room a real theme or none");
    }

    // The store page.
    {
        FSupplier Shop;
        Shop.ThemesPage = true;
        bool Tabs = Shop.Button({FSupplier::ThemesTabX, FSupplier::TabY}) == FSupplier::ThemesTab &&
            Shop.Button({FSupplier::MachinesTabX, FSupplier::TabY}) == FSupplier::MachinesTab &&
            FSupplier::ThemesTabX - FSupplier::MachinesTabX >= 2 * FSupplier::TabHalfWidth && FSupplier::ThemesTabX + FSupplier::TabHalfWidth <= 540;
        bool Buttons = true;
        for (int32 I = 0; I < 4; ++I)
            Buttons &= Shop.Button({FSupplier::PickLeft + I * FSupplier::PickStep, FSupplier::PickY}) == FSupplier::FirstThemeRoom + I;
        for (int32 T = 0; T < FRoomThemes::Count; ++T)
            Buttons &= Shop.Button({FSupplier::BuyX, FSupplier::ThemeTop + T * FSupplier::ThemeStep}) == FSupplier::FirstTheme + T;
        CHECK(Tabs, "The Themes tab sits beside Machines, inside the page, and each answers its own click");
        CHECK(Buttons && Shop.Button({FSupplier::BuyX, FSupplier::PickY}) == INDEX_NONE && Shop.Button({-400, FSupplier::ThemeTop}) == INDEX_NONE,
            "The Themes page has a button for each room and each theme, and nothing else");
        CHECK(FSupplier::PickStep >= 2 * FSupplier::PickHalfWidth && FSupplier::ThemeStep >= 2 * 26 &&
            FSupplier::PickY + FSupplier::PickHalfHeight < FSupplier::ThemeTop - 32 &&
            FSupplier::ThemeTop + (FRoomThemes::Count - 1) * FSupplier::ThemeStep + 32 <= 150,
            "Room buttons and theme rows don't overlap each other or the note under them");
        FSupplier Other;
        bool Elsewhere = true;
        for (int32 Page = 0; Page < 5; ++Page)
        {
            Other = FSupplier{};
            Other.UpgradesPage = Page == 1;
            Other.StaffPage = Page == 2;
            Other.RoomsPage = Page == 3;
            Other.MachinesPage = Page == 4;
            for (double X = -520; X <= 520; X += 10)
                for (double Y = -230; Y <= 250; Y += 6)
                {
                    const int32 B = Other.Button({X, Y});
                    Elsewhere &= B < FSupplier::FirstThemeRoom || B > FSupplier::FirstTheme + FRoomThemes::Count - 1;
                }
        }
        CHECK(Elsewhere, "No other store page has a theme button under the pointer");
        CHECK(FSupplier::ThemesTab > FSupplier::PriceUp && FSupplier::FirstThemeRoom == FSupplier::ThemesTab + 1 &&
            FSupplier::FirstTheme == FSupplier::FirstThemeRoom + 4, "Theme buttons use their own numbers after every older button");
    }

    // Sixty days with and without themes.
    {
        FReception Plain, Fancy;
        FRoomThemes None, Decor;
        int32 Thanked = 0, Forgiven = 0, Unused = 0;
        const bool PlainHonest = ThemedDays(Plain, None, 60, false, Unused, Unused);
        const bool FancyHonest = ThemedDays(Fancy, Decor, 60, true, Thanked, Forgiven);
        CHECK(PlainHonest && FancyHonest, "Over sixty days with themes, cash never drops below zero and every day's rows add up");
        CHECK(Unused == 0 && Decor.Themed() == 4 && Thanked >= 150 && Forgiven >= 10,
            "A motel that matches guests to themed rooms is thanked at most checkouts and wins stars back from noise");
        const int32 Spent = -Fancy.Books.Total(ELedger::Upgrades);
        const int32 Gain = Fancy.Books.Cash - Plain.Books.Cash;
        CHECK(Spent == 370 && Gain > 0 && Gain < 3 * Spent, "All four themes cost $370, earn it back within sixty days, and stay a modest extra");
        std::printf("        (60 days: plain $%d, themed $%d after $%d of themes; %d thanks, %d stars won back)\n",
            Plain.Books.Cash, Fancy.Books.Cash, Spent, Thanked, Forgiven);
    }

    // The decor itself: every kit present, nothing solid, nothing in the way of play.
    {
        struct FKeepOut { const char* What; double X0, X1, Y0, Y1, Z0, Z1; };
        // Room-relative boxes that must stay clear (see MotelSite.cpp, CleaningStations.cpp and Refurbish.cpp).
        static const FKeepOut Clear[] = {
            {"the bed and its covers", 252, 484, 226, 408, 0, 112},
            {"the doorway and the walk in", -40, 110, 35, 165, 4, 220},
            {"the vanity", 426, 496, 7, 130, 0, 226},
            {"the towel shelf", 270, 410, 7, 56, 80, 200},
            {"the nightstand and lamp", 418, 496, 130, 216, 0, 150},
            {"the bin", 122, 174, 386, 438, 0, 60},
            {"the inspection clipboard", 10, 32, 190, 240, 108, 180},
            {"the TV", 18, 32, 244, 396, 107, 197},
            {"a refurbished room's curtains and rail", 9, 17, 190, 430, 60, 226},
            {"a refurbished room's headboard and reading lights", 470, 496, 215, 419, 66, 160},
            {"a refurbished room's plant", 450, 482, 416, 448, 0, 96},
            {"the DELUXE plaque", -16, -10, 6, 28, 164, 180},
        };
        bool Whole = MotelThemes::Kits == FRoomThemes::Count && MotelThemes::PieceStart[0] == 0 && MotelThemes::SignStart[0] == 0 &&
            MotelThemes::PieceStart[MotelThemes::Kits] == int32(UE_ARRAY_COUNT(MotelThemes::Pieces)) &&
            MotelThemes::SignStart[MotelThemes::Kits] == int32(UE_ARRAY_COUNT(MotelThemes::Signs));
        bool Soft = true, Inside = true, OutOfTheWay = true, Plaques = true;
        const char* Blocked = nullptr;
        for (int32 T = 0; T < MotelThemes::Kits; ++T)
        {
            Whole &= MotelThemes::PieceStart[T + 1] - MotelThemes::PieceStart[T] >= 20 && MotelThemes::SignStart[T + 1] > MotelThemes::SignStart[T];
            bool Plaque = false;
            for (int32 K = MotelThemes::SignStart[T]; K < MotelThemes::SignStart[T + 1]; ++K) Plaque |= MotelThemes::Signs[K].X < 0;
            Plaques &= Plaque;
            for (int32 K = MotelThemes::PieceStart[T]; K < MotelThemes::PieceStart[T + 1]; ++K)
            {
                const MotelThemes::FPiece& P = MotelThemes::Pieces[K];
                Soft &= !P.Solid && P.Parent == 0 && P.Only == -1 && P.Shape <= MotelThemes::ShapeBall;
                // The box around a turned piece, from Unreal's rotation matrix (rows are the piece's own axes).
                const double Rad = 3.14159265358979 / 180;
                const double SP = std::sin(P.Pitch * Rad), CP = std::cos(P.Pitch * Rad), SY = std::sin(P.Yaw * Rad), CY = std::cos(P.Yaw * Rad);
                const double SR = std::sin(P.Roll * Rad), CR = std::cos(P.Roll * Rad);
                const double Axes[3][3] = {{CP * CY, CP * SY, SP}, {SR * SP * CY - CR * SY, SR * SP * SY + CR * CY, -SR * CP},
                    {-(CR * SP * CY + SR * SY), CY * SR - CR * SP * SY, CR * CP}};
                const double Half[3] = {P.SizeX / 2.0, P.SizeY / 2.0, P.SizeZ / 2.0};
                double Span[3] = {0, 0, 0};
                for (int32 Axis = 0; Axis < 3; ++Axis)
                    for (int32 Side = 0; Side < 3; ++Side) Span[Axis] += std::fabs(Axes[Side][Axis]) * Half[Side];
                const double HX = Span[0], HY = Span[1], HZ = Span[2];
                // Inside the room (front wall x 10 to back wall x 496, side walls y 7 and 453, floor to ceiling),
                // or the plaque on the walkway side of the front wall.
                const bool Outside = P.X < 0;
                Inside &= Outside ? (P.X - HX >= -16 && P.Y - HY >= 1 && P.Y + HY <= 34) :
                    (P.X - HX >= 9.9 && P.X + HX <= 496.1 && P.Y - HY >= 6.9 && P.Y + HY <= 453.1 && P.Z - HZ >= 1 && P.Z + HZ <= 282);
                for (const FKeepOut& Zone : Clear)
                    if (P.X + HX > Zone.X0 && P.X - HX < Zone.X1 && P.Y + HY > Zone.Y0 && P.Y - HY < Zone.Y1 && P.Z + HZ > Zone.Z0 && P.Z - HZ < Zone.Z1)
                    {
                        OutOfTheWay = false;
                        Blocked = Zone.What;
                    }
            }
        }
        if (Blocked) std::printf("        (a decor piece reaches into %s)\n", Blocked);
        CHECK(Whole, "The decor data has a kit of pieces and a sign for every theme");
        CHECK(Soft, "No decor piece has collision, so none can block the aim dot or a walk");
        CHECK(Inside && Plaques, "Every decor piece is inside its room, except a plaque by the door outside");
        CHECK(OutOfTheWay, "Decor keeps clear of the bed, doorway, cleaning spots, TV and everything a refurbished room adds");
    }
}
