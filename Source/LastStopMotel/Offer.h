#pragma once
#include "CoreMinimal.h"
#include "Reception.h"
#include "Regulars.h"
#include "Vip.h"

// The Match button at the desk: a rate for one stay, set to what the guest at the counter hopes to pay. The room's own
// rate, the one with - and + beside it, stays as it is for the next guest. It is what an owner gets by setting the rate
// by hand for every guest, in the desk's own $5 steps, so it saves the clicking and never earns a dollar more.
struct FDeskOffer
{
    // The highest $5 step that costs no star for its price, from the room's lowest rate to its top one, or 0 when there is
    // no guest to ask. A guest whose wish is about the price (Dot's book, Marge's prize money) is never asked for more
    // than the wish allows. When even the lowest rate is over their budget, it is the lowest. Extra is added to what they
    // hope to pay: the clerk's charm.
    static int32 Rate(const FReception& Desk, int32 Room, const FRegulars* Book, int32 Extra = 0)
    {
        const int32 Guest = Desk.Customer();
        if (!Desk.IsOpen(Room) || Guest == INDEX_NONE || Desk.Due() != INDEX_NONE) return 0;
        const int32 Least = Desk.Lowest(Room), Most = Desk.TopRate(Room) + (Desk.IsRefurbished(Room) ? FReception::RefurbBonus : 0);
        const int32 Over = FMath::Max(0, Desk.WillPayIn(Guest, Room) + Extra - Least);
        int32 Ask = FMath::Min(Most, Least + Over / FReception::RateStep * FReception::RateStep);
        const int32 Regular = Book ? FRegulars::Waiting(Desk) : INDEX_NONE, Vip = FVips::Waiting(Desk);
        const bool Penny = (Regular != INDEX_NONE && FRegulars::Wish(Regular) == EWish::SamePrice) || (Vip != INDEX_NONE && FVips::Card(Vip).Wish == EVipWish::Rate);
        while (Penny && Ask > Least && !((Regular == INDEX_NONE || Book->Grants(Desk, Regular, Room, Ask)) && FVips::Grants(Desk, Vip, Room, Ask)))
            Ask -= FReception::RateStep;
        return FMath::Max(Ask, Least);
    }
    // The rate on the button while a room is picked, or 0 when there is no button: the room's own rate already matches.
    static int32 Shown(const FReception& Desk, const FRegulars* Book)
    {
        if (Desk.Report || Desk.ConfirmMorning || !Desk.IsOpen(Desk.Selected)) return 0;
        const int32 Ask = Rate(Desk, Desk.Selected, Book);
        return Ask == Desk.Price(Desk.Selected) || Desk.TooDear(Desk.Selected, Ask) ? 0 : Ask;
    }
    static FString Label(const FReception& Desk, int32 Ask)
    {
        return FString::Printf(TEXT("%s  $%d"), Desk.Customer() != INDEX_NONE && Ask > Desk.WillPayIn(Desk.Customer(), Desk.Selected) ? TEXT("Lowest") : TEXT("Match"), Ask);
    }
};
