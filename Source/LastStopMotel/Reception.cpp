#include "Reception.h"
#include "MotelSite.h"
#include "LobbyWay.h"
#include "MotelSound.h"
#include "VoiceBook.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
    // The bell, the till and the phone on the front desk, where the desk's sounds come from.
    const FVector DeskTop(212,-310+FReception::DeskShift,110);
}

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
        {TEXT("Dot Kowalski"),TEXT("Retired bookkeeper"),TEXT("One night, dear. I'll note the price."),TEXT("A8577E"),TEXT("C9C4BC"),TEXT("D9A583"),72,Chore::Light,false,GuestAsk::None,TEXT("Paid more than the book said")},
        // The seven VIPs (see Vip.h for their wishes and their lines). Buck's face is part of the costume.
        {TEXT("Rusty Dial"),TEXT("Regional radio DJ"),TEXT("On air at five. I've slept through it twice."),TEXT("C8552B"),TEXT("8A4A22"),TEXT("DDA37C"),90,Chore::Light,false,GuestAsk::WakeUp},
        {TEXT("Marge Pettibone"),TEXT("County fair pie champion"),TEXT("I won $70 and a ribbon. The ribbon stays."),TEXT("4F7CAC"),TEXT("D8D2C8"),TEXT("E6B497"),80,Chore::Full,false,GuestAsk::None,TEXT("Paid more than the prize money")},
        {TEXT("Buck the Jackalope"),TEXT("Minor league mascot"),TEXT("(Points at the suit. Points at the towels.)"),TEXT("A9794A"),TEXT("7D5631"),TEXT("C2966A"),85,Chore::Full,false,GuestAsk::Towels},
        {TEXT("The Gravel Saints"),TEXT("Comeback tour"),TEXT("Our rider is one line: a full snack machine."),TEXT("2E2A33"),TEXT("5B2E3E"),TEXT("C08A66"),95,Chore::Full,false,GuestAsk::None,TEXT("The drinks machine was short")},
        {TEXT("Pip Larkin"),TEXT("Travel vlogger"),TEXT("I need a room that looks good behind my head."),TEXT("E0B13A"),TEXT("33262B"),TEXT("A66B47"),100,Chore::Light,false,GuestAsk::None,TEXT("Wanted a room with a theme")},
        {TEXT("Ghost O'Clock"),TEXT("Ghost-hunting TV"),TEXT("Somewhere quiet. The mics hear everything."),TEXT("3C4A57"),TEXT("1F2226"),TEXT("E2B592"),95,Chore::Full,false,GuestAsk::None,TEXT("The microphones heard the office")},
        {TEXT("Lorenzo Dashwell"),TEXT("Film star, hiding"),TEXT("I'm a normal man named Norman. The far room?"),TEXT("1F2A44"),TEXT("3B2A20"),TEXT("C99468"),120,Chore::Light,false,GuestAsk::None,TEXT("Wanted the farthest room")}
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
    GuestSpeaks();
}

void AMotelSite::GuestSpeaks()
{
    // While the morning's summary is up the owner is reading, so they wait until it is put away.
    if(Register.Report || VisibleGuest==INDEX_NONE || VisibleGuest!=Register.Customer()) return;
    AMotelSound::Say(this,VisibleGuest,FVoiceBook::Card(Register,Regulars,Vips),FLobbyWay::Guest()+FVector(0,0,160));
}

FString AMotelSite::DeskClick(int32 Button)
{
    auto& D=Register;
    if(Walking() || Button<0 || Button>FReception::MatchButton) return {};
    if(D.Report)
    {
        if(Button!=4) return {};
        D.Report=0;
        // The same button collects the first bill next, so make that a separate, deliberate click.
        Hands.Cursor={0,0};
        GuestSpeaks();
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
            D.Note=D.Payroll||D.WagesDue?FString::Printf(TEXT("Room %d runs from $%d to $%d. The lowest covers power, wages and supplies."),101+Room,D.Lowest(Room),D.TopRate(Room)+Bonus):
                FString::Printf(TEXT("Room %d's rate runs from $%d to $%d a night."),101+Room,D.Lowest(Room),D.TopRate(Room)+Bonus);
            return {};
        }
        // A guest already in the room keeps the rate they agreed to; the new one is for the next sale.
        if(D.Stays[Room].Visitor!=INDEX_NONE)
            D.Note=FString::Printf(TEXT("Room %d's guest keeps $%d. The new rate starts with the next guest."),101+Room,D.Stays[Room].Rate);
        else if(Room==D.Selected)
        {
            // A regular's wish comes first; otherwise the usual advice, with a word about the room's theme.
            FString Wish=Regulars.Advice(D,Room);
            if(Wish.IsEmpty()) Wish=FVips::Advice(D,Room);
            D.Note=Wish.IsEmpty()?Themes.Advice(D,Room):Themes.FanNote(Wish,D,Room);
        }
        else D.Note.Empty();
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
    if(Button==FReception::MatchButton)
    {
        const int32 Ask=FDeskOffer::Shown(D,&Regulars);
        return Ask?CheckInGuest(D.Selected,false,Ask):FString();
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
            const FString Vip=FVips::DirtyAdvice(D,Row);
            D.Note=Rooms[Row].State()==ERoomState::Occupied?FString(TEXT("That room already has a guest.")):
                Vip.IsEmpty()?Regulars.DirtyAdvice(D,Row):Vip;
            return {};
        }
        if(D.Customer()==INDEX_NONE)
        {
            D.Note=FString::Printf(TEXT("No more guests today. %s"),D.NoMoreWhy());
            return {};
        }
        // A regular has a wish of their own, so the desk says how this room sits with it. Otherwise the
        // desk's advice, with a word about the room's theme when this guest loves it.
        FString Wish=Regulars.Advice(D,Row);
        if(Wish.IsEmpty()) Wish=FVips::Advice(D,Row);
        D.Note=Wish.IsEmpty()?Themes.Advice(D,Row):Themes.FanNote(Wish,D,Row);
        // A guest who won't pay the room's own rate can still be matched, or the rate lowered with -.
        D.Selected=Row;
        return {};
    }
    if(D.ConfirmMorning)
    {
        if(D.Due()!=INDEX_NONE || !D.Staying()) return {};
        // An undercover critic notes what the owner could have mended or filled today, before tonight's bills.
        Critics.Dusk(D,Repairs,Vending);
        // Closing time: a clerk on staff books any wake-up call still waiting before the lights go out.
        const int32 Booked=Clerk.CloseUp(D);
        // A VIP's towels, wake-up call or snacks are settled now, before the machines sell.
        Vips.Dusk(D,Vending);
        // A dripping tap runs up the water bill overnight.
        Repairs.PayDrips(D);
        // Today's weekend event is over: it is judged on what was done and pays before the bills are due.
        // One that went well counts on the road to five stars.
        if(Events.Dusk(D,Rooms,Vending,Repairs,Store)) Fame.Host(Events.Last);
        // Guests use the ice and vending machines overnight, then the desk pays the night's bills.
        if(!Vending.CloseNight(D)) return {};
        // Anyone the till couldn't pay tonight has gone home.
        SendHome(D.WalkedOut);
        Clerk.NewDay();
        Runner.NewDay();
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
        // Now and then someone notable comes too. Their notices take turns with the regulars'.
        Vips.Morning(D,Vending,Regulars.News);
        // An organiser may leave an offer, and yesterday's event leaves the lot. None comes during the scripted
        // playtest, which counts cash.
        if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))) Events.Morning(D,Vending,Regulars.News);
        // Whoever turned up at 3 AM, now that everyone due by name is known. Nobody does during the scripted playtest,
        // which counts rooms and cash.
        if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))) SettleNight();
        ShowEvents();
        // The builders finish a stage of the pool, or leaves blow in. A handyman with nothing to mend skims it in time.
        if(SwimPool.Morning(D,D.Employs(Crew::Handyman) && !Repairs.Count(),Regulars.News))
        {
            ShowPool();
            NoteFame();
        }
        // The counter is wiped down for the morning.
        ClearBreakfast();
        ShowCustomer();
        AMotelSound::Play(this,EMotelSound::NightClose);
        // Cans the machine sold overnight, dropping one after another somewhere outside.
        if(Vending.Last.Night==D.Report && Vending.Last.Items>0) AMotelSound::Play(this,EMotelSound::Can,1.6f);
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
    if(RoomTheme::SuiteOf(Thanks.Theme)!=Suite::None)
        if(const TCHAR* Said=FRoomThemes::FanLine(D.Receipts.Last().Visitor)) Regulars.News.Add(FString(Said));
    // A suite's centrepiece plays up now and then. The room still sells; its fans wait for the owner to see to it.
    if(Thanks.Quirk!=Suite::None)
    {
        Regulars.News.Add(FString::Printf(TEXT("Room %d: %s"),101+Due,FSuites::Plan(Thanks.Quirk).Quirk));
        ShowSuites();
    }
    // A guest in a gold star room gives back the star for a call nobody answered.
    const bool Forgiven=GoldRooms.Forgive(D);
    // One who swam gives back a star for noise or a call nobody answered.
    const bool Dipped=SwimPool.Thank(D);
    // Breakfast before checkout: a tip, and for one the owner made, a star back.
    Kitchen.Thank(D);
    // An undercover critic gives themselves away on the way out. Their notice takes turns with the regulars'.
    const FString Unmasked=Critics.Review(D,Due);
    if(!Unmasked.IsEmpty()) Regulars.News.Add(Unmasked);
    // A regular remembers the stay and has something to say on the way out, whoever took the bill.
    Regulars.Remember(D);
    // A VIP who got their wish adds a big tip and, the first time, signs a photo for the lobby wall.
    const int32 Happy=Vips.Remember(D,Regulars.News);
    if(Hall.Hang(Happy,D.Day,D))
    {
        Regulars.News.Add(FHallOfFame::News(Happy));
        ShowFame();
    }
    if(ByClerk) ++D.DeskServed;
    // Some guests leave something behind for whoever turns the room over.
    Finds.Leave(Due,D.Receipts.Last().Visitor,D.Receipts.Num()-1,D.Day,Rooms[Due].Left());
    // Every review's stars count toward the motel's level.
    NoteLevel();
    // The morning's last bill can be the one that makes the motel famous.
    NoteFame();
    Partial[Due]=FWorkProgress{};
    Fixtures[Due].Lamp->SetVisibility(false);
    SetShade(Fixtures[Due],TEXT("BBBBA4"));
    // A guest who stayed up late may have blown the lamp's bulb.
    LateNight(Due,D.Receipts.Last().Visitor);
    // One left dark through the whole stay keeps its scorched shade.
    ShowBulb(Due);
    Doors[Due].Open=false;
    Refresh(Due);
    // The owner steps back from the desk; when the clerk did it, the owner is busy somewhere else.
    if(!ByClerk) PutAway();
    // Regulars and VIPs have a last word. A walk-in has said all they had to.
    const FString LastWord=FVoiceBook::Parting(D,Regulars,Happy!=INDEX_NONE);
    if(!LastWord.IsEmpty()) AMotelSound::Say(this,D.Receipts.Last().Visitor,LastWord,FLobbyWay::Guest()+FVector(0,0,160));
    SendGuest(INDEX_NONE);
    const auto& Bill=D.Receipts.Last();
    // The till, then what the guest thought of the stay. A critic showing who they are says more than either.
    AMotelSound::PlayAt(this,EMotelSound::Register,DeskTop);
    if(!Unmasked.IsEmpty()) AMotelSound::Play(this,EMotelSound::CriticReveal,.9f);
    else if(const EMotelSound Mood=FSoundBook::Review(Bill.Stars); Mood!=EMotelSound::Count) AMotelSound::PlayAt(this,Mood,DeskTop,.8f);
    const FString Why=FReception::Reasons(Bill);
    const FString Paid=Bill.Tip?FString::Printf(TEXT("%d paid $%d with a $%d tip   /   %d of 5 stars"),101+Due,Bill.Amount,Bill.Tip,Bill.Stars):
        FString::Printf(TEXT("%d paid $%d   /   %d of 5 stars"),101+Due,Bill.Amount,Bill.Stars);
    FString Notice=Why.IsEmpty()?Paid:Paid+TEXT("   /   ")+Why;
    if(Thanks.Theme!=RoomTheme::None)
    {
        Notice+=TEXT("   /   ");
        Notice+=FRoomThemes::ThanksText(Thanks);
    }
    if(Forgiven) Notice+=TEXT("   /   Gold star room: star back");
    if(Dipped) Notice+=TEXT("   /   Pool: star back");
    else if(Bill.Swam) { Notice+=TEXT("   /   "); Notice+=FSwimPool::Praise(Bill); }
    if(const FString Ate=FBreakfast::Praise(Bill); !Ate.IsEmpty()) Notice+=TEXT("   /   ")+Ate;
    return Notice;
}

FString AMotelSite::CheckInGuest(int32 I,bool ByClerk,int32 At)
{
    auto& D=Register;
    if(!Register.IsOpen(I) || Walking()) return {};
    if(VisibleGuest!=D.Customer()) ShowCustomer();
    // Owner or clerk, a regular's check-in notes whether the room and rate gave them their wish.
    if(!(ByClerk?FDeskClerk::CheckIn(D,I,Rooms,&Regulars):Regulars.CheckIn(D,I,Rooms[I],At))) return {};
    const FString Vip=Vips.Seat(D,I);
    // The first few through the door find room in the pool.
    const bool Swims=SwimPool.Swim(I,D);
    D.Selected=INDEX_NONE;
    // Any walk-in may be the critic, whoever checks them in. Nothing at the desk says so.
    Critics.Seat(D,I,Repairs,Bulbs.Overdue(I,D.Day));
    Doors[I].Open=false;
    Refresh(I);
    if(!ByClerk) PutAway();
    SendGuest(I);
    AMotelSound::PlayAt(this,EMotelSound::CheckIn,DeskTop);
    if(!Vip.IsEmpty()) return FString::Printf(TEXT("%s  /  Room %d  /  %s"),FReception::Profile(D.Stays[I].Visitor).Name,101+I,*Vip);
    if(Swims) return FString::Printf(TEXT("%s  /  Room %d, then the pool"),FReception::Profile(D.Stays[I].Visitor).Name,101+I);
    return FString::Printf(TEXT("%s  /  Room %d"),FReception::Profile(D.Stays[I].Visitor).Name,101+I);
}


