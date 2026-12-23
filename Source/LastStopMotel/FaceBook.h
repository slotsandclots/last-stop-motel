#pragma once
#include "CoreMinimal.h"

// What a face does while someone stands, walks and talks: when it blinks, where the eyes go, how it smiles and how the
// mouth follows a recording. ArtSlots.cpp puts the result on the character as morph targets of the same names, which
// ArtSource/Phase2/scripts/phase2/face.py makes.

// The mouth at one moment of a spoken line, each 0 to 1.
struct FMouthShape
{
    float Jaw = 0;
    // Lips drawn back as in "ee" and "s", or pushed out as in "oo" and "w".
    float Wide = 0;
    float Round = 0;
};

struct FFaceBook
{
    // Mouth shapes for each second of speech.
    static constexpr int32 PerSecond = 30;

    // The mouth for a whole recording. Loudness opens it, measured against the line's own loud moments so a soft
    // voice moves as much as a big one. How often the wave crosses zero tells hissing, thin sounds from round ones.
    static TArray<FMouthShape> Mouth(const TArray<int16>& Pcm, int32 Rate)
    {
        TArray<FMouthShape> Out;
        const int32 Step = Rate / PerSecond;
        if (Step <= 0 || Pcm.Num() < Step) return Out;
        const int32 Count = Pcm.Num() / Step;
        TArray<float> Loud, Crossings;
        float Peak = 0;
        for (int32 I = 0; I < Count; ++I)
        {
            double Sum = 0;
            int32 Flips = 0;
            for (int32 J = I * Step; J < (I + 1) * Step; ++J)
            {
                Sum += double(Pcm[J]) * Pcm[J];
                if (J > 0 && (Pcm[J] < 0) != (Pcm[J - 1] < 0)) ++Flips;
            }
            Loud.Add(float(FMath::Sqrt(Sum / Step)));
            Crossings.Add(float(Flips) * PerSecond);
            Peak = FMath::Max(Peak, Loud.Last());
        }
        // Silence has no mouth to move.
        if (Peak < 60) { Out.SetNumZeroed(Count); return Out; }
        float Jaw = 0, Wide = 0, Round = 0;
        for (int32 I = 0; I < Count; ++I)
        {
            const float Level = FMath::Clamp((Loud[I] / Peak - .07f) / .62f, 0.f, 1.f);
            const float Open = float(FMath::Sqrt(Level));
            const float Thin = FMath::Clamp((Crossings[I] - 1500.f) / 2500.f, 0.f, 1.f);
            const float Full = FMath::Clamp((1100.f - Crossings[I]) / 700.f, 0.f, 1.f);
            // A hiss is loud with the teeth together.
            const float WantJaw = Open * (1.f - .65f * Thin);
            const float WantWide = Open * Thin;
            const float WantRound = Open * Full * .7f;
            // Lips open faster than they close.
            Jaw += (WantJaw - Jaw) * (WantJaw > Jaw ? .75f : .45f);
            Wide += (WantWide - Wide) * .5f;
            Round += (WantRound - Round) * .35f;
            Out.Add(FMouthShape{Jaw, Wide, Round});
        }
        return Out;
    }

    // The mouth At seconds into the line, closed before it starts and after it ends.
    static FMouthShape MouthAt(const TArray<FMouthShape>& Line, float At)
    {
        const float X = At * PerSecond;
        if (X < 0 || X >= float(Line.Num())) return {};
        const int32 I = FMath::Min(int32(X), Line.Num() - 1);
        const FMouthShape& A = Line[I];
        const FMouthShape B = I + 1 < Line.Num() ? Line[I + 1] : FMouthShape{};
        const float T = X - float(I);
        return {A.Jaw + (B.Jaw - A.Jaw) * T, A.Wide + (B.Wide - A.Wide) * T, A.Round + (B.Round - A.Round) * T};
    }
};

// One character's face, kept going from frame to frame.
struct FFace
{
    // Where the eyes can turn before the head has to, in degrees, and what a morph of 1 stands for.
    static constexpr float MostSide = 19, MostUp = 11, SideUnit = 14, UpUnit = 9, DownUnit = 11;
    static constexpr float BlinkSeconds = .19f;

    // Out: morph weights.
    float Blink = 0, Smile = 0, BrowUp = 0, LookSide = 0, LookUp = 0;
    FMouthShape Mouth;

    // Characters get different seeds, so a lobby never blinks in step.
    explicit FFace(uint32 InSeed = 1) : Seed(InSeed * 2654435761u + 12345u) { NextBlink = Roll(.4f, 3.5f); }

    // Side and Up are where the player is from the eyes, in degrees (side is to the character's own left). Mood is how
    // pleased they are, 0 to 1. Mouth is closed for anyone who isn't the one speaking.
    void Step(float Dt, bool bSees, float Side, float Up, bool bTalking, float Mood, const FMouthShape& Say)
    {
        // Now and then the eyes leave the player for a moment, more often while they think of what to say.
        NextDart -= Dt;
        if (NextDart <= 0)
        {
            Away = !Away && Roll(0, 1) < (bTalking ? .55f : .4f);
            DartSide = Roll(-9, 9);
            DartUp = Roll(-6, 4);
            NextDart = Away ? Roll(.35f, 1.1f) : Roll(1.2f, 3.6f);
        }
        const bool Meets = bSees && FMath::Abs(Side) < 55 && FMath::Abs(Up) < 35;
        const float WantSide = FMath::Clamp((Meets ? Side : 0.f) + (Away ? DartSide : DartSide * .08f), -MostSide, MostSide);
        const float WantUp = FMath::Clamp((Meets ? Up : 0.f) + (Away ? DartUp : DartUp * .08f), -MostUp, MostUp);
        // Eyes jump rather than glide. A big jump usually brings a blink with it.
        if (FMath::Abs(WantSide - LookSide) > 13 && BlinkAt < 0 && NextBlink > .3f && Roll(0, 1) < .06f) NextBlink = 0;
        const float Jump = FMath::Min(1.f, Dt * 22);
        LookSide += (WantSide - LookSide) * Jump;
        LookUp += (WantUp - LookUp) * Jump;

        NextBlink -= Dt;
        if (BlinkAt < 0 && NextBlink <= 0) BlinkAt = 0;
        if (BlinkAt >= 0)
        {
            BlinkAt += Dt;
            const float T = BlinkAt / BlinkSeconds;
            // Down in a third of the time, then up.
            Blink = T < .33f ? T / .33f : FMath::Max(0.f, 1 - (T - .45f) / .55f);
            Blink = FMath::Min(1.f, Blink);
            if (T >= 1)
            {
                Blink = 0;
                BlinkAt = -1;
                // One blink in six is a double.
                NextBlink = Roll(0, 1) < .16f ? .12f : bTalking ? Roll(1.4f, 4.f) : Roll(2.2f, 6.f);
            }
        }

        Mouth.Jaw = Say.Jaw;
        Mouth.Wide = Say.Wide;
        Mouth.Round = Say.Round;
        // Brows lift with the louder words.
        const float WantBrow = .12f + .25f * Mood + (bTalking ? .55f * Say.Jaw : 0.f);
        BrowUp += (WantBrow - BrowUp) * FMath::Min(1.f, Dt * 7);
        const float WantSmile = (bTalking ? .55f : 1.f) * (.12f + .5f * Mood);
        Smile += (WantSmile - Smile) * FMath::Min(1.f, Dt * 3);
    }

private:
    uint32 Seed;
    float NextBlink = 1, BlinkAt = -1, NextDart = 1, DartSide = 0, DartUp = 0;
    bool Away = false;
    float Roll(float From, float To)
    {
        Seed = Seed * 1664525u + 1013904223u;
        return From + (To - From) * float(Seed >> 8) / float(1 << 24);
    }
};
