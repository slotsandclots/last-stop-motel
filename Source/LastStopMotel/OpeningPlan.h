#pragma once
#include "CoreMinimal.h"

// The opening cinematic, as pure timing: where the camera, the pickup, the new owner, the sun and the
// run-down pieces are at any second. Opening.cpp builds the set and moves it to match; ShiftHUD.cpp draws
// the bars, captions and title. Positions are in the motel's own space, in centimetres: the building
// faces -X, the road runs along Y at X -2200, and the lot lies between them.
//
//   Road  >  Turn in  >  Boots  >  The look  >  Sign  >  Boards  >  For sale  >  "Let's fix this place up"
//   >  Walk in  >  Fixing up (a time-lapse, one repair a beat)  >  Title, gliding into the owner's own eyes

namespace OpeningShot
{
    enum EShot { Road, TurnIn, Boots, Look, Sign, Boards, ForSale, Hero, WalkIn, FixUp, Title, Count };
}

// What is wrong with the motel, in the order the time-lapse puts it right.
namespace OpeningWreck
{
    enum EItem { SaleBoard, Entrance, Room101, Room102, Room103, Weeds, Junk, Gutter, Letters, Power, Count };
}

struct FOpeningCamera
{
    FVector Eye;
    FVector Look;
    double Fov = 60;
};

struct FOpeningTruck
{
    FVector Spot;
    double Yaw = 0;
    // Nose-down angle under braking, how far it has rolled, the front wheels' angle and the open door's.
    // Rock is the body's lean to the right on its springs.
    double Dip = 0, Rock = 0, Rolled = 0, Steer = 0, Door = 0;
    bool Lights = true;
};

// Joint angles in degrees. Index 0 is the left arm or leg, 1 the right. Forward swings are positive.
struct FOpeningPose
{
    double X = 0, Y = 0, Z = 0, Yaw = 0;
    double Lean = 0, HeadTurn = 0, HeadDown = 0;
    double Arm[2] = {0, 0}, Out[2] = {4, 4}, Elbow[2] = {8, 8}, In[2] = {0, 0};
    double Leg[2] = {0, 0}, Knee[2] = {0, 0};
};

// What the modelled owner is doing: which clip, how far into it, and where the clip's own origin stands.
struct FOpeningAct
{
    const TCHAR* Clip = TEXT("A_Drive");
    double Time = 0;
    FVector Mark = FVector(0, 0, 0);
    double Yaw = 0;
    // Riding in the pickup, so the mark is the pickup itself.
    bool Riding = false;
    bool Hammer = false;
};

struct FOpeningPlan
{
    // The time-lapse is quick: one repair a Beat, starting a moment after its picture comes up. The owner's clips are
    // made for a beat of ClipBeat and run faster to fit. Power is when the last job, the power box, comes round.
    static constexpr double Works = 36, Lead = .2, Beat = .44, ClipBeat = .86, Power = Works + Lead + OpeningWreck::Power * Beat;
    static constexpr double Length = Power + 6.7;
    static constexpr double Start(int32 Shot)
    {
        constexpr double At[OpeningShot::Count + 1] = {0, 6, 10.4, 14, 20, 22.6, 25.2, 27.6, 32.4, Works, Power + .9, Length};
        return At[Shot];
    }
    static int32 ShotAt(double T)
    {
        int32 Shot = 0;
        while (Shot + 1 < OpeningShot::Count && T >= Start(Shot + 1)) ++Shot;
        return Shot;
    }

    static double Clamp01(double A) { return A < 0. ? 0. : A > 1. ? 1. : A; }
    // 0 before From, 1 after To, easing at both ends.
    static double Ease(double From, double To, double T)
    {
        const double A = Clamp01((T - From) / (To - From));
        return A * A * (3. - 2. * A);
    }
    static double Mix(double A, double B, double Alpha) { return A + (B - A) * Alpha; }
    static FVector Mix(const FVector& A, const FVector& B, double Alpha) { return A + (B - A) * Alpha; }

    // ---- Fixing up ---------------------------------------------------------------------------------
    static constexpr double JobStart(int32 Item) { return Works + Lead + Item * Beat; }
    // When a run-down piece is put right: once their hands have it loose, or else about half a beat in.
    static constexpr double FixedAt(int32 Item)
    {
        const bool Pulls = Item == OpeningWreck::SaleBoard || Item == OpeningWreck::Weeds || Item == OpeningWreck::Entrance || Item == OpeningWreck::Room101 || Item == OpeningWreck::Room103;
        return JobStart(Item) + (Pulls ? .6 : .36) * Beat / ClipBeat;
    }
    // How far what they are pulling at has come with their hands: X toward them, Z up.
    static FVector Pulled(int32 Item, double T)
    {
        const double U = Clamp01((T - JobStart(Item)) / Beat);
        if (Item == OpeningWreck::SaleBoard || Item == OpeningWreck::Entrance || Item == OpeningWreck::Room101 || Item == OpeningWreck::Room103) return FVector(-36, 0, -5) * Ease(.05, .42, U);
        return FVector(-22, 0, 42) * Ease(.1, .55, U);
    }
    // 1 while it is still broken, then quickly down to 0 as it goes.
    static double Broken(int32 Item, double T) { return 1. - Ease(FixedAt(Item), FixedAt(Item) + .14, T); }
    // The roadside sign's tired tube, until the power comes back for good.
    static bool SignLit(double T)
    {
        if (T >= FixedAt(OpeningWreck::Power)) return true;
        if (T >= Start(OpeningShot::FixUp)) return false;
        return FMath::Fmod(T, 1.7) < .55 && FMath::Fmod(T, .23) < .16;
    }

    // ---- The pickup --------------------------------------------------------------------------------
    // It drives south in the lane nearest the motel, turns right through the gap in the fence and stops.
    static constexpr double ParkX = -1000, ParkY = 90, Turn = 650, Straight = 395, Stopped = 9.7, Shuts = 13.9;
    static double ToGo(double T)
    {
        // Distance still to drive, easing from highway speed to the turn and then to a stop.
        auto Curve = [](double A, double B, double VA, double VB, double Span, double At)
        {
            const double S = At / Span, S2 = S * S, S3 = S2 * S;
            return (2 * S3 - 3 * S2 + 1) * A + (S3 - 2 * S2 + S) * Span * VA + (-2 * S3 + 3 * S2) * B + (S3 - S2) * Span * VB;
        };
        const double Cut = Start(OpeningShot::TurnIn);
        if (T < Cut) return Curve(6900, 1500, -1050, -620, Cut, T);
        if (T < Stopped) return Curve(1500, 0, -620, 0, Stopped - Cut, T - Cut);
        return 0;
    }
    static FOpeningTruck Truck(double T)
    {
        FOpeningTruck P;
        const double S = ToGo(T), Arc = Turn * UE_PI / 2.;
        P.Rolled = -S;
        if (S <= Straight) P.Spot = FVector(ParkX - S, ParkY, 0);
        else if (S <= Straight + Arc)
        {
            const double A = (S - Straight) / Turn;
            P.Spot = FVector(ParkX - Straight - Turn * FMath::Sin(A), ParkY + Turn - Turn * FMath::Cos(A), 0);
            P.Yaw = -A * 180. / UE_PI;
        }
        else
        {
            P.Spot = FVector(ParkX - Straight - Turn, ParkY + Turn + S - Straight - Arc, 0);
            P.Yaw = -90;
        }
        P.Steer = 24. * Ease(Straight - 150, Straight + 120, S) * (1. - Ease(Straight + Arc - 60, Straight + Arc + 220, S));
        // The nose dips as it brakes and rocks back once it stops.
        P.Dip = T < Stopped ? 2.6 * Ease(Stopped - 1.3, Stopped - .1, T) :
            2.6 * FMath::Cos((T - Stopped) * 9.) * FMath::Exp(-(T - Stopped) * 3.);
        // It leans to the driver's side as they climb out, springs back, and shivers when the door slams.
        const double Off = T - 12.35, Slam = T - Shuts;
        P.Rock = -1.5 * Ease(11.5, 12.3, T) * (Off < 0 ? 1. : FMath::Cos(Off * 10.) * FMath::Exp(-Off * 3.4));
        if (Slam > 0) P.Rock += 1.1 * FMath::Sin(Slam * 17.) * FMath::Exp(-Slam * 5.);
        // The tyres press into whatever is under them: the road is a little lower than the lot.
        P.Spot.Z = Mix(-7, -3, Ease(-2000, -1780, P.Spot.X));
        // Pushed open, then swung shut, picking up speed until it slams. A_Arrive's hands follow the same swing.
        const double Shut = Clamp01((T - Shuts + .5) / .5);
        P.Door = 58. * Ease(10.9, 11.6, T) * (1. - FMath::Pow(Shut, 1.8));
        P.Lights = T < 10.8;
        return P;
    }
    // The pickup goes round the back while the camera is close on Room 101, and stands out front again for the
    // title. The game then keeps it until the player looks away.
    static bool TruckHere(double T)
    {
        // Out of the way of the time-lapse's close views, and there in every wide one.
        if (T < Start(OpeningShot::FixUp)) return true;
        const int32 Job = JobAt(T);
        return Job == OpeningWreck::SaleBoard || Job == OpeningWreck::Entrance || Job == OpeningWreck::Room102 || Job == OpeningWreck::Junk || Job == OpeningWreck::Power;
    }

    // ---- The new owner -----------------------------------------------------------------------------
    // The driver's seat, from the middle of the pickup.
    static constexpr double SeatX = 12, SeatY = -42;
    static constexpr double StandX = -960, StandY = -150;
    // The top of the lot, where they stand, and where the game puts the player's eyes at the start.
    static constexpr double LotZ = -2, EyesAt = Power + 5., HomeX = -1110, HomeY = -195, HomeZ = 161;
    static void Walk(FOpeningPose& P, FVector From, FVector To, double Begin, double End, double T)
    {
        const double Alpha = Ease(Begin, End, T), Span = FVector::Dist(From, To);
        const FVector At = Mix(From, To, Alpha);
        P.X = At.X; P.Y = At.Y;
        // Strides start and end short, so nobody slides into place.
        const double Moving = Clamp01(Alpha * Span / 45.) * Clamp01((1. - Alpha) * Span / 45.);
        const double Phase = Alpha * Span * UE_PI / 72.;
        for (int32 J = 0; J < 2; ++J)
        {
            const double Side = J ? 1. : -1., Swing = Side * FMath::Sin(Phase);
            P.Leg[J] += 25. * Swing * Moving;
            // The knee folds while its leg comes through.
            P.Knee[J] += -38. * Clamp01(Side * FMath::Cos(Phase)) * Moving;
            P.Arm[J] += -20. * Swing * Moving;
        }
        P.Z += -2.5 * FMath::Abs(FMath::Sin(Phase)) * Moving;
    }
    static FOpeningPose Owner(double T)
    {
        FOpeningPose P;
        const int32 Shot = ShotAt(T);
        if (Shot <= OpeningShot::Boots)
        {
            // Behind the wheel, then legs out, boots down, up, a step back, and the door swung shut.
            const FOpeningTruck Car = Truck(T);
            const double Rad = Car.Yaw * UE_PI / 180.;
            const FVector Seat = Car.Spot + FVector(SeatX * FMath::Cos(Rad) - SeatY * FMath::Sin(Rad),
                SeatX * FMath::Sin(Rad) + SeatY * FMath::Cos(Rad), 0);
            const double Swivel = Ease(11.35, 11.95, T), Out = Ease(11.8, 12.35, T), Up = Ease(12.3, 13., T), Back = Ease(13., 13.6, T);
            P.X = Mix(Mix(Seat.X, -992, Out), -1062, Back);
            P.Y = Mix(Mix(Seat.Y, -34, Out), -64, Back);
            P.Z = Mix(Mix(-6, -16, Out), 0, Up);
            P.Yaw = Mix(Mix(Car.Yaw, -84, Swivel), 0, Ease(13., 13.6, T));
            const double Sit = 1. - Up;
            P.Lean = 6. + 26. * Out * Sit - 6. * Up;
            for (int32 J = 0; J < 2; ++J)
            {
                // The left boot lands a moment before the right.
                const double Land = Ease(J ? 12.0 : 11.85, J ? 12.45 : 12.25, T);
                P.Leg[J] = Mix(Mix(78, 42, Land), 0, Up);
                P.Knee[J] = Mix(Mix(-66, -58, Land), 0, Up);
                P.Arm[J] = Mix(Mix(52, 20, Swivel), 0, Up);
                P.Elbow[J] = Mix(34, 8, Up);
            }
            // The right hand pushes the door to.
            const double Push = Ease(13.2, 13.55, T) * (1. - Ease(13.8, 14., T));
            P.Arm[1] += 62. * Push;
            P.Elbow[1] += 10. * Push;
            return P;
        }
        if (Shot < OpeningShot::WalkIn)
        {
            // Round the open space in front of the pickup, then a long look at what they bought.
            P.Yaw = Mix(-38, 4, Ease(14.9, 15.7, T));
            Walk(P, {-1062, -64, 0}, {StandX, StandY, 0}, 13.9, 15.8, T);
            P.HeadTurn = -30. * Ease(16.4, 17.1, T) + 66. * Ease(17.8, 18.8, T) - 36. * Ease(19.4, 20., T);
            if (Shot == OpeningShot::Hero)
            {
                const double H = Start(OpeningShot::Hero);
                const double Hips = Ease(H + .7, H + 1.3, T);
                // Hands on hips, a slow shake of the head, a breath, then a nod.
                P.HeadTurn = 9. * FMath::Sin((T - H - .3) * 5.2) * Ease(H + .2, H + .5, T) * (1. - Ease(H + 1.4, H + 1.8, T));
                P.HeadDown = 7. * (1. - Ease(H + 1.5, H + 2.1, T)) + 11. * Ease(H + 3.4, H + 3.6, T) * (1. - Ease(H + 3.6, H + 3.95, T));
                P.Lean = 4. - 7. * Ease(H + 1.6, H + 2.3, T) + 3. * Ease(H + 2.5, H + 3., T);
                for (int32 J = 0; J < 2; ++J)
                {
                    P.Arm[J] = -16. * Hips;
                    P.Out[J] = 4. + 40. * Hips;
                    P.Elbow[J] = 8. + 34. * Hips;
                    P.In[J] = 88. * Hips;
                }
            }
            return P;
        }
        if (Shot == OpeningShot::WalkIn)
        {
            const double W = Start(OpeningShot::WalkIn);
            P.Yaw = -18;
            Walk(P, {StandX, StandY, 0}, {-390, -335, 0}, W + .7, W + 5.5, T);
            // The toolbox arm barely swings.
            P.Arm[1] *= .25;
            P.Elbow[1] = 4;
            P.Lean = 4;
            return P;
        }
        // The time-lapse: a new place each beat, working away at something.
        static const double Spots[OpeningWreck::Count][5] =
        {
            // X, Y, Z, yaw, arms raised
            {-694, -589, 0, 0, 105}, {-85, -345, 0, 0, 105}, {-85, 270, 0, 0, 105}, {-85, 622, 0, 0, 105}, {-85, 1190, 0, 0, 105},
            {-605, 250, LotZ, 0, 50}, {-386, 60, LotZ, 0, 66}, {-318, 330, 118, 0, 118}, {-352, -322, 118, 0, 118}, {HomeX, HomeY, LotZ, 14, 150}
        };
        const int32 At = JobAt(T);
        P.X = Spots[At][0]; P.Y = Spots[At][1]; P.Z = Spots[At][2]; P.Yaw = Spots[At][3];
        const bool Last = At == OpeningWreck::Power;
        for (int32 J = 0; J < 2; ++J)
        {
            // Hammering with the right hand. The last beat is both arms in the air.
            P.Arm[J] = Spots[At][4] + (J && !Last ? 26. * FMath::Sin(T * 40.) : 0.);
            P.Elbow[J] = Last ? 14 : 30;
            if (Last) P.Out[J] = 22;
        }
        P.Lean = At == OpeningWreck::Weeds || At == OpeningWreck::Junk ? 30 : 5;
        if (P.Z > 0) { P.Leg[0] = 26; P.Knee[0] = -40; }
        return P;
    }
    // The same story for the modelled owner. The clips are made in Blender on this clock: A_Drive in the
    // pickup's space, A_Arrive in the set's, and the rest as short loops at each job.
    static constexpr double WalkOff = 33.3, WalkEnds = WalkOff + 4.5;
    static constexpr double CheerLength = 5.7;
    static FOpeningAct Act(double T)
    {
        FOpeningAct A;
        if (T < Start(OpeningShot::Boots))
        {
            A.Time = T;
            A.Riding = true;
            return A;
        }
        if (T < Start(OpeningShot::FixUp))
        {
            A.Clip = TEXT("A_Arrive");
            A.Time = T - Start(OpeningShot::Boots);
            A.Mark.Z = LotZ;
            return A;
        }
        const FOpeningPose At = Owner(T);
        A.Mark = FVector(At.X, At.Y, At.Z);
        A.Yaw = At.Yaw;
        // Pulling and prying happen once a job, in step with what comes loose. Hammering goes round.
        const int32 Job = JobAt(T);
        const double Into = FMath::Max(0., T - JobStart(Job));
        A.Time = FMath::Min(Into, Beat) * ClipBeat / Beat;
        switch (Job)
        {
        case OpeningWreck::Weeds: case OpeningWreck::Junk: A.Clip = TEXT("A_Pull"); break;
        case OpeningWreck::SaleBoard: case OpeningWreck::Entrance: case OpeningWreck::Room101: case OpeningWreck::Room103: A.Clip = TEXT("A_Pry"); break;
        // Played once, on through the title.
        case OpeningWreck::Power: A.Clip = TEXT("A_Cheer"); A.Time = FMath::Min(Into, CheerLength); break;
        default:
            A.Clip = Job == OpeningWreck::Gutter || Job == OpeningWreck::Letters ? TEXT("A_Ladder") : TEXT("A_Hammer");
            A.Time = FMath::Min(Into, Beat) / Beat * .43;
            A.Hammer = true;
            break;
        }
        return A;
    }
    static int32 JobAt(double T)
    {
        const int32 Job = int32((T - JobStart(0)) / Beat);
        return Job < 0 ? 0 : Job >= OpeningWreck::Count ? int32(OpeningWreck::Count) - 1 : Job;
    }
    // Until the back of their cap fills the picture.
    static bool OwnerHere(double T) { return T < EyesAt; }
    // Carried from the pickup, stood on the ground while they look, and picked up again.
    static bool Toolbox(double T) { return T >= Start(OpeningShot::Look) && T < Start(OpeningShot::FixUp); }
    static bool Ladder(double T)
    {
        return ShotAt(T) == OpeningShot::FixUp && (JobAt(T) == OpeningWreck::Gutter || JobAt(T) == OpeningWreck::Letters);
    }

    // ---- The tumbleweed: across the lot while the owner looks, then past the for-sale board ---------
    static FVector Tumbleweed(double T, double& Roll)
    {
        const bool Late = T >= Start(OpeningShot::ForSale);
        const double Going = Late ? T - Start(OpeningShot::ForSale) : T - Start(OpeningShot::Look) - .8;
        const double Y = (Late ? -860. : -1040.) + (Late ? 215. : 330.) * Going;
        Roll = -Y * 1.9;
        return FVector(Late ? -500. : -560., Y, 34. + 26. * FMath::Abs(FMath::Sin(Y / 62.)));
    }

    // When their fists are up.
    static constexpr double CheerAt = Power + 1.;

    // ---- Camera ------------------------------------------------------------------------------------
    // HomeEye and HomeLook are the owner's own eyes at the start of the game, where the last shot ends.
    static FOpeningCamera Camera(double T, const FVector& HomeEye, const FVector& HomeLook, double HomeFov)
    {
        const int32 Shot = ShotAt(T);
        const double From = Start(Shot), To = Start(Shot + 1), A = Clamp01((T - From) / (To - From)), Soft = Ease(0, 1, A);
        const FVector Car = Truck(T).Spot;
        FOpeningCamera C;
        switch (Shot)
        {
        case OpeningShot::Road:
            // The verge across the road, with the motel asleep behind it. The pickup comes down the highway.
            C.Eye = Mix(FVector(-2640, -980, 95), FVector(-2600, -860, 120), A);
            C.Look = Mix(FVector(-1500, 1300, 190), Car + FVector(300, 0, 110), Ease(.45, 1., A));
            C.Fov = 60;
            break;
        case OpeningShot::TurnIn:
            // From the driver's side, so the pickup and the owner both face the same way as in the next shot.
            C.Eye = Mix(FVector(-520, -380, 58), FVector(-600, -330, 84), Soft);
            C.Look = Mix(FVector(-1900, 560, 90), FVector(ParkX + 10, ParkY - 10, 100), Ease(.05, .8, A));
            C.Fov = 54;
            break;
        case OpeningShot::Boots:
        {
            // Starts on the boots, then backs off and tilts up until the whole of them is in the picture.
            const double Rise = Ease(11.9, 13., T);
            C.Eye = Mix(FVector(-1165, -235, 22), FVector(-1345, -335, 96), Rise);
            C.Look = Mix(FVector(-985, -28, 46), FVector(-1010, -60, 97), Rise);
            C.Fov = Mix(50, 56, Rise);
            break;
        }
        case OpeningShot::Look:
            // One long look: in slowly behind them, with the whole sorry place in front.
            C.Eye = Mix(FVector(-1530, -400, 128), FVector(-1290, -285, 188), Soft);
            C.Look = Mix(FVector(-300, -90, 178), FVector(0, 40, 182), Soft);
            C.Fov = 66;
            break;
        case OpeningShot::Sign:
            C.Eye = Mix(FVector(-700, -735, 178), FVector(-655, -712, 194), A);
            C.Look = FVector(-264, -486, 364);
            C.Fov = 66;
            break;
        case OpeningShot::Boards:
            C.Eye = Mix(FVector(-430, 40, 128), FVector(-430, 420, 138), A);
            C.Look = Mix(FVector(0, 200, 132), FVector(0, 600, 132), A);
            C.Fov = 66;
            break;
        case OpeningShot::ForSale:
            C.Eye = Mix(FVector(-945, -440, 40), FVector(-915, -452, 48), A);
            C.Look = FVector(-620, -604, 126);
            C.Fov = 56;
            break;
        case OpeningShot::Hero:
            // A long lens from the sunny side: chest up, then in to head and shoulders, with the pickup soft behind.
            C.Eye = Mix(FVector(-600, -400, 128), FVector(-655, -362, 140), Soft);
            C.Look = Mix(FVector(StandX, StandY, 134), FVector(StandX, StandY, 142), Soft) + FVector(6, 12, 0);
            C.Fov = Mix(27, 25, Soft);
            break;
        case OpeningShot::WalkIn:
        {
            // From behind, low over the toolbox as it leaves the ground, then after it toward reception.
            const double Going = Clamp01((T - WalkOff) / (WalkEnds - WalkOff)), Up = Ease(.1, .55, A);
            const FVector Stand(StandX, StandY, 0), Who = Mix(Stand, FVector(-390, -335, 0), Going);
            const FVector Ahead(.951, -.309, 0), Right(.309, .951, 0);
            C.Eye = Stand + Ahead * (-330. + 480. * Going) + Right * Mix(4, 20, Up) + FVector(0, 0, Mix(46, 92, Up));
            C.Look = Who + Right * Mix(6, 0, Up) + FVector(0, 0, Mix(82, 112, Up));
            C.Fov = 58;
            break;
        }
        case OpeningShot::FixUp:
            // The whole motel in one steady picture while the repairs and a day and a night fly over it. The title carries on from here.
            C.Eye = Wide(Clamp01((T - Works) / (CheerAt - Works)));
            C.Look = C.Eye + WideAim();
            C.Fov = 78;
            break;
        default:
            return Ending(T, HomeEye, HomeLook, HomeFov);
        }
        // A breath of hand-held movement, never enough to notice.
        C.Look = C.Look + FVector(0, 1.6 * FMath::Sin(T * 1.1), 1.2 * FMath::Sin(T * 1.7 + 1.));
        return C;
    }
    // The time-lapse's wide view.
    static FVector Wide(double A) { return Mix(FVector(-1470, -400, 262), FVector(-1440, -385, 252), A); }
    static FVector WideAim() { return FVector(1000, 250, -70); }
    // The last shot, one move from the time-lapse to the game: across to stand behind the owner while the title is up,
    // then down behind their cap, through it, and out of their own eyes.
    static FOpeningCamera Ending(double T, const FVector& HomeEye, const FVector& HomeLook, double HomeFov)
    {
        constexpr double Opens = Power + 1.7, Dive = Power + 3.4, Near = EyesAt - .16, Settled = EyesAt + .84;
        constexpr double Gap = 34, Inside = 19, Pace = (Gap - Inside) / (EyesAt - Near);
        const FVector Ahead = (HomeLook - HomeEye).GetSafeNormal();
        const FVector High = HomeEye - Ahead * 430. + FVector(0, 0, 44);
        FOpeningCamera C;
        if (T < Dive)
        {
            const double Back = Ease(Opens, Dive, T);
            C.Eye = Mix(Wide(Clamp01((T - Works) / (CheerAt - Works))), High, Back);
            C.Look = C.Eye + Mix(WideAim().GetSafeNormal(), (Ahead + FVector(0, 0, -.02)).GetSafeNormal(), Back) * 1000.;
            C.Fov = Mix(78, 72, Back);
            return C;
        }
        // How far behind their eyes: in to the cap, steadily through it, and to a stop.
        double Left = 0;
        if (T < Near)
        {
            const double S = (T - Dive) / (Near - Dive), S2 = S * S, S3 = S2 * S;
            Left = (2 * S3 - 3 * S2 + 1) * 430. + (3 * S2 - 2 * S3) * Gap - (S3 - S2) * (Near - Dive) * Pace;
        }
        else if (T < EyesAt) Left = Gap - Pace * (T - Near);
        else
        {
            const double S = Clamp01((T - EyesAt) / .5);
            Left = Inside * (1. - S) * (1. - S);
        }
        const double Down = Ease(Dive, Near - .25, T);
        C.Eye = HomeEye - Ahead * Left + FVector(0, 0, 44) * (1. - Down);
        C.Look = C.Eye + Mix((Ahead + FVector(0, 0, -.02)).GetSafeNormal(), Ahead, Down) * 1000.;
        C.Fov = T < EyesAt ? Mix(72, 48, Ease(Dive, Near, T)) : Mix(48, HomeFov, Ease(EyesAt, Settled, T));
        return C;
    }
    // Which set-up the camera is on. It cuts whenever this changes: at every shot but the title, and for each job of
    // the time-lapse.
    static int32 ViewAt(double T)
    {
        const int32 Shot = ShotAt(T);
        return Shot < OpeningShot::FixUp ? Shot : int32(OpeningShot::FixUp);
    }

    // ---- Light -------------------------------------------------------------------------------------
    // The sun's pitch and yaw in the game itself, which the last shot has to match.
    static constexpr double DayPitch = -29, DayYaw = 37;
    // Night is how deep into it we are, and Dim how much the lamps are needed, both 0 to 1.
    struct FSun { double Pitch, Yaw, Strength, Sky; FLinearColor Tint, SkyTint, Dome; double Night = 0, Dim = 0; };
    static FSun Sun(double T, double Strength, double Sky)
    {
        const FLinearColor Day(1.f, .730f, .434f), Dawn(1.f, .46f, .2f), Moon(.32f, .5f, 1.f);
        const double Fix = Start(OpeningShot::FixUp);
        const FLinearColor White(1.f, 1.f, 1.f);
        // The dawn sky as they pull in, peach, and as they start work, a soft pink.
        const FLinearColor Peach(4.9f, 2.2f, 2.f), Pink(3.2f, 2.25f, 2.6f);
        FSun S{Mix(-15, -20, Clamp01(T / Fix)), Mix(20, 26, Clamp01(T / Fix)), 0, 0, Dawn, White, White};
        if (T < Fix)
        {
            const double Up = Clamp01(T / Fix);
            S.Strength = Strength * Mix(.62, .85, Up);
            S.Sky = Sky * Mix(1.25, 1.4, Up);
            S.Tint = Blend(Dawn, Day, .45 * Up);
            // The dark hill behind the owner's face needs more light than the rest.
            if (T >= Start(OpeningShot::Hero) && T < Start(OpeningShot::WalkIn)) S.Sky *= 1.8;
            S.Dome = Heaven(S, Strength, Blend(Peach, Pink, Up));
            return S;
        }
        // One whole day and night go over the motel while it is put right.
        // The night is the short part, so most of the work is seen by day.
        const double Go = Clamp01((T - Fix) / (Start(OpeningShot::Title) - .25 - Fix));
        double Angle = Go < .5 ? Mix(-20, -180, Go / .5) : Go < .74 ? Mix(-180, -360, (Go - .5) / .24) :
            Mix(-360, DayPitch - 360, 1. - (1. - Clamp01((Go - .74) / .26)) * (1. - Clamp01((Go - .74) / .26)));
        S.Yaw = Mix(26, DayYaw, Go);
        const bool Night = Angle < -180 && Angle > -360;
        const double Height = FMath::Abs(FMath::Sin(Angle * UE_PI / 180.));
        // At night the same light swings round to stand in for the moon.
        if (Night) Angle += 180;
        S.Pitch = Angle;
        // It is weakest as it crosses the horizon, where the two change over, and the sky makes up for it.
        // The evening draws in sooner, so the last boards come down at dusk.
        const double Rise = Ease(0, Go < .5 ? Mix(.3, .85, Ease(.28, .42, Go)) : .3, Height);
        const FLinearColor Dusk(.80f, .74f, .92f), Dark(.40f, .52f, .95f);
        S.Strength = Strength * (Night ? Mix(.12, .32, Rise) : Mix(.12, 1., Rise));
        // The motel's front is in its own shade by evening, so there the sky's light has to go for it to look like dusk.
        // It holds until the middle of the night, or the sky's light would jump up as the moon takes over.
        const double Evening = Go < .62 ? Ease(.28, .42, Go) : 0.;
        S.Sky = Sky * Mix(Mix(1.35, .5, Evening), Night ? .6 : 1., Rise);
        S.Tint = Night ? Blend(Dawn, Moon, Ease(0, .16, Height)) : Blend(Dawn, Day, Rise);
        S.SkyTint = Night ? Blend(Dusk, Dark, Rise) : Blend(Blend(Dusk, FLinearColor(.5f, .55f, 1.1f), Evening), White, Rise);
        S.Night = Night ? Ease(0, .3, Height) : 0.;
        S.Dim = Night ? 1. : 1. - Rise;
        const FLinearColor Low(3.6f, 1.6f, 1.6f), Midnight(.035f, .055f, .13f), Noon(1.f, 1.f, 1.f);
        // The night sky holds until the moon is almost down: any sooner and it goes pink, dark and pink again.
        // The pink they started in clears to the day's blue, and the new morning does the same up to the game's own sky.
        S.Dome = Heaven(S, Strength, Night ? Blend(Low, Midnight, Ease(0, Go < .62 ? .22 : .07, Height)) : Go < .5 ? Blend(Low, Blend(Pink, Noon, Ease(0, .3, Go)), Rise) :
            Blend(Low, Blend(FLinearColor(2.4f, 2.2f, 2.4f), Noon, Ease(.84, .97, Go)), Ease(0, .46, Height)));
        return S;
    }
    // What to multiply the sky by for it to come out in the wanted colour. The engine lights the whole sky with the
    // sun's own colour and strength, so an orange sun gives a muddy brown one and a moon gives daylight.
    static FLinearColor Heaven(const FSun& S, double Strength, const FLinearColor& Want)
    {
        const float More = float(FMath::Clamp(Strength / FMath::Max(S.Strength, .01), 1., 4.));
        return FLinearColor(Want.R * More / FMath::Max(S.Tint.R, .05f), Want.G * More * .730f / FMath::Max(S.Tint.G, .05f), Want.B * More * .434f / FMath::Max(S.Tint.B, .05f));
    }
    static FLinearColor Blend(const FLinearColor& A, const FLinearColor& B, double Alpha)
    {
        const float F = float(Clamp01(Alpha));
        return FLinearColor(A.R + (B.R - A.R) * F, A.G + (B.G - A.G) * F, A.B + (B.B - A.B) * F);
    }

    // A soft warm lamp beside the camera for the owner's face. False when it is off.
    static bool Fill(double T, FVector& Spot, double& Strength)
    {
        Strength = 3400;
        Spot = FVector(StandX + 210, StandY - 40, 172);
        return ShotAt(T) == OpeningShot::Hero;
    }

    // ---- On screen ---------------------------------------------------------------------------------
    // How much of the picture is black.
    static double Fade(double T)
    {
        // Up from black at the start, and one blink as the camera arrives behind the owner's eyes.
        if (T < 10) return 1. - Ease(.1, 1.2, T);
        return Ease(EyesAt - .07, EyesAt - .01, T) * (1. - Ease(EyesAt + .05, EyesAt + .3, T));
    }
    // The cinema bars, 1 fully in. They slide away once we are looking out of the owner's eyes, and the game's own
    // boards and prices come up after that.
    static constexpr double Opened = Length - .45;
    static double Bars(double T) { return 1. - Ease(EyesAt + .55, Opened, T); }
    static const TCHAR* Caption(double T)
    {
        const double H = Start(OpeningShot::Hero);
        if (T >= 16.9 && T < 19.7) return TEXT("Well. It looked better in the ad.");
        if (T >= H + 1.9 && T < H + 4.6) return TEXT("All right. Let's fix this place up.");
        return TEXT("");
    }
    // When the owner says each of those out loud, and how far the music steps back while they do, 0 to 1.
    static constexpr double SighsAt = 16.95;
    static double BeginsAt() { return Start(OpeningShot::Hero) + 1.9; }
    static double Hush(double T)
    {
        const auto Around = [T](double At) { return Ease(At - .3, At, T) * (1. - Ease(At + 1.9, At + 2.5, T)); };
        return FMath::Max(Around(SighsAt), Around(BeginsAt()));
    }
    // The motel's own sign is the title. This is the small line under it, 0 to 1.
    static double Title(double T) { return Ease(Power + 1.2, Power + 1.8, T) * (1. - Ease(Power + 3.4, Power + 3.8, T)); }
};
