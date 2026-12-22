#pragma once
#include "CoreMinimal.h"
#include <cmath>

// Every sound in the game, made from arithmetic: no recordings and nothing to import. This file holds the list
// of sounds with their tuning, the recipes that build them, how loud the background is where the owner stands
// and the rules that stop repeats. MotelSound.cpp plays them. Everything tuned sits in the key of C, so two
// sounds that land together still agree.

enum class EMotelSound : uint8
{
    Step, StepSoft, StepAway, DoorSlide, DoorShut, Click, Lamp,
    Wipe, Rustle, Toss, Pat, ChoreDone, Inspected, LowStock,
    DeskBell, CheckIn, Register, Happy, Complaint, Phone, NightClose,
    Purchase, Refused, BoxLift, BoxDown, Delivery, Can,
    RepairTap, RepairDone, Break,
    Notice, VipArrival, CriticReveal, LevelUp, Firework, Fanfare,
    // Loops that play quietly all the time.
    Highway, Breeze, Crickets, Radio,
    Count
};

struct FSoundCue
{
    const TCHAR* Name;
    // Loudness, 0 to 1. The recipes all peak at the same height, so this is the whole mix.
    float Gain;
    // The pitch wanders this far either way each time, as a part of 1.
    float Wander;
    // The same sound can't start again within this many seconds.
    float Gap;
    // How far away it can still be heard, in cm. 0 is heard everywhere: the screens and the owner's own hands.
    float Reach;
    // Different takes of the same sound, so repeats don't sound stamped out.
    int32 Takes;
    // Said by the screens, so it still plays while the game is paused.
    bool Screen;
    // News with a sound of its own. The plain notice chime keeps quiet right after one of these.
    bool News;
};

// The sound setting on the pause screen.
struct FSoundVolume
{
    static constexpr int32 Off = 0, Low = 1, Medium = 2, High = 3, Count = 4;
    static constexpr int32 Usual = Medium;
    static int32 Fix(int32 Level) { return Level >= 0 && Level < Count ? Level : Usual; }
    static int32 Next(int32 Level) { return (Fix(Level) + 1) % Count; }
    static float Scale(int32 Level)
    {
        const int32 Now = Fix(Level);
        return Now == Off ? 0.f : Now == Low ? .3f : Now == Medium ? .6f : 1.f;
    }
    static const TCHAR* Name(int32 Level)
    {
        const int32 Now = Fix(Level);
        return Now == Off ? TEXT("off") : Now == Low ? TEXT("low") : Now == Medium ? TEXT("medium") : TEXT("high");
    }
};

struct FSoundBook
{
    static constexpr int32 Count = int32(EMotelSound::Count);
    static constexpr int32 FirstLoop = int32(EMotelSound::Highway);
    static constexpr int32 Loops = Count - FirstLoop;
    // Samples a second. Nothing here has anything to say above 12 kHz, which keeps it all soft.
    static constexpr int32 Rate = 24000;
    // Every sound is scaled so its loudest sample is this high, well short of clipping.
    static constexpr float Peak = .7f;
    static constexpr int32 MostTakes = 4;

    // The debug menu's mix: how loud each sound is, as a percentage of its gain below.
    struct FMix
    {
        int32 Percent[Count];
        FMix() { for (int32& P : Percent) P = 100; }
    };
    static inline FMix MixNow;
    static float GainOf(EMotelSound Sound) { return Cue(Sound).Gain * MixNow.Percent[FMath::Min(int32(Sound), Count - 1)] / 100.f; }

    static bool IsLoop(EMotelSound Sound) { return int32(Sound) >= FirstLoop && int32(Sound) < Count; }

    static const FSoundCue& Cue(EMotelSound Sound)
    {
        // Name, gain, wander, gap, reach, takes, screen, news
        static const FSoundCue Cues[Count] = {
            {TEXT("Step"), .16f, .07f, .2f, 0, 4, false, false},
            {TEXT("StepSoft"), .2f, .07f, .2f, 0, 4, false, false},
            {TEXT("StepAway"), .2f, .08f, .16f, 900, 4, false, false},
            {TEXT("DoorSlide"), .24f, .05f, .25f, 1800, 2, false, false},
            {TEXT("DoorShut"), .44f, .05f, .25f, 1800, 2, false, false},
            {TEXT("Click"), .2f, .04f, .04f, 0, 2, true, false},
            {TEXT("Lamp"), .24f, .04f, .1f, 0, 1, false, false},
            {TEXT("Wipe"), .17f, .1f, .24f, 0, 4, false, false},
            {TEXT("Rustle"), .18f, .1f, .34f, 0, 4, false, false},
            {TEXT("Toss"), .28f, .1f, .15f, 0, 2, false, false},
            {TEXT("Pat"), .3f, .08f, .15f, 0, 2, false, false},
            {TEXT("ChoreDone"), .34f, 0, .3f, 0, 1, false, false},
            {TEXT("Inspected"), .32f, 0, .5f, 3000, 1, false, false},
            {TEXT("LowStock"), .3f, 0, 8, 0, 1, false, true},
            {TEXT("DeskBell"), .3f, .015f, 1.2f, 3200, 1, false, true},
            {TEXT("CheckIn"), .3f, .04f, .5f, 1800, 2, false, false},
            {TEXT("Register"), .33f, .02f, .5f, 2400, 1, false, false},
            {TEXT("Happy"), .28f, 0, 1, 2400, 1, false, false},
            {TEXT("Complaint"), .46f, 0, 1, 2400, 1, false, false},
            {TEXT("Phone"), .34f, 0, 2.5f, 5200, 1, false, true},
            {TEXT("NightClose"), .4f, 0, 2, 0, 1, false, true},
            {TEXT("Purchase"), .36f, .01f, .12f, 0, 1, true, false},
            {TEXT("Refused"), .38f, .01f, .25f, 0, 1, true, false},
            {TEXT("BoxLift"), .32f, .08f, .2f, 0, 2, false, false},
            {TEXT("BoxDown"), .44f, .08f, .2f, 1400, 2, false, false},
            {TEXT("Delivery"), .5f, .03f, 2, 4000, 1, false, false},
            {TEXT("Can"), .32f, .06f, .3f, 2000, 2, false, false},
            {TEXT("RepairTap"), .26f, .08f, .3f, 1300, 4, false, false},
            {TEXT("RepairDone"), .34f, 0, .5f, 2400, 1, false, false},
            {TEXT("Break"), .44f, .02f, 1, 0, 1, false, true},
            {TEXT("Notice"), .22f, .01f, 1.5f, 0, 1, false, false},
            {TEXT("VipArrival"), .34f, 0, 3, 0, 1, false, true},
            {TEXT("CriticReveal"), .44f, 0, 3, 0, 1, false, true},
            {TEXT("LevelUp"), .42f, 0, 3, 0, 1, false, true},
            {TEXT("Firework"), .5f, .14f, 1.1f, 9000, 4, false, false},
            {TEXT("Fanfare"), .44f, 0, 5, 0, 1, false, true},
            {TEXT("Highway"), .11f, 0, 0, 0, 1, false, false},
            {TEXT("Breeze"), .07f, 0, 0, 0, 1, false, false},
            {TEXT("Crickets"), .024f, 0, 0, 0, 1, false, false},
            {TEXT("Radio"), .075f, 0, 0, 0, 1, false, false}};
        const int32 I = int32(Sound);
        return Cues[I >= 0 && I < Count ? I : int32(EMotelSound::Click)];
    }

    // Builds one take of a sound as samples from -Peak to Peak. The same sound and take always come out the same.
    static TArray<float> Make(EMotelSound Sound, int32 Take = 0);

    // The same as 16-bit sound, ready to play.
    static TArray<int16> Pcm(EMotelSound Sound, int32 Take = 0)
    {
        const TArray<float> Wave = Make(Sound, Take);
        TArray<int16> Out;
        for (int32 I = 0; I < Wave.Num(); ++I) Out.Add(int16(FMath::Clamp(Wave[I], -1.f, 1.f) * 32767.f));
        return Out;
    }

    // How loud a loop is, 0 to 1, for an owner standing at P in the motel's own space (cm).
    // Out of doors is the highway, the breeze and the crickets. Walls muffle them, and the lobby has its radio.
    static constexpr double LobbyFrom = -820, LobbyTo = 0, LobbyDeep = 510, DoorwayY = -380;
    static bool InLobby(const FVector& P) { return P.X > 0 && P.X < LobbyDeep && P.Y > LobbyFrom && P.Y < LobbyTo; }
    static float LoopLevel(EMotelSound Loop, const FVector& P, bool InRoom)
    {
        const bool Lobby = InLobby(P);
        const bool Inside = InRoom || Lobby;
        if (Loop == EMotelSound::Highway) return Inside ? .35f : 1.f;
        if (Loop == EMotelSound::Breeze) return Inside ? .12f : 1.f;
        if (Loop == EMotelSound::Crickets) return Inside ? .2f : 1.f;
        if (Loop != EMotelSound::Radio) return 0;
        if (Lobby) return 1;
        if (InRoom) return 0;
        // It leaks out of the lobby door and is gone 9 m away.
        const double Away = FVector2D::Distance({P.X, P.Y}, {0, DoorwayY});
        return float(.45 * FMath::Clamp(1. - Away / 900., 0., 1.));
    }

    // What a press on the desk computer or the lost and found panel should sound like, from the cash before and
    // after it and what the screen now says. New pages get a purchase sound or a plain click without being told.
    static EMotelSound Press(int32 CashBefore, int32 CashAfter, const FString& Note)
    {
        if (CashAfter < CashBefore) return EMotelSound::Purchase;
        if (CashAfter > CashBefore) return EMotelSound::Register;
        // Staff are paid at night, so hiring takes no cash yet.
        if (Note.StartsWith(TEXT("Hired"))) return EMotelSound::Purchase;
        for (const TCHAR* No : {TEXT("Not enough cash"), TEXT("Up to "), TEXT("Limit "), TEXT("Hire a "), TEXT("Turn over one room"),
                TEXT("Add a case"), TEXT("Buy the drinks machine"), TEXT("Prices run"), TEXT("You already own")})
            if (Note.StartsWith(No)) return EMotelSound::Refused;
        for (const TCHAR* No : {TEXT(" needs motel level"), TEXT(" need motel level"), TEXT(" stars. The motel has"), TEXT("Pick another room"), TEXT("Move the suite first"),
                TEXT("boarded up"), TEXT("refurbished first"), TEXT("has its gold star. It keeps")})
            if (Note.Contains(No)) return EMotelSound::Refused;
        if (Note.Contains(TEXT(" is already ")) || Note.Contains(TEXT(" has a guest"))) return EMotelSound::Refused;
        return EMotelSound::Click;
    }

    // Whether using one up is worth a warning: one or none left in the whole motel and no box coming.
    static bool RunningLow(int32 Left, int32 BoxesComing) { return Left <= 1 && BoxesComing <= 0; }

    // What a guest's review sounds like on the way out, or Count for an ordinary one.
    static EMotelSound Review(int32 Stars)
    {
        return Stars >= 5 ? EMotelSound::Happy : Stars <= 3 ? EMotelSound::Complaint : EMotelSound::Count;
    }

private:
    static constexpr double Pi = 3.14159265358979323846;
    // Notes, in Hz.
    static constexpr double C3 = 130.81, F3 = 174.61, G3 = 196., A3 = 220., C4 = 261.63, D4 = 293.66, E4 = 329.63, F4 = 349.23, G4 = 392.,
        A4 = 440., C5 = 523.25, D5 = 587.33, E5 = 659.26, G5 = 783.99, A5 = 880., C6 = 1046.5, E6 = 1318.5, G6 = 1568.;

    // Builds a sound a layer at a time.
    struct FTape
    {
        TArray<float> S;
        uint32 Seed;
        FTape(double Seconds, uint32 InSeed) : Seed(InSeed * 2654435761u + 77u)
        {
            const int32 N = int32(Seconds * Rate);
            for (int32 I = 0; I < N; ++I) S.Add(0.f);
        }
        // An even roll from 0 to 1.
        double Roll()
        {
            Seed ^= Seed << 13;
            Seed ^= Seed >> 17;
            Seed ^= Seed << 5;
            return double(Seed) / 4294967296.;
        }
        double Between(double Low, double High) { return Low + (High - Low) * Roll(); }
        // A smooth rise over Attack seconds, a fall that loses two thirds every Fall seconds, and a tidy end.
        static double Shape(double T, double Length, double Attack, double Fall)
        {
            const double Up = T < Attack ? .5 - .5 * std::cos(Pi * T / Attack) : 1.;
            const double Tail = FMath::Min(Length * .3, .3);
            const double Down = T > Length - Tail ? .5 + .5 * std::cos(Pi * (T - Length + Tail) / Tail) : 1.;
            return Up * Down * std::exp(-FMath::Max(0., T - Attack) / Fall);
        }
        // A sine that glides from one pitch to another.
        void Tone(double At, double Length, double From, double To, double Gain, double Attack, double Fall)
        {
            const int32 Start = int32(At * Rate), N = int32(Length * Rate);
            double Phase = 0;
            for (int32 I = 0; I < N && Start + I < S.Num(); ++I)
            {
                S[Start + I] += float(Gain * Shape(double(I) / Rate, Length, Attack, Fall) * std::sin(Phase));
                Phase += 2 * Pi * (From + (To - From) * I / N) / Rate;
            }
        }
        // Soft noise between two pitches: a puff, a swish or a thud's grit.
        void Hush(double At, double Length, double Low, double High, double Gain, double Attack, double Fall)
        {
            const int32 Start = int32(At * Rate), N = int32(Length * Rate);
            const double Top = 1 - std::exp(-2 * Pi * High / Rate), Bottom = 1 - std::exp(-2 * Pi * Low / Rate);
            double A = 0, B = 0, C = 0;
            for (int32 I = 0; I < N && Start + I < S.Num(); ++I)
            {
                A += (Roll() * 2 - 1 - A) * Top;
                B += (A - B) * Top;
                C += (B - C) * Bottom;
                S[Start + I] += float(Gain * Shape(double(I) / Rate, Length, Attack, Fall) * (B - C));
            }
        }
        // A warm note, like a felt-tipped mallet.
        void Note(double At, double Hz, double Gain, double Fall)
        {
            const double Length = FMath::Min(Fall * 5, double(S.Num()) / Rate - At);
            if (Length <= 0) return;
            Tone(At, Length, Hz, Hz, Gain, .008, Fall);
            Tone(At, Length, Hz * 2, Hz * 2, Gain * .22, .006, Fall * .5);
            Tone(At, Length, Hz * 3, Hz * 3, Gain * .07, .005, Fall * .25);
        }
        // A small bell, a little out of true like a real one.
        void Bell(double At, double Hz, double Gain, double Fall)
        {
            const double Length = FMath::Min(Fall * 5, double(S.Num()) / Rate - At);
            if (Length <= 0) return;
            Tone(At, Length, Hz, Hz, Gain, .003, Fall);
            Tone(At, Length, Hz * 1.003, Hz * 1.003, Gain * .5, .003, Fall * .9);
            Tone(At, Length, Hz * 2.01, Hz * 2.01, Gain * .28, .003, Fall * .45);
            Tone(At, Length, Hz * 2.76, Hz * 2.76, Gain * .12, .002, Fall * .22);
        }
        // A brassy but muted note for the fanfares.
        void Horn(double At, double Length, double Hz, double Gain)
        {
            for (int32 K = 1; K <= 5; ++K)
                Tone(At, Length, Hz * K, Hz * K, Gain / (K * K) * (K == 2 ? 1.6 : 1), .03 + .008 * K, Length * (.62 - .07 * K));
        }
        void Thud(double At, double Hz, double Gain, double Fall)
        {
            Tone(At, Fall * 5, Hz * 1.5, Hz * .8, Gain, .003, Fall);
        }
        // Folds the last part of a loop back over its start, so the end runs into the beginning without a seam.
        void Join(double Seconds)
        {
            const int32 Over = int32(Seconds * Rate), N = S.Num() - Over;
            TArray<float> Out;
            for (int32 I = 0; I < N; ++I)
            {
                const double T = I < Over ? .5 * Pi * I / Over : .5 * Pi;
                Out.Add(I < Over ? float(S[I] * std::sin(T) + S[N + I] * std::cos(T)) : S[I]);
            }
            S = Out;
        }
        // Takes out any offset and rumble too low to hear, brings the loudest sample to Peak, and starts and ends a one-off at silence.
        void Finish(bool Loop)
        {
            const int32 N = S.Num();
            if (Loop)
            {
                double Mean = 0;
                for (int32 I = 0; I < N; ++I) Mean += S[I];
                Mean /= FMath::Max(1, N);
                for (int32 I = 0; I < N; ++I) S[I] = float(S[I] - Mean);
            }
            else
            {
                const double Keep = std::exp(-2 * Pi * 25 / Rate);
                double Was = 0, V = 0;
                for (int32 I = 0; I < N; ++I)
                {
                    V = Keep * (V + S[I] - Was);
                    Was = S[I];
                    S[I] = float(V);
                }
            }
            const int32 In = int32(.002 * Rate), Out = int32(.015 * Rate);
            double Loudest = 1e-6;
            for (int32 I = 0; I < N; ++I)
            {
                double V = S[I];
                if (!Loop)
                {
                    if (I < In) V *= double(I) / In;
                    if (N - 1 - I < Out) V *= double(N - 1 - I) / Out;
                }
                S[I] = float(V);
                Loudest = FMath::Max(Loudest, FMath::Abs(V));
            }
            for (int32 I = 0; I < N; ++I) S[I] = float(S[I] * Peak / Loudest);
        }
    };
};

inline TArray<float> FSoundBook::Make(EMotelSound Sound, int32 Take)
{
    // How long each one runs, in seconds. A loop's extra second is folded away by Join.
    static const float Seconds[Count] = {
        .16f, .16f, .16f, .55f, .3f, .07f, .1f, .26f, .4f, .35f, .22f, 1.1f, 1.6f, .8f,
        1.8f, .6f, 1.1f, 1.2f, 1.f, 1.7f, 2.4f, .7f, .45f, .3f, .35f, .9f, .6f,
        .25f, 1.f, 1.f, .8f, 2.f, 1.9f, 1.9f, 1.8f, 3.6f, 15.f, 12.f, 10.f, 16.f};
    const int32 Which = int32(Sound);
    if (Which < 0 || Which >= Count) return {};
    FTape T(Seconds[Which], uint32(Which * 31 + FMath::Clamp(Take, 0, MostTakes - 1) + 1));
    // Each take is a slightly different size of the same thing.
    const double Size = Cue(Sound).Takes > 1 ? T.Between(.9, 1.12) : 1.;
    switch (Sound)
    {
    case EMotelSound::Step:
        T.Thud(0, 96 * Size, .42, .02);
        T.Hush(.004, .09, 250, 1500 * Size, 1.3, .004, .025);
        T.Hush(.045, .08, 400, 1800 * Size, .45, .012, .02);
        break;
    case EMotelSound::StepSoft:
        T.Thud(0, 84 * Size, .4, .024);
        T.Hush(.004, .12, 160, 700 * Size, 2.2, .012, .03);
        break;
    case EMotelSound::StepAway:
        T.Thud(0, 100 * Size, .4, .02);
        T.Hush(.004, .09, 220, 1100 * Size, 1.4, .006, .024);
        break;
    case EMotelSound::DoorSlide:
        T.Hush(0, .5, 180, 900 * Size, 1.2, .14, .3);
        T.Hush(0, .5, 60, 160, 1.6, .1, .3);
        T.Thud(.02, 120 * Size, .12, .03);
        break;
    case EMotelSound::DoorShut:
        T.Thud(0, 92 * Size, .55, .04);
        T.Thud(.012, 185 * Size, .4, .022);
        T.Hush(0, .12, 200, 1400, .9, .003, .02);
        T.Hush(.07, .06, 900, 2600, .5, .002, .008);
        break;
    case EMotelSound::Click:
        T.Tone(0, .06, 620 * Size, 480 * Size, .6, .002, .011);
        T.Hush(0, .03, 700, 2600, .8, .002, .006);
        break;
    case EMotelSound::Lamp:
        T.Tone(0, .05, 900, 700, .5, .002, .008);
        T.Tone(.035, .06, 620, 540, .5, .002, .01);
        T.Hush(0, .05, 800, 3000, .6, .002, .008);
        break;
    case EMotelSound::Wipe:
        T.Hush(0, .25, 450, 1700 * Size, 1, .07, .1);
        T.Tone(.03, .16, 760 * Size, 980 * Size, .035, .05, .08);
        break;
    case EMotelSound::Rustle:
        for (int32 K = 0; K < 5; ++K)
            T.Hush(K * .06 * Size, .14, 350, T.Between(1200, 2400), T.Between(.5, 1), .035, .05);
        T.Hush(0, .36, 90, 320, .9, .08, .16);
        break;
    case EMotelSound::Toss:
        T.Hush(0, .12, 400, 1700 * Size, .6, .04, .05);
        T.Thud(.14, 150 * Size, .7, .02);
        T.Hush(.14, .14, 300, 1900, 1, .004, .03);
        break;
    case EMotelSound::Pat:
        T.Thud(0, 120 * Size, .45, .022);
        T.Hush(0, .14, 150, 900 * Size, 1.5, .008, .03);
        break;
    case EMotelSound::ChoreDone:
        T.Note(0, G4, .6, .2);
        T.Note(.11, C5, .7, .24);
        T.Hush(.1, .3, 1800, 4200, .05, .06, .1);
        break;
    case EMotelSound::Inspected:
        T.Note(0, C5, .5, .24);
        T.Note(.12, E5, .5, .26);
        T.Note(.24, G5, .65, .34);
        T.Bell(.24, C6, .12, .3);
        break;
    case EMotelSound::LowStock:
        T.Note(0, E4, .6, .12);
        T.Note(.2, E4, .5, .16);
        break;
    case EMotelSound::DeskBell:
        T.Bell(0, G5 * 1.5, .7, .42);
        T.Hush(0, .03, 700, 2600, .4, .002, .006);
        break;
    case EMotelSound::CheckIn:
        for (int32 K = 0; K < 5; ++K) T.Bell(.02 + K * .075 * Size, T.Between(1500, 2300), T.Between(.2, .45), .045);
        T.Thud(.4, 140, .5, .02);
        break;
    case EMotelSound::Register:
        T.Hush(0, .09, 300, 1800, .8, .004, .02);
        T.Thud(0, 120, .6, .03);
        T.Bell(.1, C6, .5, .22);
        T.Bell(.19, E6, .5, .26);
        for (int32 K = 0; K < 4; ++K) T.Bell(.3 + K * .06, T.Between(1700, 2500), .07, .03);
        break;
    case EMotelSound::Happy:
        T.Note(0, E5, .45, .16);
        T.Note(.1, G5, .45, .16);
        T.Note(.2, C6, .5, .26);
        break;
    case EMotelSound::Complaint:
        // Two droops, like a slow muted trombone.
        T.Tone(0, .34, G3 * 1.02, G3 * .97, .6, .05, .3);
        T.Tone(0, .34, G3 * 2.04, G3 * 1.94, .2, .06, .2);
        T.Tone(.36, .6, E4 * .5, E4 * .43, .7, .06, .3);
        T.Tone(.36, .6, E4, E4 * .86, .22, .07, .2);
        break;
    case EMotelSound::Phone:
        // Two short rings of a small double bell, trembling as the clapper goes back and forth.
        for (int32 Ring = 0; Ring < 2; ++Ring)
            for (int32 K = 0; K < 11; ++K)
                T.Bell(Ring * .75 + K * .046, K % 2 ? E5 * 1.5 : E5 * 1.26, .32 * (K < 2 ? .6 : 1), .055);
        break;
    case EMotelSound::NightClose:
        T.Note(0, C4, .5, .7);
        T.Note(.16, G4, .4, .65);
        T.Note(.34, E5, .32, .6);
        T.Note(.62, C5, .3, .6);
        break;
    case EMotelSound::Purchase:
        T.Note(0, C5, .5, .09);
        T.Note(.085, G5, .6, .15);
        T.Hush(0, .05, 600, 2400, .3, .003, .01);
        break;
    case EMotelSound::Refused:
        T.Note(0, E4, .6, .07);
        T.Note(.13, C4, .65, .1);
        break;
    case EMotelSound::BoxLift:
        T.Hush(0, .2, 200, 1500 * Size, 1, .06, .08);
        T.Thud(.02, 110 * Size, .4, .025);
        break;
    case EMotelSound::BoxDown:
        T.Thud(0, 88 * Size, .5, .035);
        T.Thud(0, 175 * Size, .3, .02);
        T.Hush(0, .2, 220, 1100 * Size, 1.5, .004, .045);
        T.Hush(.09, .12, 300, 1300, .4, .02, .03);
        break;
    case EMotelSound::Delivery:
        T.Thud(0, 86, .5, .045);
        T.Thud(0, 170, .3, .025);
        T.Hush(0, .2, 200, 1000, 1.5, .004, .05);
        T.Thud(.3, 98, .4, .04);
        T.Hush(.3, .2, 200, 1100, 1.1, .004, .05);
        break;
    case EMotelSound::Can:
        T.Hush(0, .1, 250, 1500, .8, .004, .03);
        T.Thud(.1, 190 * Size, .8, .03);
        T.Bell(.1, 640 * Size, .35, .05);
        T.Bell(.21, 700 * Size, .2, .045);
        T.Thud(.3, 150 * Size, .35, .03);
        break;
    case EMotelSound::RepairTap:
        T.Bell(0, 900 * Size, .45, .03);
        T.Thud(0, 210 * Size, .6, .018);
        T.Hush(0, .04, 500, 2600, .7, .002, .008);
        break;
    case EMotelSound::RepairDone:
        T.Bell(0, 900, .3, .03);
        T.Thud(0, 210, .4, .02);
        T.Note(.14, G4, .5, .16);
        T.Note(.25, D5, .5, .18);
        T.Note(.36, G5, .5, .22);
        break;
    case EMotelSound::Break:
        // A spring lets go and something settles.
        for (int32 K = 0; K < 4; ++K) T.Tone(K * .11, .2, 420 - K * 60, 250 - K * 35, .6 - K * .1, .006, .06);
        T.Thud(.5, 110, .5, .045);
        T.Hush(.5, .2, 250, 1200, 1.1, .005, .05);
        break;
    case EMotelSound::Notice:
        T.Note(0, A4, .45, .14);
        T.Note(.1, D5, .4, .18);
        break;
    case EMotelSound::VipArrival:
        T.Horn(0, .16, G4, .5);
        T.Horn(.17, .16, C5, .5);
        T.Horn(.34, .7, E5, .5);
        T.Horn(.34, .7, C5, .3);
        for (int32 K = 0; K < 6; ++K) T.Bell(.6 + K * .09, K % 2 ? G6 : E6, .06, .16);
        break;
    case EMotelSound::CriticReveal:
        // A raised eyebrow: three tiptoeing notes and a held one that slides up.
        T.Note(0, A3, .55, .12);
        T.Note(.2, C4, .55, .12);
        T.Note(.4, D4, .55, .12);
        T.Tone(.64, 1.1, E4 * .94, E4, .6, .12, .5);
        T.Tone(.64, 1.1, E4 * 1.88, E4 * 2, .16, .14, .4);
        T.Tone(.7, 1., A3, A3, .35, .15, .5);
        break;
    case EMotelSound::LevelUp:
    {
        const double Up[] = {C4, E4, G4, C5, E5};
        for (int32 K = 0; K < 5; ++K) T.Note(K * .095, Up[K], .5, .3);
        T.Note(.5, G5, .5, .42);
        T.Note(.5, C5, .4, .42);
        break;
    }
    case EMotelSound::Firework:
        T.Thud(0, 64 * Size, .5, .12);
        T.Hush(0, .7, 130, 760 * Size, 3, .01, .16);
        for (int32 K = 0; K < 26; ++K)
        {
            const double At = .22 + 1.2 * T.Roll() * T.Roll();
            T.Hush(At, .04, 900, T.Between(2000, 4000), .75 * (1.5 - At), .003, .009);
        }
        break;
    case EMotelSound::Fanfare:
        T.Horn(0, .17, G4, .45);
        T.Horn(.18, .17, G4, .45);
        T.Horn(.36, .17, G4, .45);
        T.Horn(.54, .5, C5, .5);
        T.Horn(.54, .5, E4, .3);
        T.Horn(1.06, .24, A4, .45);
        T.Horn(1.32, .24, C5, .45);
        T.Horn(1.58, 1.7, E5, .5);
        T.Horn(1.58, 1.7, C5, .36);
        T.Horn(1.58, 1.7, G4, .3);
        T.Horn(1.58, 1.7, C4, .28);
        for (int32 K = 0; K < 10; ++K) T.Bell(1.7 + K * .11, K % 3 == 0 ? C6 : K % 3 == 1 ? E6 : G6, .06, .2);
        break;
    case EMotelSound::Highway:
        // A low far-off wash with a car or a truck going by now and then.
        T.Hush(0, 15, 45, 170, 1.6, .001, 1e6);
        for (int32 K = 0; K < 3; ++K)
        {
            const double At = 1.2 + K * 4.4 + T.Between(0, .8);
            T.Hush(At, 3.6, 110, 340 + K * 60, .75, 1.7, .9);
        }
        T.Join(1);
        break;
    case EMotelSound::Breeze:
        T.Hush(0, 12, 160, 420, .8, .001, 1e6);
        for (int32 K = 0; K < 3; ++K) T.Hush(.6 + K * 3.4 + T.Between(0, .7), 3.4, 250, 760, .8, 1.5, .9);
        T.Join(1);
        break;
    case EMotelSound::Crickets:
        // Two of them, one farther off, taking turns and resting. Nothing sounds across the join.
        for (double At = .3; At < 8.6; At += T.Between(.75, 1.5))
            for (int32 K = 0; K < 3; ++K) T.Tone(At + K * .062, .05, 3350, 3300, .5, .014, .03);
        for (double At = .7; At < 8.6; At += T.Between(1.2, 2.3))
            for (int32 K = 0; K < 4; ++K) T.Tone(At + K * .055, .045, 2900, 2870, .2, .014, .03);
        T.Join(1);
        break;
    case EMotelSound::Radio:
    {
        // Slow chords from an old set: a hum, a breath of hiss and a tune that wanders over them.
        const double Chord[8][3] = {{C4, E4, G4}, {A3, C4, E4}, {F3, A3, C4}, {G3, D4, G4}, {C4, E4, A4}, {A3, C4, G4}, {F3, A3, E4}, {G3, C4, D4}};
        const double Tune[8][2] = {{E5, 0}, {C5, D5}, {A4, 0}, {G4, D5}, {E5, G5}, {C5, 0}, {A4, C5}, {D5, 0}};
        for (int32 Bar = 0; Bar < 8; ++Bar)
        {
            // Each bar is over before the loop comes round.
            for (int32 K = 0; K < 3; ++K) T.Tone(Bar * 2 + .02 + K * .05, 1.85, Chord[Bar][K], Chord[Bar][K], .22, .12, 1.1);
            for (int32 K = 0; K < 2; ++K)
                if (Tune[Bar][K] > 0) T.Tone(Bar * 2 + .5 + K * .75, .7, Tune[Bar][K], Tune[Bar][K], .16, .03, .3);
        }
        // Whole numbers of cycles in 16 seconds, so the hum joins up too.
        for (int32 I = 0; I < T.S.Num(); ++I)
        {
            const double Phase = 2 * Pi * I / Rate;
            T.S[I] += float(.035 * std::sin(120 * Phase) + .02 * std::sin(240 * Phase) + .006 * (T.Roll() * 2 - 1));
        }
        break;
    }
    default: break;
    }
    T.Finish(IsLoop(Sound));
    return T.S;
}

// Decides whether a sound may start now, and how: repeats too close together are dropped, a run of the same
// sound gets softer, and the pitch and the take change each time. Seconds are real ones, so it works paused.
struct FSoundGate
{
    struct FStart
    {
        bool Go = false;
        float Gain = 1;
        float Pitch = 1;
        int32 Take = 0;
    };
    // How long the notice chime keeps quiet after news with a sound of its own.
    static constexpr double NewsHush = 1.2;
    // A run of repeats never falls below this part of the usual loudness.
    static constexpr float Softest = .55f;

    FSoundGate() { for (int32 I = 0; I < FSoundBook::Count; ++I) { Last[I] = -1000; Run[I] = 0; Took[I] = -1; } }

    FStart Ask(EMotelSound Sound, double Now)
    {
        FStart Out;
        const int32 I = int32(Sound);
        if (I < 0 || I >= FSoundBook::Count) return Out;
        const FSoundCue& Cue = FSoundBook::Cue(Sound);
        if (Now - Last[I] < Cue.Gap) return Out;
        if (Sound == EMotelSound::Notice && Now - NewsAt < NewsHush) return Out;
        Run[I] = Now - Last[I] < FMath::Max(1.2, Cue.Gap * 3.) ? Run[I] + 1 : 0;
        Last[I] = Now;
        if (Cue.News) NewsAt = Now;
        Out.Go = true;
        Out.Gain = FMath::Max(Softest, 1.f - .06f * Run[I]);
        Out.Pitch = 1 + Cue.Wander * float(Dice() * 2 - 1);
        // Never the same take twice in a row.
        if (Cue.Takes > 1)
        {
            Took[I] = Took[I] < 0 ? int32(Dice() * Cue.Takes) : (Took[I] + 1 + int32(Dice() * (Cue.Takes - 1))) % Cue.Takes;
            Out.Take = Took[I];
        }
        return Out;
    }

private:
    double Last[FSoundBook::Count];
    int32 Run[FSoundBook::Count];
    int32 Took[FSoundBook::Count];
    double NewsAt = -1000;
    uint32 Seed = 0x51A7C0DEu;
    double Dice()
    {
        Seed ^= Seed << 13;
        Seed ^= Seed >> 17;
        Seed ^= Seed << 5;
        return double(Seed) / 4294967296.;
    }
};

// Counts ground covered into footsteps.
struct FFootfall
{
    static constexpr float StrideLength = 150.f;
    // Farther than this in one frame is a teleport, not a step.
    static constexpr float Jump = 120.f;
    float Walked = 0;
    bool Move(float Distance)
    {
        if (Distance < .05f || Distance > Jump)
        {
            // The first step after standing still comes soon after setting off.
            Walked = StrideLength * .6f;
            return false;
        }
        Walked += Distance;
        if (Walked < StrideLength) return false;
        Walked = FMath::Min(Walked - StrideLength, StrideLength * .5f);
        return true;
    }
    // Whether a walking figure's pace, which runs on half a turn for each step, put a foot down.
    static bool Landed(float Was, float Now) { return std::floor(Was / 3.14159265f) != std::floor(Now / 3.14159265f); }
};
