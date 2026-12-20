#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Ledger.h"

// What an in-house guest may call the desk for, once, a little while after reaching their room.
namespace GuestAsk
{
    constexpr uint8 None = 0, Towels = 1, WakeUp = 2;
}
enum class EAskState : uint8 { Quiet, Waiting, Answered, Dropped };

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
};

struct FStay
{
    int32 Visitor=INDEX_NONE;
    int32 Rate=0;
    int32 Night=0;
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
};

struct FReception
{
    static constexpr int32 Count=6;
    // The counter sits 1 m from Room 101's wall, leaving walkways at both ends.
    static constexpr double DeskShift=-100;
    static const FTraveler& Profile(int32 Index);
    static constexpr int32 Rate(int32 Room) { return 65+Room*5; }
    // Refurbished rooms (bought on the desk computer's Rooms page) charge more and stay quiet.
    static constexpr int32 RefurbPrice=90;
    static constexpr int32 RefurbBonus=10;
    uint8 Refurbished=0;
    bool IsRefurbished(int32 Room) const { return Room>=0 && Room<4 && (Refurbished>>Room)&1; }
    // Tonight's rate for a room. Guests already staying keep the rate they checked in at.
    int32 Price(int32 Room) const { return Rate(Room)+(IsRefurbished(Room)?RefurbBonus:0); }
    // Blackout curtains keep the office noise out, so quiet guests don't mind Rooms 101 and 102.
    bool Noisy(int32 Room) const { return Room<2 && !IsRefurbished(Room); }
    // Power and water for the building, charged once when a night ends. Purchases always leave
    // this much in the till, so ending a night never takes cash below zero, and the guests
    // staying that night pay more than it at checkout.
    static constexpr int32 NightlyCost=20;
    FStay Stays[4];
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
        for(int32 I=0;I<4;++I)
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
        return Staying()==4?INDEX_NONE:Next;
    }
    bool CheckIn(int32 I,FRoomTurnover& Room)
    {
        if(I<0 || I>=4 || Due()!=INDEX_NONE || Stays[I].Visitor!=INDEX_NONE || !Room.Occupy()) return false;
        Stays[I]={Next,Price(I),Day};
        Stays[I].Ask=Profile(Next).Ask;
        for(int32 J=0;J<Count;++J)
        {
            Next=(Next+1)%Count;
            bool InHouse=false;
            for(const auto& S:Stays) InHouse|=S.Visitor==Next;
            if(!InHouse) break;
        }
        return true;
    }
    bool Collect(int32 I,FRoomTurnover& Room)
    {
        if(I<0 || I>=4 || Due()!=I) return false;
        const FStay Bill=Stays[I];
        const auto& Guest=Profile(Bill.Visitor);
        if(!Room.Checkout(Guest.Turnover)) return false;
        // A request left unanswered costs a star; an answered one earns a tip with the bill.
        const bool Missed=Bill.Ask!=GuestAsk::None && Bill.AskState==EAskState::Waiting;
        const int32 Tip=Bill.AskState==EAskState::Answered?ThankYouTip:0;
        const int32 Stars=5-int32(Guest.Quiet && Noisy(I))-int32(Bill.Rate>WillPay(Bill.Visitor))-int32(Missed);
        Receipts.Add({Bill.Visitor,I,Bill.Rate+Tip,Bill.Night,Stars,Tip});
        Books.Record(Day,ELedger::RoomPayment,Bill.Rate+Tip);
        Stays[I]=FStay{};
        // Anything last night's till could not cover comes out of the first bill, which always covers it.
        if(OwedPower) Books.Record(Day,ELedger::Operating,-OwedPower);
        if(OwedWages) Books.Record(Day,ELedger::Wages,-OwedWages);
        if(OwedPower+OwedWages) { CarriedDay=Day; Carried=OwedPower+OwedWages; }
        OwedPower=OwedWages=0;
        return true;
    }
    // Daily wage of the staff on the books now, and the wages already owed for today. Letting someone
    // go stops tomorrow's wage, but a day that has started is still paid when the night ends.
    int32 Payroll=0;
    int32 WagesDue=0;
    // Puts a daily wage on the books. Today's wage is held back from spending like the power and
    // water, so hiring needs that much spendable cash unless today is already paid for.
    bool Hire(int32 Wage)
    {
        if(Wage<=0 || Payroll) return false;
        if(Wage>WagesDue && Wage-WagesDue>Spendable()) return false;
        Payroll=Wage;
        WagesDue=FMath::Max(WagesDue,Wage);
        return true;
    }
    void LetGo() { Payroll=0; }
    // Power, water and wages that the till could not cover when the night ended. They are taken from
    // the next bill collected, so cash never goes below zero.
    int32 OwedPower=0;
    int32 OwedWages=0;
    // The day whose power and wages include Carried dollars left over from the night before.
    int32 CarriedDay=0;
    int32 Carried=0;
    // Rooms the housekeeper made ready today, and on the day that last closed.
    int32 StaffRooms=0;
    int32 StaffRoomsClosed=0;
    // What the owner can spend right now without touching tonight's power, water and wages.
    int32 Spendable() const { return FMath::Max(0,Books.Cash-NightlyCost-WagesDue-OwedPower-OwedWages); }
    // What a purchase of this kind may use. With no guest staying, the night cannot end yet, so supplies
    // may use the power and water money too. Otherwise an empty motel short of one case could never
    // clean a room, sell it and earn again.
    int32 Budget(ELedger Kind) const
    {
        return Kind==ELedger::Supplies && !Staying() ? Books.Cash : Spendable();
    }
    bool Buy(ELedger Kind,int32 Cost)
    {
        return Cost<=Budget(Kind) && Books.Spend(Day,Kind,Cost);
    }
    // The motel's rating: the average stars of the latest reviews. Word of mouth moves what walk-ins
    // will pay by up to $10 either way, once there are enough reviews to go on.
    static constexpr int32 RatingReviews=10;
    static constexpr int32 RatingMinimum=5;
    // In tenths of a star (46 means 4.6), or 0 while there are fewer than RatingMinimum reviews.
    int32 Rating10() const
    {
        const int32 N=FMath::Min(Receipts.Num(),RatingReviews);
        if(N<RatingMinimum) return 0;
        int32 Sum=0;
        for(int32 I=Receipts.Num()-N;I<Receipts.Num();++I) Sum+=Receipts[I].Stars;
        return (Sum*10+N/2)/N;
    }
    // Dollars added to every guest's budget: +6 at a 4.6 rating, -10 at 3.0 or below.
    int32 WordOfMouth() const
    {
        const int32 R=Rating10();
        return R?FMath::Clamp(R-40,-10,10):0;
    }
    int32 WillPay(int32 Visitor) const { return Profile(Visitor).Budget+WordOfMouth(); }
    static constexpr int32 ThankYouTip=8;
    static const TCHAR* AskText(uint8 Kind) { return Kind==GuestAsk::Towels?TEXT("extra towels"):TEXT("a wake-up call"); }
    // The guest in room I calls the desk. Only once per stay, and only on the night they arrived.
    bool Raise(int32 I)
    {
        if(I<0 || I>=4) return false;
        FStay& S=Stays[I];
        if(S.Visitor==INDEX_NONE || S.Ask==GuestAsk::None || S.AskState!=EAskState::Quiet || S.Night!=Day) return false;
        S.AskState=EAskState::Waiting;
        return true;
    }
    bool Asking(int32 I,uint8 Kind) const
    {
        return I>=0 && I<4 && Stays[I].Visitor!=INDEX_NONE && Stays[I].Ask==Kind && Stays[I].AskState==EAskState::Waiting &&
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
        for(int32 I=0;I<4;++I)
            if(Stays[I].Visitor!=INDEX_NONE && Stays[I].AskState==EAskState::Waiting && Stays[I].Night==Day) return I;
        return INDEX_NONE;
    }
    // Pays to refurbish a room once, keeping tonight's power, water and wages in the till.
    bool Refurbish(int32 Room)
    {
        if(Room<0 || Room>=4 || IsRefurbished(Room) || !Buy(ELedger::Upgrades,RefurbPrice)) return false;
        Refurbished|=uint8(1<<Room);
        return true;
    }
    bool EndDay()
    {
        if(Due()!=INDEX_NONE || !Staying()) return false;
        // Guests who never got round to calling won't call now.
        for(FStay& S:Stays)
            if(S.Visitor!=INDEX_NONE && S.AskState==EAskState::Quiet) S.AskState=EAskState::Dropped;
        // Pay what the till holds now; the rest waits for the morning's first bill.
        const int32 Power=FMath::Min(NightlyCost,Books.Cash);
        Books.Record(Day,ELedger::Operating,-Power);
        OwedPower=NightlyCost-Power;
        const int32 Wages=FMath::Min(WagesDue,Books.Cash);
        if(Wages) Books.Record(Day,ELedger::Wages,-Wages);
        OwedWages=WagesDue-Wages;
        WagesDue=Payroll;
        StaffRoomsClosed=StaffRooms;
        StaffRooms=0;
        Report=Day++;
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
    static int32 Button(FVector2D Cursor)
    {
        if(FMath::Abs(Cursor.X-PanelX)>258) return INDEX_NONE;
        if(FMath::Abs(Cursor.Y-AcceptY)<27) return 4;
        if(FMath::Abs(Cursor.Y-MorningY)<23) return 5;
        for(int32 I=0;I<4;++I)
            if(FMath::Abs(Cursor.Y-(RowTop+I*RowStep))<25) return I;
        return INDEX_NONE;
    }
};

