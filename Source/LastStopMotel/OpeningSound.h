#pragma once
#include "OpeningPlan.h"

// The opening cinematic's sound, made in code from the same timing as the picture: wind, the pickup, the
// door, boots, a tired neon tube, a hammer on every repair, and a small slide-guitar tune over the top.
// The game has no sound files yet, so this needs none. Make() returns the whole track, mono, 16 bit.
struct FOpeningSound
{
    static constexpr int32 Rate = 32000;

    static TArray<int16> Make()
    {
        const int32 Tail = Rate * 3 / 2, Total = int32(FOpeningPlan::Length * Rate) + Tail;
        TArray<float> Mix;
        Mix.SetNumZeroed(Total);
        uint32 Seed = 90210;
        auto Noise = [&Seed]()
        {
            Seed = Seed * 1664525u + 1013904223u;
            return float(int32(Seed)) / 2147483648.f;
        };
        constexpr double Turn = 2. * UE_PI;

        // Wind, the engine and the neon run under everything. Slow parts are worked out 1,000 times a second.
        constexpr int32 Step = 32;
        double Low = 0, Lower = 0, Grit = 0, Engine = 0, Smooth = 0;
        for (int32 I = 0; I < Total; I += Step)
        {
            const double T = double(I) / Rate;
            const double Gust = .5 + .5 * FMath::Sin(T * .55 + 1.3) * FMath::Sin(T * .23);
            const double Calm = 1. - .75 * FOpeningPlan::Ease(FOpeningPlan::Start(OpeningShot::FixUp) - 1, FOpeningPlan::Start(OpeningShot::FixUp) + 1, T);
            const double Wind = (.06 + .1 * Gust) * Calm * FOpeningPlan::Ease(0, 1.5, T) * (1. - FOpeningPlan::Ease(FOpeningPlan::Length - 2, FOpeningPlan::Length, T));
            const double Tone = .012 + .03 * Gust;
            const double Speed = T < FOpeningPlan::Stopped ? (FOpeningPlan::ToGo(T) - FOpeningPlan::ToGo(T + .02)) / .02 : 0.;
            // Nearer is louder, measured from this shot's camera.
            const FOpeningCamera View = FOpeningPlan::Camera(T, FVector(0, 0, 0), FVector(1, 0, 0), 90);
            const double Away = FVector::Dist(View.Eye, FOpeningPlan::Truck(T).Spot);
            const double Near = 1. / (1. + Away / 700.);
            const double Off = FOpeningPlan::Ease(10.5, 10.95, T);
            const double Motor = T < 11 ? .7 * Near * (1. - Off) : 0.;
            const double Revs = (24. + Speed * .035) * (1. - .55 * Off);
            const double Gravel = .5 * Near * FOpeningPlan::Clamp01(Speed / 700.) * FOpeningPlan::Ease(7, 7.8, T);
            const int32 Shot = FOpeningPlan::ShotAt(T);
            const double Buzz = Shot == OpeningShot::Sign && FOpeningPlan::SignLit(T) ? .07 : 0.;
            for (int32 K = I; K < I + Step && K < Total; ++K)
            {
                const double N = Noise();
                Low += (N - Low) * Tone;
                Lower += (Low - Lower) * .06;
                double Out = (Low - Lower * .5) * Wind * 5.;
                if (Motor > 0 || Gravel > 0)
                {
                    // Four uneven thumps a turn, softened, with a rattle on top.
                    Engine += Revs / Rate;
                    if (Engine >= 1) Engine -= 1;
                    const double Thump = FMath::Frac(Engine * 4.);
                    const double Fire = (1. - Thump) * (1. - Thump) * (Engine < .25 ? 1. : .72);
                    Smooth += (Fire + .25 * N * Fire - Smooth) * .06;
                    Grit += (N - Grit) * .3;
                    Out += (Smooth - .33) * Motor * 1.5 + (N - Grit) * Gravel * .22;
                }
                if (Buzz > 0) Out += Buzz * (FMath::Frac(double(K) / Rate * 120.) - .5) * (.7 + .3 * N);
                Mix[K] += float(Out);
            }
        }

        // One-off noises: a decaying mix of a tone that can slide and some filtered noise.
        auto Hit = [&](double At, double Level, double Hz, double SlideTo, double Length, double Hiss, double Dull)
        {
            const int32 From = int32(At * Rate), Count = int32(Length * Rate);
            double Phase = 0, Soft = 0;
            for (int32 I = 0; I < Count && From + I < Total; ++I)
            {
                const double A = double(I) / Count, Env = (1. - A) * (1. - A) * FOpeningPlan::Clamp01(I / 40.);
                Phase += (Hz + (SlideTo - Hz) * A) / Rate;
                Soft += (Noise() - Soft) * Dull;
                Mix[From + I] += float(Level * Env * ((1. - Hiss) * FMath::Sin(Phase * Turn) + Hiss * Soft * 2.));
            }
        };
        // Handbrake, then the door: latch, creak, and a good solid shut.
        Hit(10.0, .10, 900, 500, .16, .8, .5);
        Hit(10.88, .22, 320, 180, .07, .6, .5);
        for (int32 I = 0; I < 9; ++I) Hit(10.98 + I * .058, .05, 410 + (I % 3) * 46, 470 + (I % 2) * 60, .05, .25, .6);
        Hit(FOpeningPlan::Shuts - .02, .75, 92, 48, .28, .45, .2);
        Hit(FOpeningPlan::Shuts, .20, 700, 300, .09, .7, .6);
        // Boots down, then every step they walk.
        auto Boot = [&](double At, double Level)
        {
            Hit(At, Level, 110, 60, .09, .55, .16);
            Hit(At + .02, Level * .5, 0, 0, .12, 1., .55);
        };
        Boot(12.2, .42);
        Boot(12.42, .46);
        // The rest are where the recorded walk puts its heels down (ArtSource/Opening/source/play.py).
        for (const double At : {13.25, 13.45, 13.6, 14.05, 14.2, 14.55, 16.11, 16.45}) Boot(At, .2);
        for (const double At : {1.03, 1.56, 2.06, 2.53, 2.96, 3.48}) Boot(FOpeningPlan::Start(OpeningShot::WalkIn) + At, .3);
        // One clap, then the palms rubbed together.
        const double Clap = FOpeningPlan::Start(OpeningShot::Hero) + 2.72;
        Hit(Clap, .30, 900, 420, .035, .85, .75);
        Hit(Clap, .14, 260, 170, .07, .5, .4);
        for (int32 I = 0; I < 5; ++I) Hit(Clap + .34 + I * .27, .06, 0, 0, .2, 1., .8);
        // Reception's plank drops, the sign spits, Room 101's plank lets go, and the for-sale board squeaks.
        const double Sign = FOpeningPlan::Start(OpeningShot::Sign), Boards = FOpeningPlan::Start(OpeningShot::Boards), Sale = FOpeningPlan::Start(OpeningShot::ForSale);
        Hit(Sign - .98, .2, 170, 110, .12, .5, .3);
        for (const double At : {.45, .62, 1.2}) Hit(Sign + At, .12, 0, 0, .16, 1., .9);
        Hit(Boards + .2, .06, 190, 240, .4, .1, .3);
        Hit(Boards + .52, .16, 240, 150, .1, .5, .4);
        Hit(Sale + .3, .05, 610, 720, .3, .05, .3);
        Hit(Sale + 1.1, .04, 700, 590, .3, .05, .3);
        // The toolbox is set down, and later comes up off the ground with a rattle.
        Hit(15.16, .22, 210, 130, .1, .5, .4);
        for (int32 I = 0; I < 3; ++I) Hit(15.18 + I * .05, .07, 1250 - 170 * I, 900, .05, .45, .7);
        const double Lift = FOpeningPlan::Start(OpeningShot::WalkIn) + .64;
        for (int32 I = 0; I < 4; ++I) Hit(Lift + I * .07, .1 - .018 * I, 1150 + 260 * (I % 3), 900, .06, .45, .7);

        // A plucked string: noise in a loop as long as one wave, dulled a little each time round.
        TArray<float> Loop;
        auto Pluck = [&](double At, double Hz, double Level, double Ring, double Slide = 0)
        {
            const int32 From = int32(At * Rate), Size = 2 + int32(Rate / (Hz * .94));
            Loop.Reset();
            Loop.SetNumZeroed(Size);
            float Soft = 0;
            for (int32 I = 0; I < Size; ++I) { Soft += (Noise() - Soft) * .45f; Loop[I] = Soft; }
            const double Keep = FMath::Pow(.001, 1. / (Hz * Ring));
            int32 Write = 0;
            float Last = 0;
            const int32 Count = FMath::Min(Total - From, int32(Ring * 1.1 * Rate));
            for (int32 I = 0; I < Count; ++I)
            {
                const double T = double(I) / Rate;
                // The slide: arrive from below, then a little shake while it rings.
                const double Bend = -Slide * (1. - FOpeningPlan::Ease(0, .16, T)) + (Slide > 0 ? .0035 * FMath::Sin(T * 33.) * FOpeningPlan::Ease(.25, .7, T) : 0.);
                const double Back = FMath::Min(double(Size) - 1.5, Rate / (Hz * (1. + Bend)) - .5);
                double Read = Write - Back;
                if (Read < 0) Read += Size;
                const int32 R0 = int32(Read) % Size, R1 = (R0 + 1) % Size;
                const float Frac = float(Read - FMath::FloorToInt(Read));
                const float V = Loop[R0] * (1.f - Frac) + Loop[R1] * Frac;
                const float New = float(Keep) * (.68f * V + .32f * Last);
                Last = V;
                Loop[Write] = New;
                Write = (Write + 1) % Size;
                Mix[From + I] += float(Level) * V * 3.f;
            }
        };
        // Notes as half-steps from the low E string.
        auto Note = [](int32 Half) { return 82.41 * FMath::Pow(2., Half / 12.); };
        struct FNote { double At; int32 Half; double Level; double Ring; double Slide; };
        // Lonely and slow while they look the place over, in E minor.
        const FNote Lonely[] =
        {
            {1.6, 0, .30, 5, 0}, {2.3, 19, .20, 3.5, .06}, {3.3, 22, .20, 3, .06}, {4.0, 19, .16, 3, 0}, {4.8, 15, .20, 4, .06},
            {7.0, 8, .24, 4, 0}, {7.9, 15, .16, 3, .05}, {8.9, 12, .18, 3.5, .05},
            {14.3, 0, .30, 5, 0}, {15.2, 19, .20, 3.5, .06}, {16.1, 22, .20, 3, .06}, {16.9, 24, .20, 3.5, .06}, {18.3, 19, .18, 3.5, .06},
            {20.3, 5, .24, 4, 0}, {21.2, 17, .16, 3, .05}, {22.8, 8, .24, 4, 0}, {23.8, 15, .16, 3, .05}, {25.3, 10, .24, 4, 0}, {26.3, 14, .16, 3, .05}
        };
        for (const FNote& N : Lonely) Pluck(N.At, Note(N.Half), N.Level, N.Ring, N.Slide);
        auto Strum = [&](double At, int32 Root, bool Minor, double Level, double Ring)
        {
            const int32 Shape[5] = {0, 7, 12, Minor ? 15 : 16, 19};
            for (int32 I = 0; I < 5; ++I) Pluck(At + I * .014, Note(Root + Shape[I]), Level * (I ? .62 : 1.), Ring);
        };
        // The turn: it goes major as they make up their mind, then picks up on the walk in.
        const double Resolve = FOpeningPlan::Start(OpeningShot::Hero) + 1.9;
        Strum(Resolve, 3, false, .22, 3.5);
        Pluck(Resolve + .8, Note(22), .18, 3, .06);
        Pluck(Resolve + 1.4, Note(24), .18, 3, .06);
        const double Go = FOpeningPlan::Start(OpeningShot::FixUp), Beat = FOpeningPlan::Beat;
        const int32 Steps[8] = {3, 10, 15, 10, 8, 15, 20, 15};
        for (int32 I = 0; I < 8; ++I) Pluck(Go - (8 - I) * Beat / 2, Note(Steps[I]), .2 + .012 * I, 1.6);
        // The time-lapse: G, D, C, D and home to G, a chord a repair and a hammer on the beat.
        const int32 Roots[OpeningWreck::Count] = {3, 3, 10, 10, 8, 8, 3, 3, 10, 10};
        for (int32 I = 0; I < OpeningWreck::Count; ++I)
        {
            const double At = FOpeningPlan::FixedAt(I);
            Strum(At, Roots[I], false, .24, .9);
            Pluck(At + Beat / 4, Note(Roots[I] + 12), .13, .5);
            Pluck(At + Beat / 2, Note(Roots[I] + 19), .16, .5);
            Pluck(At + Beat * .75, Note(Roots[I] + 12), .13, .5);
            if (I == OpeningWreck::Power) continue;
            Hit(At, .34, 240, 150, .07, .5, .5);
            Hit(At + Beat / 2, .16, 300, 190, .05, .5, .6);
        }
        // The power comes back with a thunk, and the last chord rings into the game.
        const double Lit = FOpeningPlan::FixedAt(OpeningWreck::Power);
        Hit(Lit, .5, 70, 44, .3, .3, .2);
        Strum(Lit + Beat, 3, false, .34, 4.5);
        Pluck(Lit + 2 * Beat, Note(22), .2, 3, .06);
        Pluck(Lit + 2.5 * Beat, Note(27), .22, 3.5, .06);
        // One more, softly, as the owner's eyes open.
        Strum(FOpeningPlan::EyesAt + .1, 3, false, .2, 1.8);

        TArray<int16> Track;
        Track.SetNumZeroed(Total);
        for (int32 I = 0; I < Total; ++I)
        {
            // Soft limit, and a short fade so the track never ends on a click.
            const double Out = FMath::Clamp(double(Total - I) / (Rate * .8), 0., 1.), V = Mix[I] * 1.15;
            Track[I] = int16(30000. * Out * V / (1. + FMath::Abs(V) * .55));
        }
        return Track;
    }
};
