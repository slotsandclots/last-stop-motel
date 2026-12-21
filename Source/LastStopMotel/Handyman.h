#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Reception.h"
#include "Machines.h"
#include "Repairs.h"

// The handyman, the third hire on the staff ladder (Staff page of the desk computer). They wait in the drinks
// corner, walk to whatever breaks (Repairs.h) and give it the same three goes with the toolbox as the owner,
// at a steady pace. Parts are bought from the till under the owner's own rules. Repairs are all they do.
// This header holds the rules and the way they walk; MotelSite moves the figure and asks Work what to do.
enum class EHandyState : uint8 { Off, Idle, Walking, Mending, Blocked };
// Why nothing broken can be mended right now: the till can't spare the parts, a guest is in the room, the
// vanity under the tap still needs scrubbing, or the owner is in the room.
enum class EHandyHold : uint8 { None, Money, Guest, Vanity, Owner };

// What one call to Work got done, for the notice and the scenery.
struct FHandyDeed
{
    // The thing that was mended, or INDEX_NONE. Bought is what this handyman paid for its parts, or 0 when
    // the owner had already bought them. Improved says it came back with something extra.
    int32 Mended = INDEX_NONE;
    int32 Bought = 0;
    bool Improved = false;
};

struct FHandyman
{
    static constexpr int32 Wage = FReception::WageOf(Crew::Handyman);
    // Seconds for each of a repair's three goes, before MotelSite applies its own pace.
    static constexpr float StepSeconds = 8.f;
    // The handyman's one quirk (blueprint section 9): they fix anything but now and then leave it "improved".
    // One repair in every ImproveOdds comes back with a small, useless extra (never their very first repair),
    // and each thing is improved at most once. It is only ever something to look at.
    static constexpr int32 ImproveOdds = 4;
    // With nobody staying, supplies may use the money kept back for the night, which includes the
    // handyman's own wage. It covers a case of each product, so buying parts never strands an empty motel.
    static_assert(FReception::NightlyCost + Wage >= 4 * FReception::RoomSupplies, "The night's reserve must still buy a case of each product");

    EHandyState State = EHandyState::Off;
    // The broken thing being walked to or mended, or INDEX_NONE for their spot in the drinks corner.
    int32 Thing = INDEX_NONE;
    // Seconds spent on the go in hand, and what they have paid for parts on this job.
    float Clock = 0;
    int32 Bought = 0;
    // While Blocked: what is waiting, and why.
    int32 Waiting = INDEX_NONE;
    EHandyHold Hold = EHandyHold::None;
    // Things mended since first being hired, and which repair of the current run of ImproveOdds is improved.
    int32 Mends = 0;
    int32 Slot = 0;
    // Things that wear an improvement, one bit each. It stays through later breakdowns, whoever mends them.
    uint16 Improved = 0;
    uint32 Seed = 0x2F6E2B1u;

    bool Hired() const { return State != EHandyState::Off; }
    // The count of repairs and the improvements stay through being let go and hired back.
    void Hire()
    {
        if (Hired()) return;
        Drop();
        State = EHandyState::Idle;
    }
    void LetGo()
    {
        Drop();
        State = EHandyState::Off;
    }

    // Why this broken thing can't be mended now. Avoid is the room the owner is in, which the handyman doesn't
    // walk into; Inside is set once they are already at the job, when the owner is welcome to join in.
    static EHandyHold Holding(int32 Which, const FReception& Desk, const FRepairs& Fix, const FRoomTurnover* Rooms, int32 Avoid, bool Inside = false)
    {
        if (const int32 Room = FRepairs::TapRoom(Which); Room != INDEX_NONE)
        {
            // The same as for the owner: a guest isn't disturbed, and cleaning never waits on a repair.
            if (Rooms[Room].State() == ERoomState::Occupied) return EHandyHold::Guest;
            if (Rooms[Room].Needs(Chore::Sink)) return EHandyHold::Vanity;
            if (Room == Avoid && !Inside) return EHandyHold::Owner;
        }
        if (Fix.NextStep(Which) == 0 && FRepairs::Parts(Which) > Desk.Budget(ELedger::Upgrades)) return EHandyHold::Money;
        return EHandyHold::None;
    }
    // Everything that can break, in the order it is worth mending: what costs sales first, as in FRepairs::First.
    static int32 InOrder(int32 I)
    {
        static const int32 Order[Fault::Count] = {Fault::Sign, Fault::DrinksMachine, Fault::IceMachine, 0, 1, 2, 3, Fault::WingTap, Fault::WingTap + 1};
        return Order[FMath::Clamp(I, 0, Fault::Count - 1)];
    }
    // The next thing to mend, or INDEX_NONE when nothing broken can be mended now.
    static int32 Next(const FReception& Desk, const FRepairs& Fix, const FRoomTurnover* Rooms, int32 Avoid)
    {
        for (int32 I = 0; I < Fault::Count; ++I)
            if (Fix.IsBroken(InOrder(I)) && Holding(InOrder(I), Desk, Fix, Rooms, Avoid) == EHandyHold::None) return InOrder(I);
        return INDEX_NONE;
    }

    // Advances the handyman by Dt seconds. There says whether the figure is standing at Thing. The goes
    // with the toolbox are counted on the thing itself (FRepairs::Progress), so the owner can lend a hand at
    // any point and the parts are only ever bought once.
    FHandyDeed Work(float Dt, FReception& Desk, FVending& Machines, FRepairs& Fix, const FRoomTurnover* Rooms, int32 Avoid, bool There)
    {
        if (!Hired()) return {};
        // Leave a job the owner has finished, or one that can't be carried on with.
        if (Thing != INDEX_NONE && (!Fix.IsBroken(Thing) || Holding(Thing, Desk, Fix, Rooms, Avoid, There) != EHandyHold::None)) Drop();
        Waiting = INDEX_NONE;
        Hold = EHandyHold::None;
        if (Thing == INDEX_NONE)
        {
            Thing = Next(Desk, Fix, Rooms, Avoid);
            if (Thing == INDEX_NONE)
            {
                // Money comes first: it is the one thing only the owner's next bill can fix.
                Waiting = Fix.First();
                for (int32 I = 0; I < Fault::Count; ++I)
                    if (Fix.IsBroken(InOrder(I)) && Holding(InOrder(I), Desk, Fix, Rooms, Avoid) == EHandyHold::Money) { Waiting = InOrder(I); break; }
                Hold = Waiting == INDEX_NONE ? EHandyHold::None : Holding(Waiting, Desk, Fix, Rooms, Avoid);
                State = Waiting == INDEX_NONE ? EHandyState::Idle : EHandyState::Blocked;
                return {};
            }
            There = false;
        }
        if (!There)
        {
            State = EHandyState::Walking;
            return {};
        }
        State = EHandyState::Mending;
        Clock += Dt;
        if (Clock < StepSeconds) return {};
        Clock = 0;
        const int32 Which = Thing;
        const bool First = Fix.NextStep(Which) == 0;
        const FRepairs::EFix Result = Fix.Fix(Which, Desk, Machines);
        if (First && (Result == FRepairs::EFix::Working || Result == FRepairs::EFix::Mended)) Bought = FRepairs::Parts(Which);
        if (Result != FRepairs::EFix::Mended) return {};
        FHandyDeed Deed;
        Deed.Mended = Which;
        Deed.Bought = Bought;
        Deed.Improved = Improve(Which);
        ++Desk.StaffMends;
        Drop();
        State = EHandyState::Idle;
        return Deed;
    }

    bool IsImproved(int32 Which) const { return FRepairs::Known(Which) && ((Improved >> Which) & 1); }
    // What each thing gains, to follow "Now with". The scenery is in Handyman.cpp.
    static const TCHAR* Extra(int32 Which)
    {
        static const TCHAR* Extras[Fault::Count] = {TEXT("a rubber duck"), TEXT("a spare tap"), TEXT("a paper umbrella"), TEXT("a dinner bell"),
            TEXT("a winter hat"), TEXT("an aerial"), TEXT("a weathervane"), TEXT("racing stripes"), TEXT("a tiny top hat")};
        return Extras[FMath::Clamp(Which, 0, Fault::Count - 1)];
    }
    // The notice for a finished job.
    static FString News(const FHandyDeed& Deed)
    {
        const FString What = FRepairs::Name(Deed.Mended);
        if (Deed.Improved) return FString::Printf(TEXT("Mended: %s  /  Now with %s"), *What, Extra(Deed.Mended));
        return Deed.Bought ? FString::Printf(TEXT("Handyman mended %s  /  $%d parts"), *What, Deed.Bought) : FString::Printf(TEXT("Handyman mended %s"), *What);
    }

    // Whether the owner needs to do something about it: only when the till can't spare the parts.
    bool NeedsOwner() const { return State == EHandyState::Blocked && Hold == EHandyHold::Money; }
    // One short line for the HUD and the Staff page. Strolling is set while the figure walks back to its spot.
    FString Status(const FRepairs& Fix, bool Strolling) const
    {
        switch (State)
        {
        case EHandyState::Off: return TEXT("Not hired");
        case EHandyState::Walking: if (Thing != INDEX_NONE) return FString::Printf(TEXT("Walking to %s"), *FRepairs::Name(Thing)); break;
        case EHandyState::Mending:
            if (Thing != INDEX_NONE) return FString::Printf(TEXT("Mending %s  /  %d of %d"), *FRepairs::Name(Thing), Fix.NextStep(Thing) + 1, FRepairs::Steps);
            break;
        case EHandyState::Blocked:
        {
            if (Waiting == INDEX_NONE) break;
            const FString What = FRepairs::Name(Waiting);
            if (Hold == EHandyHold::Money) return FString::Printf(TEXT("Needs $%d to mend %s"), FRepairs::Parts(Waiting), *What);
            if (Hold == EHandyHold::Guest) return FString::Printf(TEXT("%s  /  Guest staying"), *What);
            if (Hold == EHandyHold::Vanity) return FString::Printf(TEXT("%s  /  Scrub the vanity"), *What);
            if (Hold == EHandyHold::Owner) return FString::Printf(TEXT("Waiting for you to leave Room %d"), 101 + FRepairs::TapRoom(Waiting));
            break;
        }
        default: break;
        }
        return Strolling ? TEXT("Walking back to the machines") : TEXT("Nothing to mend");
    }

    // The way they walk, in the site's own space: along the walkway in front of the rooms, in and out through a
    // room's doorway, into the open drinks corner, and between the sign's posts and the building.
    static constexpr double Walkway = -100;
    static constexpr double CornerFrom = MotelPlan::FirstRooms * MotelPlan::RoomPitch, CornerTo = CornerFrom + MotelPlan::WingGap;
    static constexpr double CornerMouth = (CornerFrom + CornerTo) / 2;
    static constexpr double SignLane = -340, SignFront = -345;
    // Where they wait, clear of the machines' fronts and the bin.
    static FVector Home() { return {300, CornerMouth + 40, 0}; }
    // Where they stand to mend each thing, and what they face.
    static FVector Spot(int32 Which)
    {
        if (const int32 Room = FRepairs::TapRoom(Which); Room != INDEX_NONE) return {366, MotelPlan::RoomY(Room) + 92, 0};
        return Which == Fault::IceMachine ? FVector(205, 1978, 0) : Which == Fault::DrinksMachine ? FVector(95, 1980, 0) :
            Which == Fault::Sign ? FVector(SignFront, -414, 0) : Home();
    }
    static FVector Facing(int32 Which)
    {
        if (const int32 Room = FRepairs::TapRoom(Which); Room != INDEX_NONE) return {462, MotelPlan::RoomY(Room) + 68, 0};
        return Which == Fault::IceMachine ? FVector(205, 1883, 0) : Which == Fault::DrinksMachine ? FVector(95, 1885, 0) :
            Which == Fault::Sign ? FVector(-278, -414, 0) : FVector(Walkway, CornerMouth + 40, 0);
    }
    // The room a point is in, or INDEX_NONE. Beyond the front wall counts as the walkway.
    static int32 RoomAt(const FVector& P) { return P.X > -40 ? MotelPlan::RoomAtY(P.Y) : INDEX_NONE; }
    static bool InCorner(const FVector& P) { return P.X > -40 && P.Y > CornerFrom && P.Y < CornerTo; }
    // Points to walk through from Here to a broken thing, or back to their spot for INDEX_NONE.
    static void Path(const FVector& Here, int32 Which, TArray<FVector>& Out)
    {
        Out.Reset();
        const int32 From = RoomAt(Here), To = FRepairs::TapRoom(Which);
        const bool AtSign = Here.X < Walkway - 10, ToSign = Which == Fault::Sign, ToCorner = To == INDEX_NONE && !ToSign;
        if ((From != INDEX_NONE && From == To) || (InCorner(Here) && ToCorner))
        {
            // A step inside the doorway first, so nobody cuts through the door frame.
            if (From != INDEX_NONE && Here.X < 130) Out.Add(FVector(130, MotelPlan::DoorY(To), 0));
            Out.Add(Spot(Which));
            return;
        }
        if (AtSign && ToSign)
        {
            if (Here.X > SignFront + 20) Out.Add(FVector(SignFront, SignLane, 0));
            Out.Add(Spot(Which));
            return;
        }
        // Out to the walkway from wherever they are.
        if (From != INDEX_NONE)
        {
            if (Here.X > 130) Out.Add(FVector(130, MotelPlan::DoorY(From), 0));
            Out.Add(FVector(Walkway, MotelPlan::DoorY(From), 0));
        }
        else if (InCorner(Here)) Out.Add(FVector(Walkway, CornerMouth, 0));
        else if (AtSign)
        {
            if (Here.Y < SignLane - 1) Out.Add(FVector(SignFront, SignLane, 0));
            Out.Add(FVector(Walkway, SignLane, 0));
        }
        // Along it, then in.
        if (ToSign)
        {
            Out.Add(FVector(Walkway, SignLane, 0));
            Out.Add(FVector(SignFront, SignLane, 0));
        }
        else if (ToCorner) Out.Add(FVector(Walkway, CornerMouth, 0));
        else
        {
            Out.Add(FVector(Walkway, MotelPlan::DoorY(To), 0));
            Out.Add(FVector(130, MotelPlan::DoorY(To), 0));
        }
        Out.Add(Spot(Which));
    }

private:
    void Drop()
    {
        Thing = Waiting = INDEX_NONE;
        Clock = 0;
        Bought = 0;
        Hold = EHandyHold::None;
    }
    // Counts a finished repair and decides whether it comes back improved. Each run of ImproveOdds repairs has
    // one turn, on a repair the dice pick, so improvements neither bunch up nor vanish. A turn that lands on
    // something already improved passes.
    bool Improve(int32 Which)
    {
        if (Mends % ImproveOdds == 0)
        {
            Seed = Seed * 1664525u + 1013904223u;
            Slot = int32((Seed >> 16) % uint32(ImproveOdds));
        }
        const bool Turn = Mends % ImproveOdds == Slot && Mends >= 1;
        ++Mends;
        if (!Turn || IsImproved(Which)) return false;
        Improved = uint16(Improved | (1 << Which));
        return true;
    }
};
