#pragma once
#include "CoreMinimal.h"
#include "Ledger.h"
#include "Reception.h"
#include "Machines.h"
#include "Repairs.h"

// Surprise undercover critics (blueprint section 6, feature 5). Once the motel is doing well, about every
// 7 to 10 days one of the day's ordinary walk-ins is secretly writing a column. They look, pay and complain
// like anyone else, so nobody is replaced and nothing announces them: the only tell is what they are carrying,
// on the guest card. They mark a stay down for everything a guest does, and also for things the owner left
// broken or empty. The review counts twice in the motel rating (FReception::Rating), so the worst stay takes
// one star off a 5.0 motel, and a stay with nothing to mark down has guests hoping to pay more for a few days.
// Only what the owner knew about and could pay for is ever marked down, and a motel knocked below ComeRating
// is left alone until it has recovered, so one bad column never brings the next.
struct FCritics
{
    // A new motel already counts as 4.0 stars, so the rating alone is not enough: the motel also needs a
    // level and some days behind it.
    static constexpr int32 FirstDay = 10;
    static constexpr int32 ComeLevel = 2;
    static constexpr int32 ComeRating = 42;
    // Days from one critic's check-in until the next may come: MinGap, or up to GapSpread - 1 more.
    static constexpr int32 MinGap = 7;
    static constexpr int32 GapSpread = 4;
    // The most stars lost for things left broken, however many there are, and for an empty drinks machine.
    static constexpr int32 BrokenStars = 1;
    static constexpr int32 EmptyStars = 1;

    // The first day the next critic may come.
    int32 Next = FirstDay;
    // Which of today's ordinary walk-ins is the critic (0 is the first), or INDEX_NONE for none today.
    int32 Pick = INDEX_NONE;
    // Ordinary walk-ins checked in so far today.
    int32 Served = 0;
    // The room the critic is staying in, or INDEX_NONE, and what they have noted so far (CriticNote bits).
    int32 Room = INDEX_NONE;
    uint8 Notes = 0;
    // What was already broken when last night closed, one bit for each Fault: the owner has had a whole day
    // to mend it.
    uint16 Old = 0;

    static bool Ordinary(int32 Visitor) { return Visitor >= 0 && Visitor < FReception::Count; }
    // Whether the motel is doing well enough for a critic to bother.
    static bool Ready(const FReception& Desk)
    {
        return Desk.Day >= FirstDay && Desk.Level() >= ComeLevel && Desk.Rating() >= ComeRating;
    }
    // Runs when a night closes, once the new day has begun. Who it is depends only on the day and what is
    // saved, so loading gives the same visitor. A critic nobody checked in yesterday tries again today.
    void Morning(const FReception& Desk)
    {
        Served = 0;
        Pick = INDEX_NONE;
        if (Desk.Day < Next || !Ready(Desk)) return;
        // One of the first walk-ins, so a regular, a slow road or a dropped rating rarely crowds them out.
        Pick = Dice(Desk.Day, FMath::Max(1, Desk.Arrivals() - 2));
    }
    // Whether the guest at the counter is the critic.
    bool Waiting(const FReception& Desk) const
    {
        return Pick != INDEX_NONE && Served == Pick && Desk.Due() == INDEX_NONE && Ordinary(Desk.Customer());
    }
    // Call right after any check-in, whoever did it. A tap can't be mended around a guest, so a dripping one
    // is noted here, and only when it dripped all of yesterday too and the parts could be paid for. A rate over
    // their budget is let pass when it is the lowest the motel can charge for any room. DarkLamp says the room's
    // lamp has had a blown bulb since an earlier day (Bulbs.h); a new one never waits for money.
    void Seat(FReception& Desk, int32 InRoom, const FRepairs& Repairs, bool DarkLamp = false)
    {
        if (!Desk.IsOpen(InRoom) || !Ordinary(Desk.Stays[InRoom].Visitor)) return;
        if (Pick != INDEX_NONE && Served == Pick)
        {
            Room = InRoom;
            Notes = 0;
            Pick = INDEX_NONE;
            Next = Desk.Day + MinGap + Dice(Desk.Day + 7, GapSpread);
            FStay& Stay = Desk.Stays[InRoom];
            if (Stay.Rate > Stay.Budget && Stay.Rate <= Desk.Cheapest()) Stay.Budget = Stay.Rate;
            const int32 Tap = FRepairs::TapOf(InRoom);
            int32 Cash = Desk.Spendable();
            if (((Old >> Tap) & 1) && CouldMend(Repairs, Tap, Cash)) Notes |= CriticNote::Tap;
            if (DarkLamp) Notes |= CriticNote::Lamp;
        }
        ++Served;
    }
    // Call as the night closes, before the machines sell and any bill is paid. The critic notes the sign and
    // the machines, as long as the owner could still have put them right today.
    void Dusk(const FReception& Desk, const FRepairs& Repairs, const FVending& Machines)
    {
        Old = Repairs.Broken;
        if (!Staying(Desk) || Desk.Stays[Room].Night != Desk.Day) return;
        int32 Cash = Desk.Spendable();
        if (CouldMend(Repairs, Fault::Sign, Cash)) Notes |= CriticNote::Sign;
        if (CouldMend(Repairs, Fault::DrinksMachine, Cash)) Notes |= CriticNote::Drinks;
        if (CouldMend(Repairs, Fault::IceMachine, Cash)) Notes |= CriticNote::Ice;
        // A motel without a drinks machine is never marked down for it, and one out of order isn't also empty.
        if (Machines.Runs(Machine::Vending) && !Machines.Stock && Cash >= FVending::CasePrice) Notes |= CriticNote::Empty;
    }
    // Call once, right after a room's bill is collected and any theme has had its thanks. Does nothing unless
    // that was the critic's room. Returns the notice that gives them away.
    FString Review(FReception& Desk, int32 FromRoom)
    {
        if (Room == INDEX_NONE || FromRoom != Room || Desk.Receipts.IsEmpty()) return {};
        FReceipt& Bill = Desk.Receipts.Last();
        Room = INDEX_NONE;
        if (Bill.Room != FromRoom || !Ordinary(Bill.Visitor)) return {};
        Bill.Critic = uint8(CriticNote::Seen | Notes);
        Bill.Stars = FMath::Max(1, Bill.Stars - StarsOff(Notes));
        Notes = 0;
        return FString::Printf(TEXT("%s shuts a tiny notebook. An undercover critic! Column tomorrow."), FReception::Profile(Bill.Visitor).Name);
    }
    static int32 StarsOff(uint8 Noted)
    {
        const uint8 Broken = CriticNote::Sign | CriticNote::Drinks | CriticNote::Ice | CriticNote::Tap | CriticNote::Lamp;
        return ((Noted & Broken) ? BrokenStars : 0) + ((Noted & CriticNote::Empty) ? EmptyStars : 0);
    }
    bool Staying(const FReception& Desk) const { return Desk.IsOpen(Room) && Ordinary(Desk.Stays[Room].Visitor); }

    // The tell: one small line on every ordinary walk-in's card, once critics can turn up at all. A critic is
    // always carrying something for measuring or taking notes. Anyone else is carrying anything else.
    FString Carrying(const FReception& Desk) const
    {
        if (Desk.Level() < ComeLevel || Desk.Due() != INDEX_NONE || !Ordinary(Desk.Customer())) return {};
        static const TCHAR* Tools[] = {
            TEXT("a very small notebook"),
            TEXT("one white glove, for surfaces"),
            TEXT("a pocket tape measure"),
            TEXT("a spirit level, \"for fun\""),
            TEXT("a thermometer, \"for soup\""),
            TEXT("a pen that keeps clicking"),
        };
        static const TCHAR* Things[] = {
            TEXT("a road atlas, folded wrong"),
            TEXT("half a sandwich"),
            TEXT("a cactus in a cup"),
            TEXT("two pairs of sunglasses"),
            TEXT("a cooler with a goose sticker"),
            TEXT("a jar of quarters"),
            TEXT("a kite, in pieces"),
            TEXT("someone else's umbrella"),
            TEXT("a map to a different motel"),
        };
        const int32 Roll = Desk.Day * 8 + Served;
        return FString::Printf(TEXT("Carrying %s"), Waiting(Desk) ? Tools[Dice(Roll, int32(UE_ARRAY_COUNT(Tools)))] :
            Things[Dice(Roll, int32(UE_ARRAY_COUNT(Things)))]);
    }

    // The latest critic's review as a place in the desk's receipts, or INDEX_NONE before the first.
    static int32 LastVisit(const FReception& Desk)
    {
        for (int32 I = Desk.Receipts.Num() - 1; I >= 0; --I)
            if (Desk.Receipts[I].Critic) return I;
        return INDEX_NONE;
    }
    // The review whose column is printed with the summary of the day that just closed, or INDEX_NONE. The critic
    // checked out during that day, the day after their night.
    static int32 Column(const FReception& Desk, int32 Closed)
    {
        const int32 I = Closed > 0 ? LastVisit(Desk) : INDEX_NONE;
        return I != INDEX_NONE && Desk.Receipts[I].Night + 1 == Closed ? I : INDEX_NONE;
    }
    static const TCHAR* Headline(const FReceipt& Bill)
    {
        static const TCHAR* Lines[Moods][Takes] = {
            {TEXT("I CAME TO COMPLAIN AND COULD NOT"), TEXT("A ROADSIDE GEM, AND I CHECKED")},
            {TEXT("PLEASANT, WITH A FOOTNOTE"), TEXT("GOOD NIGHT, SMALL GRUMBLE")},
            {TEXT("FINE, IF YOU SQUINT"), TEXT("SOME GRUMBLES AND A MINT")},
            {TEXT("I HAVE SLEPT IN BETTER BUS STOPS"), TEXT("LAST STOP? I CERTAINLY HOPE SO")},
        };
        return Lines[Mood(Bill)][Dice(Bill.Night, Takes)];
    }
    static const TCHAR* Verdict(const FReceipt& Bill)
    {
        static const TCHAR* Lines[Moods][Takes] = {
            {TEXT("I have nothing to write. This is a disaster for me."), TEXT("I measured the pillows. The pillows were correct.")},
            {TEXT("I would stay again, and I would check again."), TEXT("It is written down. Twice, in case I lose one.")},
            {TEXT("I squinted. It was mostly fine."), TEXT("The mint was mine. I brought it from home.")},
            {TEXT("The bus stop did not send me a bill."), TEXT("My notebook is full. I had to start on the napkins.")},
        };
        return Lines[Mood(Bill)][Dice(Bill.Night, Takes)];
    }
    // Everything the critic marked down, a few to a line. One cheerful line when there was nothing.
    static TArray<FString> Complaints(const FReceipt& Bill)
    {
        TArray<FString> Out;
        auto Say = [&Out](const FString& What)
        {
            if (Out.IsEmpty() || Out.Last().Len() + What.Len() > 44) Out.Add(What);
            else Out.Last() += FString(TEXT(", ")) + What;
        };
        if (Bill.Noisy) Say(TEXT("Wanted a quiet room"));
        if (Bill.Over > 0) Say(FString::Printf(TEXT("$%d over budget"), Bill.Over));
        if (Bill.Missed != GuestAsk::None) Say(FString::Printf(TEXT("Never got %s"), FReception::AskText(Bill.Missed)));
        for (int32 Bit = CriticNote::Sign; Bit < CriticNote::All; Bit <<= 1)
            if (Bill.Critic & Bit) Say(FReception::CriticText(Bit));
        if (Out.IsEmpty()) Out.Add(TEXT("Nothing to complain about"));
        return Out;
    }
    // What the column does for the motel.
    static FString Effect(const FReceipt& Bill)
    {
        if (!FReception::Glowing(Bill)) return FString(TEXT("A critic's stars count as two reviews in your rating."));
        return FString::Printf(TEXT("Counts as two reviews. Guests hope to pay $%d more through day %d."), FReception::ColumnPay, FReception::ColumnUntil(Bill.Night));
    }

    // Saving. TSave is FSaveText (SaveState.h); a template so this header doesn't need that one. The finished
    // visits are in the receipts.
    template <typename TSave> void Write(TSave& S) const
    {
        S.Set(TEXT("critic.next"), Next);
        S.Set(TEXT("critic.pick"), Pick);
        S.Set(TEXT("critic.served"), Served);
        S.Set(TEXT("critic.room"), Room);
        S.Set(TEXT("critic.notes"), Notes);
        S.Set(TEXT("critic.old"), Old);
    }
    // Desk must already hold the loaded day and stays. A save from before critics loads as a motel none has
    // visited yet.
    template <typename TSave> void Read(const TSave& S, const FReception& Desk)
    {
        *this = FCritics{};
        // Never further off than a check-in today could have put it.
        Next = S.Get(TEXT("critic.next"), FirstDay, 0, FMath::Max(FirstDay, Desk.Day + MinGap + GapSpread - 1));
        Pick = S.Get(TEXT("critic.pick"), INDEX_NONE, INDEX_NONE, FReception::MaxRooms - 1);
        Served = S.Get(TEXT("critic.served"), 0, 0, FReception::MaxRooms);
        Room = S.Get(TEXT("critic.room"), INDEX_NONE, INDEX_NONE, FReception::MaxRooms - 1);
        if (!Staying(Desk)) Room = INDEX_NONE;
        else Notes = uint8(S.Get(TEXT("critic.notes"), 0, 0, CriticNote::All) & ~CriticNote::Seen);
        Old = uint16(S.Get(TEXT("critic.old"), 0, 0, (1 << Fault::Count) - 1));
    }

private:
    static constexpr int32 Moods = 4, Takes = 2;
    // Glowing, good, mixed or poor. A star given back later never turns a list of complaints into a glowing column.
    static int32 Mood(const FReceipt& Bill) { return FReception::Glowing(Bill) ? 0 : Bill.Stars >= 4 ? 1 : Bill.Stars == 3 ? 2 : 3; }
    // Broken, and the owner either has the parts already or could buy them out of what is left of Cash.
    static bool CouldMend(const FRepairs& Repairs, int32 Thing, int32& Cash)
    {
        if (!Repairs.IsBroken(Thing)) return false;
        if (Repairs.NextStep(Thing) > 0) return true;
        if (FRepairs::Parts(Thing) > Cash) return false;
        Cash -= FRepairs::Parts(Thing);
        return true;
    }
    // A number from 0 to Range - 1 that depends only on Seed.
    static int32 Dice(int32 Seed, int32 Range)
    {
        uint32 X = uint32(Seed) * 2654435761u + 0x3C6EF372u;
        X ^= X >> 15;
        X *= 0x85EBCA6Bu;
        X ^= X >> 13;
        return int32((X >> 8) % uint32(FMath::Max(1, Range)));
    }
};
