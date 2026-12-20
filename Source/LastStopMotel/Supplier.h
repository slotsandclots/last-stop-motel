#pragma once
#include "CoreMinimal.h"

// Online wholesale store on the front desk computer. Each product ships as one case of four units.
// Below the products sits the motel's first upgrade: soundproofing for a room next to the office.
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
    int32 Total() const { return Cart[0] * Price(0) + Cart[1] * Price(1) + Cart[2] * Price(2); }
    int32 Boxes() const { return Cart[0] + Cart[1] + Cart[2]; }

    // Page layout, relative to the centre of the 1280 x 720 reference view.
    static constexpr double RowTop = -128;
    static constexpr double RowStep = 76;
    static constexpr double RowHeight = 66;
    static constexpr double MinusX = -10;
    static constexpr double PlusX = 90;
    static constexpr double OrderX = 340;
    static constexpr double OrderY = 178;
    // Two upgrade rows sit under the three products; their buttons cover the quantity column.
    static constexpr double UpgradeY = RowTop + 3 * RowStep;
    static constexpr double CartY = RowTop + 4 * RowStep;
    static constexpr double BuyX = 40;
    static const TCHAR* UpgradeAccent() { return TEXT("7B2E3A"); }
    static const TCHAR* CartAccent() { return TEXT("B88A2E"); }
    // 0-2 remove one case, 3-5 add one case, 6 place order, 7 buy soundproofing, 8 buy the cart.
    static int32 Button(FVector2D Cursor)
    {
        if (FMath::Abs(Cursor.X - OrderX) <= 170 && FMath::Abs(Cursor.Y - OrderY) <= 30) return 6;
        if (FMath::Abs(Cursor.X - BuyX) <= 62 && FMath::Abs(Cursor.Y - UpgradeY) <= 24) return 7;
        if (FMath::Abs(Cursor.X - BuyX) <= 62 && FMath::Abs(Cursor.Y - CartY) <= 24) return 8;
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
