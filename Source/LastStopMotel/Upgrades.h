#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Reception.h"

// Tools and services sold on the Upgrades page of the front desk computer. Each one is bought once,
// works as soon as it is paid for and lasts for the rest of the play session.
namespace Upgrade
{
    constexpr int32 Cloth = 0, Cart = 1, Express = 2;
}

struct FToolkit
{
    static constexpr int32 Count = 3;
    // The microfiber cloth wipes this many times wider than the old rag.
    static constexpr double ClothReach = 1.7;
    // Units of each product the bag holds once the cleaning cart is bought.
    static constexpr int32 CartCapacity = 4;
    // Express shipping takes this share of the normal delivery time.
    static constexpr float ExpressShare = 1.f / 3.f;

    static inline int32 Prices[Count] = {40, 120, 60};
    static int32 Price(int32 I) { return Prices[I == Upgrade::Cloth ? Upgrade::Cloth : I == Upgrade::Cart ? Upgrade::Cart : Upgrade::Express]; }
    static const TCHAR* Title(int32 I)
    {
        return I == Upgrade::Cloth ? TEXT("Microfiber cloth") : I == Upgrade::Cart ? TEXT("Cleaning cart") : TEXT("Express shipping");
    }
    // Two short lines for the store page: what it is, then what changes in play.
    static const TCHAR* Pitch(int32 I)
    {
        return I == Upgrade::Cloth ? TEXT("A wide, lint-free cloth for mirrors and counters.")
            : I == Upgrade::Cart ? TEXT("A rolling cart parked by the supply shelf.")
            : TEXT("Priority handling on every supply order.");
    }
    static const TCHAR* Effect(int32 I)
    {
        return I == Upgrade::Cloth ? TEXT("Wipes a wider path, so a vanity takes about half the strokes.")
            : I == Upgrade::Cart ? TEXT("Your bag holds 4 of each product instead of 2, enough for 4 rooms.")
            : TEXT("Boxes reach the lobby in about 20 seconds instead of a minute.");
    }
    // Shown on the store page after paying.
    static const TCHAR* Ready(int32 I)
    {
        return I == Upgrade::Cloth ? TEXT("The microfiber cloth is ready for your next vanity.")
            : I == Upgrade::Cart ? TEXT("The cart is by the supply shelf. Fill bag now packs 4 of each.")
            : TEXT("Your next orders arrive in about 20 seconds.");
    }
    static const TCHAR* Accent(int32 I) { return I == Upgrade::Cloth ? TEXT("5468D9") : I == Upgrade::Cart ? TEXT("D9A13B") : TEXT("C95B3C"); }

    uint8 Owned = 0;
    bool Has(int32 I) const { return I >= 0 && I < Count && (Owned & (1 << I)) != 0; }
    // Pays for an upgrade once through the desk, which keeps tonight's power and water money back.
    // Owned, unknown or unaffordable upgrades charge nothing and return false.
    bool Buy(int32 I, FReception& Desk)
    {
        if (I < 0 || I >= Count || Has(I)) return false;
        if (!Desk.Buy(ELedger::Upgrades, Price(I))) return false;
        Owned |= 1 << I;
        return true;
    }
    double WipeRadius(double Base) const { return Has(Upgrade::Cloth) ? Base * ClothReach : Base; }
    int32 BagCapacity() const { return Has(Upgrade::Cart) ? CartCapacity : FSupplyBag::BaseCapacity; }
    float DeliveryWait(float Normal) const { return Has(Upgrade::Express) ? Normal * ExpressShare : Normal; }
};
