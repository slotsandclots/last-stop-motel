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
    double Dip = 0, Rolled = 0, Steer = 0, Door = 0;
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
    static constexpr double Length = 45.5;
    static constexpr double Start(int32 Shot)
    {
        constexpr double At[OpeningShot::Count + 1] = {0, 6, 10.4, 14, 20, 22.6, 25.2, 27.6, 32.4, 36, 41, Length};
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
    static constexpr double Beat = .44;
    // When a run-down piece is put right. Half a beat in, so the first cut has time to read.
    static constexpr double FixedAt(int32 Item) { return Start(OpeningShot::FixUp) + .3 + Item * Beat; }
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
    static constexpr double ParkX = -1000, ParkY = 90, Turn = 650, Straight = 395, Stopped = 9.7;
    static double ToGo(double T)
    {
        // Distance still to drive, easing from highway speed to the turn and then to a stop.
        auto Curve = [](double A, double B, double VA, double VB, double Span, double At)
        {
            const double S = At / Span, S2 = S * S, S3 = S2 * S;
            return (2 * S3 - 3 * S2 + 1) * A + (S3 - 2 * S2 + S) * Span * VA + (-2 * S3 + 3 * S2) * B + (S3 - S2) * Span * VB;
        };
        const double Cut = Start(OpeningShot::TurnIn);
        if (T < Cut) return Curve(8900, 1500, -1500, -620, Cut, T);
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
        P.Dip = T < Stopped ? 1.7 * Ease(Stopped - 1.6, Stopped - .1, T) :
            1.7 * FMath::Cos((T - Stopped) * 9.) * FMath::Exp(-(T - Stopped) * 3.5);
        // Pushed open, then swung shut, picking up speed until it slams. A_Arrive's hands follow the same swing.
        const double Shut = Clamp01((T - 13.5) / .36);
        P.Door = 58. * Ease(10.9, 11.6, T) * (1. - FMath::Pow(Shut, 1.8));
        P.Lights = T < 10.8;
        return P;
    }
    // The pickup is parked round the back once the first repair is done.
    static bool TruckHere(double T) { return T < FixedAt(OpeningWreck::Entrance); }

    // ---- The new owner -----------------------------------------------------------------------------
    // The driver's seat, from the middle of the pickup.
    static constexpr double SeatX = 12, SeatY = -42;
    static constexpr double StandX = -960, StandY = -150;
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
            Walk(P, {StandX, StandY, 0}, {-390, -335, 0}, W - 1., W + 4.1, T);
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
            {-705, -585, 0, -12, 58}, {-85, -345, 0, 0, 105}, {-85, 270, 0, 0, 105}, {-85, 640, 0, 0, 105}, {-85, 1190, 0, 0, 105},
            {-600, 250, 0, 40, 50}, {-430, 700, 0, 70, 66}, {-318, 330, 118, 0, 118}, {-352, -440, 118, 0, 118}, {-560, -300, 0, 0, 150}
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
    static constexpr double WalkOff = 31.55, WalkEnds = 36.9;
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
            return A;
        }
        const FOpeningPose At = Owner(T);
        A.Mark = FVector(At.X, At.Y, At.Z);
        A.Yaw = At.Yaw;
        double Loop = .5;
        switch (JobAt(T))
        {
        case OpeningWreck::SaleBoard: case OpeningWreck::Weeds: case OpeningWreck::Junk: A.Clip = TEXT("A_Pull"); Loop = .8; break;
        case OpeningWreck::Gutter: case OpeningWreck::Letters: A.Clip = TEXT("A_Ladder"); A.Hammer = true; break;
        case OpeningWreck::Power: A.Clip = TEXT("A_Cheer"); Loop = .6; break;
        default: A.Clip = TEXT("A_Hammer"); A.Hammer = true; break;
        }
        A.Time = FMath::Fmod(T - Start(OpeningShot::FixUp), Loop);
        return A;
    }
    static int32 JobAt(double T)
    {
        const int32 Job = int32((T - Start(OpeningShot::FixUp)) / Beat);
        return Job < 0 ? 0 : Job >= OpeningWreck::Count ? int32(OpeningWreck::Count) - 1 : Job;
    }
    static bool OwnerHere(double T) { return T < Start(OpeningShot::Title); }
    static bool Toolbox(double T) { return ShotAt(T) == OpeningShot::WalkIn; }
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
            C.Eye = Mix(FVector(-470, 600, 62), FVector(-520, 540, 80), Soft);
            C.Look = Mix(FVector(-1900, 560, 90), FVector(ParkX, ParkY + 10, 105), Ease(.05, .8, A));
            C.Fov = 54;
            break;
        case OpeningShot::Boots:
            C.Eye = Mix(FVector(-1190, -235, 20), FVector(-1200, -250, 34), Soft);
            C.Look = Mix(FVector(-985, -30, 42), FVector(-1035, -55, 92), Ease(.5, 1., A));
            C.Fov = 52;
            break;
        case OpeningShot::Look:
            C.Eye = Mix(FVector(-1530, -400, 128), FVector(-1290, -285, 188), Soft);
            C.Look = Mix(FVector(-300, -90, 178), FVector(0, 40, 182), Soft);
            C.Fov = 66;
            break;
        case OpeningShot::Sign:
            C.Eye = Mix(FVector(-690, -680, 150), FVector(-640, -650, 172), A);
            C.Look = FVector(-264, -486, 352);
            C.Fov = 56;
            break;
        case OpeningShot::Boards:
            C.Eye = Mix(FVector(-430, 40, 128), FVector(-430, 420, 138), A);
            C.Look = Mix(FVector(0, 200, 132), FVector(0, 600, 132), A);
            C.Fov = 66;
            break;
        case OpeningShot::ForSale:
            C.Eye = Mix(FVector(-935, -720, 44), FVector(-900, -700, 58), A);
            C.Look = FVector(-560, -555, 112);
            C.Fov = 50;
            break;
        case OpeningShot::Hero:
            C.Eye = Mix(FVector(-625, -258, 120), FVector(-690, -236, 134), Soft);
            C.Look = Mix(FVector(StandX, StandY, 131), FVector(StandX, StandY, 138), Soft);
            C.Fov = 43;
            break;
        case OpeningShot::WalkIn:
        {
            const FVector Who = Mix(FVector(StandX, StandY, 0), FVector(-390, -335, 0), Clamp01((T - WalkOff) / (WalkEnds - WalkOff)));
            C.Eye = Mix(FVector(-420, 250, 44), FVector(-430, 215, 60), A);
            C.Look = FVector(Who.X, Who.Y, 116);
            C.Fov = 50;
            break;
        }
        case OpeningShot::FixUp:
            C.Eye = Mix(FVector(-1470, -400, 262), FVector(-1440, -385, 252), A);
            C.Look = C.Eye + FVector(1000, 250, -70);
            C.Fov = 78;
            break;
        default:
        {
            // One move from the time-lapse's last frame into the owner's own eyes, settling before the end.
            const FVector Eye(-1440, -385, 252), Aim = FVector(1000, 250, -70);
            const double Glide = Ease(.25, .86, A);
            C.Eye = Mix(Eye, HomeEye, Glide);
            C.Look = C.Eye + Mix(Aim, (HomeLook - HomeEye).GetSafeNormal() * Aim.Size(), Glide);
            C.Fov = Mix(78, HomeFov, Glide);
            return C;
        }
        }
        // A breath of hand-held movement, never enough to notice.
        C.Look = C.Look + FVector(0, 1.6 * FMath::Sin(T * 1.1), 1.2 * FMath::Sin(T * 1.7 + 1.));
        return C;
    }

    // ---- Light -------------------------------------------------------------------------------------
    // The sun's pitch and yaw in the game itself, which the last shot has to match.
    static constexpr double DayPitch = -29, DayYaw = 37;
    struct FSun { double Pitch, Yaw, Strength, Sky; FLinearColor Tint, SkyTint; };
    static FSun Sun(double T, double Strength, double Sky)
    {
        const FLinearColor Day(1.f, .730f, .434f), Dawn(1.f, .46f, .2f), Moon(.32f, .5f, 1.f);
        const double Fix = Start(OpeningShot::FixUp);
        const FLinearColor White(1.f, 1.f, 1.f);
        FSun S{Mix(-15, -20, Clamp01(T / Fix)), Mix(20, 26, Clamp01(T / Fix)), 0, 0, Dawn, White};
        if (T < Fix)
        {
            const double Up = Clamp01(T / Fix);
            S.Strength = Strength * Mix(.62, .85, Up);
            S.Sky = Sky * Mix(.6, .95, Up);
            S.Tint = Blend(Dawn, Day, .45 * Up);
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
        const double Rise = Ease(0, .3, Height);
        S.Strength = Strength * (Night ? .6 * Rise : Mix(.25, 1., Rise));
        S.Sky = Sky * (Night ? 1.15 : Mix(.62, 1., Rise));
        S.Tint = Night ? Moon : Blend(Dawn, Day, Rise);
        if (Night) S.SkyTint = FLinearColor(.42f, .55f, 1.f);
        return S;
    }
    static FLinearColor Blend(const FLinearColor& A, const FLinearColor& B, double Alpha)
    {
        const float F = float(Clamp01(Alpha));
        return FLinearColor(A.R + (B.R - A.R) * F, A.G + (B.G - A.G) * F, A.B + (B.B - A.B) * F);
    }

    // ---- On screen ---------------------------------------------------------------------------------
    // How much of the picture is black: up from black at the start.
    static double Fade(double T) { return 1. - Ease(.2, 1.8, T); }
    // The cinema bars, 1 fully in. They slide away as the owner's eyes take over.
    static double Bars(double T) { return 1. - Ease(Length - 1.3, Length - .2, T); }
    static const TCHAR* Caption(double T)
    {
        const double H = Start(OpeningShot::Hero);
        if (T >= 16.6 && T < 19.6) return TEXT("Well. It looked better in the ad.");
        if (T >= H + 1.9 && T < H + 4.6) return TEXT("All right. Let's fix this place up.");
        return TEXT("");
    }
    // The title over the last shot, 0 to 1.
    static double Title(double T)
    {
        const double From = Start(OpeningShot::Title);
        return Ease(From + .15, From + .6, T) * (1. - Ease(Length - 1.1, Length - .4, T));
    }
};
