#include "Reception.h"
#include "MotelSite.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

const FTraveler& FReception::Profile(int32 Index)
{
    static const FTraveler Guests[Count]={
        {TEXT("June Ellis"),TEXT("Road trip"),TEXT("Just one night. I'd like to keep it under $80."),TEXT("BA4D32"),TEXT("472E2A"),TEXT("CD895F"),79,Chore::Full,false},
        {TEXT("Ben Ortiz"),TEXT("Field engineer"),TEXT("Early start tomorrow. Somewhere quiet?"),TEXT("217578"),TEXT("272629"),TEXT("B77455"),85,Chore::Light,true},
        {TEXT("Maya Reed"),TEXT("Weekend traveler"),TEXT("Is there a room for $70 or less?"),TEXT("BE7634"),TEXT("2C2324"),TEXT("89513B"),70,Chore::Full,false},
        {TEXT("Ria Shah"),TEXT("Road trip"),TEXT("A clean bed for the night. About $75?"),TEXT("84628A"),TEXT("28202A"),TEXT("AD6D48"),75,Chore::Full,false},
        {TEXT("Cal Bennett"),TEXT("Photographer"),TEXT("Could I stay away from the office?"),TEXT("445B83"),TEXT("814324"),TEXT("E3AE86"),85,Chore::Light,true},
        {TEXT("Sam Brooks"),TEXT("Sales rep"),TEXT("I'd prefer the quiet end of the building."),TEXT("3B6955"),TEXT("56413A"),TEXT("E3AD8B"),85,Chore::Light,true,true}
    };
    return Guests[Index];
}

FString AMotelSite::DeskStatus() const
{
    if(Walking())
    {
        const FString Who=FReception::FirstName(VisibleGuest);
        return Destination<0?FString::Printf(TEXT("%s heading out"),*Who):
            FString::Printf(TEXT("%s walking to %d"),*Who,101+Destination);
    }
    if(Register.Due()!=INDEX_NONE)
        return FString::Printf(TEXT("Checkout  /  %d"),101+Register.Due());
    if(Register.Staying()==4) return TEXT("No vacancy");
    return FString::Printf(TEXT("%s waiting"),FReception::Profile(Register.Customer()).Name);
}

void AMotelSite::OpenReception()
{
    Register.Selected=INDEX_NONE;
    Register.ConfirmMorning=false;
    Register.Note.Empty();
    Hands=FHandWork{};
    Hands.Room=0;
    Hands.Task=Chore::Reception;
    Hands.Frame({292,-282+FReception::DeskShift,151},{140,-343+FReception::DeskShift,137},755);
}

FString AMotelSite::DeskClick(int32 Button)
{
    auto& D=Register;
    if(Button<0 || Button>5) return {};
    // While a guest walks off, the player may already pick a room for the walk-in who is up next
    // (with its forecast); confirming waits until that guest is at the counter.
    if(Walking() && Button>=4) return {};
    const int32 Due=D.Due();
    // The day summary covers the whole screen until the player starts the new day.
    if(D.Report)
    {
        if(Button!=4) return {};
        D.Report=0;
        D.Note.Empty();
        Hands.Cursor={0,0};
        return {};
    }
    if(Button==5)
    {
        if(Due!=INDEX_NONE || !D.Staying()) return {};
        D.ConfirmMorning=!D.ConfirmMorning;
        D.Selected=INDEX_NONE;
        D.Note.Empty();
        return {};
    }
    if(Button!=4)
    {
        if(Due!=INDEX_NONE || D.ConfirmMorning) return {};
        D.Selected=INDEX_NONE;
        if(!Rooms[Button].Available())
        {
            D.Note=Rooms[Button].State()==ERoomState::Occupied?TEXT("That room already has a guest."):
                TEXT("Finish cleaning and inspect this room first.");
            return {};
        }
        D.Selected=Button;
        D.Note=Forecast(Button);
        return {};
    }
    if(D.ConfirmMorning)
    {
        if(!D.EndNight()) return {};
        ShowCustomer();
        // Keep the pointer away from the payment button as the page changes.
        Hands.Cursor={0,0};
        return {};
    }
    // The desk stays open after each sale, so the next guest can be served as soon as they step up.
    if(Due!=INDEX_NONE)
    {
        if(!D.Collect(Due,Rooms[Due])) return {};
        Partial[Due]=FWorkProgress{};
        Fixtures[Due].Lamp->SetVisibility(false);
        // A blown bulb leaves a scorched shade, so the broken lamp reads differently from one switched off.
        Fixtures[Due].Shade->SetMaterial(0,Color(Rooms[Due].Needs(Chore::Repair)?TEXT("77705F"):TEXT("BBBBA4")));
        Doors[Due].Open=false;
        Refresh(Due);
        SendGuest(INDEX_NONE);
        const auto& Bill=D.Receipts.Last();
        const FString Paid=Bill.Tip?FString::Printf(TEXT("Room %d paid $%d + $%d tip.   %d of 5 stars"),101+Due,Bill.Amount,Bill.Tip,Bill.Stars):
            FString::Printf(TEXT("Room %d paid $%d.   %d of 5 stars, no tip"),101+Due,Bill.Amount,Bill.Stars);
        // A late-night guest owns up to the blown bulb, so the player knows why the lamp needs fixing.
        const TCHAR* Said=FReception::Profile(Bill.Visitor).LateNights?TEXT("Up late working. Sorry, I blew the lamp bulb."):Bill.Quote;
        D.Note=FString::Printf(TEXT("%s\n%s: \"%s\""),*Paid,*FReception::FirstName(Bill.Visitor),Said);
        return Paid;
    }
    const int32 I=D.Selected;
    if(I==INDEX_NONE || !D.CheckIn(I,Rooms[I])) return {};
    D.Selected=INDEX_NONE;
    Doors[I].Open=false;
    Refresh(I);
    SendGuest(I);
    const int32 Guest=D.Stays[I].Visitor;
    D.Note=FString::Printf(TEXT("%s checked into %d. Payment is due at checkout."),FReception::Profile(Guest).Name,101+I);
    return FString::Printf(TEXT("%s  /  Room %d"),FReception::Profile(Guest).Name,101+I);
}

FString AMotelSite::Forecast(int32 Room) const
{
    const auto& D=Register;
    const int32 Guest=D.Customer();
    if(Guest==INDEX_NONE || Room<0 || Room>=4) return {};
    const FTraveler& T=FReception::Profile(Guest);
    const FString Who=FReception::FirstName(Guest);
    const FReview R=D.Review(Guest,Room,D.Rate(Room));
    if(R.Stars==5)
        return FString::Printf(TEXT("Matches %s's request.\nExpect 5 stars and a $%d tip."),*Who,FReception::TipAmount);
    if(R.Noisy && R.Pricey)
        return FString::Printf(TEXT("Near the office and over %s's $%d budget.\nExpect 3 stars and no tip."),*Who,T.Budget);
    if(R.Pricey)
        return FString::Printf(TEXT("$%d is over %s's $%d budget.\nExpect 4 stars and no tip."),D.Rate(Room),*Who,T.Budget);
    // A quiet guest in a room by the office. Say whether a quiet room could be made ready instead.
    int32 Ready=INDEX_NONE, Dirty=INDEX_NONE;
    for(int32 I=3;I>=0;--I)
    {
        if(!D.Quiet(I)) continue;
        if(Rooms[I].Available()) Ready=I;
        else if(Rooms[I].State()==ERoomState::Dirty) Dirty=I;
    }
    const FString Line=FString::Printf(TEXT("%s wants quiet. %d is next to the office."),*Who,101+Room);
    if(Ready!=INDEX_NONE)
        return FString::Printf(TEXT("%s\n4 stars, no tip. Quiet room %d is ready."),*Line,101+Ready);
    if(Dirty!=INDEX_NONE)
        return FString::Printf(TEXT("%s\n4 stars, no tip. Or clean %d first: %s will wait."),*Line,101+Dirty,*Who);
    // Only suggest the upgrade when it could be bought for this very room right now.
    if(D.UpgradeTarget()==Room && D.Books.Cash>=FReception::SoundproofCost)
        return FString::Printf(TEXT("%s\n4 stars, no tip. Soundproof %d first ($%d)?"),*Line,101+Room,FReception::SoundproofCost);
    return FString::Printf(TEXT("%s\n4 stars, no tip. Quiet rooms are full tonight."),*Line);
}


