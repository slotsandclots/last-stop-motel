#pragma once
#include "CoreMinimal.h"
#include "Reception.h"

// How the staff who come and go through the lobby get about without walking through the guest at the front desk,
// and the stock runner's whole route. Only points on the ground: MotelSite walks the figures along them. The
// guest's place is always kept clear, whether or not anyone is standing there, so nobody ever has to wait and
// nobody can get stuck waiting.
struct FLobbyWay
{
    // Where a guest waits at the counter. They leave straight out through the middle of the entrance.
    static FVector Guest() { return FVector(144, -281 + FReception::DeskShift, 0); }
    // How far from the middle of the guest the middle of anyone passing stays: two figures side by side.
    static constexpr double Clear = 62;
    // The staff use the shelf side of the entrance (the opening runs from Y -490 to -270).
    static FVector DoorIn() { return FVector(60, -450, 0); }
    static FVector DoorOut() { return FVector(-100, -450, 0); }
    // Where the walkway meets the drinks corner and the strip south of the building.
    static FVector CornerOut() { return FVector(-100, 1985, 0); }
    static FVector SouthOut() { return FVector(-100, -900, 0); }
    // Round the lobby end of the front desk, for a box left on the staff side.
    static FVector DeskFront() { return FVector(150, -540, 0); }
    static FVector DeskBack() { return FVector(330, -540, 0); }
    // The victory lap: once round the roadside sign.
    static constexpr int32 LapCount = 5;
    static FVector Lap(int32 I)
    {
        return I == 1 ? FVector(-400, -330, 0) : I == 2 ? FVector(-400, -660, 0) : I == 3 ? FVector(-180, -660, 0) : FVector(-180, -330, 0);
    }

    // The parts of the property the runner crosses between: the open walkway and lot, the lobby, the drinks
    // corner, and the strip south of the building. Boxes are never left in guest rooms.
    enum class EGround : uint8 { Open, Lobby, Corner, South };
    static EGround GroundAt(const FVector& P)
    {
        return P.X <= 0 ? EGround::Open : P.Y > 0 ? EGround::Corner : P.Y < -827 ? EGround::South : EGround::Lobby;
    }
    static bool BehindDesk(const FVector& P) { return P.X > 190 && P.Y > -500; }

    static double Flat(const FVector& A, const FVector& B) { return FMath::Sqrt(FMath::Square(A.X - B.X) + FMath::Square(A.Y - B.Y)); }
    // How close the straight walk from A to B comes to P.
    static double Passes(const FVector& A, const FVector& B, const FVector& P)
    {
        const double DX = B.X - A.X, DY = B.Y - A.Y, Long = DX * DX + DY * DY;
        const double T = Long > 0 ? FMath::Clamp(((P.X - A.X) * DX + (P.Y - A.Y) * DY) / Long, 0., 1.) : 0.;
        return Flat(FVector(A.X + DX * T, A.Y + DY * T, 0), P);
    }
    // A straight walk is fine when it keeps clear of the guest, or comes no nearer than where it starts or ends.
    static bool Free(const FVector& A, const FVector& B)
    {
        return Passes(A, B, Guest()) >= FMath::Min(Clear, FMath::Min(Flat(A, Guest()), Flat(B, Guest()))) - .5;
    }
    // From one place in the lobby to another, round the guest when they are in the way. The desk is on their
    // other side, so the way round is by the wall.
    static void Walk(const FVector& From, const FVector& To, TArray<FVector>& Out)
    {
        const FVector G = Guest();
        const FVector Ring[4] = {FVector(G.X + 6, G.Y - 81, 0), FVector(60, G.Y - 69, 0), FVector(60, G.Y + 69, 0), FVector(G.X + 6, G.Y + 81, 0)};
        int32 First = INDEX_NONE, Last = INDEX_NONE;
        if (!Free(From, To))
        {
            // The shortest way along the ring that is clear all through, in either direction.
            double Shortest = 0;
            for (int32 A = 0; A < 4; ++A)
                for (int32 B = 0; B < 4; ++B)
                {
                    if (!Free(From, Ring[A]) || !Free(Ring[B], To)) continue;
                    double Long = Flat(From, Ring[A]) + Flat(Ring[B], To);
                    for (int32 K = FMath::Min(A, B); K < FMath::Max(A, B); ++K) Long += Flat(Ring[K], Ring[K + 1]);
                    if (First != INDEX_NONE && Long >= Shortest) continue;
                    Shortest = Long;
                    First = A;
                    Last = B;
                }
        }
        if (First != INDEX_NONE)
            for (int32 K = First;; K += Last > First ? 1 : -1)
            {
                Out.Add(Ring[K]);
                if (K == Last) break;
            }
        Out.Add(To);
    }
    // Where to stand to lift a box: at arm's length, on the side they come from. In the lobby not on top of the
    // guest, inside the desk or in the wall; when a box is right by the guest, the side farthest from them.
    static constexpr double Arm = 50;
    static bool Standable(const FVector& P) { return P.X >= 25 && !(P.X > 172 && P.X < 310 && P.Y > -505 && P.Y < -130); }
    static FVector Stand(const FVector& Box, const FVector& From)
    {
        const double Far = Flat(From, Box);
        const FVector Near(Box.X + (From.X - Box.X) * Arm / Far, Box.Y + (From.Y - Box.Y) * Arm / Far, 0);
        if (GroundAt(Box) != EGround::Lobby || (Standable(Near) && Flat(Near, Guest()) >= Clear)) return Near;
        FVector Best = Near, Farthest = Near;
        double Trip = -1, Room = -1;
        for (int32 K = 0; K < 8; ++K)
        {
            constexpr double Slant = Arm * .70710678;
            const double X = K == 0 ? Arm : K == 4 ? -Arm : K == 2 || K == 6 ? 0. : K == 1 || K == 7 ? Slant : -Slant;
            const double Y = K == 2 ? Arm : K == 6 ? -Arm : K == 0 || K == 4 ? 0. : K < 4 ? Slant : -Slant;
            const FVector Spot(Box.X + X, Box.Y + Y, 0);
            if (!Standable(Spot)) continue;
            const double Away = Flat(Spot, Guest()), Steps = Flat(Spot, From);
            if (Away > Room) { Room = Away; Farthest = Spot; }
            if (Away >= Clear && (Trip < 0 || Steps < Trip)) { Trip = Steps; Best = Spot; }
        }
        return Trip >= 0 ? Best : Farthest;
    }

    // The runner's way from Here to a job at To: to the exact spot, or to arm's length from a box. On a lap To
    // is ignored and the way ends with once round the sign.
    static void Route(const FVector& Here, const FVector& Job, bool OnLap, bool ToBox, TArray<FVector>& Out)
    {
        Out.Reset();
        const FVector To = OnLap ? Lap(0) : Job;
        const EGround From = GroundAt(Here), Into = GroundAt(To);
        FVector At = Here;
        auto Step = [&](const FVector& P)
        {
            if (GroundAt(At) == EGround::Lobby && GroundAt(P) == EGround::Lobby) Walk(At, P, Out);
            else Out.Add(P);
            At = P;
        };
        if (From != Into)
        {
            // Out to the walkway by the nearest way, along it, then in where the job is.
            if (From == EGround::Lobby)
            {
                if (BehindDesk(Here)) { Step(DeskBack()); Step(DeskFront()); }
                Step(DoorIn());
                Step(DoorOut());
            }
            else if (From == EGround::Corner) Step(CornerOut());
            else if (From == EGround::South) Step(SouthOut());
            if (Into == EGround::Lobby)
            {
                Step(DoorOut());
                Step(DoorIn());
                if (BehindDesk(To)) { Step(DeskFront()); Step(DeskBack()); }
            }
            else if (Into == EGround::Corner) Step(CornerOut());
            else if (Into == EGround::South) Step(SouthOut());
        }
        else if (From == EGround::Lobby && BehindDesk(Here) != BehindDesk(To))
        {
            Step(BehindDesk(Here) ? DeskBack() : DeskFront());
            Step(BehindDesk(Here) ? DeskFront() : DeskBack());
        }
        if (OnLap)
        {
            for (int32 I = 0; I < LapCount; ++I) Step(Lap(I));
            return;
        }
        if (!ToBox) { Step(To); return; }
        // Already within arm's length: lift it from here.
        if (Flat(At, To) > Arm) Step(Stand(To, At));
    }
};
