#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Ledger.h"
#include "RoadReport.h"
#include "Growth.h"
#include "Suites.h"

// What an in-house guest may call the desk for, once, a little while after reaching their room.
namespace GuestAsk
{
    constexpr uint8 None = 0, Towels = 1, WakeUp = 2;
}
enum class EAskState : uint8 { Quiet, Waiting, Answered, Dropped };

// The jobs on the staff ladder that can be hired so far, in the order they open up. Saves keep one bit for
// each. Those bits never move.
namespace Crew
{
    constexpr int32 Housekeeper = 0, Clerk = 1, Handyman = 2, Runner = 3, Auditor = 4, Count = 5;
    // What the desk calls each of them.
    inline const TCHAR* Name(int32 Job)
    {
        return Job == Housekeeper ? TEXT("housekeeper") : Job == Clerk ? TEXT("clerk") : Job == Handyman ? TEXT("handyman") :
            Job == Runner ? TEXT("stock runner") : TEXT("night auditor");
    }
    // Everyone in a set of jobs, one bit each: "clerk", "clerk and handyman", or "crew" for three or more.
    inline FString Names(uint8 Jobs)
    {
        FString Text;
        int32 Many = 0;
        for (int32 J = 0; J < Count; ++J) Many += (Jobs >> J) & 1;
        if (Many > 2) return TEXT("crew");
        for (int32 J = 0; J < Count; ++J)
        {
            if (!((Jobs >> J) & 1)) continue;
            if (!Text.IsEmpty()) Text += TEXT(" and ");
            Text += Name(J);
        }
        return Text;
    }
}

// What an undercover critic (Critics.h) marks down on top of the usual reasons, as bits of FReceipt::Critic.
// Seen is on every critic's review. The rest are things the owner left broken or empty.
namespace CriticNote
{
    constexpr uint8 Seen = 1, Sign = 2, Ice = 4, Drinks = 8, Tap = 16, Empty = 32, Lamp = 64, All = 127;
}

struct FTraveler
{
    const TCHAR* Name;
    const TCHAR* Kind;
    const TCHAR* Request;
    const TCHAR* Coat;
    const TCHAR* Hair;
    const TCHAR* Skin;
    int32 Budget;
    uint8 Turnover;
    bool Quiet;
    uint8 Ask;
    // Regulars and VIPs only: what their review says when their wish was missed (see Regulars.h and Vip.h).
    const TCHAR* Gripe=nullptr;
};

struct FStay
{
    int32 Visitor=INDEX_NONE;
    int32 Rate=0;
    int32 Night=0;
    // What the guest hoped to pay when they checked in. 0 means their usual budget.
    int32 Budget=0;
    uint8 Ask=GuestAsk::None;
    EAskState AskState=EAskState::Quiet;
};

struct FReceipt
{
    int32 Visitor;
    int32 Room;
    int32 Amount;
    int32 Night;
    int32 Stars;
    // Part of Amount: a thank-you for a request answered during the stay.
    int32 Tip=0;
    // Why stars were lost: a quiet guest put near the office, dollars paid over their budget and a
    // request nobody answered (the GuestAsk they made, or None).
    bool Noisy=false;
    int32 Over=0;
    uint8 Missed=0;
    // A regular or a VIP who didn't get their wish, which cost a star (see Regulars.h and Vip.h).
    bool Snubbed=false;
    // An undercover critic's review: 0 for everyone else, otherwise CriticNote bits. It counts CriticWeight
    // times in the rating.
    uint8 Critic=0;
    // They went for a swim in the motel's pool (Pool.h), and the review says so.
    bool Swam=false;
    // The breakfast this guest had before checking out, as Fed packs it (Breakfast.h), or 0.
    uint8 Breakfast=0;
};

struct FReception
{
    // Every traveler who can ever stop here. The first six come from day one; the rest arrive as the
    // motel's level rises (Growth.h).
    static constexpr int32 Count=FMotelGrowth::Guests;
    // Regulars sit after the walk-ins in the guest table. They come back by name (see Regulars.h)
    // and are never part of the walk-in rotation.
    static constexpr int32 Regulars=3;
    // Then the VIPs, who come once the motel is well known (see Vip.h).
    static constexpr int32 FirstVip=Count+Regulars;
    static constexpr int32 Vips=7;
    static constexpr int32 Everyone=FirstVip+Vips;
    // The counter sits 1 m from Room 101's wall, leaving walkways at both ends.
    static constexpr double DeskShift=-100;
    static const FTraveler& Profile(int32 Index);
    // The starting nightly rate of each room. The owner can change it at the desk.
    static constexpr int32 Rate(int32 Room) { return 65+Room*5; }
    // The owner's nightly rate for each room, set with - and + at the desk. A refurbished room adds
    // RefurbBonus on top. The lowest rate still covers a night's power and a housekeeper's wage, so the
    // first bill of a morning can always pay what last night's till was short (see Staff.h).
    static constexpr int32 MinRate=55;
    // One unit each of sheets, cleaner and towels: a quarter of each case at the supply store.
    static inline int32 RoomSupplies=12;
    static constexpr int32 UsualMaxRate=120;
    static inline int32 MaxRate=UsualMaxRate;
    static constexpr int32 RateStep=5;
    // A guest takes a room up to this much over their budget, losing a star for every $10 or part of it.
    static inline int32 Stretch=20;
    // The motel rating is the average of the last few reviews. Until there are that many, the gaps
    // count as the motel's old reputation.
    static constexpr int32 ReviewWindow=8;
    static constexpr int32 StartingStars=4;
    // An undercover critic's review takes this many of those places (Critics.h), so the worst one can do is
    // take a whole star off a 5.0 motel.
    static constexpr int32 CriticWeight=2;
    // After a glowing column every guest hopes to pay this much more, for this many days from the morning
    // it is printed.
    static constexpr int32 ColumnPay=10;
    static constexpr int32 ColumnDays=3;
    // Rooms 105 and 106 are the wing: closed until the owner opens it (OpenWing). Every array below has a
    // place for them, and Rooms() is how many rooms are open.
    static constexpr int32 FirstRooms=MotelPlan::FirstRooms;
    static constexpr int32 MaxRooms=MotelPlan::MaxRooms;
    bool Wing=false;
    int32 Rooms() const { return Wing?MaxRooms:FirstRooms; }
    bool IsOpen(int32 Room) const { return Room>=0 && Room<Rooms(); }
    int32 Prices[MaxRooms]={Rate(0),Rate(1),Rate(2),Rate(3),Rate(4),Rate(5)};
    // Walk-ins checked in today. The rating decides how many come (Arrivals).
    int32 Walkins=0;
    // A regular who is back today and goes to the front of the walk-ins, or INDEX_NONE. Goodwill is what
    // their memory of earlier stays adds to (or takes off) what they hope to pay. Both are set by Regulars.h.
    int32 Caller=INDEX_NONE;
    int32 Goodwill=0;
    // A VIP who is here today and comes after the regular, or INDEX_NONE, and one bit for each room wearing a
    // decor theme, which some of them ask for. Both are set by Vip.h.
    int32 Vip=INDEX_NONE;
    uint8 Decor=0;
    // Signed photos on the lobby wall (HallOfFame.h keeps the count). Each one adds PhotoBudget dollars to
    // what every guest hopes to pay.
    static constexpr int32 PhotoBudget=1;
    int32 Photos=0;
    // What each room's themed suite adds to every guest's budget for that room and to its top rate, or 0.
    // Set by FRoomThemes::Tell (Themes.h), which knows where the suites are. Never part of the lowest rate.
    int32 SuiteExtra[MaxRooms]={};
    int32 ExtraIn(int32 Room) const { return Room>=0 && Room<MaxRooms?SuiteExtra[Room]:0; }
    // The highest nightly rate the desk allows for a room, before the refurbished bonus.
    int32 TopRate(int32 Room) const { return FMath::Max(MaxRate+ExtraIn(Room),Floor()); }
    // Dollars every guest hopes to pay on top for a few days after a great weekend event (set by Events.h).
    int32 Acclaim=0;
    // A VIP waits while only one more guest can come today, so there is always an ordinary walk-in too.
    bool VipNext() const { return Vip!=INDEX_NONE && Arrivals()-Walkins>=2; }
    // Refurbished rooms (bought on the desk computer's Rooms page) charge more and stay quiet.
    static inline int32 RefurbPrice=90;
    static constexpr int32 RefurbBonus=10;
    uint8 Refurbished=0;
    bool IsRefurbished(int32 Room) const { return Room>=0 && Room<MaxRooms && (Refurbished>>Room)&1; }
    // Tonight's rate for a room: the owner's rate plus the refurbished bonus. Guests already staying
    // keep the rate they checked in at.
    int32 Price(int32 Room) const { return !IsOpen(Room)?0:FMath::Clamp(Prices[Room],Floor(),TopRate(Room))+(IsRefurbished(Room)?RefurbBonus:0); }
    // The lowest rate the desk allows right now: enough for one room to pay a night's power, the wages on
    // the books and its own supplies, so a motel selling one cheap room a night never runs down to a till
    // that can't buy what the next room needs. $55 with no staff, $70 with the housekeeper.
    // Only the housekeeper's wage counts here. A bigger crew needs more than one room sold a night, and
    // anyone further up the ladder is paid from the till at night or not kept on (see EndDay).
    int32 Floor() const
    {
        const int32 Need=NightlyCost+(((OnBooks|Worked)>>Crew::Housekeeper)&1?WageOf(Crew::Housekeeper):0)+RoomSupplies;
        return FMath::Max(MinRate,(Need+RateStep-1)/RateStep*RateStep);
    }
    int32 Lowest(int32 Room) const { return Floor()+(IsRefurbished(Room)?RefurbBonus:0); }
    // Blackout curtains keep the office noise out, so quiet guests don't mind Rooms 101 and 102.
    bool Noisy(int32 Room) const { return Room<2 && !IsRefurbished(Room); }
    // Power and water for the building, charged once when a night ends. Purchases always leave
    // this much in the till, so ending a night never takes cash below zero, and the guests
    // staying that night pay more than it at checkout.
    static inline int32 NightlyCost=20;
    FStay Stays[MaxRooms];
    TArray<FReceipt> Receipts;
    int32 Day=1;
    FLedger Books;
    int32 Revenue() const { return Books.Total(ELedger::RoomPayment); }
    int32 Next=0;
    int32 Selected=INDEX_NONE;
    bool ConfirmMorning=false;
    // The day whose closing summary is on the desk screen, or 0 when none is showing.
    int32 Report=0;
    FString Note;
    // One guest at the counter at a time. The room state controls availability.
    int32 Due() const
    {
        for(int32 I=0;I<MaxRooms;++I)
            if(Stays[I].Visitor!=INDEX_NONE && Stays[I].Night<Day) return I;
        return INDEX_NONE;
    }
    int32 Staying() const
    {
        int32 N=0;
        for(const auto& S:Stays) N+=S.Visitor!=INDEX_NONE;
        return N;
    }
    int32 Customer() const
    {
        const int32 I=Due();
        if(I!=INDEX_NONE) return Stays[I].Visitor;
        // A regular who is back comes before whoever the road report sends.
        return Staying()>=Rooms() || Walkins>=Arrivals()?INDEX_NONE:Caller!=INDEX_NONE?Caller:VipNext()?Vip:Favored(Next);
    }
    // Motel rating in tenths of a star (42 means 4.2), from the last ReviewWindow reviews. A critic's
    // review fills CriticWeight places, or the one place left at the far end of the window. So eight new
    // reviews always push any older one out, and 5.0 is every place at five stars, as before.
    int32 Rating() const
    {
        int32 Sum=0, Places=0;
        for(int32 I=Receipts.Num()-1;I>=0 && Places<ReviewWindow;--I)
        {
            const int32 Weight=FMath::Min(Receipts[I].Critic?CriticWeight:1,ReviewWindow-Places);
            Sum+=Receipts[I].Stars*Weight;
            Places+=Weight;
        }
        Sum+=(ReviewWindow-Places)*StartingStars;
        return (Sum*10+ReviewWindow/2)/ReviewWindow;
    }
    // Every star guests have ever left. It only grows, and it sets the motel's level (Growth.h). It is
    // counted from the receipts, so they must all be kept; the motel's fame is still its Rating().
    int32 LifetimeStars() const
    {
        int32 Sum=0;
        for(const FReceipt& Bill:Receipts) Sum+=Bill.Stars;
        return Sum;
    }
    int32 Level() const { return FMotelGrowth::LevelAt(LifetimeStars()); }
    // Set while reading a save the debug menu has had a hand in: what the motel owns stays, whatever its level.
    bool Loose=false;
    bool KeepsAt(int32 AtLevel) const { return Loose || Level()>=AtLevel; }
    // How many different travelers stop here now. Each level adds one to the first six.
    int32 Pool() const { return FMotelGrowth::GuestsAt(Level()); }
    // How many walk-ins come in a day at a rating. Never fewer than one, so an empty motel always has
    // someone to sell a room to.
    static constexpr int32 ArrivalsAt(int32 Tenths) { return Tenths>=38?4:Tenths>=30?3:Tenths>=22?2:1; }
    // With the wing open there are two more rooms to fill, and a well-rated motel fills them: one more
    // walk-in a day from 3.8 stars and two more from 4.4.
    static constexpr int32 WingArrivalsAt(int32 Tenths) { return Tenths>=44?2:Tenths>=38?1:0; }
    // What the rating alone brings today, before the road report has its say.
    int32 UsualArrivals() const
    {
        const int32 Come=ArrivalsAt(Rating())+(Wing?WingArrivalsAt(Rating()):0);
        return MoreGuests?FMath::Clamp(Come+MoreGuests,1,Rooms()):Come;
    }
    // The debug menu's own say: walk-ins a day on top of that, and dollars on top of every guest's budget.
    static inline int32 MoreGuests=0;
    static inline int32 MoreBudget=0;
    // Whether the motel has earned the wing: the level and the rating, whatever the cash.
    bool WingEarned() const { return Level()>=MotelPlan::WingLevel && Rating()>=MotelPlan::WingRating; }
    // What the till can put toward anything but supplies and wages: a tool, a kit, a refurbishment, a machine, a
    // case of cans, repair parts, the wing or a building work. With nobody staying there is no bill coming in the
    // morning, so a case of each product stays in the till too: the owner can always clean a room and sell it.
    static inline int32 SupplyReserve=48;
    int32 ProjectBudget() const { return FMath::Max(0,Spendable()-(Staying()?0:SupplyReserve)); }
    // Whether the page should say why it offers less than the till seems to hold, and the words for it. Short
    // goes after a refusal, and the other stands on its own.
    bool Reserving() const { return ProjectBudget()<Spendable(); }
    FString ReserveNote() const
    {
        return Reserving()?FString::Printf(TEXT("Nobody is staying, so $%d is kept for a case of each supply. Check a guest in to free it."),SupplyReserve):FString();
    }
    FString ReserveWhy() const
    {
        return Reserving()?FString::Printf(TEXT(" Nobody is staying: $%d is for supplies."),SupplyReserve):FString();
    }
    // Pays to open Rooms 105 and 106, once, keeping tonight's power, water and wages in the till.
    // AllRooms is the motel's MaxRooms rooms. The wing has stood empty for years, so its rooms come dirty:
    // each needs a full turnover and an inspection before its first guest.
    bool OpenWing(FRoomTurnover* AllRooms)
    {
        if(Wing || !AllRooms || !WingEarned() || MotelPlan::WingPrice>ProjectBudget() || !Buy(ELedger::Upgrades,MotelPlan::WingPrice)) return false;
        Wing=true;
        for(int32 I=FirstRooms;I<MaxRooms;++I) AllRooms[I].Restore(int32(ERoomState::Dirty),Chore::Full);
        return true;
    }
    // This morning's road report (RoadReport.h). It depends only on the day, so it needs no place in the save.
    const FRoadReport& Road() const { return FRoadReport::For(Day); }
    // Today's walk-ins: what the rating brings, one more or fewer when the road report says so.
    // The roadside sign is out (Repairs.h): drivers can't read it, so one walk-in fewer finds the motel.
    // A motel already down to two walk-ins or fewer loses none, so a dead sign never halves a slow day.
    bool SignOut=false;
    // What the road brings before a dead sign has its say.
    int32 RoadArrivals() const { return Road().Walkins(UsualArrivals(),Rooms()); }
    // What is left of that when the sign is out.
    int32 SignedArrivals() const
    {
        const int32 Usual=RoadArrivals();
        return SignOut && Usual>2?Usual-1:Usual;
    }
    int32 Arrivals() const
    {
        const int32 Found=SignedArrivals();
        // The giant donut (Growth.h) brings one more on top of whatever the road and the sign leave, while
        // there is a room for them: never more guests than rooms.
        return HasWork(SiteWork::Donut)?FMath::Min(Found+FSiteWorks::DonutWalkins,Rooms()):Found;
    }
    // How many of today's walk-ins came for the giant donut: 0 when every room would have filled anyway.
    int32 DonutDrew() const { return Arrivals()-SignedArrivals(); }
    // How many day-trippers stop for a photo with the donut today, each buying one souvenir.
    int32 DayTrippers() const { return HasWork(SiteWork::Donut)?FSiteWorks::DayTrippersAt(Rating()):0; }
    // Rooms a guest who wants quiet is happy in: the far end, and any room with blackout curtains.
    int32 QuietRooms() const
    {
        int32 N=0;
        for(int32 I=0;I<Rooms();++I) N+=!Noisy(I);
        return N;
    }
    // What today's road report means at the desk, in plain words.
    FString RoadEffect() const
    {
        const FString News=Road().Effect(UsualArrivals(),Rooms());
        // The news can say one fewer on a day the donut wins that guest back.
        return RoadArrivals()<UsualArrivals() && DonutDrew()>0?News+TEXT(" The donut brings one back."):News;
    }
    // Why nobody else is walking in once today's guests are all in.
    const TCHAR* NoMoreWhy() const
    {
        if(SignOut && Arrivals()<RoadArrivals()) return TEXT("The flickering sign kept one away.");
        return Arrivals()<UsualArrivals()?TEXT("Slow roads kept one away."):TEXT("Better reviews bring more.");
    }
    // Who walks in next, counting from a guest in the usual order. When the road report favors one kind of
    // guest, the first of that kind who isn't staying comes instead; otherwise the usual guest does, except
    // that a guest who wants quiet waits a day when a regular has left no quiet room free. Next
    // itself keeps the usual order, so yesterday's news never chooses today's guests.
    //
    // The news never sends more quiet guests in a day than the motel has quiet rooms, and never one
    // unless a quiet room is still free: once those are spoken for, by anyone, the rest of the day's
    // walk-ins are guests who don't mind the office. So a quiet-guest day
    // costs no stars, and blackout curtains in 101 or 102 let one more quiet guest come.
    int32 Favored(int32 From) const
    {
        const FRoadReport& News=Road();
        // A quiet room with nobody in it, whoever is in the others: a regular or an easygoing walk-in may
        // have taken one.
        int32 QuietFree=0;
        for(int32 I=0;I<Rooms();++I) QuietFree+=!Noisy(I) && Stays[I].Visitor==INDEX_NONE;
        // On a day the news favors no one, the usual guest comes. The one exception: a regular's wish can
        // put them in a quiet room (Dale's is always 104). While a regular is in one and no quiet room is
        // free, a walk-in who wants quiet waits for another day and the next guest who doesn't mind the
        // office comes instead. With no regular in a quiet room, filling the quiet rooms with easygoing
        // walk-ins is still the owner's lookout.
        bool RegularInQuiet=false;
        for(int32 I=0;I<Rooms();++I) RegularInQuiet|=!Noisy(I) && Stays[I].Visitor>=Count;
        if(News.Crowd==ERoadCrowd::Anyone && (QuietFree>0 || !RegularInQuiet || !Profile(From).Quiet)) return From;
        bool WantQuiet=News.Crowd==ERoadCrowd::Quiet;
        if(WantQuiet)
        {
            int32 QuietToday=0;
            for(const auto& S:Stays) QuietToday+=S.Visitor!=INDEX_NONE && S.Night==Day && Profile(S.Visitor).Quiet;
            WantQuiet=QuietToday<QuietRooms() && QuietFree>0;
        }
        // Only the travelers this motel level brings can come.
        const int32 Known=Pool();
        for(int32 J=0;J<Known;++J)
        {
            const int32 Guest=(From+J)%Known;
            bool InHouse=false;
            for(const auto& S:Stays) InHouse|=S.Visitor==Guest;
            if(!InHouse && Profile(Guest).Quiet==WantQuiet) return Guest;
        }
        return From;
    }
    // A well-rated motel can ask more: guests add a dollar to their budget for every tenth of a star
    // above 4.0, and take one off for every tenth below.
    static constexpr int32 BudgetShift(int32 Tenths) { return Tenths-StartingStars*10; }
    // A critic's review with nothing marked down. Its column is what brings in guests who will pay more.
    static bool Glowing(const FReceipt& Bill)
    {
        return Bill.Critic==CriticNote::Seen && Bill.Stars==5 && !Bill.Noisy && !Bill.Over && !Bill.Missed;
    }
    // The last day a glowing column still counts. The critic checks out the day after their night, and the
    // column is printed the morning after that.
    static constexpr int32 ColumnUntil(int32 Night) { return Night+1+ColumnDays; }
    // Dollars the latest critic's column adds to every budget today, or 0. It is read from the reviews, so it
    // needs no place of its own in the save.
    int32 Buzz() const
    {
        for(int32 I=Receipts.Num()-1;I>=0 && ColumnUntil(Receipts[I].Night)>=Day;--I)
            if(Receipts[I].Critic) return Day>Receipts[I].Night+1 && Glowing(Receipts[I])?ColumnPay:0;
        return 0;
    }
    // The road report can add or take a few dollars on top, and so can a regular's memory of earlier stays
    // and a repaved lot. News that tightens budgets never pushes one below the cheapest rate the motel can
    // charge: the owner can't go lower, so that would be a star lost with nothing to do about it. A budget
    // already under that rate (a poor rating does that) is left where it was.
    int32 WillPay(int32 Visitor) const
    {
        const int32 Usual=Profile(Visitor).Budget+MoreBudget+BudgetShift(Rating())+(Visitor==Caller?Goodwill:0)+(HasWork(SiteWork::Lot)?FSiteWorks::LotBudget:0)+Photos*PhotoBudget+Buzz()+Acclaim;
        return FMath::Max(Usual+Road().Pay,FMath::Min(Usual,Cheapest()));
    }
    // The same for one room: a themed suite is worth more to everyone. With no room it is the usual budget.
    int32 WillPayIn(int32 Visitor,int32 Room) const { return WillPay(Visitor)+ExtraIn(Room); }
    // Building works bought out on the property (Growth.h): one bit for each SiteWork.
    uint8 Works=0;
    bool HasWork(int32 Work) const { return Work>=0 && Work<SiteWork::Count && (Works>>Work)&1; }
    // Whether the motel has the level and the rating a work needs, whatever the cash.
    bool WorkEarned(int32 Work) const
    {
        return Work>=0 && Work<SiteWork::Count && Level()>=FSiteWorks::Plan(Work).Level && Rating()>=FSiteWorks::Plan(Work).Rating;
    }
    // Pays for a work once, leaving in the till what every purchase leaves (ProjectBudget).
    bool BuyWork(int32 Work)
    {
        if(Work<0 || Work>=SiteWork::Count || HasWork(Work) || !WorkEarned(Work)) return false;
        const int32 Cost=FSiteWorks::Plan(Work).Price;
        if(Cost>ProjectBudget() || !Buy(ELedger::Upgrades,Cost)) return false;
        Works|=uint8(1<<Work);
        return true;
    }
    // The lowest rate of the motel's cheapest room. Refurbished rooms cost more, so this is above Floor()
    // only when every room is refurbished.
    int32 Cheapest() const
    {
        int32 Rate=Lowest(0);
        for(int32 I=1;I<Rooms();++I) Rate=FMath::Min(Rate,Lowest(I));
        return Rate;
    }
    // Stars lost for paying Over dollars more than hoped: one for every $10 or part of it.
    static constexpr int32 PriceStars(int32 Over) { return Over<=0?0:(Over+9)/10; }
    // The waiting guest walks away from a room priced more than Stretch over their budget. At is a rate for this
    // stay only (Offer.h), or 0 for the room's own.
    bool TooDear(int32 Room,int32 At=0) const
    {
        const int32 Guest=Customer();
        // Every guest takes a room at its lowest rate, so a poor rating can never leave the desk unable to sell.
        return IsOpen(Room) && Guest!=INDEX_NONE && Due()==INDEX_NONE && (At?At:Price(Room))>FMath::Max(WillPayIn(Guest,Room)+Stretch,Lowest(Room));
    }
    // Moves a room's rate by Delta in RateSteps, between today's lowest rate and the room's top rate. A guest already staying
    // keeps the rate they agreed to.
    bool SetRate(int32 Room,int32 Delta)
    {
        if(!IsOpen(Room)) return false;
        // A rate below today's lowest counts as the lowest, so the first + is a real $5 step.
        const int32 Was=FMath::Clamp(Prices[Room],Floor(),TopRate(Room));
        const int32 Now=FMath::Clamp(Was+Delta*RateStep,Floor(),TopRate(Room));
        if(Now==Was) return false;
        Prices[Room]=Now;
        return true;
    }
    // What the desk says about offering this room to the waiting guest.
    FString Advice(int32 Room) const
    {
        const int32 Guest=Customer();
        if(!IsOpen(Room) || Guest==INDEX_NONE) return {};
        const FTraveler& G=Profile(Guest);
        const int32 Over=Price(Room)-WillPayIn(Guest,Room);
        if(TooDear(Room)) return FString::Printf(TEXT("%s won't pay $%d. Match them or lower the rate."),G.Name,Price(Room));
        if(Over>0) return FString::Printf(TEXT("$%d over what they hoped. Expect to lose %d %s."),Over,PriceStars(Over),
            PriceStars(Over)==1?TEXT("star"):TEXT("stars"));
        if(G.Quiet && Noisy(Room))
        {
            // Only send them looking for a quieter room when one isn't taken.
            bool Spare=false;
            for(int32 I=0;I<Rooms();++I) Spare|=!Noisy(I) && Stays[I].Visitor==INDEX_NONE;
            return Spare?TEXT("This room hears the office. Try a quieter one."):
                TEXT("No quiet room is free. This one hears the office: expect to lose 1 star.");
        }
        return TEXT("This room matches the request.");
    }
    // The reasons a guest gave for the stars they took off, or an empty string for five stars.
    static FString Reasons(const FReceipt& Bill)
    {
        FString Text;
        if(Bill.Noisy) Text=TEXT("Wanted a quiet room");
        if(Bill.Over>0)
        {
            if(!Text.IsEmpty()) Text+=TEXT(", ");
            Text+=FString::Printf(TEXT("$%d over budget"),Bill.Over);
        }
        if(Bill.Missed!=GuestAsk::None)
        {
            if(!Text.IsEmpty()) Text+=TEXT(", ");
            Text+=FString::Printf(TEXT("Never got %s"),AskText(Bill.Missed));
        }
        if(Bill.Snubbed && Bill.Visitor>=0 && Bill.Visitor<Everyone && Profile(Bill.Visitor).Gripe)
        {
            if(!Text.IsEmpty()) Text+=TEXT(", ");
            Text+=Profile(Bill.Visitor).Gripe;
        }
        for(int32 Bit=CriticNote::Sign;Bit<CriticNote::All;Bit<<=1)
        {
            if(!(Bill.Critic&Bit)) continue;
            if(!Text.IsEmpty()) Text+=TEXT(", ");
            Text+=CriticText(Bit);
        }
        return Text;
    }
    // What a critic writes down about something the owner left broken or empty.
    static const TCHAR* CriticText(int32 Bit)
    {
        return Bit==CriticNote::Sign?TEXT("Flickering sign"):Bit==CriticNote::Ice?TEXT("Broken ice machine"):
            Bit==CriticNote::Drinks?TEXT("Broken drinks machine"):Bit==CriticNote::Tap?TEXT("Dripping tap"):Bit==CriticNote::Lamp?TEXT("Dark lamp"):TEXT("Empty drinks machine");
    }
    // At is a rate agreed for this stay only, between the room's lowest and top rates, or 0 for the room's own.
    bool CheckIn(int32 I,FRoomTurnover& Room,int32 At=0)
    {
        if(!IsOpen(I) || Due()!=INDEX_NONE || Customer()==INDEX_NONE || Stays[I].Visitor!=INDEX_NONE || TooDear(I,At)) return false;
        if(At && (At<Lowest(I) || At>TopRate(I)+(IsRefurbished(I)?RefurbBonus:0))) return false;
        if(!Room.Occupy()) return false;
        const int32 Who=Customer();
        Stays[I]={Who,At?At:Price(I),Day,WillPayIn(Who,I)};
        Stays[I].Ask=Profile(Who).Ask;
        ++Walkins;
        // A regular came by name, so the walk-in rotation stays where it was.
        if(Who==Caller)
        {
            Caller=INDEX_NONE;
            Goodwill=0;
            return true;
        }
        if(Who==Vip)
        {
            Vip=INDEX_NONE;
            return true;
        }
        // The usual order moves on past anyone now staying, through the travelers this level brings. A guest
        // the road report sent ahead of their turn leaves it alone, unless they were next anyway.
        const int32 Known=Pool();
        for(int32 J=0;J<Known;++J)
        {
            bool InHouse=false;
            for(const auto& S:Stays) InHouse|=S.Visitor==Next;
            if(!InHouse) break;
            Next=(Next+1)%Known;
        }
        return true;
    }
    bool Collect(int32 I,FRoomTurnover& Room)
    {
        if(I<0 || I>=MaxRooms || Due()!=I) return false;
        const FStay Bill=Stays[I];
        const auto& Guest=Profile(Bill.Visitor);
        if(!Room.Checkout(Guest.Turnover)) return false;
        // A request left unanswered costs a star; an answered one earns a tip with the bill.
        const bool Missed=Bill.Ask!=GuestAsk::None && Bill.AskState==EAskState::Waiting;
        const int32 Tip=Bill.AskState==EAskState::Answered?ThankYouTip:0;
        const int32 Over=FMath::Max(0,Bill.Rate-(Bill.Budget>0?Bill.Budget:Guest.Budget));
        const bool Loud=Guest.Quiet && Noisy(I);
        const int32 Stars=FMath::Max(1,5-int32(Loud)-PriceStars(Over)-int32(Missed));
        FReceipt Review{Bill.Visitor,I,Bill.Rate+Tip,Bill.Night,Stars,Tip};
        Review.Noisy=Loud;
        Review.Over=Over;
        Review.Missed=Missed?Bill.Ask:GuestAsk::None;
        Receipts.Add(Review);
        Books.Record(Day,ELedger::RoomPayment,Bill.Rate+Tip);
        Stays[I]=FStay{};
        // Anything last night's till could not cover comes out of the first bill, which always covers it at the
        // usual costs. With costs raised on the debug menu it may not: then the next bill pays the rest.
        const int32 Power=FMath::Min(OwedPower,Books.Cash);
        if(Power) Books.Record(Day,ELedger::Operating,-Power);
        const int32 Pay=FMath::Min(OwedWages,Books.Cash);
        if(Pay) Books.Record(Day,ELedger::Wages,-Pay);
        if(Power+Pay) { Carried=(CarriedDay==Day?Carried:0)+Power+Pay; CarriedDay=Day; }
        OwedPower-=Power;
        OwedWages-=Pay;
        return true;
    }
    // What each job on the staff ladder is paid for a night.
    static inline int32 WagePay[Crew::Count]={35,45,30,30,25};
    static int32 WageOf(int32 Job) { return Job>=0 && Job<Crew::Count?WagePay[Job]:0; }
    static int32 Wages(uint8 Jobs)
    {
        int32 Sum=0;
        for(int32 J=0;J<Crew::Count;++J) if((Jobs>>J)&1) Sum+=WageOf(J);
        return Sum;
    }
    // Who is on the books now (OnBooks), and who is owed a wage for today (Worked), one bit per job.
    // Letting someone go stops tomorrow's wage, but a day that has started is still paid when the night ends.
    uint8 OnBooks=0;
    uint8 Worked=0;
    // Daily wage of the staff on the books now, and the wages already owed for today. Both follow from
    // OnBooks and Worked; Employ, Dismiss and EndDay keep them in step.
    int32 Payroll=0;
    int32 WagesDue=0;
    bool Employs(int32 Job) const { return Job>=0 && Job<Crew::Count && (OnBooks>>Job)&1; }
    // Puts someone on the books. Today's wage is held back from spending like the power and
    // water, so hiring needs that much spendable cash unless their day is already being paid for.
    bool Employ(int32 Job)
    {
        if(Job<0 || Job>=Crew::Count || Employs(Job) || !WageOf(Job)) return false;
        const bool PaidToday=(Worked>>Job)&1;
        // Anyone who went home short is paid what they are still owed before they come back.
        const int32 Back=BackPayOf(Job);
        if(Back+(PaidToday?0:WageOf(Job))>Spendable()) return false;
        // A wage is only kept back, so supplies can still use it. Back pay leaves the till today.
        if(Back>ProjectBudget()) return false;
        if(Back)
        {
            Books.Record(Day,ELedger::Wages,-Back);
            OwedTo(Job)=0;
        }
        OnBooks|=uint8(1<<Job);
        Worked|=uint8(1<<Job);
        Payroll=Wages(OnBooks);
        WagesDue=Wages(Worked);
        return true;
    }
    void Dismiss(int32 Job)
    {
        if(!Employs(Job)) return;
        OnBooks&=uint8(~(1<<Job));
        Payroll=Wages(OnBooks);
    }
    // Staff who went home when the last night closed because the till could not cover their wage, one
    // bit per job. Only the housekeeper's wage can wait for the morning's first bill, which the lowest
    // room rate always covers (see Floor); nobody further up the ladder works on credit.
    uint8 WalkedOut=0;
    // What the clerk was left short when they went home. It never comes out of the till by itself, so it
    // can't starve the motel of supplies, but it is paid in full before the clerk can be hired again.
    int32 BackPay=0;
    // The same for the handyman, kept apart so hiring one of them back never means paying off the other.
    int32 HandymanBackPay=0;
    // And for the stock runner, who is owed separately too.
    int32 RunnerBackPay=0;
    // And for the night auditor.
    int32 AuditorBackPay=0;
    // Where the back pay of anyone but the housekeeper is kept.
    int32& OwedTo(int32 Job) { return Job==Crew::Handyman?HandymanBackPay:Job==Crew::Runner?RunnerBackPay:Job==Crew::Auditor?AuditorBackPay:BackPay; }
    // What someone is owed before they can be hired again.
    int32 BackPayOf(int32 Job) const { return Job==Crew::Housekeeper?0:Job==Crew::Handyman?HandymanBackPay:Job==Crew::Runner?RunnerBackPay:Job==Crew::Auditor?AuditorBackPay:BackPay; }
    // Power, water and the housekeeper's wage that the till could not cover when the night ended. They
    // are taken from the next bill collected, so cash never goes below zero.
    int32 OwedPower=0;
    int32 OwedWages=0;
    // The day whose power and wages include Carried dollars left over from the night before.
    int32 CarriedDay=0;
    int32 Carried=0;
    // Rooms the housekeeper made ready today, and on the day that last closed.
    int32 StaffRooms=0;
    int32 StaffRoomsClosed=0;
    // Guests the front desk clerk checked in or out today, and on the day that last closed.
    int32 DeskServed=0;
    int32 DeskServedClosed=0;
    // Things the handyman mended today, and on the day that last closed.
    int32 StaffMends=0;
    int32 StaffMendsClosed=0;
    // Boxes the stock runner put away today, and on the day that last closed.
    int32 BoxesRun=0;
    int32 BoxesRunClosed=0;
    // Day-trippers who stopped for the donut on the day that last closed. Not saved: a loaded game shows no summary.
    int32 TrippersClosed=0;
    // What the owner can spend right now without touching tonight's power, water and wages.
    int32 Spendable() const { return FMath::Max(0,Books.Cash-NightlyCost-WagesDue-OwedPower-OwedWages); }
    // What a purchase of this kind may use. With no guest staying, the night cannot end yet, so supplies
    // may use the power and water money too. Otherwise an empty motel short of one case could never
    // clean a room, sell it and earn again. Everything else leaves the money for those supplies behind.
    // A case of cans is written down as supplies but is a treat: FVending::OrderCase holds it to ProjectBudget.
    int32 Budget(ELedger Kind) const
    {
        return Kind!=ELedger::Supplies ? ProjectBudget() : Staying() ? Spendable() : Books.Cash;
    }
    bool Buy(ELedger Kind,int32 Cost)
    {
        // Only the debug menu makes anything free. It leaves nothing to write down.
        return Cost==0 || (Cost<=Budget(Kind) && Books.Spend(Day,Kind,Cost));
    }
    static inline int32 ThankYouTip=8;
    static const TCHAR* AskText(uint8 Kind) { return Kind==GuestAsk::Towels?TEXT("extra towels"):TEXT("a wake-up call"); }
    // The guest in room I calls the desk. Only once per stay, and only on the night they arrived.
    bool Raise(int32 I)
    {
        if(I<0 || I>=MaxRooms) return false;
        FStay& S=Stays[I];
        if(S.Visitor==INDEX_NONE || S.Ask==GuestAsk::None || S.AskState!=EAskState::Quiet || S.Night!=Day) return false;
        S.AskState=EAskState::Waiting;
        return true;
    }
    bool Asking(int32 I,uint8 Kind) const
    {
        return I>=0 && I<MaxRooms && Stays[I].Visitor!=INDEX_NONE && Stays[I].Ask==Kind && Stays[I].AskState==EAskState::Waiting &&
            Stays[I].Night==Day;
    }
    // Answers count only on the night of the stay; by morning the guest has given up.
    bool Answer(int32 I,uint8 Kind)
    {
        if(!Asking(I,Kind) || Stays[I].Night!=Day) return false;
        Stays[I].AskState=EAskState::Answered;
        return true;
    }
    int32 FirstAsk() const
    {
        for(int32 I=0;I<MaxRooms;++I)
            if(Stays[I].Visitor!=INDEX_NONE && Stays[I].AskState==EAskState::Waiting && Stays[I].Night==Day) return I;
        return INDEX_NONE;
    }
    // Pays to refurbish a room once, leaving in the till what every purchase leaves (ProjectBudget).
    bool Refurbish(int32 Room)
    {
        // The wing's rooms can't be refurbished yet: the Rooms page has rows for 101 to 104 only.
        if(Room<0 || Room>=FirstRooms || IsRefurbished(Room) || !Buy(ELedger::Upgrades,RefurbPrice)) return false;
        Refurbished|=uint8(1<<Room);
        return true;
    }
    bool EndDay()
    {
        if(Due()!=INDEX_NONE || !Staying()) return false;
        // Guests who never got round to calling won't call now.
        for(FStay& S:Stays)
            if(S.Visitor!=INDEX_NONE && S.AskState==EAskState::Quiet) S.AskState=EAskState::Dropped;
        // The day's donut souvenirs are counted first, so they can help pay the bills.
        TrippersClosed=DayTrippers();
        if(const int32 Sales=TrippersClosed*FSiteWorks::SouvenirPrice; Sales>0) Books.Record(Day,ELedger::Souvenirs,Sales);
        // Pay what the till holds now; the rest waits for the morning's first bill.
        const int32 Power=FMath::Min(NightlyCost,Books.Cash);
        Books.Record(Day,ELedger::Operating,-Power);
        OwedPower=NightlyCost-Power;
        const int32 KeeperDue=(Worked>>Crew::Housekeeper)&1?WageOf(Crew::Housekeeper):0;
        const int32 KeeperPaid=FMath::Min(KeeperDue,Books.Cash);
        if(KeeperPaid) Books.Record(Day,ELedger::Wages,-KeeperPaid);
        OwedWages=KeeperDue-KeeperPaid;
        // Everyone further up the ladder is paid from what is left. Someone the till can't pay in full
        // takes what there is and goes home, and the rest is back pay (see Employ). A clerk the owner let
        // go earlier today is owed the same way.
        WalkedOut=0;
        for(int32 J=Crew::Housekeeper+1;J<Crew::Count;++J)
        {
            if(!((Worked>>J)&1)) continue;
            const int32 Paid=FMath::Min(WageOf(J),Books.Cash);
            if(Paid) Books.Record(Day,ELedger::Wages,-Paid);
            OwedTo(J)+=WageOf(J)-Paid;
            if(Paid<WageOf(J) && Employs(J))
            {
                Dismiss(J);
                WalkedOut|=uint8(1<<J);
            }
        }
        Worked=OnBooks;
        WagesDue=Payroll;
        StaffRoomsClosed=StaffRooms;
        StaffRooms=0;
        DeskServedClosed=DeskServed;
        DeskServed=0;
        StaffMendsClosed=StaffMends;
        StaffMends=0;
        BoxesRunClosed=BoxesRun;
        BoxesRun=0;
        Report=Day++;
        Walkins=0;
        ConfirmMorning=false;
        return true;
    }
    // Stays last one night, so the rooms sold on a day are the bills due the next morning.
    int32 Sold(int32 OnDay) const
    {
        int32 N=0;
        for(const auto& S:Stays) N+=S.Visitor!=INDEX_NONE && S.Night==OnDay;
        return N;
    }
    int32 Owed() const
    {
        int32 Sum=0;
        for(const auto& S:Stays)
            if(S.Visitor!=INDEX_NONE && S.Night<Day) Sum+=S.Rate+(S.AskState==EAskState::Answered?ThankYouTip:0);
        return Sum;
    }
    static constexpr double PanelX=300;
    static constexpr double RowTop=-99;
    static constexpr double RowStep=57;
    static constexpr double AcceptY=161;
    static constexpr double MorningY=229;
    // The - and + beside each room's nightly rate. Buttons 6 to 9 lower rooms 101 to 104; 10 to 13 raise them.
    static constexpr int32 FirstMinus=6;
    static constexpr int32 FirstPlus=10;
    // The wing's rows came later, so their buttons follow the others: 14 and 15 pick Rooms 105 and 106,
    // 16 and 17 lower their rates, 18 and 19 raise them.
    static constexpr int32 FirstWingRow=14;
    static constexpr int32 FirstWingMinus=16;
    static constexpr int32 FirstWingPlus=18;
    static constexpr int32 LastButton=FirstWingPlus+MotelPlan::WingRooms-1;
    // The button beside Check in that offers the picked room at the guest's own budget, for this stay only (Offer.h).
    static constexpr int32 MatchButton=LastButton+1;
    // While it shows, the Check in button gives up its right end. The middle of the panel is still Check in.
    static constexpr double AcceptLeft=PanelX-258, AcceptWide=516, AcceptShort=340;
    static constexpr double MatchLeft=AcceptLeft+AcceptShort+8, MatchWide=AcceptWide-AcceptShort-8;
    static constexpr int32 RowButton(int32 Room) { return Room<FirstRooms?Room:FirstWingRow+Room-FirstRooms; }
    static constexpr int32 MinusButton(int32 Room) { return Room<FirstRooms?FirstMinus+Room:FirstWingMinus+Room-FirstRooms; }
    static constexpr int32 PlusButton(int32 Room) { return Room<FirstRooms?FirstPlus+Room:FirstWingPlus+Room-FirstRooms; }
    // The room a button belongs to, or INDEX_NONE when it is not that kind of button.
    static constexpr int32 RowOf(int32 Button)
    {
        return Button>=0 && Button<FirstRooms?Button:Button>=FirstWingRow && Button<FirstWingMinus?FirstRooms+Button-FirstWingRow:INDEX_NONE;
    }
    static constexpr int32 MinusOf(int32 Button)
    {
        return Button>=FirstMinus && Button<FirstPlus?Button-FirstMinus:Button>=FirstWingMinus && Button<FirstWingPlus?FirstRooms+Button-FirstWingMinus:INDEX_NONE;
    }
    static constexpr int32 PlusOf(int32 Button)
    {
        return Button>=FirstPlus && Button<FirstWingRow?Button-FirstPlus:Button>=FirstWingPlus && Button<=LastButton?FirstRooms+Button-FirstWingPlus:INDEX_NONE;
    }
    static constexpr double MinusX=PanelX+138;
    static constexpr double PlusX=PanelX+240;
    static constexpr double ArrowHalf=17;
    // With the wing open the six rows sit closer together in the same space as the four.
    static constexpr double WingRowTop=-116;
    static constexpr double WingRowStep=39;
    static constexpr double RowY(int32 Room,int32 Open) { return Open>FirstRooms?WingRowTop+Room*WingRowStep:RowTop+Room*RowStep; }
    static constexpr double RowHalf(int32 Open) { return Open>FirstRooms?18:25; }
    static constexpr double ArrowHalfFor(int32 Open) { return Open>FirstRooms?15:ArrowHalf; }
    // Open is how many room rows the desk shows: FReception::Rooms(). Matching is whether the Match button shows.
    static int32 Button(FVector2D Cursor,int32 Open=FirstRooms,bool Matching=false)
    {
        if(FMath::Abs(Cursor.X-PanelX)>258) return INDEX_NONE;
        if(FMath::Abs(Cursor.Y-AcceptY)<27)
            return !Matching || Cursor.X<=AcceptLeft+AcceptShort?4:Cursor.X>=MatchLeft?MatchButton:INDEX_NONE;
        if(FMath::Abs(Cursor.Y-MorningY)<23) return 5;
        for(int32 I=0;I<Open && I<MaxRooms;++I)
            if(FMath::Abs(Cursor.Y-RowY(I,Open))<RowHalf(Open))
            {
                if(FMath::Abs(Cursor.X-MinusX)<ArrowHalfFor(Open)) return MinusButton(I);
                if(FMath::Abs(Cursor.X-PlusX)<ArrowHalfFor(Open)) return PlusButton(I);
                return RowButton(I);
            }
        return INDEX_NONE;
    }
};

static_assert(FReception::MinRate%FReception::RateStep==0 && FReception::Rate(0)>=FReception::MinRate,"Usual rates sit on the desk's $5 steps");
