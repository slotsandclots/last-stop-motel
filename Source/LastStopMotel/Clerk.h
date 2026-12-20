#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Reception.h"

// The front desk clerk, the second hire on the staff ladder (Staff page of the desk computer). The clerk
// stays behind the counter and does the desk's routine: collects the morning's bills, checks guests in at
// the owner's rates and books wake-up calls, so the owner can leave the lobby. Towel runs, room rates and
// ending the night stay with the owner, who can still do any of the desk work by hand.
// This header holds only the rules; MotelSite shows the figure and carries out what Work hands back.
enum class EClerkState : uint8 { Off, Idle, Serving, Napping, Stuck };
enum class EClerkJob : uint8 { None, Bill, WakeUp, CheckIn };

struct FClerkTask
{
    EClerkJob Job = EClerkJob::None;
    int32 Room = INDEX_NONE;
};

struct FDeskClerk
{
    static constexpr int32 Wage = FReception::WageOf(Crew::Clerk);
    // Seconds the clerk takes over each bill, check-in or call, before MotelSite applies its own pace.
    static constexpr float ServeSeconds = 6.f;
    // The clerk's one quirk, with an upside and a downside (blueprint section 9).
    // Upside: great with guests. Anyone the clerk checks in is happy to pay this much more than they hoped.
    static constexpr int32 Charm = 5;
    // Downside: naps on slow days. It is rare and never costs much: about one day in NapOdds is a sleepy
    // one, the clerk nods off at most once that day and only after NapAfter seconds with nothing to do,
    // wakes alone once something has waited NapPatience seconds, and wakes at once when the owner comes
    // to the desk. Wake-up calls are booked at closing time either way (CloseUp), so a nap never costs a star.
    static constexpr int32 NapOdds = 6;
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
    // While Stuck: true when no room is ready at all, false when the ready rooms would each cost a star.
    bool NoRoom = false;
    uint32 Seed = 0x51ED270Bu;

    bool Hired() const { return State != EClerkState::Off; }
    void Hire()
    {
        if (Hired()) return;
        const uint32 Kept = Seed;
        const int32 Count = Naps;
        *this = FDeskClerk{};
        Seed = Kept;
        Naps = Count;
        State = EClerkState::Idle;
    }
    void LetGo()
    {
        const uint32 Kept = Seed;
        const int32 Count = Naps;
        *this = FDeskClerk{};
        Seed = Kept;
        Naps = Count;
    }
    // A night has closed: decide whether the new day is a sleepy one.
    void NewDay()
    {
        if (!Hired()) return;
        Seed = Seed * 1664525u + 1013904223u;
        Sleepy = (Seed >> 16) % uint32(NapOdds) == 0;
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

    // What the waiting guest will pay the clerk without minding: what they hoped, plus the clerk's charm.
    static int32 Hopes(const FReception& Desk, int32 Guest) { return Desk.WillPay(Guest) + Charm; }
    // Whether the clerk would give this room to the waiting guest: it is ready and costs no star, neither
    // for the price nor for office noise. The clerk never sells a room that would lose the motel a star.
    static bool Suits(const FReception& Desk, const FRoomTurnover* Rooms, int32 Room)
    {
        const int32 Guest = Desk.Customer();
        if (Room < 0 || Room >= 4 || Guest == INDEX_NONE || Desk.Due() != INDEX_NONE) return false;
        if (!Rooms[Room].Available() || Desk.Stays[Room].Visitor != INDEX_NONE || Desk.TooDear(Room)) return false;
        if (Desk.Price(Room) > Hopes(Desk, Guest)) return false;
        return !(FReception::Profile(Guest).Quiet && Desk.Noisy(Room));
    }
    // The room the clerk offers the waiting guest, or INDEX_NONE when none suits. Guests who don't mind the
    // office get a room beside it, which keeps the quiet end free for those who do; after that, the dearest
    // room that suits. Avoid is the room the owner is standing in, which is never sold from under them.
    static int32 BestRoom(const FReception& Desk, const FRoomTurnover* Rooms, int32 Avoid)
    {
        int32 Best = INDEX_NONE, BestScore = -1;
        for (int32 I = 0; I < 4; ++I)
        {
            if (I == Avoid || !Suits(Desk, Rooms, I)) continue;
            const int32 Score = (Desk.Noisy(I) ? 1000 : 0) + Desk.Price(I);
            if (Score > BestScore) { Best = I; BestScore = Score; }
        }
        return Best;
    }
    // The next thing at the desk the clerk can do: bills first, then wake-up calls, then the waiting guest.
    // Nothing while the day's summary is still on the desk screen for the owner to read.
    static FClerkTask Next(const FReception& Desk, const FRoomTurnover* Rooms, int32 Avoid)
    {
        if (Desk.Report) return {};
        if (const int32 Due = Desk.Due(); Due != INDEX_NONE) return {EClerkJob::Bill, Due};
        for (int32 I = 0; I < 4; ++I)
            if (Desk.Asking(I, GuestAsk::WakeUp)) return {EClerkJob::WakeUp, I};
        if (Desk.Customer() == INDEX_NONE) return {};
        const int32 Room = BestRoom(Desk, Rooms, Avoid);
        return Room == INDEX_NONE ? FClerkTask{} : FClerkTask{EClerkJob::CheckIn, Room};
    }
    // A guest is at the counter and the clerk has no room to give them, so the owner has to step in.
    static bool NeedsOwner(const FReception& Desk, const FRoomTurnover* Rooms, int32 Avoid)
    {
        return !Desk.Report && Desk.Due() == INDEX_NONE && Desk.Customer() != INDEX_NONE && BestRoom(Desk, Rooms, Avoid) == INDEX_NONE;
    }

    // Advances the clerk by Dt seconds. Free is false while the desk can't be worked: a guest is still
    // walking away from the counter, or the owner is using the desk. Returns the job to carry out now,
    // or a task with Job None. The caller carries it out with Do, or its own version with the world's side.
    FClerkTask Work(float Dt, const FReception& Desk, const FRoomTurnover* Rooms, int32 Avoid, bool Free)
    {
        if (!Hired()) return {};
        const FClerkTask Task = Next(Desk, Rooms, Avoid);
        const bool Held = Task.Job == EClerkJob::None && NeedsOwner(Desk, Rooms, Avoid);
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
                NoRoom = true;
                for (int32 I = 0; I < 4; ++I) NoRoom &= I == Avoid || !Rooms[I].Available();
                return {};
            }
            State = EClerkState::Idle;
            // Time the owner spends at the desk doesn't count: nobody dozes off beside the boss.
            if (!Free) { Slack = 0; return {}; }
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
    static bool CheckIn(FReception& Desk, int32 Room, FRoomTurnover* Rooms)
    {
        if (!Suits(Desk, Rooms, Room) || !Desk.CheckIn(Room, Rooms[Room])) return false;
        Desk.Stays[Room].Budget += Charm;
        ++Desk.DeskServed;
        return true;
    }
    static bool Collect(FReception& Desk, int32 Room, FRoomTurnover* Rooms)
    {
        if (Room < 0 || Room >= 4 || !Desk.Collect(Room, Rooms[Room])) return false;
        ++Desk.DeskServed;
        return true;
    }
    static bool Do(const FClerkTask& Task, FReception& Desk, FRoomTurnover* Rooms)
    {
        switch (Task.Job)
        {
        case EClerkJob::Bill: return Collect(Desk, Task.Room, Rooms);
        case EClerkJob::WakeUp: return Desk.Answer(Task.Room, GuestAsk::WakeUp);
        case EClerkJob::CheckIn: return CheckIn(Desk, Task.Room, Rooms);
        default: return false;
        }
    }
    // Closing time: the clerk books every wake-up call still waiting, awake or not, before the owner
    // ends the night. Returns how many were booked.
    int32 CloseUp(FReception& Desk) const
    {
        int32 Booked = 0;
        if (!Hired()) return 0;
        for (int32 I = 0; I < 4; ++I) Booked += Desk.Answer(I, GuestAsk::WakeUp);
        return Booked;
    }

    // One line on what the clerk is doing, for the HUD and the Staff page.
    FString Status(const FReception& Desk, const FRoomTurnover* Rooms, int32 Avoid) const
    {
        switch (State)
        {
        case EClerkState::Off: return TEXT("Not hired");
        case EClerkState::Napping: return TEXT("Napping at the desk  /  Use the desk to wake them");
        case EClerkState::Stuck:
        {
            const int32 Guest = Desk.Customer();
            if (Guest == INDEX_NONE) break;
            return NoRoom ? FString::Printf(TEXT("No ready room for %s"), FReception::Profile(Guest).Name)
                : FString::Printf(TEXT("%s needs you  /  Free rooms would cost a star"), FReception::Profile(Guest).Name);
        }
        case EClerkState::Serving:
        {
            const FClerkTask Task = Next(Desk, Rooms, Avoid);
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
