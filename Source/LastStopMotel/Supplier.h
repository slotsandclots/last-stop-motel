#pragma once
#include "CoreMinimal.h"
#include "Upgrades.h"

// Online wholesale store on the front desk computer. Each product ships as one case of four units.
// A second page sells the one-time upgrades in Upgrades.h.
struct FSupplier
{
    static constexpr int32 Products = 3;
    static constexpr int32 MaxPerProduct = 4;
    // Each product may have this many boxes waiting, carried or on the way, so a product
    // that has run out can always be ordered. The delivery area has a spot for every box.
    static constexpr int32 MaxBoxes = Products * MaxPerProduct;
    static int32 Price(int32 I) { return I == 0 ? 20 : I == 1 ? 12 : 16; }
    static const TCHAR* Title(int32 I)
    {
        return I == 0 ? TEXT("Bed sheets") : I == 1 ? TEXT("Cleaner") : TEXT("Towels + soap");
    }
    static const TCHAR* Accent(int32 I) { return I == 0 ? TEXT("C26C3B") : I == 1 ? TEXT("278C9A") : TEXT("52826C"); }

    int32 Cart[Products] = {0, 0, 0};
    FString Note;
    // Which page of the website is showing: supplies, tools and upgrades, or staff.
    bool UpgradesPage = false;
    bool StaffPage = false;
    bool RoomsPage = false;
    int32 Total() const { return Cart[0] * Price(0) + Cart[1] * Price(1) + Cart[2] * Price(2); }
    int32 Boxes() const { return Cart[0] + Cart[1] + Cart[2]; }

    // Page layout, relative to the centre of the 1280 x 720 reference view.
    static constexpr double RowTop = -118;
    static constexpr double RowStep = 92;
    static constexpr double MinusX = -10;
    static constexpr double PlusX = 90;
    static constexpr double OrderX = 340;
    static constexpr double OrderY = 178;
    // Page tabs in the website's header bar.
    static constexpr double TabY = -261;
    static constexpr double SuppliesTabX = -150;
    static constexpr double UpgradesTabX = -5;
    static constexpr double StaffTabX = 140;
    static constexpr double RoomsTabX = 285;
    static constexpr double TabHalfWidth = 70;
    // Room rows on the Rooms page, closer together than upgrades so all four fit.
    static constexpr double RoomTop = -160;
    static constexpr double RoomStep = 84;
    // Upgrade rows and their Buy buttons.
    static constexpr double UpgradeTop = -150;
    static constexpr double UpgradeStep = 100;
    static constexpr double BuyX = 410;
    // Every page: 7 shows supplies, 8 shows upgrades, 12 shows staff, 14 shows rooms.
    // Supplies page: 0-2 remove one case, 3-5 add one case, 6 place order.
    // Upgrades page: 9 + n buys upgrade n. Staff page: 13 hires or lets go of the housekeeper.
    // Rooms page: 15 + n refurbishes room n.
    static constexpr int32 SuppliesTab = 7;
    static constexpr int32 UpgradesTab = 8;
    static constexpr int32 FirstUpgrade = 9;
    static constexpr int32 StaffTab = 12;
    static constexpr int32 StaffButton = 13;
    static constexpr int32 RoomsTab = 14;
    static constexpr int32 FirstRoom = 15;
    int32 Button(FVector2D Cursor) const
    {
        if (FMath::Abs(Cursor.Y - TabY) <= 22)
        {
            if (FMath::Abs(Cursor.X - SuppliesTabX) <= TabHalfWidth) return SuppliesTab;
            if (FMath::Abs(Cursor.X - UpgradesTabX) <= TabHalfWidth) return UpgradesTab;
            if (FMath::Abs(Cursor.X - StaffTabX) <= TabHalfWidth) return StaffTab;
            if (FMath::Abs(Cursor.X - RoomsTabX) <= TabHalfWidth) return RoomsTab;
        }
        if (RoomsPage)
        {
            for (int32 I = 0; I < 4; ++I)
                if (FMath::Abs(Cursor.X - BuyX) <= 90 && FMath::Abs(Cursor.Y - (RoomTop + I * RoomStep)) <= 26) return FirstRoom + I;
            return INDEX_NONE;
        }
        if (StaffPage)
            return FMath::Abs(Cursor.X - BuyX) <= 90 && FMath::Abs(Cursor.Y - UpgradeTop) <= 28 ? StaffButton : INDEX_NONE;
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
