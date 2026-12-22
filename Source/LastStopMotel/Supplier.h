#pragma once
#include "CoreMinimal.h"
#include "Upgrades.h"
#include "Themes.h"

// Online wholesale store on the front desk computer. Each product ships as one case of four units.
// A second page sells the one-time upgrades in Upgrades.h.
struct FSupplier
{
    static constexpr int32 Products = 3;
    static constexpr int32 MaxPerProduct = 4;
    // Each product may have this many boxes waiting, carried or on the way, so a product
    // that has run out can always be ordered. The delivery area has a spot for every box.
    static constexpr int32 MaxBoxes = Products * MaxPerProduct;
    // Sheets, cleaner, towels. A room uses a quarter of each (FReception::RoomSupplies).
    static inline int32 CasePrices[Products] = {20, 12, 16};
    static int32 Price(int32 I) { return CasePrices[I == 0 ? 0 : I == 1 ? 1 : 2]; }
    // Item 3 is a case of cans and snacks for the vending machine (Machines.h), ordered on the Machines page.
    static const TCHAR* Title(int32 I)
    {
        return I == 0 ? TEXT("Bed sheets") : I == 1 ? TEXT("Cleaner") : I == 3 ? TEXT("Cans + snacks") : TEXT("Towels + soap");
    }
    static const TCHAR* Accent(int32 I) { return I == 0 ? TEXT("C26C3B") : I == 1 ? TEXT("278C9A") : I == 3 ? TEXT("B93F29") : TEXT("52826C"); }

    int32 Cart[Products] = {0, 0, 0};
    FString Note;
    // Which page of the website is showing: supplies, tools and upgrades, staff, rooms, machines or themes.
    bool UpgradesPage = false;
    bool StaffPage = false;
    bool RoomsPage = false;
    bool MachinesPage = false;
    bool ThemesPage = false;
    // Whether the Themes page is on its Suites sheet, and the suite whose button now says what it will charge
    // and pays on the next click, or INDEX_NONE. Any other click calls that off.
    bool SuitesPage = false;
    int32 SuiteAsked = INDEX_NONE;
    // Whether the Rooms page is on its Gold stars sheet, and the room whose button now says what it will charge, or
    // INDEX_NONE, the same way.
    bool StarsPage = false;
    int32 StarAsked = INDEX_NONE;
    // The Staff page's second sheet, for the stock runner.
    bool RunnerPage = false;
    // And its third, for the night auditor.
    bool AuditorPage = false;
    // The room the Themes page is dressing: 0 for Room 101.
    int32 ThemeRoom = 0;
    // How many rooms the Themes page offers: four, or six once the wing is open. Set when the computer opens.
    int32 ThemeRooms = 4;
    int32 Total() const { return Cart[0] * Price(0) + Cart[1] * Price(1) + Cart[2] * Price(2); }
    int32 Boxes() const { return Cart[0] + Cart[1] + Cart[2]; }

    // Page layout, relative to the centre of the 1280 x 720 reference view.
    static constexpr double RowTop = -118;
    static constexpr double RowStep = 92;
    static constexpr double MinusX = -10;
    static constexpr double PlusX = 90;
    static constexpr double OrderX = 340;
    static constexpr double OrderY = 178;
    // Page tabs in the website's header bar, between the store's name and the spending figure.
    static constexpr double TabY = -261;
    static constexpr double SuppliesTabX = -165;
    static constexpr double UpgradesTabX = -45;
    static constexpr double StaffTabX = 75;
    static constexpr double RoomsTabX = 195;
    static constexpr double MachinesTabX = 315;
    static constexpr double ThemesTabX = 435;
    static constexpr double TabHalfWidth = 56;
    // Themes page: a row of four room buttons, then one row per theme with its button on the right.
    static constexpr double PickY = -178;
    static constexpr double PickLeft = -300;
    static constexpr double PickStep = 160;
    static constexpr double PickHalfWidth = 75;
    static constexpr double PickHalfHeight = 20;
    // With the wing open the six room buttons sit closer together and a little narrower.
    static constexpr double WidePickStep = 132;
    static constexpr double WidePickHalfWidth = 62;
    static constexpr double PickX(int32 Room, int32 Shown) { return PickLeft + Room * (Shown > 4 ? WidePickStep : PickStep); }
    static constexpr double PickHalf(int32 Shown) { return Shown > 4 ? WidePickHalfWidth : PickHalfWidth; }
    static constexpr double ThemeTop = -112;
    static constexpr double ThemeStep = 74;
    // Room rows on the Rooms page, closer together than upgrades so all four fit.
    static constexpr double RoomTop = -160;
    static constexpr double RoomStep = 84;
    // Upgrade rows and their Buy buttons.
    static constexpr double UpgradeTop = -150;
    static constexpr double UpgradeStep = 100;
    static constexpr double BuyX = 410;
    // Machines page: the price row's - and + buttons either side of the price.
    static constexpr double PriceStep = 65;
    // Every page: 7 shows supplies, 8 shows upgrades, 12 shows staff, 14 shows rooms, 19 shows machines.
    // Supplies page: 0-2 remove one case, 3-5 add one case, 6 place order.
    // Upgrades page: 9 + n buys upgrade n. Staff page: 13 hires or lets go of the housekeeper and
    // 40 and 41 do the same for the front desk clerk and the handyman on the rows below.
    // Rooms page: 15 + n refurbishes room n.
    // Machines page: 20 buys the ice machine, 21 buys the vending machine or, once owned, orders a case
    // for it; 22 and 23 lower and raise the vending price.
    // 24 shows themes. Themes page: 25 + n picks room n, 29 + n puts theme n up in the picked room.
    static constexpr int32 SuppliesTab = 7;
    static constexpr int32 UpgradesTab = 8;
    static constexpr int32 FirstUpgrade = 9;
    static constexpr int32 StaffTab = 12;
    static constexpr int32 StaffButton = 13;
    static constexpr int32 RoomsTab = 14;
    static constexpr int32 FirstRoom = 15;
    static constexpr int32 MachinesTab = 19;
    static constexpr int32 FirstMachine = 20;
    static constexpr int32 PriceDown = 22;
    static constexpr int32 PriceUp = 23;
    static constexpr int32 ThemesTab = 24;
    static constexpr int32 FirstThemeRoom = 25;
    static constexpr int32 FirstTheme = 29;
    // The wing's two room buttons came later: 33 and 34 pick Rooms 105 and 106.
    static constexpr int32 FirstWingThemeRoom = 33;
    static constexpr int32 PickButton(int32 Room) { return Room < 4 ? FirstThemeRoom + Room : FirstWingThemeRoom + Room - 4; }
    // The room a Themes page room button picks, or INDEX_NONE for any other button.
    static constexpr int32 PickOf(int32 Button)
    {
        return Button >= FirstThemeRoom && Button < FirstThemeRoom + 4 ? Button - FirstThemeRoom :
            Button >= FirstWingThemeRoom && Button < FirstWingThemeRoom + 2 ? 4 + Button - FirstWingThemeRoom : INDEX_NONE;
    }
    // The front desk clerk's Hire button on the Staff page, clear of the Themes page's buttons.
    static constexpr int32 ClerkButton = 40;
    static constexpr int32 HandymanButton = 41;
    // Staff page: one row per job up to the handyman. The stock runner has a sheet of their own.
    static constexpr double StaffStep = 84;
    static constexpr double StaffRowY(int32 Rung) { return UpgradeTop + Rung * StaffStep; }
    static constexpr int32 StaffButtonOf(int32 Rung) { return Rung == Crew::Housekeeper ? StaffButton : Rung == Crew::Clerk ? ClerkButton : Rung == Crew::Handyman ? HandymanButton : Rung == Crew::Runner ? RunnerButton : AuditorButton; }
    // The Staff page's button to and from the stock runner's sheet, and that sheet's own buttons: hire or let
    // go on the first row, and automatic orders on or off on the second.
    static constexpr int32 RunnerTab = 50;
    static constexpr int32 RunnerButton = 51;
    static constexpr int32 RunnerOrders = 52;
    // The night auditor's sheet comes after the runner's: the same button at the top turns from one to the next. It has
    // a button to hire or let go and one to keep a room back.
    static constexpr int32 AuditorButton = 53;
    static constexpr int32 AuditorHold = 54;
    void NextStaffSheet()
    {
        const bool Auditor = RunnerPage;
        RunnerPage = !RunnerPage && !AuditorPage;
        AuditorPage = Auditor;
    }
    static constexpr double RunnerTabX = 160;
    static constexpr double RunnerTabY = -215;
    static constexpr double RunnerTabHalfWidth = 110;
    static constexpr double RunnerTabHalfHeight = 15;
    // The Themes page's button to and from the Suites sheet, in the same place as the Staff page's, and that
    // sheet's rows: 71 + n builds suite n in the picked room, or moves it there.
    static constexpr int32 SuitesTab = 70;
    static constexpr int32 FirstSuite = 71;
    static constexpr double SuiteTop = -108;
    static constexpr double SuiteStep = 84;
    // The Rooms page's button to and from the Gold stars sheet, in the same place again, and that sheet's six rows:
    // 81 + n gives room n its gold star.
    static constexpr int32 StarsTab = 80;
    static constexpr int32 FirstStar = 81;
    static constexpr double StarTop = -168;
    static constexpr double StarStep = 56;
    static constexpr double StarHalf = 22;
    int32 Button(FVector2D Cursor) const
    {
        if (FMath::Abs(Cursor.Y - TabY) <= 22)
        {
            if (FMath::Abs(Cursor.X - SuppliesTabX) <= TabHalfWidth) return SuppliesTab;
            if (FMath::Abs(Cursor.X - UpgradesTabX) <= TabHalfWidth) return UpgradesTab;
            if (FMath::Abs(Cursor.X - StaffTabX) <= TabHalfWidth) return StaffTab;
            if (FMath::Abs(Cursor.X - RoomsTabX) <= TabHalfWidth) return RoomsTab;
            if (FMath::Abs(Cursor.X - MachinesTabX) <= TabHalfWidth) return MachinesTab;
            if (FMath::Abs(Cursor.X - ThemesTabX) <= TabHalfWidth) return ThemesTab;
        }
        if (ThemesPage)
        {
            for (int32 I = 0; I < ThemeRooms && I < 6; ++I)
                if (FMath::Abs(Cursor.X - PickX(I, ThemeRooms)) <= PickHalf(ThemeRooms) && FMath::Abs(Cursor.Y - PickY) <= PickHalfHeight)
                    return PickButton(I);
            if (FMath::Abs(Cursor.X - RunnerTabX) <= RunnerTabHalfWidth && FMath::Abs(Cursor.Y - RunnerTabY) <= RunnerTabHalfHeight) return SuitesTab;
            if (SuitesPage)
            {
                for (int32 I = 0; I < Suite::Count; ++I)
                    if (FMath::Abs(Cursor.X - BuyX) <= 90 && FMath::Abs(Cursor.Y - (SuiteTop + I * SuiteStep)) <= 26) return FirstSuite + I;
                return INDEX_NONE;
            }
            for (int32 I = 0; I < FRoomThemes::Count; ++I)
                if (FMath::Abs(Cursor.X - BuyX) <= 90 && FMath::Abs(Cursor.Y - (ThemeTop + I * ThemeStep)) <= 26) return FirstTheme + I;
            return INDEX_NONE;
        }
        if (MachinesPage)
        {
            for (int32 I = 0; I < 2; ++I)
                if (FMath::Abs(Cursor.X - BuyX) <= 90 && FMath::Abs(Cursor.Y - (UpgradeTop + I * UpgradeStep)) <= 28)
                    return FirstMachine + I;
            if (FMath::Abs(Cursor.Y - (UpgradeTop + 2 * UpgradeStep)) <= 22)
            {
                if (FMath::Abs(Cursor.X - (BuyX - PriceStep)) <= 22) return PriceDown;
                if (FMath::Abs(Cursor.X - (BuyX + PriceStep)) <= 22) return PriceUp;
            }
            return INDEX_NONE;
        }
        if (RoomsPage)
        {
            if (FMath::Abs(Cursor.X - RunnerTabX) <= RunnerTabHalfWidth && FMath::Abs(Cursor.Y - RunnerTabY) <= RunnerTabHalfHeight) return StarsTab;
            if (StarsPage)
            {
                for (int32 I = 0; I < FReception::MaxRooms; ++I)
                    if (FMath::Abs(Cursor.X - BuyX) <= 90 && FMath::Abs(Cursor.Y - (StarTop + I * StarStep)) <= StarHalf) return FirstStar + I;
                return INDEX_NONE;
            }
            for (int32 I = 0; I < 4; ++I)
                if (FMath::Abs(Cursor.X - BuyX) <= 90 && FMath::Abs(Cursor.Y - (RoomTop + I * RoomStep)) <= 26) return FirstRoom + I;
            return INDEX_NONE;
        }
        if (StaffPage)
        {
            if (FMath::Abs(Cursor.X - RunnerTabX) <= RunnerTabHalfWidth && FMath::Abs(Cursor.Y - RunnerTabY) <= RunnerTabHalfHeight) return RunnerTab;
            if (AuditorPage)
            {
                if (FMath::Abs(Cursor.X - BuyX) > 90) return INDEX_NONE;
                if (FMath::Abs(Cursor.Y - UpgradeTop) <= 28) return AuditorButton;
                return FMath::Abs(Cursor.Y - (UpgradeTop + UpgradeStep)) <= 28 ? AuditorHold : INDEX_NONE;
            }
            if (RunnerPage)
            {
                if (FMath::Abs(Cursor.X - BuyX) > 90) return INDEX_NONE;
                if (FMath::Abs(Cursor.Y - UpgradeTop) <= 28) return RunnerButton;
                return FMath::Abs(Cursor.Y - (UpgradeTop + UpgradeStep)) <= 28 ? RunnerOrders : INDEX_NONE;
            }
            if (FMath::Abs(Cursor.X - BuyX) > 90) return INDEX_NONE;
            for (int32 I = 0; I <= Crew::Handyman; ++I)
                if (FMath::Abs(Cursor.Y - StaffRowY(I)) <= 26) return StaffButtonOf(I);
            return INDEX_NONE;
        }
        if (UpgradesPage)
        {
            for (int32 I = 0; I < FToolkit::Count; ++I)
                if (FMath::Abs(Cursor.X - BuyX) <= 90 && FMath::Abs(Cursor.Y - (UpgradeTop + I * UpgradeStep)) <= 28)
                    return FirstUpgrade + I;
            return INDEX_NONE;
        }
        if (FMath::Abs(Cursor.X - OrderX) <= 170 && FMath::Abs(Cursor.Y - OrderY) <= 30) return 6;
        for (int32 I = 0; I < Products; ++I)
        {
            if (FMath::Abs(Cursor.Y - (RowTop + I * RowStep)) > 22) continue;
            if (FMath::Abs(Cursor.X - MinusX) <= 22) return I;
            if (FMath::Abs(Cursor.X - PlusX) <= 22) return 3 + I;
        }
        return INDEX_NONE;
    }
};

struct FShipment
{
    TArray<int32> Items;
    double Arrives = 0;
};

struct FParcel
{
    int32 Item = INDEX_NONE;
    FVector Spot = FVector::ZeroVector;
    float Yaw = 0;
};
