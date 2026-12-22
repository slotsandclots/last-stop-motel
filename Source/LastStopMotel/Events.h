#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Ledger.h"
#include "Reception.h"
#include "Machines.h"
#include "Repairs.h"

// Big weekend events (blueprint section 6, feature 4): a wedding, a Bigfoot convention or a car show takes over
// part of the parking lot for a day. Every couple of weeks an organiser leaves an offer on the events board by the
// lobby, three days ahead. Saying no is free. Saying yes costs some money up front, shown first, and never the
// money kept back for the night. Until the day there is a short checklist made of things the motel already does,
// so the staff help with it by doing their own jobs. When the owner closes the night of the event, it is judged by
// how much of the list was done, and the organiser pays. Nobody at the desk is replaced: the visitors come for the day,
// and a poor event costs no stars. This header holds only the rules and the lines.
namespace MotelEvent
{
    constexpr int32 Wedding = 0, Bigfoot = 1, CarShow = 2;
    constexpr int32 Count = 3;
}

// One line of a checklist.
enum class EMotelEventNeed : uint8 { Rooms, Calls, Mended, Shelf, Cans, SetUp };

// Where an event has got to. A booked one is on when its day comes, and is over when that night closes.
enum class EMotelEventStage : uint8 { None, Offered, Booked };

// What the checklist looks at.
struct FMotelEventView
{
    const FReception& Desk;
    const FRoomTurnover* Rooms;
    const FVending& Machines;
    const FRepairs& Faults;
    const FSupplyStock& Shelf;
};

struct FMotelEventPlan
{
    // What the event is called in the middle of a line.
    const TCHAR* Short;
    const TCHAR* Organiser;
    // The organiser's note on the board.
    const TCHAR* Pitch;
    // Paid when the owner accepts.
    int32 UpFront;
    // What the organiser pays: a poor event, a fair one and a great one. Tips come with a great one only.
    int32 Fee[3];
    int32 Tips;
    // How many lines of the list, other than the set-up, this crowd lets pass without minding.
    int32 Forgives;
    // Rooms to have clean, with a guest in them or not. 0 means every open one.
    int32 Rooms;
    // Units of each product to have on the shelf or in its carton: sheets, cleaner, towel sets.
    int32 Shelf[3];
    // Cans and snacks to have in a working drinks machine.
    int32 Cans;
    int32 Needs;
    EMotelEventNeed List[5];
    // The three things to set up in the lot.
    const TCHAR* Spots[3];
    // What people said afterwards: poor, fair, great.
    const TCHAR* Review[3];
};

// How the last event went, for the summary of the day it was on.
struct FMotelEventResult
{
    int32 Day = 0;
    int32 Which = 0;
    // How many of this kind had been held before, which decides a wedding's couple.
    int32 Before = 0;
    // One bit for each line of the checklist that was done.
    int32 Marks = 0;
    // 0 poor, 1 fair, 2 great.
    int32 Grade = 0;
    int32 Fee = 0;
    int32 Tips = 0;
    // The convention's cans, and what they paid for them.
    int32 Cans = 0;
    int32 CanSales = 0;
    // The car show's visitors, and what they paid to look.
    int32 Viewers = 0;
    int32 Gate = 0;
    // Not one of the three things for the lot was set up, which makes any event a poor one.
    bool Bare = false;
    int32 Total() const { return Fee + Tips + CanSales + Gate; }
};

struct FMotelEvents
{
    static constexpr int32 Count = MotelEvent::Count;
    static constexpr int32 Spots = 3;
    static constexpr int32 AllSpots = (1 << Spots) - 1;
    // How many pieces the lot is built with: a card on both faces of each crate, and three set-ups for each event.
    static constexpr int32 Cards = Spots * 2;
    static constexpr int32 Sets = Count * Spots;
    // All the tuning is here and in Plan(). A motel hosts events from this day, level and rating (tenths of a
    // star), with this many staff on the books or the wing open.
    static constexpr int32 FirstDay = 10;
    static constexpr int32 HostLevel = 3;
    static constexpr int32 HostRating = 40;
    static constexpr int32 HostCrew = 2;
    // Days from the offer to the event, and how many days the offer stays on the board, the first included.
    static constexpr int32 Lead = 3;
    static constexpr int32 OfferDays = 2;
    // Days from an event to the next offer: MinGap, or up to GapSpread - 1 more. A refused or unanswered offer
    // brings the next one after RefusedGap days.
    static inline int32 MinGap = 9;
    static constexpr int32 GapSpread = 3;
    // What the organiser pays and tips, as a percentage of Plan(). Money up front stays as it is.
    static inline int32 PayPercent = 100;
    static int32 Share(int32 Dollars) { return Dollars * PayPercent / 100; }
    static constexpr int32 RefusedGap = 7;
    // After a great event every guest hopes to pay this much more, for this many days from the next morning.
    static constexpr int32 GlowPay = 5;
    static constexpr int32 GlowDays = 3;
    // The convention buys up to this many cans at up to this price each, after leaving enough for
    // tonight's guests and the neon sign's drivers.
    static constexpr int32 CrowdCans = 12;
    static constexpr int32 CrowdMost = 3;
    // It leaves a heap of cans at each thing that was set up, worth this much a heap to whoever clears it the next day.
    static constexpr int32 HeapPays = 5;
    // Visitors to the car show pay to look: more of them the better the motel's name. Half as many bother with a poor one.
    static constexpr int32 LookPrice = 4;
    static constexpr int32 ViewersAt(int32 Tenths) { return Tenths >= 48 ? 24 : Tenths >= 44 ? 20 : Tenths >= 38 ? 16 : 12; }

    static const FMotelEventPlan& Plan(int32 Kind)
    {
        using N = EMotelEventNeed;
        static const FMotelEventPlan Plans[Count] = {
            // The wedding is the fussiest and pays best.
            {TEXT("wedding"), TEXT("Hattie Blum"), TEXT("\"The last venue had bees. Do you have bees?\""),
                90, {70, 220, 240}, 60, 0, 0, {2, 0, 2}, 0, 5, {N::Rooms, N::Calls, N::Mended, N::Shelf, N::SetUp},
                {TEXT("flower arch"), TEXT("chairs"), TEXT("cake table")},
                {TEXT("The cake was the calmest one there."), TEXT("Lovely. Only one chair fell over, and it was mine."),
                    TEXT("Everyone cried, even the man who came in for ice.")}},
            // The convention is easygoing and pays least, but it is thirsty.
            {TEXT("convention"), TEXT("Wendell Crisp"), TEXT("\"We meet every year. He hasn't come yet.\""),
                50, {20, 110, 130}, 15, 1, 2, {0, 4, 0}, 12, 4, {N::Rooms, N::Cans, N::Shelf, N::SetUp, N::SetUp},
                {TEXT("photo cut-out"), TEXT("evidence table"), TEXT("blurry photo")},
                {TEXT("Bigfoot was right not to come."), TEXT("We saw something huge and hairy. It was a coat."),
                    TEXT("No Bigfoot. Our best turnout ever for no Bigfoot.")}},
            // The car show needs the repaved lot, and its visitors pay for the view.
            {TEXT("car show"), TEXT("Loretta Spokes"), TEXT("\"Forty coats of wax each. No potholes, please.\""),
                80, {25, 140, 160}, 0, 0, 3, {0, 3, 0}, 0, 4, {N::Rooms, N::Mended, N::Shelf, N::SetUp, N::SetUp},
                {TEXT("winners' steps"), TEXT("rope line"), TEXT("pie stand")},
                {TEXT("I paid to look at a parking lot. It was full, at least."), TEXT("Good cars. The pie lost to a hubcap."),
                    TEXT("I saw my face in eleven hoods. I looked happy.")}},
        };
        return Plans[FMath::Clamp(Kind, 0, Count - 1)];
    }
    // The event's full name. Every wedding has another couple.
    static const TCHAR* Title(int32 Kind, int32 Before)
    {
        static const TCHAR* Couples[] = {TEXT("The Quill-Barlow wedding"), TEXT("The Tupper-Finnegan wedding"),
            TEXT("The Moss-Applegate wedding"), TEXT("The Pratt-Pratt wedding")};
        if (Kind == MotelEvent::Wedding) return Couples[FMath::Max(0, Before) % int32(UE_ARRAY_COUNT(Couples))];
        return Kind == MotelEvent::Bigfoot ? TEXT("Tri-County Bigfoot Convention") : TEXT("Chrome and Pie Car Show");
    }
    static const TCHAR* GradeName(int32 Grade)
    {
        return Grade >= 2 ? TEXT("A great day") : Grade == 1 ? TEXT("It went fine") : TEXT("A bit of a shambles");
    }

    EMotelEventStage Stage = EMotelEventStage::None;
    // The event on offer or booked, and the day it is on.
    int32 Which = 0;
    int32 Date = 0;
    // The last day an offer can be answered.
    int32 Until = 0;
    // The first day the next offer may come.
    int32 Next = FirstDay;
    // Set-up spots done, one bit each.
    int32 Done = 0;
    // How many of each kind the motel has hosted.
    int32 Held[Count] = {};
    // The last day guests hope to pay more after a great event, or 0.
    int32 GlowUntil = 0;
    // Heaps of cans still in the lot, one bit each, and the day they are there.
    int32 Heaps = 0;
    int32 HeapDay = 0;
    // Not saved: a loaded game never shows a day's summary.
    FMotelEventResult Last;

    bool Offered() const { return Stage == EMotelEventStage::Offered; }
    bool Booked() const { return Stage == EMotelEventStage::Booked; }
    bool Today(const FReception& Desk) const { return Booked() && Desk.Day == Date; }
    bool SetUpDone(int32 Spot) const { return Spot >= 0 && Spot < Spots && ((Done >> Spot) & 1) != 0; }
    bool HeapAt(int32 Spot) const { return Spot >= 0 && Spot < Spots && ((Heaps >> Spot) & 1) != 0; }
    const TCHAR* Name() const { return Title(Which, Held[FMath::Clamp(Which, 0, Count - 1)]); }

    static int32 CrewSize(const FReception& Desk)
    {
        int32 N = 0;
        for (int32 J = 0; J < Crew::Count; ++J) N += Desk.Employs(J);
        return N;
    }
    // Whether organisers have heard of the motel.
    static bool Ready(const FReception& Desk)
    {
        return Desk.Day >= FirstDay && Desk.Level() >= HostLevel && Desk.Rating() >= HostRating && (Desk.Wing || CrewSize(Desk) >= HostCrew);
    }
    // The one thing still missing, in few words, or empty.
    static FString Missing(const FReception& Desk)
    {
        if (Desk.Level() < HostLevel) return FString::Printf(TEXT("Needs level %d (now %d)"), HostLevel, Desk.Level());
        if (Desk.Rating() < HostRating)
            return FString::Printf(TEXT("Needs %d.%d stars (now %d.%d)"), HostRating / 10, HostRating % 10, Desk.Rating() / 10, Desk.Rating() % 10);
        if (!Desk.Wing && CrewSize(Desk) < HostCrew) return FString::Printf(TEXT("Needs %d staff or the wing"), HostCrew);
        return {};
    }
    // Whether the motel has what an event can't do without.
    static bool Suits(int32 Kind, const FReception& Desk, const FVending& Machines)
    {
        return Kind == MotelEvent::Bigfoot ? Machines.Has(Machine::Vending) : Kind == MotelEvent::CarShow ? Desk.HasWork(SiteWork::Lot) : true;
    }

    // Runs each morning, once the new day has begun. What comes depends only on the day and what is saved, so
    // loading brings the same offer.
    void Morning(FReception& Desk, const FVending& Machines, TArray<FString>& News)
    {
        if (Desk.Day > HeapDay) Heaps = 0;
        Tell(Desk);
        const FMotelEventPlan& Now = Plan(Which);
        if (Booked())
        {
            if (Desk.Day == Date) News.Add(FString::Printf(TEXT("Today is the %s!  /  Closing the night ends it"), Now.Short));
            else if (Desk.Day == Date - 1) News.Add(FString::Printf(TEXT("The %s is tomorrow  /  Tab shows what is left"), Now.Short));
            return;
        }
        if (Offered())
        {
            if (Desk.Day <= Until) return;
            Close();
            Next = Desk.Day + RefusedGap - 1;
            News.Add(FString::Printf(TEXT("%s booked somewhere else. No hard feelings."), Now.Organiser));
            return;
        }
        if (Desk.Day < Next || !Ready(Desk)) return;
        // Whichever the motel has hosted least, starting from a place in the list that the day decides.
        const int32 From = Dice(Desk.Day, Count);
        int32 Pick = INDEX_NONE;
        for (int32 J = 0; J < Count; ++J)
        {
            const int32 E = (From + J) % Count;
            if (Suits(E, Desk, Machines) && (Pick == INDEX_NONE || Held[E] < Held[Pick])) Pick = E;
        }
        if (Pick == INDEX_NONE) return;
        Which = Pick;
        Stage = EMotelEventStage::Offered;
        Date = Desk.Day + Lead;
        Until = Desk.Day + OfferDays - 1;
        Done = 0;
        News.Add(FString::Printf(TEXT("Events board  /  %s offers a %s on day %d"), Plan(Pick).Organiser, Plan(Pick).Short, Date));
    }
    // Pays the money up front and books the event. It leaves in the till what any big purchase does.
    bool CanPay(const FReception& Desk) const { return Plan(Which).UpFront <= Desk.ProjectBudget(); }
    bool Accept(FReception& Desk)
    {
        if (!Offered() || !CanPay(Desk) || !Desk.Buy(ELedger::Events, Plan(Which).UpFront)) return false;
        Stage = EMotelEventStage::Booked;
        Until = 0;
        Done = 0;
        return true;
    }
    // Saying no costs nothing.
    bool Decline(const FReception& Desk)
    {
        if (!Offered()) return false;
        Close();
        Next = Desk.Day + RefusedGap;
        return true;
    }
    // Sets up one spot in the lot. Any day from the booking until the event's night closes will do.
    bool SetUp(int32 Spot)
    {
        if (!Booked() || Spot < 0 || Spot >= Spots || SetUpDone(Spot)) return false;
        Done |= 1 << Spot;
        return true;
    }
    // Clears a heap of cans the convention left, for the deposit on them.
    bool ClearHeap(int32 Spot, FReception& Desk)
    {
        if (!HeapAt(Spot)) return false;
        Heaps &= ~(1 << Spot);
        Desk.Books.Record(Desk.Day, ELedger::Events, HeapPays);
        return true;
    }

    int32 Needs() const { return Plan(Which).Needs; }
    static int32 CleanRooms(const FMotelEventView& V)
    {
        int32 N = 0;
        for (int32 I = 0; I < V.Desk.Rooms(); ++I) N += V.Rooms[I].State() != ERoomState::Dirty;
        return N;
    }
    int32 RoomsWanted(const FReception& Desk) const { return Plan(Which).Rooms ? Plan(Which).Rooms : Desk.Rooms(); }
    // The first broken thing the visitors would notice, or INDEX_NONE. A tap behind a guest's door can't be
    // mended until they leave, so nobody holds it against the motel.
    static int32 BrokenThing(const FMotelEventView& V)
    {
        for (int32 Thing : {Fault::Sign, Fault::DrinksMachine, Fault::IceMachine}) if (V.Faults.IsBroken(Thing)) return Thing;
        for (int32 I = 0; I < V.Desk.Rooms(); ++I)
            if (V.Faults.IsBroken(FRepairs::TapOf(I)) && V.Rooms[I].State() != ERoomState::Occupied) return FRepairs::TapOf(I);
        return INDEX_NONE;
    }
    int32 SpotsDone() const
    {
        int32 N = 0;
        for (int32 I = 0; I < Spots; ++I) N += SetUpDone(I);
        return N;
    }
    // Whether a line of the checklist is done right now.
    bool Met(int32 Row, const FMotelEventView& V) const
    {
        const FMotelEventPlan& P = Plan(Which);
        if (Row < 0 || Row >= P.Needs) return false;
        switch (P.List[Row])
        {
        case EMotelEventNeed::Rooms: return CleanRooms(V) >= RoomsWanted(V.Desk);
        case EMotelEventNeed::Calls: return V.Desk.FirstAsk() == INDEX_NONE;
        case EMotelEventNeed::Mended: return BrokenThing(V) == INDEX_NONE;
        case EMotelEventNeed::Shelf:
            for (int32 I = 0; I < 3; ++I) if (V.Shelf.Rack[I] + V.Shelf.Cases[I] < P.Shelf[I]) return false;
            return true;
        case EMotelEventNeed::Cans: return V.Machines.Runs(Machine::Vending) && V.Machines.Stock >= P.Cans;
        default: return Done == AllSpots;
        }
    }
    int32 MetMask(const FMotelEventView& V) const
    {
        int32 Mask = 0;
        for (int32 I = 0; I < Needs(); ++I) if (Met(I, V)) Mask |= 1 << I;
        return Mask;
    }
    // Marks has a bit for each line that was done, and SetUps says how many of the three crates were opened.
    static int32 GradeOf(int32 Kind, int32 Marks, int32 SetUps)
    {
        const FMotelEventPlan& P = Plan(Kind);
        // Nobody forgives an empty lot: every crate left shut is a thing missing, so one press never does for three.
        int32 Others = 0, Short = FMath::Clamp(Spots - SetUps, 0, Spots);
        for (int32 I = 0; I < P.Needs; ++I) Others += !((Marks >> I) & 1) && P.List[I] != EMotelEventNeed::SetUp;
        Short += FMath::Max(0, Others - P.Forgives);
        return Short <= 0 ? 2 : Short == 1 ? 1 : 0;
    }
    // Runs as the night closes, after the clerk's last calls and before the machines sell or any bill is paid.
    // Judges today's event, puts what it earned in the till and says how it went. Returns true if there was one.
    // The shelf and machine are looked at as they stand. The convention only buys cans tonight's guests don't want.
    bool Dusk(FReception& Desk, const FRoomTurnover* Rooms, FVending& Machines, const FRepairs& Faults, const FSupplyStock& Shelf)
    {
        // The night can't close without a guest, or before every bill is in.
        if (!Today(Desk) || Desk.Due() != INDEX_NONE || !Desk.Staying()) return false;
        const FMotelEventPlan& P = Plan(Which);
        Last = FMotelEventResult{};
        Last.Day = Desk.Day;
        Last.Which = Which;
        Last.Before = Held[Which];
        Last.Marks = MetMask(FMotelEventView{Desk, Rooms, Machines, Faults, Shelf});
        // Taking the booking and leaving the lot empty is a shambles however tidy the rest is, so an event has to
        // be worked for: a poor day never quite pays back the money up front.
        Last.Bare = Done == 0;
        Last.Grade = Last.Bare ? 0 : GradeOf(Which, Last.Marks, SpotsDone());
        Last.Fee = Share(P.Fee[Last.Grade]);
        Last.Tips = Last.Grade == 2 ? Share(P.Tips) : 0;
        if (Which == MotelEvent::Bigfoot)
        {
            if (Machines.Runs(Machine::Vending) && Machines.ItemPrice <= CrowdMost)
                Last.Cans = FMath::Clamp(Machines.Stock - FVending::Demand(Desk, Machines.ItemPrice), 0, CrowdCans);
            Machines.Stock -= Last.Cans;
            Last.CanSales = Last.Cans * Machines.ItemPrice;
            // People only stood around, and left cans, where there was something to look at.
            Heaps = Done;
            HeapDay = Desk.Day + 1;
        }
        if (Which == MotelEvent::CarShow)
        {
            Last.Viewers = ViewersAt(Desk.Rating()) / (Last.Grade ? 1 : 2);
            Last.Gate = Last.Viewers * LookPrice;
        }
        Desk.Books.Record(Desk.Day, ELedger::Events, Last.Total());
        if (Last.Grade == 2) GlowUntil = Desk.Day + GlowDays;
        ++Held[Which];
        Close();
        Next = Desk.Day + MinGap + Dice(Desk.Day + 3, GapSpread);
        return true;
    }
    // Tells the desk what guests hope to pay on top today.
    void Tell(FReception& Desk) const { Desk.Acclaim = Desk.Day <= GlowUntil ? GlowPay : 0; }

    // While a great event's word is still going round: what it is worth and the last day of it. Empty otherwise.
    static FString GlowText(int32 Pay, int32 Day) { return FString::Printf(TEXT("Guests hope to pay $%d more through day %d"), Pay, Day); }
    FString GlowLine(const FReception& Desk) const { return Desk.Acclaim > 0 && Desk.Day <= GlowUntil ? GlowText(Desk.Acclaim, GlowUntil) : FString(); }

    // What a great event would bring in at today's rating, not counting the convention's cans.
    static int32 Best(int32 Kind, const FReception& Desk)
    {
        return Share(Plan(Kind).Fee[2]) + Share(Plan(Kind).Tips) + (Kind == MotelEvent::CarShow ? ViewersAt(Desk.Rating()) * LookPrice : 0);
    }
    // The price line of an offer.
    FString Terms(const FReception& Desk) const
    {
        return FString::Printf(TEXT("$%d up front. A great day pays $%d%s."), Plan(Which).UpFront, Best(Which, Desk),
            Which == MotelEvent::Bigfoot ? TEXT(" plus cans") : TEXT(""));
    }
    // One line of the checklist, with how far it has got.
    FString Line(int32 Row, const FMotelEventView& V) const
    {
        const FMotelEventPlan& P = Plan(Which);
        if (Row < 0 || Row >= P.Needs) return {};
        switch (P.List[Row])
        {
        case EMotelEventNeed::Rooms:
            return FString::Printf(TEXT("Clean rooms, taken or not  /  %d of %d"), FMath::Min(CleanRooms(V), RoomsWanted(V.Desk)), RoomsWanted(V.Desk));
        case EMotelEventNeed::Calls:
        {
            const int32 Room = V.Desk.FirstAsk();
            return Room == INDEX_NONE ? FString(TEXT("Quiet  /  no guest call left ringing")) :
                FString::Printf(TEXT("Quiet  /  Room %d is still calling"), 101 + Room);
        }
        case EMotelEventNeed::Mended:
        {
            const int32 Thing = BrokenThing(V);
            return Thing == INDEX_NONE ? FString(TEXT("Nothing broken")) : FString::Printf(TEXT("Nothing broken  /  mend %s"), *FRepairs::Name(Thing));
        }
        case EMotelEventNeed::Shelf:
            return FString::Printf(TEXT("Shelf + cartons  /  %s"), *ShelfText(V));
        case EMotelEventNeed::Cans:
            if (!V.Machines.Runs(Machine::Vending)) return TEXT("Drinks machine  /  out of order");
            return FString::Printf(TEXT("Drinks machine  /  %d of %d cans"), FMath::Min(V.Machines.Stock, P.Cans), P.Cans);
        default:
            return FString::Printf(TEXT("Set up in the lot  /  %d of %d"), SpotsDone(), Spots);
        }
    }
    // The objective line's part, when the rooms and the desk are done: an offer to answer, the crates to set up on
    // any day, and on the day itself the first thing still missing. Else follows the first two, which can wait.
    FString ToDo(const FMotelEventView& V, const FString& Else = TEXT("Or end the day")) const
    {
        const FMotelEventPlan& P = Plan(Which);
        if (Offered()) return FString::Printf(TEXT("Events board has an offer  /  %s"), *Else);
        if (!Booked()) return {};
        if (Today(V.Desk))
        {
            for (int32 I = 0; I < P.Needs; ++I)
            {
                if (Met(I, V)) continue;
                switch (P.List[I])
                {
                case EMotelEventNeed::Rooms: return FString::Printf(TEXT("Clean the rooms for the %s"), P.Short);
                case EMotelEventNeed::Calls: return FString::Printf(TEXT("Answer the calls: the %s wants quiet"), P.Short);
                case EMotelEventNeed::Mended: return FString::Printf(TEXT("Before tonight  /  Mend %s"), *FRepairs::Name(BrokenThing(V)));
                case EMotelEventNeed::Shelf: return FString::Printf(TEXT("Shelve for tonight  /  %s"), *ShelfText(V));
                case EMotelEventNeed::Cans: return FString::Printf(TEXT("Get %d cans in the machine for tonight"), P.Cans);
                default: return FString::Printf(TEXT("Set up the %s in the lot  /  %d of %d"), P.Short, SpotsDone(), Spots);
                }
            }
        }
        else if (Done != AllSpots) return FString::Printf(TEXT("Event set-up by day %d  /  %s"), Date, *Else);
        return Today(V.Desk) ? FString(TEXT("All set  /  Advance to morning at the desk")) : FString();
    }
    // The money line of the day summary.
    static FString Money(const FMotelEventResult& R)
    {
        FString Text = FString::Printf(TEXT("Paid $%d"), R.Fee);
        if (R.Tips) Text += FString::Printf(TEXT(", $%d in tips"), R.Tips);
        if (R.Cans) Text += FString::Printf(TEXT(", $%d for %d cans"), R.CanSales, R.Cans);
        if (R.Gate) Text += FString::Printf(TEXT(", $%d from %d visitors"), R.Gate, R.Viewers);
        return Text;
    }
    // A checklist line in a few words, for the summary's ticks.
    static const TCHAR* Word(EMotelEventNeed Need)
    {
        return Need == EMotelEventNeed::Rooms ? TEXT("Clean rooms") : Need == EMotelEventNeed::Calls ? TEXT("Quiet") : Need == EMotelEventNeed::Mended ? TEXT("Nothing broken") :
            Need == EMotelEventNeed::Shelf ? TEXT("Full shelf") : Need == EMotelEventNeed::Cans ? TEXT("Cold cans") : TEXT("All set up");
    }
    // What the event leaves behind, said under its result.
    static FString After(const FMotelEventResult& R)
    {
        if (R.Grade == 2) return FString::Printf(TEXT("Word gets round: guests hope to pay $%d more through day %d."), GlowPay, R.Day + GlowDays);
        if (R.Bare) return TEXT("The lot was left empty. It costs no stars. They will ask again.");
        return R.Grade == 1 ? TEXT("One more thing done would have made it a great day.") : TEXT("It costs you no stars. They will ask again.");
    }

    // Saving. TSave is FSaveText (SaveState.h); a template so this header doesn't need that one.
    template <typename TSave> void Write(TSave& S) const
    {
        S.Set(TEXT("event.stage"), int32(Stage));
        S.Set(TEXT("event.which"), Which);
        S.Set(TEXT("event.date"), Date);
        S.Set(TEXT("event.until"), Until);
        S.Set(TEXT("event.next"), Next);
        S.Set(TEXT("event.done"), Done);
        S.Set(TEXT("event.glow"), GlowUntil);
        S.Set(TEXT("event.heaps"), Heaps);
        S.Set(TEXT("event.heapday"), HeapDay);
        for (int32 I = 0; I < Count; ++I) S.Set(FString::Printf(TEXT("event.%d.held"), I), Held[I]);
    }
    // Desk must already hold the loaded day, reviews and works, and Machines what the motel owns. A save from
    // before events loads as a motel nobody has asked yet, and one that couldn't have an event has none.
    template <typename TSave> void Read(const TSave& S, FReception& Desk, const FVending& Machines)
    {
        constexpr int32 Big = 1000000;
        *this = FMotelEvents{};
        Which = S.Get(TEXT("event.which"), 0, 0, Count - 1);
        Next = S.Get(TEXT("event.next"), FirstDay, 0, FMath::Max(FirstDay, Desk.Day + MinGap + GapSpread));
        for (int32 I = 0; I < Count; ++I) Held[I] = S.Get(FString::Printf(TEXT("event.%d.held"), I), 0, 0, Big);
        const int32 Saved = S.Get(TEXT("event.stage"), 0, 0, 2);
        if (Saved && Desk.KeepsAt(HostLevel) && Suits(Which, Desk, Machines))
        {
            Stage = EMotelEventStage(Saved);
            Date = S.Get(TEXT("event.date"), Desk.Day, Desk.Day, Desk.Day + Lead);
            if (Offered()) Until = S.Get(TEXT("event.until"), Desk.Day, Desk.Day, Desk.Day + OfferDays - 1);
            if (Booked()) Done = S.Get(TEXT("event.done"), 0, 0, AllSpots);
        }
        GlowUntil = S.Get(TEXT("event.glow"), 0, 0, Desk.Day + GlowDays - 1);
        HeapDay = S.Get(TEXT("event.heapday"), 0, 0, Desk.Day);
        if (HeapDay == Desk.Day) Heaps = S.Get(TEXT("event.heaps"), 0, 0, AllSpots);
        Tell(Desk);
    }

private:
    // Nothing on offer and nothing booked.
    void Close()
    {
        Stage = EMotelEventStage::None;
        Date = Until = Done = 0;
    }
    // The products an event wants and how many of each are in, for example "sheets 1 of 2, towels 2 of 2".
    FString ShelfText(const FMotelEventView& V) const
    {
        static const TCHAR* Names[3] = {TEXT("sheets"), TEXT("cleaner"), TEXT("towels")};
        const FMotelEventPlan& P = Plan(Which);
        FString Text;
        for (int32 I = 0; I < 3; ++I)
        {
            if (!P.Shelf[I]) continue;
            if (!Text.IsEmpty()) Text += TEXT(", ");
            Text += FString::Printf(TEXT("%s %d/%d"), Names[I], FMath::Min(V.Shelf.Rack[I] + V.Shelf.Cases[I], P.Shelf[I]), P.Shelf[I]);
        }
        return Text;
    }
    // A number from 0 to Range - 1 that depends only on Seed.
    static int32 Dice(int32 Seed, int32 Range)
    {
        uint32 X = uint32(Seed) * 2654435761u + 0x1B873593u;
        X ^= X >> 15;
        X *= 0x85EBCA6Bu;
        X ^= X >> 13;
        return int32((X >> 8) % uint32(FMath::Max(1, Range)));
    }
};
