#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Reception.h"
#include "Upgrades.h"
#include "Staff.h"
#include "Clerk.h"
#include "Repairs.h"
#include "Bulbs.h"
#include "Critics.h"
#include "Handyman.h"
#include "Machines.h"
#include "Finds.h"
#include "Regulars.h"
#include "Themes.h"
#include "Vip.h"
#include "HallOfFame.h"
#include "GoldStars.h"
#include "Pool.h"
#include "Fame.h"
#include "StockRunner.h"
#include "Events.h"
#include "Breakfast.h"
#include "NightDesk.h"

// A saved game as plain "key=value" lines, one whole number per key. Keys that a build doesn't know are
// ignored and missing keys fall back to defaults, so saves from older or newer builds still load.
struct FSaveText
{
    TArray<FString> Keys;
    TArray<int32> Values;
    void Set(const FString& Key, int32 Value)
    {
        Keys.Add(Key);
        Values.Add(Value);
    }
    bool Has(const FString& Key) const
    {
        for (const FString& K : Keys)
            if (K == Key) return true;
        return false;
    }
    int32 Get(const FString& Key, int32 Default) const
    {
        for (int32 I = Keys.Num() - 1; I >= 0; --I)
            if (Keys[I] == Key) return Values[I];
        return Default;
    }
    // Reads a whole number and clamps it into [Low, High].
    int32 Get(const FString& Key, int32 Default, int32 Low, int32 High) const
    {
        return FMath::Clamp(Get(Key, Default), Low, High);
    }
    FString ToText() const
    {
        FString Text;
        for (int32 I = 0; I < Keys.Num(); ++I) Text += FString::Printf(TEXT("%s=%d\n"), *Keys[I], Values[I]);
        return Text;
    }
    // Skips any line that isn't a key, an equals sign and a whole number.
    static FSaveText Parse(const FString& Text)
    {
        FSaveText Out;
        FString Key;
        int64 Number = 0;
        int32 Sign = 1, Digits = 0;
        bool InValue = false, Bad = false;
        auto Finish = [&]()
        {
            if (InValue && !Bad && Digits > 0 && Digits <= 9 && !Key.IsEmpty()) Out.Set(Key, int32(Sign * Number));
            Key.Empty();
            Number = 0;
            Sign = 1;
            Digits = 0;
            InValue = Bad = false;
        };
        for (int32 I = 0; I < Text.Len(); ++I)
        {
            const TCHAR C = Text[I];
            if (C == TEXT('\n') || C == TEXT('\r')) { Finish(); continue; }
            if (!InValue)
            {
                if (C == TEXT('=')) InValue = true;
                else if (C > TEXT(' ')) Key.AppendChar(C);
                continue;
            }
            if (C == TEXT('-') && Digits == 0 && Sign == 1) Sign = -1;
            else if (C >= TEXT('0') && C <= TEXT('9')) { Number = Number * 10 + (C - TEXT('0')); ++Digits; }
            else if (C != TEXT(' ')) Bad = true;
        }
        Finish();
        return Out;
    }
};

// Everything about the motel that lasts between play sessions. Things in motion (a guest on the path,
// the housekeeper mid-walk, a half-wiped mirror) are not kept: guests stay in their rooms, the housekeeper
// starts again from the lobby and a chore that was not finished has to be done again.
struct FMotelSnapshot
{
    static constexpr int32 Version = 1;
    // A box waiting outside the lobby, where the owner left it.
    struct FBoxSpot
    {
        int32 Item = INDEX_NONE;
        int32 X = 0, Y = 0, Yaw = 0, Z = 0;
    };
    FReception Desk;
    FRoomTurnover Rooms[FReception::MaxRooms];
    FSupplyBag Bag;
    FSupplyStock Stock;
    FToolkit Tools;
    FVending Vending;
    bool HasKey = false;
    bool Hired = false;
    int32 Turned = 0;
    int32 OwnerInspections = 0;
    // The front desk clerk is on staff when the desk's books say so. These keep their day going: whether
    // today is a sleepy one, whether the nap has happened, and where their dice left off.
    bool ClerkSleepy = false;
    bool ClerkNapped = false;
    int32 ClerkDays = 0;
    int32 ClerkSlot = 0;
    uint32 ClerkSeed = FDeskClerk{}.Seed;
    // The stock runner's day, dice and order switch, the same way. Whether they are hired is in the desk's
    // books, and a box in their hands is among Boxes at the spot it was picked up from.
    FStockRunner Runner;
    // What is broken around the motel, and where the breakdown dice left off.
    FRepairs Repairs;
    // The undercover critic: when the next may come, and a visit in progress.
    FCritics Critics;
    // Which lamps have a blown bulb, and since when (Bulbs.h).
    FLampBulbs Bulbs;
    // The handyman is on staff when the desk's books say so. Kept: what they have mended and improved, and
    // where their dice left off. They start again from the drinks corner.
    FHandyman Handyman;
    TArray<FBoxSpot> Boxes;
    // Boxes still on the way, each with whole seconds until it arrives.
    TArray<int32> ShipItems;
    TArray<int32> ShipSeconds;
    // Things guests left behind: still in a room, in the lost and found box, on display, sold or returned.
    FLostAndFound Finds;
    // Regulars and what they remember of earlier stays.
    FRegulars Regulars;
    // VIP guests: who has stayed and when the next may come.
    FVips Vips;
    // Signed photos on the lobby wall.
    FHallOfFame Hall;
    // The decor theme each room wears.
    FRoomThemes Themes;
    // Which rooms are finished with a gold star (GoldStars.h).
    FGoldStars Gold;
    // The swimming pool: its stages, its leaves and who swam (Pool.h).
    FSwimPool Pool;
    // The day the motel reached five stars, if it has, and which events have gone well (Fame.h).
    FFame Fame;
    // The weekend event on offer or booked, and when the next may come (Events.h).
    FMotelEvents Events;
    // The breakfast counter, its sign, and who has had breakfast this morning (Breakfast.h).
    FBreakfast Breakfast;
    // The night log, and the last night settled (NightDesk.h). Whether the auditor is hired is in the desk's books.
    FNightDesk Night;
    // The debug menu's marks: whether one of its shortcuts was ever used on this motel, and whether it ever ran with
    // the levels moved. Either way what the motel owns stays on loading, though its reviews may not account for it.
    bool DebugUsed = false;
    bool DebugLevels = false;

    FString Write() const
    {
        FSaveText S;
        auto Key = [](const TCHAR* Group, int32 I, const TCHAR* Field) { return FString::Printf(TEXT("%s.%d.%s"), Group, I, Field); };
        S.Set(TEXT("version"), Version);
        S.Set(TEXT("day"), Desk.Day);
        S.Set(TEXT("next"), Desk.Next);
        S.Set(TEXT("payroll"), Desk.Payroll);
        S.Set(TEXT("wagesdue"), Desk.WagesDue);
        S.Set(TEXT("owedpower"), Desk.OwedPower);
        S.Set(TEXT("owedwages"), Desk.OwedWages);
        S.Set(TEXT("staffrooms"), Desk.StaffRooms);
        S.Set(TEXT("staffroomsclosed"), Desk.StaffRoomsClosed);
        S.Set(TEXT("crew"), Desk.OnBooks);
        S.Set(TEXT("worked"), Desk.Worked);
        S.Set(TEXT("backpay"), Desk.BackPay);
        S.Set(TEXT("deskserved"), Desk.DeskServed);
        S.Set(TEXT("deskservedclosed"), Desk.DeskServedClosed);
        S.Set(TEXT("clerk.sleepy"), ClerkSleepy);
        S.Set(TEXT("clerk.napped"), ClerkNapped);
        S.Set(TEXT("clerk.days"), ClerkDays);
        S.Set(TEXT("clerk.slot"), ClerkSlot);
        S.Set(TEXT("clerk.seed.hi"), int32(ClerkSeed >> 16));
        S.Set(TEXT("clerk.seed.lo"), int32(ClerkSeed & 0xFFFF));
        S.Set(TEXT("handyman.backpay"), Desk.HandymanBackPay);
        S.Set(TEXT("handyman.today"), Desk.StaffMends);
        S.Set(TEXT("handyman.closed"), Desk.StaffMendsClosed);
        S.Set(TEXT("handyman.mends"), Handyman.Mends);
        S.Set(TEXT("handyman.slot"), Handyman.Slot);
        S.Set(TEXT("handyman.improved"), Handyman.Improved);
        S.Set(TEXT("handyman.seed.hi"), int32(Handyman.Seed >> 16));
        S.Set(TEXT("handyman.seed.lo"), int32(Handyman.Seed & 0xFFFF));
        S.Set(TEXT("runner.backpay"), Desk.RunnerBackPay);
        S.Set(TEXT("auditor.backpay"), Desk.AuditorBackPay);
        S.Set(TEXT("runner.boxes"), Desk.BoxesRun);
        S.Set(TEXT("runner.boxesclosed"), Desk.BoxesRunClosed);
        S.Set(TEXT("runner.orders"), Runner.Orders);
        S.Set(TEXT("runner.moved"), Runner.Moved);
        S.Set(TEXT("runner.lapday"), Runner.LapDay);
        S.Set(TEXT("runner.lapped"), Runner.Lapped);
        S.Set(TEXT("runner.days"), Runner.Days);
        S.Set(TEXT("runner.slot"), Runner.Slot);
        S.Set(TEXT("runner.seed.hi"), int32(Runner.Seed >> 16));
        S.Set(TEXT("runner.seed.lo"), int32(Runner.Seed & 0xFFFF));
        S.Set(TEXT("carriedday"), Desk.CarriedDay);
        S.Set(TEXT("carried"), Desk.Carried);
        S.Set(TEXT("walkins"), Desk.Walkins);
        S.Set(TEXT("wing"), Desk.Wing);
        S.Set(TEXT("works"), Desk.Works);
        S.Set(TEXT("ledger"), Desk.Books.Entries.Num());
        for (int32 I = 0; I < Desk.Books.Entries.Num(); ++I)
        {
            const FLedgerEntry& E = Desk.Books.Entries[I];
            S.Set(Key(TEXT("ledger"), I, TEXT("day")), E.Day);
            S.Set(Key(TEXT("ledger"), I, TEXT("kind")), int32(E.Kind));
            S.Set(Key(TEXT("ledger"), I, TEXT("amount")), E.Amount);
        }
        S.Set(TEXT("receipts"), Desk.Receipts.Num());
        for (int32 I = 0; I < Desk.Receipts.Num(); ++I)
        {
            const FReceipt& R = Desk.Receipts[I];
            S.Set(Key(TEXT("receipt"), I, TEXT("visitor")), R.Visitor);
            S.Set(Key(TEXT("receipt"), I, TEXT("room")), R.Room);
            S.Set(Key(TEXT("receipt"), I, TEXT("amount")), R.Amount);
            S.Set(Key(TEXT("receipt"), I, TEXT("night")), R.Night);
            S.Set(Key(TEXT("receipt"), I, TEXT("stars")), R.Stars);
            S.Set(Key(TEXT("receipt"), I, TEXT("tip")), R.Tip);
            S.Set(Key(TEXT("receipt"), I, TEXT("noisy")), R.Noisy);
            S.Set(Key(TEXT("receipt"), I, TEXT("over")), R.Over);
            S.Set(Key(TEXT("receipt"), I, TEXT("missed")), R.Missed);
            S.Set(Key(TEXT("receipt"), I, TEXT("snubbed")), R.Snubbed);
            if (R.Critic) S.Set(Key(TEXT("receipt"), I, TEXT("critic")), R.Critic);
            if (R.Swam) S.Set(Key(TEXT("receipt"), I, TEXT("swam")), 1);
            if (R.Breakfast) S.Set(Key(TEXT("receipt"), I, TEXT("breakfast")), R.Breakfast);
        }
        // A closed wing has nothing to keep, so its rooms are written only once it is open.
        for (int32 I = 0; I < Desk.Rooms(); ++I)
        {
            S.Set(Key(TEXT("room"), I, TEXT("state")), int32(Rooms[I].State()));
            S.Set(Key(TEXT("room"), I, TEXT("left")), Rooms[I].Left());
            S.Set(Key(TEXT("stay"), I, TEXT("visitor")), Desk.Stays[I].Visitor);
            S.Set(Key(TEXT("stay"), I, TEXT("rate")), Desk.Stays[I].Rate);
            S.Set(Key(TEXT("stay"), I, TEXT("night")), Desk.Stays[I].Night);
            S.Set(Key(TEXT("stay"), I, TEXT("budget")), Desk.Stays[I].Budget);
            S.Set(Key(TEXT("price"), I, TEXT("rate")), Desk.Prices[I]);
            S.Set(Key(TEXT("stay"), I, TEXT("ask")), Desk.Stays[I].Ask);
            S.Set(Key(TEXT("stay"), I, TEXT("askstate")), int32(Desk.Stays[I].AskState));
        }
        for (int32 I = 0; I < 3; ++I)
        {
            S.Set(Key(TEXT("bag"), I, TEXT("units")), Bag.Item(I));
            S.Set(Key(TEXT("shelf"), I, TEXT("units")), Stock.Rack[I]);
            S.Set(Key(TEXT("carton"), I, TEXT("units")), Stock.Cases[I]);
        }
        S.Set(TEXT("upgrades"), Tools.Owned);
        S.Set(TEXT("refurbished"), Desk.Refurbished);
        Themes.Save(S);
        S.Set(TEXT("machines"), Vending.Owned);
        S.Set(TEXT("vending.stock"), Vending.Stock);
        S.Set(TEXT("vending.price"), Vending.ItemPrice);
        S.Set(TEXT("vending.night"), Vending.Last.Night);
        S.Set(TEXT("vending.items"), Vending.Last.Items);
        S.Set(TEXT("vending.ice"), Vending.Last.IceBags);
        S.Set(TEXT("vending.takings"), Vending.Last.Takings);
        S.Set(TEXT("vending.passed"), Vending.Last.Passed);
        S.Set(TEXT("vending.passedguest"), Vending.Last.PassedGuest);
        S.Set(TEXT("vending.missed"), Vending.Last.Missed);
        S.Set(TEXT("vending.drivers"), Vending.Last.Drivers);
        S.Set(TEXT("vending.driveritems"), Vending.Last.DriverItems);
        S.Set(TEXT("vending.droveon"), Vending.Last.DroveOn);
        S.Set(TEXT("repairs.broken"), Repairs.Broken);
        for (int32 I = 0; I < Fault::Count; ++I) S.Set(Key(TEXT("repair"), I, TEXT("progress")), Repairs.Progress[I]);
        S.Set(TEXT("repairs.calm"), Repairs.Calm);
        S.Set(TEXT("repairs.mended"), Repairs.Mended);
        S.Set(TEXT("repairs.breakdowns"), Repairs.Breakdowns);
        S.Set(TEXT("repairs.dripday"), Repairs.DripDay);
        S.Set(TEXT("repairs.dripbill"), Repairs.DripBill);
        S.Set(TEXT("repairs.seed.hi"), int32(Repairs.Seed >> 16));
        S.Set(TEXT("repairs.seed.lo"), int32(Repairs.Seed & 0xFFFF));
        Critics.Write(S);
        Bulbs.Write(S);
        S.Set(TEXT("haskey"), HasKey);
        S.Set(TEXT("hired"), Hired);
        S.Set(TEXT("turned"), Turned);
        S.Set(TEXT("inspections"), OwnerInspections);
        S.Set(TEXT("boxes"), Boxes.Num());
        for (int32 I = 0; I < Boxes.Num(); ++I)
        {
            S.Set(Key(TEXT("box"), I, TEXT("item")), Boxes[I].Item);
            S.Set(Key(TEXT("box"), I, TEXT("x")), Boxes[I].X);
            S.Set(Key(TEXT("box"), I, TEXT("y")), Boxes[I].Y);
            S.Set(Key(TEXT("box"), I, TEXT("yaw")), Boxes[I].Yaw);
            S.Set(Key(TEXT("box"), I, TEXT("z")), Boxes[I].Z);
        }
        S.Set(TEXT("shipping"), ShipItems.Num());
        for (int32 I = 0; I < ShipItems.Num(); ++I)
        {
            S.Set(Key(TEXT("ship"), I, TEXT("item")), ShipItems[I]);
            S.Set(Key(TEXT("ship"), I, TEXT("seconds")), ShipSeconds[I]);
        }
        // The seed is split in two, because a saved number holds at most nine digits.
        S.Set(TEXT("findseed.hi"), int32(Finds.Seed >> 16));
        S.Set(TEXT("findseed.lo"), int32(Finds.Seed & 0xFFFF));
        S.Set(TEXT("finds"), Finds.Finds.Num());
        for (int32 I = 0; I < Finds.Finds.Num(); ++I)
        {
            const FFind& F = Finds.Finds[I];
            S.Set(Key(TEXT("find"), I, TEXT("item")), F.Item);
            S.Set(Key(TEXT("find"), I, TEXT("room")), F.Room);
            S.Set(Key(TEXT("find"), I, TEXT("guest")), F.Guest);
            S.Set(Key(TEXT("find"), I, TEXT("receipt")), F.Receipt);
            S.Set(Key(TEXT("find"), I, TEXT("spot")), int32(F.Spot));
            S.Set(Key(TEXT("find"), I, TEXT("state")), int32(F.State));
            S.Set(Key(TEXT("find"), I, TEXT("nights")), F.Nights);
            S.Set(Key(TEXT("find"), I, TEXT("day")), F.Day);
            S.Set(Key(TEXT("find"), I, TEXT("settled")), F.Settled);
        }
        Regulars.Write(S, Desk);
        Vips.Write(S, Desk);
        Hall.Write(S);
        Gold.Save(S);
        Pool.Save(S);
        Fame.Save(S);
        Events.Write(S);
        Breakfast.Write(S);
        Night.Write(S);
        if (DebugUsed) S.Set(TEXT("debug.used"), 1);
        if (DebugLevels || FMotelGrowth::StarsMoved()) S.Set(TEXT("debug.levels"), 1);
        return S.ToText();
    }

    // Rebuilds a consistent motel from saved text. Returns false, leaving this snapshot untouched, when
    // the text is not a Last Stop Motel save. Everything read is checked, so a damaged or edited save
    // can lose detail but never break the rules: cash always matches the ledger, only rooms with a
    // guest are occupied and no count goes negative or past its limit.
    bool Read(const FString& Text)
    {
        const FSaveText S = FSaveText::Parse(Text);
        if (!S.Has(TEXT("version")) || !S.Has(TEXT("day"))) return false;
        auto Key = [](const TCHAR* Group, int32 I, const TCHAR* Field) { return FString::Printf(TEXT("%s.%d.%s"), Group, I, Field); };
        constexpr int32 Big = 1000000;
        FMotelSnapshot Out;
        FReception& D = Out.Desk;
        Out.DebugUsed = S.Get(TEXT("debug.used"), 0) == 1;
        Out.DebugLevels = S.Get(TEXT("debug.levels"), 0) == 1;
        D.Loose = Out.DebugUsed || Out.DebugLevels || FMotelGrowth::StarsMoved();
        D.Day = S.Get(TEXT("day"), 1, 1, Big);
        D.Next = S.Get(TEXT("next"), 0, 0, FReception::Count - 1);
        // Who is on the books and who is owed for today. Saves from before the clerk only say whether
        // the housekeeper was hired and what was due. Wages always follow from the two lists.
        int32 Everyone = 0;
        for (int32 J = 0; J < Crew::Count; ++J) if (FReception::WageOf(J)) Everyone |= 1 << J;
        const bool Keeper = S.Get(TEXT("hired"), 0) != 0 && S.Get(TEXT("payroll"), 0) > 0;
        D.OnBooks = uint8(S.Get(TEXT("crew"), Keeper ? 1 << Crew::Housekeeper : 0, 0, (1 << Crew::Count) - 1) & Everyone);
        if (S.Get(TEXT("hired"), 0) == 0) D.OnBooks &= uint8(~(1 << Crew::Housekeeper));
        D.Worked = uint8(S.Get(TEXT("worked"), S.Get(TEXT("wagesdue"), 0) > 0 ? 1 << Crew::Housekeeper : 0, 0, (1 << Crew::Count) - 1) & Everyone) | D.OnBooks;
        D.Payroll = FReception::Wages(D.OnBooks);
        D.WagesDue = FReception::Wages(D.Worked);
        D.OwedPower = S.Get(TEXT("owedpower"), 0, 0, FReception::NightlyCost);
        D.OwedWages = S.Get(TEXT("owedwages"), 0, 0, FHousekeeper::Wage);
        D.StaffRooms = S.Get(TEXT("staffrooms"), 0, 0, Big);
        D.StaffRoomsClosed = S.Get(TEXT("staffroomsclosed"), 0, 0, Big);
        D.BackPay = S.Get(TEXT("backpay"), 0, 0, Big);
        D.HandymanBackPay = S.Get(TEXT("handyman.backpay"), 0, 0, Big);
        D.StaffMends = S.Get(TEXT("handyman.today"), 0, 0, Big);
        D.StaffMendsClosed = S.Get(TEXT("handyman.closed"), 0, 0, Big);
        D.DeskServed = S.Get(TEXT("deskserved"), 0, 0, Big);
        D.DeskServedClosed = S.Get(TEXT("deskservedclosed"), 0, 0, Big);
        D.CarriedDay = S.Get(TEXT("carriedday"), 0, 0, D.Day);
        D.Carried = S.Get(TEXT("carried"), 0, 0, FReception::NightlyCost + FHousekeeper::Wage);
        // Rates stay on the desk's $5 steps. A suite's room can go above the usual top rate, so the themes, read
        // further down, bring every rate back to its own room's top.
        for (int32 I = 0; I < FReception::MaxRooms; ++I)
        {
            const int32 Price = S.Get(Key(TEXT("price"), I, TEXT("rate")), FReception::Rate(I), FReception::MinRate, FReception::MaxRate + FSuites::BestExtra);
            D.Prices[I] = FReception::MinRate + (Price - FReception::MinRate) / FReception::RateStep * FReception::RateStep;
        }
        // Cash is never stored: it is the starting cash plus every ledger entry, so the books always reconcile.
        const int32 Entries = S.Get(TEXT("ledger"), 0, 0, Big);
        for (int32 I = 0; I < Entries; ++I)
        {
            const int32 Kind = S.Get(Key(TEXT("ledger"), I, TEXT("kind")), -1);
            if (Kind < 0 || Kind > int32(ELedger::Breakfast)) continue;
            D.Books.Record(S.Get(Key(TEXT("ledger"), I, TEXT("day")), 1, 1, D.Day), ELedger(Kind),
                S.Get(Key(TEXT("ledger"), I, TEXT("amount")), 0, -Big, Big));
        }
        if (D.Books.Cash < 0) return false;
        const int32 Paid = S.Get(TEXT("receipts"), 0, 0, Big);
        for (int32 I = 0; I < Paid; ++I)
        {
            FReceipt Bill{S.Get(Key(TEXT("receipt"), I, TEXT("visitor")), 0, 0, FReception::Everyone - 1),
                S.Get(Key(TEXT("receipt"), I, TEXT("room")), 0, 0, FReception::MaxRooms - 1),
                S.Get(Key(TEXT("receipt"), I, TEXT("amount")), 0, 0, Big),
                S.Get(Key(TEXT("receipt"), I, TEXT("night")), 1, 1, D.Day),
                S.Get(Key(TEXT("receipt"), I, TEXT("stars")), 5, 1, 5),
                // A tip can be a thank-you for an answered call plus one from a guest who loved the room's theme,
                // or a VIP's. The debug menu can make them any size.
                S.Get(Key(TEXT("receipt"), I, TEXT("tip")), 0, 0, Big)};
            Bill.Noisy = S.Get(Key(TEXT("receipt"), I, TEXT("noisy")), 0) != 0;
            Bill.Over = S.Get(Key(TEXT("receipt"), I, TEXT("over")), 0, 0, Big);
            Bill.Missed = uint8(S.Get(Key(TEXT("receipt"), I, TEXT("missed")), GuestAsk::None, GuestAsk::None, GuestAsk::WakeUp));
            // Only a regular's or a VIP's review can say their wish was missed.
            Bill.Snubbed = Bill.Visitor >= FReception::Count && S.Get(Key(TEXT("receipt"), I, TEXT("snubbed")), 0) != 0;
            // Only an ordinary walk-in is ever a critic.
            const int32 Critic = S.Get(Key(TEXT("receipt"), I, TEXT("critic")), 0, 0, CriticNote::All);
            if (Bill.Visitor < FReception::Count && (Critic & CriticNote::Seen)) Bill.Critic = uint8(Critic);
            Bill.Swam = S.Get(Key(TEXT("receipt"), I, TEXT("swam")), 0) == 1;
            // A byte no breakfast could have written counts as none.
            const int32 Ate = S.Get(Key(TEXT("receipt"), I, TEXT("breakfast")), 0, 0, 255);
            if (Fed::Kind(uint8(Ate)) != Fed::None && Fed::Kind(uint8(Ate)) < Fed::Kinds && Fed::Pattern(uint8(Ate)) < Waffle::Count) Bill.Breakfast = uint8(Ate);
            D.Receipts.Add(Bill);
        }
        // Older saves have no wing: it stays closed. An open wing needs the level its reviews earned.
        D.Wing = S.Get(TEXT("wing"), 0) != 0 && D.KeepsAt(MotelPlan::WingLevel);
        // A building work, like the wing, needs the level its reviews earned.
        // A value no save could have written counts as none.
        int32 Built = S.Get(TEXT("works"), 0);
        if (Built < 0 || Built >= (1 << SiteWork::Count)) Built = 0;
        for (int32 I = 0; I < SiteWork::Count; ++I)
            if (((Built >> I) & 1) && D.KeepsAt(FSiteWorks::Plan(I).Level)) D.Works |= uint8(1 << I);
        D.Walkins = S.Get(TEXT("walkins"), 0, 0, D.Rooms());
        // Only open rooms are read: while the wing is closed its rooms stay as new and nobody stays in them.
        for (int32 I = 0; I < D.Rooms(); ++I)
        {
            Out.Rooms[I].Restore(S.Get(Key(TEXT("room"), I, TEXT("state")), int32(ERoomState::Dirty)),
                S.Get(Key(TEXT("room"), I, TEXT("left")), Chore::Full));
            const int32 Visitor = S.Get(Key(TEXT("stay"), I, TEXT("visitor")), INDEX_NONE, INDEX_NONE, FReception::Everyone - 1);
            bool Twice = false;
            for (int32 J = 0; J < I; ++J) Twice |= Visitor != INDEX_NONE && D.Stays[J].Visitor == Visitor;
            if (Visitor != INDEX_NONE && !Twice)
            {
                // A guest keeps their room, whatever state the save gave it.
                D.Stays[I] = {Visitor, FReception::Rate(I), S.Get(Key(TEXT("stay"), I, TEXT("night")), D.Day, 1, D.Day)};
                // A bill is never less than the lowest rate, so it always covers what the till was short.
                D.Stays[I].Rate = S.Get(Key(TEXT("stay"), I, TEXT("rate")), FReception::Rate(I), FReception::MinRate, Big);
                D.Stays[I].Budget = S.Get(Key(TEXT("stay"), I, TEXT("budget")), 0, 0, Big);
                // Older saves have no requests: those guests simply won't call.
                D.Stays[I].Ask = uint8(S.Get(Key(TEXT("stay"), I, TEXT("ask")), GuestAsk::None, GuestAsk::None, GuestAsk::WakeUp));
                D.Stays[I].AskState = EAskState(S.Get(Key(TEXT("stay"), I, TEXT("askstate")), int32(EAskState::Dropped),
                    int32(EAskState::Quiet), int32(EAskState::Dropped)));
                Out.Rooms[I].Restore(int32(ERoomState::Occupied), 0);
            }
            else if (Out.Rooms[I].State() == ERoomState::Occupied)
                Out.Rooms[I].Restore(int32(ERoomState::Dirty), Chore::Full);
        }
        // The next walk-in is never someone already staying.
        // They also come from the travelers the motel's level brings, which the saved reviews decide.
        const int32 Known = D.Pool();
        if (D.Next >= Known) D.Next = 0;
        for (int32 J = 0; J < Known; ++J)
        {
            bool InHouse = false;
            for (const FStay& Stay : D.Stays) InHouse |= Stay.Visitor == D.Next;
            if (!InHouse) break;
            D.Next = (D.Next + 1) % Known;
        }
        Out.Tools.Owned = uint8(S.Get(TEXT("upgrades"), 0, 0, (1 << FToolkit::Count) - 1));
        D.Refurbished = uint8(S.Get(TEXT("refurbished"), 0, 0, (1 << FReception::FirstRooms) - 1));
        Out.Themes.Load(S, D);
        D.Decor = FVips::Decor(Out.Themes);
        Out.Bag.Capacity = Out.Tools.BagCapacity();
        FVending& V = Out.Vending;
        V.Owned = uint8(S.Get(TEXT("machines"), 0, 0, (1 << FVending::Count) - 1));
        V.Stock = V.Has(Machine::Vending) ? S.Get(TEXT("vending.stock"), 0, 0, FVending::Capacity) : 0;
        V.ItemPrice = S.Get(TEXT("vending.price"), FVending::StartPrice, FVending::LowestPrice, FVending::HighestPrice);
        // The neon sign is only ever bought by a motel with the drinks machine.
        if (!V.WorkReady(SiteWork::Sign)) D.Works = uint8(D.Works & ~(1 << SiteWork::Sign));
        V.Last.Night = S.Get(TEXT("vending.night"), 0, 0, D.Day);
        V.Last.Items = S.Get(TEXT("vending.items"), 0, 0, FVending::Capacity);
        V.Last.IceBags = S.Get(TEXT("vending.ice"), 0, 0, FReception::MaxRooms);
        V.Last.Takings = S.Get(TEXT("vending.takings"), 0, 0, FVending::Capacity * FVending::HighestPrice + FReception::MaxRooms * FVending::IcePrice);
        V.Last.Passed = S.Get(TEXT("vending.passed"), 0, 0, FReception::MaxRooms);
        V.Last.PassedGuest = V.Last.Passed ? S.Get(TEXT("vending.passedguest"), 0, 0, FReception::Everyone - 1) : INDEX_NONE;
        V.Last.Missed = S.Get(TEXT("vending.missed"), 0, 0, FVending::MostMissed);
        V.Last.Drivers = S.Get(TEXT("vending.drivers"), 0, 0, FSiteWorks::DriversAt(50));
        V.Last.DriverItems = S.Get(TEXT("vending.driveritems"), 0, 0, V.Last.Items);
        V.Last.DroveOn = S.Get(TEXT("vending.droveon"), 0, 0, V.Last.Drivers);
        for (int32 I = 0; I < 3; ++I)
        {
            Out.Bag.Item(I) = S.Get(Key(TEXT("bag"), I, TEXT("units")), 0, 0, Out.Bag.Capacity);
            Out.Stock.Rack[I] = S.Get(Key(TEXT("shelf"), I, TEXT("units")), 0, 0, FSupplyStock::Limit);
            Out.Stock.Cases[I] = S.Get(Key(TEXT("carton"), I, TEXT("units")), 0, 0, FSupplyStock::Limit);
        }
        // Only things that are there can be broken, and never more than the rules allow at once. The
        // machines and the desk are told, so a broken machine sells nothing straight after loading.
        FRepairs& Fix = Out.Repairs;
        const int32 SavedBroken = S.Get(TEXT("repairs.broken"), 0, 0, (1 << Fault::Count) - 1);
        for (int32 I = 0; I < Fault::Count; ++I)
            if (((SavedBroken >> I) & 1) && FRepairs::Exists(I, D, V) && Fix.Count() < FRepairs::MostBroken) Fix.Broken |= uint16(1 << I);
        // Parts already bought for a half-done repair stay bought.
        for (int32 I = 0; I < Fault::Count; ++I)
            Fix.Progress[I] = Fix.IsBroken(I) ? uint8(S.Get(Key(TEXT("repair"), I, TEXT("progress")), 0, 0, FRepairs::Steps - 1)) : 0;
        Fix.Calm = S.Get(TEXT("repairs.calm"), 0, 0, Big);
        Fix.Mended = S.Get(TEXT("repairs.mended"), 0, 0, Big);
        Fix.Breakdowns = S.Get(TEXT("repairs.breakdowns"), 0, 0, Big);
        Fix.DripDay = S.Get(TEXT("repairs.dripday"), 0, 0, D.Day);
        Fix.DripBill = S.Get(TEXT("repairs.dripbill"), 0, 0, FReception::MaxRooms * FRepairs::DripCost);
        const uint32 FixDice = (uint32(S.Get(TEXT("repairs.seed.hi"), 0, 0, 0xFFFF)) << 16) | uint32(S.Get(TEXT("repairs.seed.lo"), 0, 0, 0xFFFF));
        if (FixDice) Fix.Seed = FixDice;
        Fix.Tell(D, V);
        // The critic too: whoever they are must still be an ordinary walk-in in that room.
        Out.Critics.Read(S, D);
        Out.Bulbs.Read(S, D);
        // Older saves have no handyman and nothing improved. Only things that are there can wear an improvement.
        FHandyman& H = Out.Handyman;
        H.Mends = S.Get(TEXT("handyman.mends"), 0, 0, Big);
        H.Slot = S.Get(TEXT("handyman.slot"), 0, 0, FHandyman::ImproveOdds - 1);
        const int32 Extras = S.Get(TEXT("handyman.improved"), 0, 0, (1 << Fault::Count) - 1);
        for (int32 I = 0; I < Fault::Count; ++I)
            if (((Extras >> I) & 1) && FRepairs::Exists(I, D, V)) H.Improved = uint16(H.Improved | (1 << I));
        const uint32 HandyDice = (uint32(S.Get(TEXT("handyman.seed.hi"), 0, 0, 0xFFFF)) << 16) | uint32(S.Get(TEXT("handyman.seed.lo"), 0, 0, 0xFFFF));
        if (HandyDice) H.Seed = HandyDice;
        if (D.Employs(Crew::Handyman)) H.Hire();
        Out.HasKey = S.Get(TEXT("haskey"), 0) != 0;
        Out.Hired = D.Employs(Crew::Housekeeper);
        Out.ClerkSleepy = S.Get(TEXT("clerk.sleepy"), 0) != 0;
        Out.ClerkNapped = S.Get(TEXT("clerk.napped"), 0) != 0;
        Out.ClerkDays = S.Get(TEXT("clerk.days"), 0, 0, Big);
        Out.ClerkSlot = S.Get(TEXT("clerk.slot"), 0, 0, FDeskClerk::NapOdds - 1);
        const uint32 Dice = (uint32(S.Get(TEXT("clerk.seed.hi"), 0, 0, 0xFFFF)) << 16) | uint32(S.Get(TEXT("clerk.seed.lo"), 0, 0, 0xFFFF));
        if (Dice) Out.ClerkSeed = Dice;
        // Older saves have no runner: nobody hired, nothing owed and automatic orders on for when one is.
        D.RunnerBackPay = S.Get(TEXT("runner.backpay"), 0, 0, Big);
        D.AuditorBackPay = S.Get(TEXT("auditor.backpay"), 0, 0, Big);
        D.BoxesRun = S.Get(TEXT("runner.boxes"), 0, 0, Big);
        D.BoxesRunClosed = S.Get(TEXT("runner.boxesclosed"), 0, 0, Big);
        FStockRunner& Run = Out.Runner;
        Run.Orders = S.Get(TEXT("runner.orders"), 1) != 0;
        Run.Moved = S.Get(TEXT("runner.moved"), 0, 0, Big);
        Run.LapDay = S.Get(TEXT("runner.lapday"), 0) != 0;
        Run.Lapped = S.Get(TEXT("runner.lapped"), 0) != 0;
        Run.Days = S.Get(TEXT("runner.days"), 0, 0, Big);
        Run.Slot = S.Get(TEXT("runner.slot"), 0, 0, FStockRunner::LapOdds - 1);
        const uint32 RunDice = (uint32(S.Get(TEXT("runner.seed.hi"), 0, 0, 0xFFFF)) << 16) | uint32(S.Get(TEXT("runner.seed.lo"), 0, 0, 0xFFFF));
        if (RunDice) Run.Seed = RunDice;
        Out.Turned = S.Get(TEXT("turned"), 0, 0, Big);
        Out.OwnerInspections = S.Get(TEXT("inspections"), 0, 0, Big);
        // Boxes: at most four of each product and two vending cases waiting or on the way, as the store allows.
        constexpr int32 MostBoxes = 12 + FVending::MaxBoxes;
        int32 PerItem[4] = {0, 0, 0, 0};
        auto Fits = [&](int32 Item) { return Item >= 0 && Item <= FVending::BoxItem && PerItem[Item] < (Item == FVending::BoxItem ? FVending::MaxBoxes : 4); };
        const int32 Waiting = S.Get(TEXT("boxes"), 0, 0, MostBoxes);
        for (int32 I = 0; I < Waiting; ++I)
        {
            FBoxSpot B;
            B.Item = S.Get(Key(TEXT("box"), I, TEXT("item")), INDEX_NONE);
            if (!Fits(B.Item)) continue;
            ++PerItem[B.Item];
            B.X = S.Get(Key(TEXT("box"), I, TEXT("x")), -70, -5000, 5000);
            B.Y = S.Get(Key(TEXT("box"), I, TEXT("y")), -575, -5000, 5000);
            B.Yaw = S.Get(Key(TEXT("box"), I, TEXT("yaw")), 0, -360, 360);
            B.Z = S.Get(Key(TEXT("box"), I, TEXT("z")), 0, -100, 100);
            Out.Boxes.Add(B);
        }
        const int32 Shipping = S.Get(TEXT("shipping"), 0, 0, MostBoxes);
        for (int32 I = 0; I < Shipping; ++I)
        {
            const int32 Item = S.Get(Key(TEXT("ship"), I, TEXT("item")), INDEX_NONE);
            if (!Fits(Item)) continue;
            ++PerItem[Item];
            Out.ShipItems.Add(Item);
            Out.ShipSeconds.Add(S.Get(Key(TEXT("ship"), I, TEXT("seconds")), 0, 0, 3600));
        }
        // Left-behind finds. Something can only still be hidden in a room that is waiting to be cleaned, one per
        // room, and the display case holds one of each item; anything else is put back in the box.
        FLostAndFound& L = Out.Finds;
        const uint32 Seed = (uint32(S.Get(TEXT("findseed.hi"), 0, 0, 0xFFFF)) << 16) | uint32(S.Get(TEXT("findseed.lo"), 0, 0, 0xFFFF));
        if (Seed) L.Seed = Seed;
        const int32 Found = S.Get(TEXT("finds"), 0, 0, 10000);
        for (int32 I = 0; I < Found; ++I)
        {
            FFind F;
            F.Item = S.Get(Key(TEXT("find"), I, TEXT("item")), INDEX_NONE);
            if (F.Item < 0 || F.Item >= FLostAndFound::Items) continue;
            F.Room = S.Get(Key(TEXT("find"), I, TEXT("room")), 0, 0, FReception::MaxRooms - 1);
            F.Guest = S.Get(Key(TEXT("find"), I, TEXT("guest")), INDEX_NONE, INDEX_NONE, FReception::Everyone - 1);
            F.Receipt = S.Get(Key(TEXT("find"), I, TEXT("receipt")), INDEX_NONE, INDEX_NONE, D.Receipts.Num() - 1);
            F.Spot = EFindSpot(S.Get(Key(TEXT("find"), I, TEXT("spot")), int32(EFindSpot::Television), 0, int32(EFindSpot::Television)));
            F.State = EFindState(S.Get(Key(TEXT("find"), I, TEXT("state")), int32(EFindState::Waiting), 0, int32(EFindState::Returned)));
            F.Nights = S.Get(Key(TEXT("find"), I, TEXT("nights")), 0, 0, FLostAndFound::HoldNights);
            F.Day = S.Get(Key(TEXT("find"), I, TEXT("day")), D.Day, 1, D.Day);
            F.Settled = S.Get(Key(TEXT("find"), I, TEXT("settled")), 0, 0, D.Day);
            if (F.State == EFindState::Hidden && (Out.Rooms[F.Room].State() != ERoomState::Dirty || L.HiddenIn(F.Room) != INDEX_NONE))
                F.State = EFindState::Waiting;
            if (F.State == EFindState::Waiting && F.Nights >= FLostAndFound::HoldNights) F.State = EFindState::Unclaimed;
            if (F.State == EFindState::Displayed && L.InCase(F.Item) != INDEX_NONE) F.State = EFindState::Unclaimed;
            L.Finds.Add(F);
        }
        // Regulars last, once the day and the stays are known.
        Out.Regulars.Read(S, D);
        Out.Vips.Read(S, D, Out.Regulars.News);
        Out.Hall.Read(S, D, Out.Vips);
        // A motel that was famous when it was saved stays famous, and never celebrates again.
        Out.Fame.Load(S, D);
        Out.Gold.Load(S, D);
        Out.Pool.Load(S, D);
        Out.Events.Read(S, D, V);
        Out.Breakfast.Read(S, D);
        Out.Night.Read(S, D);
        *this = Out;
        return true;
    }
};
