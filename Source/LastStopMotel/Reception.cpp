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
        {TEXT("Cal Bennett"),TEXT("Photographer"),TEXT("Could I stay away from the office?"),TEXT("445B83"),TEXT("814324"),TEXT("E3AE86"),85,Chore::Light,true},
        {TEXT("Ria Shah"),TEXT("Road trip"),TEXT("A clean bed for the night. About $75?"),TEXT("84628A"),TEXT("28202A"),TEXT("AD6D48"),75,Chore::Full,false},
        {TEXT("Sam Brooks"),TEXT("Sales rep"),TEXT("I'd prefer the quiet end of the building."),TEXT("3B6955"),TEXT("56413A"),TEXT("E3AD8B"),85,Chore::Light,true}
    };
    return Guests[Index];
}

FString AMotelSite::DeskStatus() const
{
    if(Walking()) return Destination<0?TEXT("Guest heading out"):
        FString::Printf(TEXT("Guest walking to %d"),101+Destination);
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
    if(Walking() || Button<0 || Button>5) return {};
    if(D.Report)
    {
        if(Button!=4) return {};
        D.Report=0;
        // The same button collects the first bill next, so make that a separate, deliberate click.
        Hands.Cursor={0,0};
        return {};
    }
    const int32 Due=D.Due();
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
        const auto& Guest=FReception::Profile(D.Customer());
        D.Note=FReception::Rate(Button)>Guest.Budget?TEXT("Above the guest's preferred price."):
            Guest.Quiet && Button<2?TEXT("Rooms 103 and 104 are quieter."):TEXT("This room matches the request.");
        return {};
    }
    if(D.ConfirmMorning)
    {
        if(!D.EndDay()) return {};
        // Overnight, guests may call about things they left behind.
        FindsNight();
        ShowCustomer();
        // Keep the pointer away from the payment button as the page changes.
        Hands.Cursor={0,0};
        // Every closed night is saved, so the next session can carry on from this morning.
        const FString Saved=SaveMotel();
        return Saved.StartsWith(TEXT("Saved"))?FString(TEXT("Night closed  /  Game saved")):Saved;
    }
    if(Due!=INDEX_NONE)
    {
        if(!D.Collect(Due,Rooms[Due])) return {};
        // Some guests leave something behind for whoever turns the room over.
        Finds.Leave(Due,D.Receipts.Last().Visitor,D.Receipts.Num()-1,D.Day,Rooms[Due].Left());
        Partial[Due]=FWorkProgress{};
        Fixtures[Due].Lamp->SetVisibility(false);
        Fixtures[Due].Shade->SetMaterial(0,Color(TEXT("BBBBA4")));
        Doors[Due].Open=false;
        Refresh(Due);
        PutAway();
        SendGuest(INDEX_NONE);
        const auto& Bill=D.Receipts.Last();
        return FString::Printf(TEXT("%d paid $%d   /   %d of 5 stars"),101+Due,Bill.Amount,Bill.Stars);
    }
    const int32 I=D.Selected;
    if(I==INDEX_NONE || !D.CheckIn(I,Rooms[I])) return {};
    D.Selected=INDEX_NONE;
    Doors[I].Open=false;
    Refresh(I);
    PutAway();
    SendGuest(I);
    return FString::Printf(TEXT("%s  /  Room %d"),FReception::Profile(D.Stays[I].Visitor).Name,101+I);
}


