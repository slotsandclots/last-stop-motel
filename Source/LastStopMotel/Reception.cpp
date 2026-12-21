#include "Reception.h"
#include "MotelSite.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

const FTraveler& FReception::Profile(int32 Index)
{
    // The six walk-ins, then the three regulars (see Regulars.h for their wishes and their lines).
    static const FTraveler Guests[Everyone]={
        {TEXT("June Ellis"),TEXT("Road trip"),TEXT("Just one night. Nothing fancy, please."),TEXT("BA4D32"),TEXT("472E2A"),TEXT("CD895F"),79,Chore::Full,false,GuestAsk::Towels},
        {TEXT("Ben Ortiz"),TEXT("Field engineer"),TEXT("Early start tomorrow. Somewhere quiet?"),TEXT("217578"),TEXT("272629"),TEXT("B77455"),85,Chore::Light,true,GuestAsk::WakeUp},
        {TEXT("Maya Reed"),TEXT("Weekend traveler"),TEXT("What's your cheapest room tonight?"),TEXT("BE7634"),TEXT("2C2324"),TEXT("89513B"),70,Chore::Full,false,GuestAsk::None},
        {TEXT("Cal Bennett"),TEXT("Photographer"),TEXT("Could I stay away from the office?"),TEXT("445B83"),TEXT("814324"),TEXT("E3AE86"),85,Chore::Light,true,GuestAsk::Towels},
        {TEXT("Ria Shah"),TEXT("Road trip"),TEXT("A clean bed for the night, that's all."),TEXT("84628A"),TEXT("28202A"),TEXT("AD6D48"),75,Chore::Full,false,GuestAsk::None},
        {TEXT("Sam Brooks"),TEXT("Sales rep"),TEXT("I'd prefer the quiet end of the building."),TEXT("3B6955"),TEXT("56413A"),TEXT("E3AD8B"),85,Chore::Light,true,GuestAsk::WakeUp},
        // These three arrive with motel levels 2, 3 and 4 (Growth.h). Each hopes to pay more than the first six.
        // None of them asks for quiet: the motel has two quiet rooms, and the first six never bring more than
        // two quiet guests in a day.
        {TEXT("Opal Finch"),TEXT("Birdwatcher"),TEXT("I'm up at four for the roadrunners."),TEXT("6F7F3F"),TEXT("B9B4A8"),TEXT("D9A27E"),90,Chore::Light,false,GuestAsk::WakeUp},
        {TEXT("Gus Novak"),TEXT("Touring accordionist"),TEXT("The accordion needs its own pillow."),TEXT("8E2F3C"),TEXT("2B2422"),TEXT("C98F6B"),95,Chore::Full,false,GuestAsk::Towels},
        {TEXT("Lena Marsh"),TEXT("Antique picker"),TEXT("Is the lobby lamp for sale? A room, then."),TEXT("7A5C8E"),TEXT("6B3F2A"),TEXT("9C6244"),105,Chore::Light,false,GuestAsk::None},
        // The three regulars (see Regulars.h for their wishes and their lines).
        {TEXT("Dale Pruitt"),TEXT("Long-haul trucker"),TEXT("104, please. I can see my truck from there."),TEXT("8A3B2A"),TEXT("6B5A4B"),TEXT("C98F6B"),85,Chore::Light,false,GuestAsk::WakeUp,TEXT("Wanted Room 104")},
        {TEXT("Vern Whitlow"),TEXT("Ghost enthusiast"),TEXT("This place is haunted. Any room will do."),TEXT("4A4470"),TEXT("3A3330"),TEXT("E0B894"),80,Chore::Full,false,GuestAsk::Towels,TEXT("Had already investigated that room")},
        {TEXT("Dot Kowalski"),TEXT("Retired bookkeeper"),TEXT("One night, dear. I'll note the price."),TEXT("A8577E"),TEXT("C9C4BC"),TEXT("D9A583"),72,Chore::Light,false,GuestAsk::None,TEXT("Paid more than the book said")}
    };
    return Guests[Index];
}

FString AMotelSite::DeskStatus() const
{
    if(Walking()) return Destination<0?TEXT("Guest heading out"):
        FString::Printf(TEXT("Guest walking to %d"),101+Destination);
    if(Register.Due()!=INDEX_NONE)
        return FString::Printf(TEXT("Checkout  /  %d"),101+Register.Due());
    if(Register.FirstAsk()!=INDEX_NONE)
    {
        const int32 I=Register.FirstAsk();
        return FString::Printf(TEXT("Room %d wants %s"),101+I,FReception::AskText(Register.Stays[I].Ask));
    }
    if(Register.Customer()==INDEX_NONE) return Register.Staying()>=Register.Rooms()?TEXT("No vacancy"):TEXT("No more guests today");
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
    if(Walking() || Button<0 || Button>FReception::LastButton) return {};
    if(D.Report)
    {
        if(Button!=4) return {};
        D.Report=0;
        // The same button collects the first bill next, so make that a separate, deliberate click.
        Hands.Cursor={0,0};
        return {};
    }
    const int32 Due=D.Due();
    if(FReception::MinusOf(Button)!=INDEX_NONE || FReception::PlusOf(Button)!=INDEX_NONE)
    {
        if(D.ConfirmMorning) return {};
        const bool Up=FReception::PlusOf(Button)!=INDEX_NONE;
        const int32 Room=Up?FReception::PlusOf(Button):FReception::MinusOf(Button);
        if(!D.IsOpen(Room)) return {};
        if(!D.SetRate(Room,Up?1:-1))
        {
            // A refurbished room's range includes its bonus, so say the prices the desk actually shows.
            const int32 Bonus=D.IsRefurbished(Room)?FReception::RefurbBonus:0;
            D.Note=D.Payroll||D.WagesDue?FString::Printf(TEXT("Room %d runs from $%d to $%d. The lowest covers power, wages and supplies."),101+Room,D.Lowest(Room),FReception::MaxRate+Bonus):
                FString::Printf(TEXT("Room %d's rate runs from $%d to $%d a night."),101+Room,D.Lowest(Room),FReception::MaxRate+Bonus);
            return {};
        }
        // A guest already in the room keeps the rate they agreed to; the new one is for the next sale.
        if(D.Stays[Room].Visitor!=INDEX_NONE)
            D.Note=FString::Printf(TEXT("Room %d's guest keeps $%d. The new rate starts with the next guest."),101+Room,D.Stays[Room].Rate);
        else if(Room==D.Selected)
        {
            // A regular's wish comes first; otherwise the usual advice, with a word about the room's theme.
            const FString Wish=Regulars.Advice(D,Room);
            D.Note=Wish.IsEmpty()?Themes.Advice(D,Room):Wish;
        }
        else D.Note.Empty();
        if(D.Selected==Room && D.TooDear(Room)) D.Selected=INDEX_NONE;
        return FString::Printf(TEXT("Room %d  /  $%d a night"),101+Room,D.Price(Room));
    }
    if(Button==5)
    {
        if(Due!=INDEX_NONE || !D.Staying()) return {};
        D.ConfirmMorning=!D.ConfirmMorning;
        D.Selected=INDEX_NONE;
        D.Note.Empty();
        return {};
    }
    // A click on a room's row. Rooms 105 and 106 have rows only once the wing is open.
    const int32 Row=FReception::RowOf(Button);
    if(Button!=4 && !D.IsOpen(Row)) return {};
    if(Button!=4 && !D.ConfirmMorning && D.Answer(Row,GuestAsk::WakeUp))
    {
        D.Note=FString::Printf(TEXT("Wake-up call booked for Room %d."),101+Row);
        return FString::Printf(TEXT("Wake-up call booked  /  %d"),101+Row);
    }
    if(Button!=4)
    {
        if(Due!=INDEX_NONE || D.ConfirmMorning) return {};
        D.Selected=INDEX_NONE;
        if(!Rooms[Row].Available())
        {
            // With a regular waiting, a room still to be cleaned says whether it is the one they want.
            D.Note=Rooms[Row].State()==ERoomState::Occupied?FString(TEXT("That room already has a guest.")):
                Regulars.DirtyAdvice(D,Row);
            return {};
        }
        if(D.Customer()==INDEX_NONE)
        {
            D.Note=FString::Printf(TEXT("No more guests today. %s"),D.NoMoreWhy());
            return {};
        }
        // A regular has a wish of their own, so the desk says how this room sits with it. Otherwise the
        // desk's advice, with a word about the room's theme when this guest loves it.
        const FString Wish=Regulars.Advice(D,Row);
        D.Note=Wish.IsEmpty()?Themes.Advice(D,Row):Wish;
        // A guest who won't pay the rate isn't offered the room; lower it with - first.
        if(!D.TooDear(Row)) D.Selected=Row;
        return {};
    }
    if(D.ConfirmMorning)
    {
        if(D.Due()!=INDEX_NONE || !D.Staying()) return {};
        // An undercover critic notes what the owner could have mended or filled today, before tonight's bills.
        Critics.Dusk(D,Repairs,Vending);
        // Closing time: a clerk on staff books any wake-up call still waiting before the lights go out.
        const int32 Booked=Clerk.CloseUp(D);
        // A dripping tap runs up the water bill overnight.
        Repairs.PayDrips(D);
        // Guests use the ice and vending machines overnight, then the desk pays the night's bills.
        if(!Vending.CloseNight(D)) return {};
        // Anyone the till couldn't pay tonight has gone home.
        SendHome(D.WalkedOut);
        Clerk.NewDay();
        // Now and then something around the motel gives out overnight.
        RepairsNight();
        ShowMachines();
        ClearAsks();
        // Overnight, guests may call about things they left behind.
        FindsNight();
        // A star for something sent back can be the one that lifts the motel a level.
        NoteLevel();
        // Now and then one of the day's walk-ins is secretly a critic. The scripted playtest counts stars, so
        // none comes during it.
        if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))) Critics.Morning(D);
        // A regular who is due pulls in this morning.
        Regulars.Morning(D);
        ShowCustomer();
        // Keep the pointer away from the payment button as the page changes.
        Hands.Cursor={0,0};
        // Every closed night is saved, so the next session can carry on from this morning.
        const FString Saved=SaveMotel();
        if(!Saved.StartsWith(TEXT("Saved"))) return Saved;
        return Booked?FString::Printf(TEXT("Night closed  /  Clerk booked %d wake-up %s  /  Game saved"),Booked,Booked==1?TEXT("call"):TEXT("calls")):
            FString(TEXT("Night closed  /  Game saved"));
    }
    if(Due!=INDEX_NONE) return CollectBill(Due,false);
    return CheckInGuest(D.Selected,false);
}

FString AMotelSite::CollectBill(int32 Due,bool ByClerk)
{
    auto& D=Register;
    if(!Register.IsOpen(Due) || Walking()) return {};
    // The figure at the counter is the guest being dealt with, even if today's walk-ins just changed.
    if(VisibleGuest!=D.Customer()) ShowCustomer();
    // A guest who loved the room's theme adds a tip to the bill and forgives a star lost to noise or a missed call.
    FThemeThanks Thanks;
    if(!Themes.Collect(D,Due,Rooms[Due],&Thanks)) return {};
    // An undercover critic gives themselves away on the way out. Their notice takes turns with the regulars'.
    const FString Unmasked=Critics.Review(D,Due);
    if(!Unmasked.IsEmpty()) Regulars.News.Add(Unmasked);
    // A regular remembers the stay and has something to say on the way out, whoever took the bill.
    Regulars.Remember(D);
    if(ByClerk) ++D.DeskServed;
    // Some guests leave something behind for whoever turns the room over.
    Finds.Leave(Due,D.Receipts.Last().Visitor,D.Receipts.Num()-1,D.Day,Rooms[Due].Left());
    // Every review's stars count toward the motel's level.
    NoteLevel();
    Partial[Due]=FWorkProgress{};
    Fixtures[Due].Lamp->SetVisibility(false);
    Fixtures[Due].Shade->SetMaterial(0,Color(TEXT("BBBBA4")));
    Doors[Due].Open=false;
    Refresh(Due);
    // The owner steps back from the desk; when the clerk did it, the owner is busy somewhere else.
    if(!ByClerk) PutAway();
    SendGuest(INDEX_NONE);
    const auto& Bill=D.Receipts.Last();
    const FString Why=FReception::Reasons(Bill);
    const FString Paid=Bill.Tip?FString::Printf(TEXT("%d paid $%d with a $%d tip   /   %d of 5 stars"),101+Due,Bill.Amount,Bill.Tip,Bill.Stars):
        FString::Printf(TEXT("%d paid $%d   /   %d of 5 stars"),101+Due,Bill.Amount,Bill.Stars);
    FString Notice=Why.IsEmpty()?Paid:Paid+TEXT("   /   ")+Why;
    if(Thanks.Theme!=RoomTheme::None)
    {
        Notice+=TEXT("   /   ");
        Notice+=FRoomThemes::ThanksText(Thanks);
    }
    return Notice;
}

FString AMotelSite::CheckInGuest(int32 I,bool ByClerk)
{
    auto& D=Register;
    if(!Register.IsOpen(I) || Walking()) return {};
    if(VisibleGuest!=D.Customer()) ShowCustomer();
    // Owner or clerk, a regular's check-in notes whether the room and rate gave them their wish.
    if(!(ByClerk?FDeskClerk::CheckIn(D,I,Rooms,&Regulars):Regulars.CheckIn(D,I,Rooms[I]))) return {};
    D.Selected=INDEX_NONE;
    // Any walk-in may be the critic, whoever checks them in. Nothing at the desk says so.
    Critics.Seat(D,I,Repairs);
    Doors[I].Open=false;
    Refresh(I);
    if(!ByClerk) PutAway();
    SendGuest(I);
    return FString::Printf(TEXT("%s  /  Room %d"),FReception::Profile(D.Stays[I].Visitor).Name,101+I);
}


