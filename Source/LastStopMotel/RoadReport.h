#pragma once
#include "CoreMinimal.h"

// The morning road report: a short piece of local news on the lobby radio that changes who stops at
// the motel that day. It can bring one guest more or fewer than the rating alone would, put one kind
// of guest at the front of the line, and nudge what guests hope to pay.
//
// The report depends only on the day number, so it needs nothing in the save and the same day always
// has the same news. The desk (Reception.h) applies it; this file only says what the news is.

// Which guests a report sends to the front of the line.
enum class ERoadCrowd : uint8
{
    Anyone,
    // Guests who ask for a quiet room: the ones travelling for work.
    Quiet,
    // Guests who don't mind the office next door: road trippers and weekenders.
    Easygoing
};

struct FRoadReport
{
    // A few words for tight spots on the desk screen.
    const TCHAR* Title;
    // What the radio says.
    const TCHAR* Headline;
    // Walk-ins added to (or taken from) the number the motel's rating brings.
    int32 Guests;
    ERoadCrowd Crowd;
    // Dollars added to (or taken from) what every guest hopes to pay today.
    int32 Pay;

    static constexpr int32 Count=10;
    // A new owner's first mornings are ordinary, so the first shifts teach the usual rules.
    static constexpr int32 OrdinaryDays=3;
    // The most a report moves a guest's budget either way. Always less than the desk's $20 stretch.
    static constexpr int32 MostPay=5;

    static const FRoadReport& Story(int32 Index)
    {
        // Three ordinary days, one slow one, two busy ones, and four that change who comes first or what
        // they pay. Only one story in ten costs a guest, because a full motel has no room to gain one.
        static const FRoadReport Stories[Count]={
            {TEXT("Clear roads"),TEXT("Nothing to report. The highway is, once again, a highway."),0,ERoadCrowd::Anyone,0},
            {TEXT("Slow news day"),TEXT("Top story: a tumbleweed crossed Main Street. It looked both ways."),0,ERoadCrowd::Anyone,0},
            {TEXT("Rubber duck spill"),TEXT("4,000 rubber ducks spilled at the off-ramp. Families are stopping."),0,ERoadCrowd::Easygoing,0},
            {TEXT("Cows on the highway"),TEXT("Cows are standing on the highway. Whoever gets past wants a bed."),-1,ERoadCrowd::Anyone,MostPay},
            {TEXT("Interstate detour"),TEXT("The interstate is closed, and the detour runs right past your sign."),1,ERoadCrowd::Anyone,0},
            {TEXT("Long weekend"),TEXT("It's a long weekend. Half the state has packed a cooler and left."),1,ERoadCrowd::Easygoing,0},
            {TEXT("Stapler Expo"),TEXT("The Regional Stapler Expo is in town. Expense accounts are open."),0,ERoadCrowd::Quiet,MostPay},
            {TEXT("Rare bird sighting"),TEXT("A rare warbler was seen behind the gas station. Whisper, please."),0,ERoadCrowd::Quiet,0},
            {TEXT("Gas prices up"),TEXT("Gas prices jumped overnight. Drivers are counting their quarters."),0,ERoadCrowd::Anyone,-MostPay},
            {TEXT("Free pancake day"),TEXT("The diner up the road is giving away pancakes. No effect on traffic."),0,ERoadCrowd::Anyone,0}
        };
        return Stories[Index>=0 && Index<Count?Index:0];
    }

    // Which story runs on a day. After the ordinary first days, the stories are dealt like a deck of cards:
    // every ten days each story comes up exactly once, in an order that depends on which ten days they
    // are. So every stretch has the same mix of days, and no story runs two mornings in a row.
    static int32 IndexFor(int32 Day)
    {
        if(Day<=OrdinaryDays) return 0;
        const int32 Since=Day-OrdinaryDays-1;
        const int32 Deck=Since/Count, Card=Since%Count;
        const int32 Pick=Dealt(Deck,Card);
        if(Deck==0)
        {
            // The ordinary first days all run story 0, so the first deck must not open with it.
            if(Card>1 || Dealt(0,0)!=0) return Pick;
            return Dealt(0,1-Card);
        }
        // If a deck would open with the story the last one closed on, its first two cards swap.
        if(Card>1 || Dealt(Deck,0)!=Dealt(Deck-1,Count-1)) return Pick;
        return Dealt(Deck,1-Card);
    }
    static const FRoadReport& For(int32 Day) { return Story(IndexFor(Day)); }
    int32 Index() const { return int32(this-&Story(0)); }

    // True when the report changes nothing about the day.
    bool Ordinary() const { return !Guests && !Pay && Crowd==ERoadCrowd::Anyone; }
    // How many walk-ins come today, given how many the rating alone would bring and how many the motel
    // can take. Never fewer than one, so there is always someone to sell a room to.
    int32 Walkins(int32 Usual,int32 Most) const { return FMath::Clamp(Usual+Guests,1,FMath::Max(1,Most)); }
    // Whether today's news sends this guest to the front of the line.
    bool Favors(bool WantsQuiet) const
    {
        return Crowd==ERoadCrowd::Quiet?WantsQuiet:Crowd==ERoadCrowd::Easygoing?!WantsQuiet:false;
    }
    // What the news means for the desk today, in plain words. Says only what really changes: a busy road
    // can't bring a fifth guest to four rooms, and one guest always gets through.
    FString Effect(int32 Usual,int32 Most) const
    {
        const int32 Today=Walkins(Usual,Most);
        FString Text;
        auto Say=[&Text](const TCHAR* Part)
        {
            if(!Text.IsEmpty()) Text+=TEXT(" ");
            Text+=Part;
        };
        if(Today>Usual) Say(TEXT("One more guest than usual."));
        else if(Today<Usual) Say(TEXT("One guest fewer than usual."));
        if(Crowd==ERoadCrowd::Quiet) Say(TEXT("Guests wanting quiet come first."));
        else if(Crowd==ERoadCrowd::Easygoing) Say(TEXT("Easygoing road trippers come first."));
        if(Pay>0) Say(*FString::Printf(TEXT("Budgets are $%d higher."),Pay));
        else if(Pay<0) Say(*FString::Printf(TEXT("Budgets are $%d lower."),-Pay));
        if(Text.IsEmpty()) Text=Guests>0?TEXT("Busy roads, but the motel is already as full as it gets."):
            Guests<0?TEXT("Slow roads, but one guest always gets through."):TEXT("An ordinary day.");
        return Text;
    }

private:
    // The card at a position in a deck: a shuffle of the ten stories that depends only on the deck's number.
    static int32 Dealt(int32 Deck,int32 Card)
    {
        int32 Order[Count];
        for(int32 I=0;I<Count;++I) Order[I]=I;
        uint32 Seed=uint32(Deck)*2654435761u+0x9E3779B9u;
        for(int32 I=Count-1;I>0;--I)
        {
            // A small scrambler; the top bits are the well-mixed ones.
            Seed=Seed*1664525u+1013904223u;
            const int32 J=int32((Seed>>16)%uint32(I+1));
            const int32 Held=Order[I];
            Order[I]=Order[J];
            Order[J]=Held;
        }
        return Order[Card];
    }
};
