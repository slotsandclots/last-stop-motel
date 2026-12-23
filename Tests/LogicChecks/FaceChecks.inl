// Faces: blinking, looking about and the mouth following a recording (Source/LastStopMotel/FaceBook.h).
#include "FaceBook.h"

static void FaceChecks()
{
    Section("Faces");
    using Book = FFaceBook;
    constexpr int32 Rate = 24000;
    auto Tone = [](TArray<int16>& Out, float Seconds, float Hz, float Size)
    {
        for (int32 I = 0; I < int32(Seconds * Rate); ++I) Out.Add(int16(Size * FMath::Sin(2 * UE_PI * Hz * I / Rate)));
    };
    TArray<int16> Line;
    Tone(Line, .3f, 200, 0);
    Tone(Line, .4f, 250, 9000);
    Tone(Line, .4f, 200, 0);
    Tone(Line, .4f, 3000, 9000);
    const TArray<FMouthShape> Lips = Book::Mouth(Line, Rate);
    CHECK(Lips.Num() == 45, "a line has thirty mouth shapes a second");
    CHECK(Book::MouthAt(Lips, .15f).Jaw < .01f && Book::MouthAt(Lips, 1.05f).Jaw < .05f, "the mouth is shut before the words and in the gaps");
    CHECK(Book::MouthAt(Lips, .55f).Jaw > .8f, "a loud open sound opens the mouth");
    CHECK(Book::MouthAt(Lips, .6f).Round > .3f && Book::MouthAt(Lips, .6f).Wide < .01f, "a deep sound rounds the lips");
    CHECK(Book::MouthAt(Lips, 1.4f).Wide > .4f && Book::MouthAt(Lips, 1.4f).Jaw < .6f, "a hiss draws them back with the teeth together");
    CHECK(Book::MouthAt(Lips, -1).Jaw == 0 && Book::MouthAt(Lips, 9).Jaw == 0 && Book::MouthAt({}, 0).Jaw == 0, "nothing moves outside the line");
    TArray<int16> Soft;
    for (const int16 V : Line) Soft.Add(int16(V / 9));
    CHECK(FMath::Abs(Book::MouthAt(Book::Mouth(Soft, Rate), .55f).Jaw - Book::MouthAt(Lips, .55f).Jaw) < .02f, "a soft voice moves the mouth as much as a loud one");
    TArray<int16> Hush;
    Tone(Hush, 1, 200, 0);
    CHECK(Book::MouthAt(Book::Mouth(Hush, Rate), .5f).Jaw == 0 && Book::Mouth({}, Rate).IsEmpty(), "silence and an empty recording are safe");

    FFace A(1), B(2);
    int32 Blinks = 0, Together = 0;
    bool Sane = true, WasA = false;
    float Shut = 0, Met = 0;
    constexpr float Dt = 1 / 60.f;
    for (int32 I = 0; I < 60 * 120; ++I)
    {
        A.Step(Dt, true, 10, 3, I % 600 < 200, .5f, FMouthShape{.5f, 0, 0});
        B.Step(Dt, true, 10, 3, false, .5f, {});
        for (const FFace* F : {&A, &B})
            Sane &= F->Blink >= 0 && F->Blink <= 1 && F->Smile >= 0 && F->Smile <= 1 && F->BrowUp >= 0 && F->BrowUp <= 1
                && FMath::Abs(F->LookSide) <= FFace::MostSide && FMath::Abs(F->LookUp) <= FFace::MostUp;
        const bool IsA = A.Blink > .5f;
        Blinks += IsA && !WasA;
        Together += IsA && B.Blink > .5f;
        WasA = IsA;
        Shut += IsA ? Dt : 0;
        Met += FMath::Abs(A.LookSide - 10) < 3 ? Dt : 0;
    }
    CHECK(Sane, "every part of the face stays in range for two minutes");
    CHECK(Blinks >= 20 && Blinks <= 70, "someone blinks ten to thirty-five times a minute");
    CHECK(Shut < 8, "eyes are open nearly all the time");
    CHECK(Together < Blinks * 4, "two people don't blink in step");
    CHECK(Met > 60 && Met < 118, "the eyes meet the player's most of the time and wander now and then");
    FFace C(3);
    for (int32 I = 0; I < 120; ++I) C.Step(Dt, true, 170, 0, false, .5f, {});
    CHECK(FMath::Abs(C.LookSide) < 12, "nobody rolls their eyes at a player behind them");
}
