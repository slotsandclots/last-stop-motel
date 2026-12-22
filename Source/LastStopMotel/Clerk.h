#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Offer.h"
#include "Reception.h"
#include "Regulars.h"
#include "Themes.h"
#include "Vip.h"

// The front desk clerk, the second hire on the staff ladder (Staff page of the desk computer). The clerk
// stays behind the counter and does the desk's routine: collects the morning's bills, checks each guest in at
// what they hope to pay, as the desk's Match button does (Offer.h), and books wake-up calls, so the owner can leave
// the lobby. The rates on the board are for the owner's own check-ins, so a clerk never sells for less than the owner
// would have. Towel runs and ending the night stay with the owner, who can still do any of the desk work by hand.
// This header holds only the rules; MotelSite shows the figure and carries out what Work hands back.
enum class EClerkState : uint8 { Off, Idle, Serving, Napping, Stuck };
enum class EClerkJob : uint8 { None, Bill, WakeUp, CheckIn };
// Why the clerk has no room for the guest at the counter: none is ready, the only one that would do is
// the room the owner is standing in, the ready ones hear the office and this guest wants quiet, or even the
// lowest rate of the ready ones is more than the guest will pay without minding (a poor rating does that), or the
// guest is a regular and no ready room is the one they wish for (Dale's 104, a room Vern hasn't investigated).
// Dot's wish is about the price, so the clerk asks no more than her book. A VIP is treated the same way (Vip.h).
// Saved: the last clean room is being kept for whoever turns up at 3 AM (NightDesk.h).
enum class EClerkHold : uint8 { None, NoRoom, OwnerInRoom, Noise, Price, Wish, Saved };

struct FClerkTask
{
    EClerkJob Job = EClerkJob::None;
    int32 Room = INDEX_NONE;
};

struct FDeskClerk
{
    static inline const int32& Wage = FReception::WagePay[Crew::Clerk];
    // Seconds the clerk takes over each bill, check-in or call, before MotelSite applies its own pace.
    static constexpr float ServeSeconds = 6.f;
    // The clerk's one quirk, with an upside and a downside (blueprint section 9).
    // Upside: great with guests. Anyone the clerk checks in is happy to pay this much more than they hoped.
    static constexpr int32 Charm = 5;
    // Downside: naps on slow days. It is rare and never costs much: one day in every NapOdds is a sleepy
    // one (never the first two after hiring), the clerk nods off at most once that day and only after
    // NapAfter seconds with nothing to do, wakes alone once something has waited NapPatience seconds, and
    // wakes at once when the owner comes to the desk. Wake-up calls are booked at closing time either way
    // (CloseUp), so a nap never costs a star.
    static inline int32 NapOdds = 6;
    static constexpr float NapAfter = 20.f;
    static constexpr float NapPatience = 12.f;

    EClerkState State = EClerkState::Off;
    // Seconds spent on the job in hand, seconds with nothing to do, and seconds something has waited on a nap.
    float Clock = 0;
    float Slack = 0;
    float Waited = 0;
    // Today is a sleepy day, and whether today's nap has already happened.
    bool Sleepy = false;
    bool Napped = false;
    // Naps so far, so the HUD can say so once each time.
    int32 Naps = 0;
    // The room a point is in or in the doorway of, in the building's own centimetres, or INDEX_NONE. Wider than
    // AMotelSite::InsideRoom, so a door never shuts on the owner. Outside the wall only the door opening counts,
    // not the walkway along the rooms.
    static int32 RoomHolding(double X, double Y)
    {
        const int32 Room = X < -60 || X > 510 ? INDEX_NONE : MotelPlan::RoomAtY(Y);
        return Room != INDEX_NONE && X < 0 && FMath::Abs(Y - MotelPlan::DoorY(Room)) >= 104 ? INDEX_NONE : Room;
    }
    // While Stuck: why there is no room for the waiting guest.
    EClerkHold Hold = EClerkHold::None;
    // Whether to keep the last clean room back tonight. Set by the site each tick.
    bool Saving = false;
    // Which room to sell last while Saving, or INDEX_NONE (FNightDesk::Keeps).
    int32 Keep = INDEX_NONE;
    // Nights closed since hiring, and which day of the current run of NapOdds days is the sleepy one.
    int32 Days = 0;
    int32 Slot = 0;
    uint32 Seed = 0x51ED270Bu;

    bool Hired() const { return State != EClerkState::Off; }
    // Letting the clerk go and hiring them back the same day changes nothing about their day: a sleepy
    // day stays sleepy and a nap already taken stays taken.
    void Hire()
    {
        if (Hired()) return;
        Clock = Slack = Waited = 0;
        Hold = EClerkHold::None;
        State = EClerkState::Idle;
    }
    void LetGo()
    {
        Clock = Slack = Waited = 0;
        Hold = EClerkHold::None;
        State = EClerkState::Off;
    }
    // A night has closed: decide whether the new day is a sleepy one. Each run of NapOdds days has
    // exactly one, on a day the dice pick, so naps neither bunch up nor vanish for weeks.
    void NewDay()
    {
        if (!Hired()) return;
        if (Days % NapOdds == 0)
        {
            Seed = Seed * 1664525u + 1013904223u;
            Slot = int32((Seed >> 16) % uint32(NapOdds));
        }
        Sleepy = Days % NapOdds == Slot && Days >= 2;
        ++Days;
        Napped = false;
        Clock = Slack = Waited = 0;
        State = EClerkState::Idle;
    }
    // The owner comes to the desk and the clerk jolts awake. Returns true when there was a nap to end.
    bool Wake()
    {
        if (State != EClerkState::Napping) return false;
        State = EClerkState::Idle;
        Slack = Waited = 0;
        return true;
    }

    // What the waiting guest will pay the clerk for a room without minding: what they hoped, plus the clerk's charm.
    static int32 Hopes(const FReception& Desk, int32 Guest, int32 Room) { return Desk.WillPayIn(Guest, Room) + Charm; }
    // What the clerk asks the waiting guest for a room: their budget and the charm on top, for this stay only.
    static int32 Asks(const FReception& Desk, int32 Room, const FRegulars* Book = nullptr) { return FDeskOffer::Rate(Desk, Room, Book, Charm); }
    // Whether the clerk would give this room to the waiting guest: it is ready and costs no star, neither
    // for the price nor for office noise. The clerk never sells a room that would lose the motel a star.
    // Book is the motel's regulars: the clerk never gives a regular a room or rate that misses their wish,
    // because that costs a star too. That guest waits for the owner instead.
    static bool Suits(const FReception& Desk, const FRoomTurnover* Rooms, int32 Room, const FRegulars* Book = nullptr)
    {
        const int32 Guest = Desk.Customer();
        if (!Desk.IsOpen(Room) || Guest == INDEX_NONE || Desk.Due() != INDEX_NONE) return false;
        if (!Rooms[Room].Available() || Desk.Stays[Room].Visitor != INDEX_NONE) return false;
        const int32 Ask = Asks(Desk, Room, Book);
        if (Ask > Hopes(Desk, Guest, Room)) return false;
        if (Book && !Book->Grants(Desk, FRegulars::Waiting(Desk), Room, Ask)) return false;
        // A VIP only gets a room that suits their wish, for the same reason.
        if (!FVips::Grants(Desk, FVips::Waiting(Desk), Room, Ask)) return false;
        return !(FReception::Profile(Guest).Quiet && Desk.Noisy(Room));
    }
    // A guest in a room they love tips and forgives a star, so it counts as this many dollars on top of the tip.
    static constexpr int32 FanWorth = 10;
    // Whether an easygoing guest can have this room without using up the last quiet one: it is by the office, or
    // another quiet room is still free.
    static bool Spares(const FReception& Desk, int32 Room)
    {
        if (Desk.Noisy(Room)) return true;
        for (int32 I = 0; I < Desk.Rooms(); ++I)
            if (I != Room && !Desk.Noisy(I) && Desk.Stays[I].Visitor == INDEX_NONE) return true;
        return false;
    }
    // The room the clerk offers the waiting guest, or INDEX_NONE when none suits. Guests who don't mind the
    // office get a room beside it, which keeps the quiet end free for those who do, or the room whose kit or suite they
    // love as long as that doesn't take the last quiet one. After that, the room that brings in the most, with a fan's
    // tip counted, and of two alike, the one with the higher rate on the board. Avoid is the room the owner is standing in, which is never sold from under them, and Keep is another to leave out.
    static int32 BestRoom(const FReception& Desk, const FRoomTurnover* Rooms, int32 Avoid, const FRegulars* Book = nullptr, const FRoomThemes* Decor = nullptr, int32 Keep = INDEX_NONE)
    {
        int32 Best = INDEX_NONE, BestScore = -1;
        for (int32 I = 0; I < Desk.Rooms(); ++I)
        {
            if (I == Avoid || I == Keep || !Suits(Desk, Rooms, I, Book)) continue;
            const bool Fan = Decor && Decor->Loves(Desk.Customer(), I);
            const int32 Worth = (Desk.Noisy(I) || (Fan && Spares(Desk, I)) ? 1000 : 0) + Asks(Desk, I, Book) + (Fan ? FRoomThemes::Kit(Decor->In(I)).Tip + FanWorth : 0);
            const int32 Score = Worth * 1000 + Desk.Price(I);
            if (Score > BestScore) { Best = I; BestScore = Score; }
        }
        return Best;
    }
    // The next thing at the desk the clerk can do: bills first, then wake-up calls, then the waiting guest.
    // Nothing while the day's summary is still on the desk screen for the owner to read.
    static FClerkTask Next(const FReception& Desk, const FRoomTurnover* Rooms, int32 Avoid, const FRegulars* Book = nullptr, const FRoomThemes* Decor = nullptr)
    {
        if (Desk.Report) return {};
        if (const int32 Due = Desk.Due(); Due != INDEX_NONE) return {EClerkJob::Bill, Due};
        for (int32 I = 0; I < Desk.Rooms(); ++I)
            if (Desk.Asking(I, GuestAsk::WakeUp)) return {EClerkJob::WakeUp, I};
        if (Desk.Customer() == INDEX_NONE) return {};
        const int32 Room = BestRoom(Desk, Rooms, Avoid, Book, Decor);
        return Room == INDEX_NONE ? FClerkTask{} : FClerkTask{EClerkJob::CheckIn, Room};
    }
    // A guest is at the counter and the clerk has no room to give them: why, or None when there is a
    // room, nobody is waiting or the desk is busy with something else.
    static EClerkHold Holding(const FReception& Desk, const FRoomTurnover* Rooms, int32 Avoid, const FRegulars* Book = nullptr)
    {
        const int32 Guest = Desk.Customer();
        if (Desk.Report || Desk.Due() != INDEX_NONE || Guest == INDEX_NONE || BestRoom(Desk, Rooms, Avoid, Book) != INDEX_NONE) return EClerkHold::None;
        if (BestRoom(Desk, Rooms, INDEX_NONE, Book) != INDEX_NONE) return EClerkHold::OwnerInRoom;
        // A regular or a VIP only counts the ready rooms that give them their wish. One about the price is always
        // met, so the others are waiting for the right room to be made ready.
        const int32 R = Book ? FRegulars::Waiting(Desk) : INDEX_NONE;
        const int32 Vip = FVips::Waiting(Desk);
        bool Ready = false, Affordable = false, Wrong = false;
        for (int32 I = 0; I < Desk.Rooms(); ++I)
        {
            if (!Rooms[I].Available() || Desk.Stays[I].Visitor != INDEX_NONE) continue;
            const int32 Ask = Asks(Desk, I, Book);
            if (!(Vip != INDEX_NONE ? FVips::Grants(Desk, Vip, I, Ask) : R == INDEX_NONE || Book->Grants(Desk, R, I, Ask))) { Wrong = true; continue; }
            Ready = true;
            Affordable |= Ask <= Hopes(Desk, Guest, I);
        }
        if (!Ready) return Wrong ? EClerkHold::Wish : EClerkHold::NoRoom;
        return Affordable ? EClerkHold::Noise : EClerkHold::Price;
    }
    static bool NeedsOwner(const FReception& Desk, const FRoomTurnover* Rooms, int32 Avoid, const FRegulars* Book = nullptr)
    {
        return Holding(Desk, Rooms, Avoid, Book) != EClerkHold::None;
    }

    // Whether the clerk leaves the waiting walk-in waiting: one clean room is left, it is being kept, and somebody is
    // staying already, so the night can end. A regular or a VIP is always served.
    bool Saves(const FReception& Desk, const FRoomTurnover* Rooms) const
    {
        if (!Saving || !Desk.Staying() || Desk.Customer() == INDEX_NONE || Desk.Customer() >= FReception::Count) return false;
        int32 Clean = 0;
        for (int32 I = 0; I < Desk.Rooms(); ++I) Clean += Rooms[I].Available() && Desk.Stays[I].Visitor == INDEX_NONE;
        return Clean == 1;
    }

    // Advances the clerk by Dt seconds. Free is false while the desk can't be worked: a guest is still
    // walking away from the counter, or the owner is using the desk. Returns the job to carry out now,
    // or a task with Job None. The caller carries it out with Do, or its own version with the world's side.
    FClerkTask Work(float Dt, const FReception& Desk, const FRoomTurnover* Rooms, int32 Avoid, bool Free, const FRegulars* Book = nullptr, const FRoomThemes* Decor = nullptr)
    {
        if (!Hired()) return {};
        FClerkTask Task = Next(Desk, Rooms, Avoid, Book, Decor);
        // A walk-in gets any other room that suits before the one worth keeping.
        if (Saving && Task.Job == EClerkJob::CheckIn && Task.Room == Keep && Desk.Customer() < FReception::Count)
            if (const int32 Other = BestRoom(Desk, Rooms, Avoid, Book, Decor, Keep); Other != INDEX_NONE) Task.Room = Other;
        const bool Kept = Task.Job == EClerkJob::CheckIn && Saves(Desk, Rooms);
        if (Kept) Task = FClerkTask{};
        const EClerkHold Why = Kept ? EClerkHold::Saved : Task.Job == EClerkJob::None ? Holding(Desk, Rooms, Avoid, Book) : EClerkHold::None;
        const bool Held = Why != EClerkHold::None;
        Hold = Why;
        if (State == EClerkState::Napping)
        {
            // A ringing phone, a bill or a guest clearing their throat wakes the clerk before long.
            if (Task.Job == EClerkJob::None && !Held) { Waited = 0; return {}; }
            Waited += Dt;
            if (Waited < NapPatience) return {};
            Wake();
        }
        if (Task.Job == EClerkJob::None)
        {
            Clock = 0;
            if (Held)
            {
                State = EClerkState::Stuck;
                Slack = 0;
                return {};
            }
            State = EClerkState::Idle;
            // Time the owner spends at the desk doesn't count: nobody dozes off beside the boss. Nor does
            // the wait for the owner to start the day.
            if (!Free || Desk.Report) { Slack = 0; return {}; }
            Slack += Dt;
            if (Sleepy && !Napped && Slack >= NapAfter)
            {
                State = EClerkState::Napping;
                Napped = true;
                Waited = 0;
                ++Naps;
            }
            return {};
        }
        State = EClerkState::Serving;
        Slack = 0;
        if (!Free) return {};
        Clock += Dt;
        if (Clock < ServeSeconds) return {};
        Clock = 0;
        return Task;
    }

    // The rules' side of each job. Guests the clerk checks in were charmed into hoping to pay a little more.
    // With the regulars' book, a regular is seated through it so they remember the stay.
    static bool CheckIn(FReception& Desk, int32 Room, FRoomTurnover* Rooms, FRegulars* Book = nullptr)
    {
        if (!Suits(Desk, Rooms, Room, Book)) return false;
        const int32 Ask = Asks(Desk, Room, Book);
        if (!(Book ? Book->CheckIn(Desk, Room, Rooms[Room], Ask) : Desk.CheckIn(Room, Rooms[Room], Ask))) return false;
        Desk.Stays[Room].Budget += Charm;
        ++Desk.DeskServed;
        return true;
    }
    static bool Collect(FReception& Desk, int32 Room, FRoomTurnover* Rooms, FRegulars* Book = nullptr)
    {
        if (!Desk.IsOpen(Room) || !Desk.Collect(Room, Rooms[Room])) return false;
        if (Book) Book->Remember(Desk);
        ++Desk.DeskServed;
        return true;
    }
    static bool Do(const FClerkTask& Task, FReception& Desk, FRoomTurnover* Rooms, FRegulars* Book = nullptr)
    {
        switch (Task.Job)
        {
        case EClerkJob::Bill: return Collect(Desk, Task.Room, Rooms, Book);
        case EClerkJob::WakeUp: return Desk.Answer(Task.Room, GuestAsk::WakeUp);
        case EClerkJob::CheckIn: return CheckIn(Desk, Task.Room, Rooms, Book);
        default: return false;
        }
    }
    // Closing time: the clerk books every wake-up call still waiting, awake or not, before the owner
    // ends the night. Returns how many were booked.
    int32 CloseUp(FReception& Desk) const
    {
        int32 Booked = 0;
        if (!Hired()) return 0;
        for (int32 I = 0; I < Desk.Rooms(); ++I) Booked += Desk.Answer(I, GuestAsk::WakeUp);
        return Booked;
    }

    // Whether the stuck clerk needs the owner to decide something at the desk. Waiting for a room to be
    // cleaned, or for the owner to step out of one, is an ordinary part of the day.
    bool NeedsDecision() const { return State == EClerkState::Stuck && (Hold == EClerkHold::Noise || Hold == EClerkHold::Price); }

    // One short line on what the clerk is doing, for the HUD and the Staff page.
    FString Status(const FReception& Desk, const FRoomTurnover* Rooms, int32 Avoid, const FRegulars* Book = nullptr) const
    {
        switch (State)
        {
        case EClerkState::Off: return TEXT("Not hired");
        case EClerkState::Napping: return TEXT("Napping  /  The desk wakes them");
        case EClerkState::Stuck:
        {
            const int32 Guest = Desk.Customer();
            if (Guest == INDEX_NONE) break;
            const TCHAR* Name = FReception::Profile(Guest).Name;
            if (Hold == EClerkHold::Saved) return TEXT("Keeping a room free for 3 AM");
            if (Hold == EClerkHold::OwnerInRoom && Avoid != INDEX_NONE) return FString::Printf(TEXT("Waiting for you to leave Room %d"), 101 + Avoid);
            if (const int32 Vip = FVips::Waiting(Desk); Hold == EClerkHold::Wish && Vip != INDEX_NONE)
                return FString::Printf(TEXT("%s: %s"), Name, *FVips::Wants(Desk, Vip));
            if (Hold == EClerkHold::Wish)
                return FRegulars::Waiting(Desk) == FRegulars::Dale ? FString(TEXT("Dale is waiting for Room 104")) : FString::Printf(TEXT("%s wants a room he hasn't checked"), Name);
            if (Hold == EClerkHold::Noise) return FString::Printf(TEXT("%s needs a quiet room"), Name);
            if (Hold == EClerkHold::Price) return FString::Printf(TEXT("%s needs you at the desk"), Name);
            return FString::Printf(TEXT("%s is waiting for a room"), Name);
        }
        case EClerkState::Serving:
        {
            const FClerkTask Task = Next(Desk, Rooms, Avoid, Book);
            if (Task.Job == EClerkJob::Bill) return FString::Printf(TEXT("Checking out Room %d"), 101 + Task.Room);
            if (Task.Job == EClerkJob::WakeUp) return FString::Printf(TEXT("Booking Room %d's wake-up call"), 101 + Task.Room);
            if (Task.Job == EClerkJob::CheckIn && Desk.Customer() != INDEX_NONE)
                return FString::Printf(TEXT("Checking in %s"), FReception::Profile(Desk.Customer()).Name);
            break;
        }
        default: break;
        }
        return Desk.Report ? TEXT("Waiting for you to start the day") : TEXT("Minding the front desk");
    }
};
