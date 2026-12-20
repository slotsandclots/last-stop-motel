#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Ledger.h"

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
    // Up late with the reading lamp on: the bulb is blown by checkout.
    bool LateNights=false;
};

struct FStay
{
    int32 Visitor=INDEX_NONE;
    int32 Rate=0;
    int32 Night=0;
};

// What a guest thinks of a room at a given rate. The same rules forecast the review at the
// desk and score it at checkout, so the player is never surprised by the result.
struct FReview
{
    int32 Stars=5;
    bool Noisy=false;
    bool Pricey=false;
    int32 Tip=0;
    const TCHAR* Quote=TEXT("");
};

struct FReceipt
{
    int32 Visitor;
    int32 Room;
    int32 Amount;
    int32 Night;
    int32 Stars;
    int32 Tip;
    const TCHAR* Quote;
    bool Noisy;
    bool Pricey;
    // The business day the bill was paid, which is the day its money appears in the summary.
    int32 Paid;
};

struct FReception
{
    static constexpr int32 Count=6;
    // The counter sits 1 m from Room 101's wall, leaving walkways at both ends.
    static constexpr double DeskShift=-100;
    // A guest who gets everything they asked for leaves this on the counter.
    static constexpr int32 TipAmount=10;
    // Heavy curtains and door seals for a room next to the office, bought on the desk computer.
    static constexpr int32 SoundproofCost=220;
    static const FTraveler& Profile(int32 Index);
    static FString FirstName(int32 Index)
    {
        FString First,Last;
        return FString(Profile(Index).Name).Split(TEXT(" "),&First,&Last)?First:FString(Profile(Index).Name);
    }
    static int32 BaseRate(int32 Room) { return 65+Room*5; }
    // A soundproofed room by the office sells at the quiet-end price, so the upgrade earns its keep
    // every night it is let, not only through tips.
    static constexpr int32 SoundproofPremium=10;
    int32 Rate(int32 Room) const { return BaseRate(Room)+(Room>=0 && Room<2 && Soundproofed[Room]?SoundproofPremium:0); }
    FStay Stays[4];
    TArray<FReceipt> Receipts;
    int32 Day=1;
    FLedger Books;
    int32 Revenue() const { return Books.Total(ELedger::RoomPayment); }
    int32 Tips() const { return Books.Total(ELedger::Tip); }
    // The first walk-in asks for quiet while a quiet room is ready, so the opening shift teaches
    // the preference with a fair choice. June, who only minds the price, comes later.
    int32 Next=1;
    int32 Selected=INDEX_NONE;
    bool ConfirmMorning=false;
    FString Note;

    // Nightly bills: a flat amount for the building plus laundry and power for each occupied room.
    static constexpr int32 NightlyBase=10;
    static constexpr int32 NightlyPerRoom=5;
    int32 RunningCost() const { return NightlyBase+NightlyPerRoom*Staying(); }
    // Staff wages owed each night, set when someone is hired or let go.
    int32 Payroll=0;
    // Tonight's wages stay owed once someone has worked today, even if they are let go before the close.
    int32 WagesOwed=0;
    // Rooms the housekeeper made ready, by day, for the summary.
    TMap<int32,int32> StaffRooms;
    int32 WagesTonight() const { return FMath::Max(Payroll,WagesOwed); }
    // The day whose summary is waiting on the desk screen, or 0 when none is.
    int32 Report=0;
    // Close the night: pay the running costs on the day that is ending, then open the next day
    // with that day's summary on screen. A night needs at least one guest, so it never runs empty.
    bool EndNight()
    {
        if(Due()!=INDEX_NONE || !Staying() || Report) return false;
        Books.Record(Day,ELedger::Running,-RunningCost());
        if(const int32 Wages=WagesTonight()) Books.Record(Day,ELedger::Wages,-Wages);
        WagesOwed=Payroll;
        Report=Day;
        ++Day;
        ConfirmMorning=false;
        Selected=INDEX_NONE;
        return true;
    }

    // Rooms 101 and 102 share a wall with the office until they are soundproofed.
    bool Soundproofed[2]={false,false};
    bool Quiet(int32 Room) const { return Room>=2 || (Room>=0 && Soundproofed[Room]); }
    int32 UpgradesLeft() const { return int32(!Soundproofed[0])+int32(!Soundproofed[1]); }
    // The next room that can take the upgrade now: not done yet and with nobody staying in it.
    int32 UpgradeTarget() const
    {
        for(int32 I=0;I<2;++I)
            if(!Soundproofed[I] && Stays[I].Visitor==INDEX_NONE) return I;
        return INDEX_NONE;
    }
    bool Soundproof(int32 Room)
    {
        if(Room<0 || Room>=2 || Room!=UpgradeTarget()) return false;
        if(!Books.Spend(Day,ELedger::Upgrade,SoundproofCost)) return false;
        Soundproofed[Room]=true;
        return true;
    }

    FReview Review(int32 Visitor,int32 Room,int32 Rate) const
    {
        const FTraveler& Guest=Profile(Visitor);
        FReview R;
        R.Noisy=Guest.Quiet && !Quiet(Room);
        R.Pricey=Rate>Guest.Budget;
        R.Stars=5-int32(R.Noisy)-int32(R.Pricey);
        R.Tip=R.Stars==5?TipAmount:0;
        if(R.Noisy && R.Pricey) R.Quote=TEXT("Noisy, and more than I wanted to pay.");
        else if(R.Noisy) R.Quote=TEXT("I could hear the office all night.");
        else if(R.Pricey) R.Quote=TEXT("Nice room, but over my budget.");
        else if(Guest.Quiet && Room<2) R.Quote=TEXT("The new curtains kept it quiet. Thanks!");
        else if(Guest.Quiet) R.Quote=TEXT("Slept well. Nice and quiet.");
        else R.Quote=TEXT("Clean room at a fair price. Thanks!");
        return R;
    }
    static constexpr int32 FiveStarGoal=10;
    int32 FiveStarStays() const
    {
        int32 N=0;
        for(const FReceipt& R:Receipts) N+=R.Stars==5;
        return N;
    }
    // Room bills plus the tips forecast for everyone staying now: money that arrives at checkout.
    int32 DueAtCheckout() const
    {
        int32 Sum=0;
        for(int32 I=0;I<4;++I)
            if(Stays[I].Visitor!=INDEX_NONE)
                Sum+=Stays[I].Rate+Review(Stays[I].Visitor,I,Stays[I].Rate).Tip;
        return Sum;
    }
    // Checkouts paid on one business day, and what they say about how to do better.
    int32 Checkouts(int32 OnDay) const
    {
        int32 N=0;
        for(const FReceipt& R:Receipts) N+=R.Paid==OnDay;
        return N;
    }
    FString Advice(int32 OnDay) const
    {
        int32 Noisy=0,Pricey=0;
        for(const FReceipt& R:Receipts)
            if(R.Paid==OnDay) { Noisy+=R.Noisy; Pricey+=R.Pricey; }
        if(Noisy)
        {
            // Point at the fix that is actually left, never at the player when no quiet room was free.
            const FString Fix=UpgradesLeft()==2?TEXT("Soundproofing 101 or 102 on the computer fixes that."):
                UpgradesLeft()==1?FString::Printf(TEXT("Soundproofing Room %d on the computer fixes that."),Soundproofed[0]?102:101):
                FString(TEXT("Both rooms are soundproofed now, so it won't happen again."));
            return FString::Printf(TEXT("%d quiet guest%s stayed by the office and lost the tip.\n%s"),Noisy,Noisy==1?TEXT(""):TEXT("s"),*Fix);
        }
        if(Pricey)
            return FString::Printf(TEXT("%d guest%s paid over budget, so no tip.\nA cheaper room keeps them at 5 stars."),Pricey,Pricey==1?TEXT(""):TEXT("s"));
        if(!Checkouts(OnDay))
            return TEXT("Guests pay when they check out, so last night's stays\nshow up in this morning's takings.");
        return TEXT("Every guest got what they asked for. Nice work.");
    }
    float Rating() const
    {
        if(Receipts.IsEmpty()) return 0.f;
        int32 Sum=0;
        for(const FReceipt& R:Receipts) Sum+=R.Stars;
        return float(Sum)/Receipts.Num();
    }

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
        Stays[I]={Next,Rate(I),Day};
        for(int32 J=0;J<Count;++J)
        {
            Next=(Next+1)%Count;
            bool InHouse=false;
            for(const auto& S:Stays) InHouse|=S.Visitor==Next;
            if(!InHouse) break;
        }
        return true;
    }
    // Room payment and any tip are separate ledger entries, so the books show what the
    // guest's satisfaction was worth.
    bool Collect(int32 I,FRoomTurnover& Room)
    {
        if(I<0 || I>=4 || Due()!=I) return false;
        const FStay Bill=Stays[I];
        const auto& Guest=Profile(Bill.Visitor);
        if(!Room.Checkout(uint8(Guest.Turnover|(Guest.LateNights?Chore::Repair:0)))) return false;
        const FReview R=Review(Bill.Visitor,I,Bill.Rate);
        Receipts.Add({Bill.Visitor,I,Bill.Rate,Bill.Night,R.Stars,R.Tip,R.Quote,R.Noisy,R.Pricey,Day});
        Books.Record(Day,ELedger::RoomPayment,Bill.Rate);
        if(R.Tip) Books.Record(Day,ELedger::Tip,R.Tip);
        Stays[I]=FStay{};
        return true;
    }
    static constexpr double PanelX=300;
    // Rows sit a little higher than before to leave two lines for the guest's forecast or review.
    static constexpr double RowTop=-113;
    static constexpr double RowStep=53;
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
