// Sound: the recipes, the mix, the repeat rules and the volume setting (Source/LastStopMotel/SoundBook.h).
#include "SoundBook.h"
#include <cmath>

static void SoundRecipeChecks()
{
    Section("Sounds");
    bool Named = true, Lengths = true, Finite = true, Level = true, Ends = true, Smooth = true, Same = true, Different = true,
        Soft = true, Centred = true, Loud = true, Early = true;
    double AllSeconds = 0;
    for (int32 I = 0; I < FSoundBook::Count; ++I)
    {
        const EMotelSound Sound = EMotelSound(I);
        const FSoundCue& Cue = FSoundBook::Cue(Sound);
        const bool Loop = FSoundBook::IsLoop(Sound);
        Named &= Cue.Name && FString(Cue.Name).Len() > 2;
        for (int32 J = 0; J < I; ++J) Named &= FString(Cue.Name) != FString(FSoundBook::Cue(EMotelSound(J)).Name);
        Named &= Cue.Gain > 0 && Cue.Gain <= .5f && Cue.Wander >= 0 && Cue.Wander <= .15f && Cue.Takes >= 1 && Cue.Takes <= FSoundBook::MostTakes;
        TArray<float> First;
        for (int32 Take = 0; Take < Cue.Takes; ++Take)
        {
            const TArray<float> Wave = FSoundBook::Make(Sound, Take);
            const double Seconds = double(Wave.Num()) / FSoundBook::Rate;
            AllSeconds += Seconds;
            Lengths &= Loop ? Seconds >= 8 && Seconds <= 20 : Seconds >= .05 && Seconds <= 4;
            if (!Wave.Num()) { Finite = false; continue; }
            double Top = 0, Step = 0, Sum = 0, Energy = 0, Bright = 0, Slow = 0, Opening = 0;
            for (int32 K = 0; K < Wave.Num(); ++K)
            {
                const double V = Wave[K];
                Finite &= std::isfinite(V);
                Top = FMath::Max(Top, FMath::Abs(V));
                if (K) Step = FMath::Max(Step, FMath::Abs(V - Wave[K - 1]));
                if (K < FSoundBook::Rate / 20) Opening = FMath::Max(Opening, FMath::Abs(V));
                Sum += V;
                // What is left after taking away everything below about 4 kHz.
                Slow += (V - Slow) * .65;
                Energy += V * V;
                Bright += (V - Slow) * (V - Slow);
            }
            Level &= Top <= FSoundBook::Peak + .001 && Top >= FSoundBook::Peak - .01;
            Centred &= FMath::Abs(Sum / Wave.Num()) < .01;
            // The crickets are the one high voice, and by far the quietest.
            if (Sound != EMotelSound::Crickets) Soft &= Bright < Energy * .2;
            if (Loop) Smooth &= FMath::Abs(double(Wave[0]) - Wave[Wave.Num() - 1]) <= Step + 1e-6;
            else
            {
                Ends &= FMath::Abs(Wave[0]) < .001 && FMath::Abs(Wave[Wave.Num() - 1]) < .001 && FMath::Abs(Wave[1]) < .05 && FMath::Abs(Wave[Wave.Num() - 2]) < .01;
                // An answer to a press has to be prompt.
                Early &= Opening > .05;
            }
            const TArray<float> Again = FSoundBook::Make(Sound, Take);
            Same &= Again.Num() == Wave.Num();
            for (int32 K = 0; K < Wave.Num() && Same; K += 7) Same &= Again[K] == Wave[K];
            if (!Take) First = Wave;
            else
            {
                double Off = 0;
                for (int32 K = 0; K < Wave.Num(); ++K) Off = FMath::Max(Off, FMath::Abs(double(Wave[K]) - First[K]));
                Different &= Off > .05;
            }
        }
        if (Loop) Loud &= Cue.Gain <= .12f;
    }
    CHECK(Named, "Every sound has its own name, a sane loudness, a small pitch wander and one to four takes");
    CHECK(Lengths, "One-off sounds last between a twentieth of a second and four seconds, and loops 8 to 20 seconds");
    CHECK(Finite, "No sound is empty or holds a broken number");
    CHECK(Level, "Every sound peaks at the same height, well short of clipping");
    CHECK(Centred, "No sound sits off centre, which would thump as it stops");
    CHECK(Ends, "One-off sounds start and end in silence, so nothing clicks");
    CHECK(Smooth, "Loops run from their end into their beginning without a jump");
    CHECK(Early, "Every one-off sound is heard within a twentieth of a second");
    CHECK(Soft, "Nothing is shrill: very little of any sound but the quiet crickets lies in the highest range");
    CHECK(Same, "The same sound and take always come out the same");
    CHECK(Different, "Different takes of a sound really differ");
    CHECK(Loud, "The background loops stay far below everything else");
    CHECK(AllSeconds < 110, "All the sounds together stay small enough to make as the game starts");

    const TArray<int16> Pcm = FSoundBook::Pcm(EMotelSound::DeskBell);
    int32 Top = 0;
    for (int32 K = 0; K < Pcm.Num(); ++K) Top = FMath::Max(Top, FMath::Abs(int32(Pcm[K])));
    CHECK(Pcm.Num() == FSoundBook::Make(EMotelSound::DeskBell).Num() && Top > 22000 && Top < 23500, "The 16-bit version keeps the length and the height");
    CHECK(FSoundBook::Make(EMotelSound::Count).Num() == 0 && FSoundBook::Make(EMotelSound(250)).Num() == 0 &&
        FSoundBook::Make(EMotelSound::Step, 99).Num() > 0 && FSoundBook::Make(EMotelSound::Step, -3).Num() > 0,
        "A sound that doesn't exist is silence, and a take that doesn't exist falls back to one that does");
}

static void SoundRuleChecks()
{
    Section("Sound rules");
    // The volume key.
    CHECK(FSoundVolume::Next(0) == 1 && FSoundVolume::Next(1) == 2 && FSoundVolume::Next(2) == 3 && FSoundVolume::Next(3) == 0,
        "The sound key steps through off, low, medium and high and back to off");
    CHECK(FSoundVolume::Scale(0) == 0 && FSoundVolume::Scale(1) > 0 && FSoundVolume::Scale(1) < FSoundVolume::Scale(2) &&
        FSoundVolume::Scale(2) < FSoundVolume::Scale(3) && FSoundVolume::Scale(3) == 1, "Off is silent and each step up is louder");
    CHECK(FSoundVolume::Fix(-7) == FSoundVolume::Usual && FSoundVolume::Fix(99) == FSoundVolume::Usual && FSoundVolume::Next(99) == FSoundVolume::High &&
        FString(FSoundVolume::Name(0)) == FString("off") && FString(FSoundVolume::Name(FSoundVolume::Usual)) == FString("medium"),
        "A damaged setting falls back to medium, which is how a new player starts");

    // Repeats.
    FSoundGate Gate;
    CHECK(Gate.Ask(EMotelSound::Phone, 10).Go && !Gate.Ask(EMotelSound::Phone, 11).Go && Gate.Ask(EMotelSound::Phone, 14).Go,
        "The phone doesn't ring over itself");
    FSoundGate Busy;
    int32 Wipes = 0, Repeats = 0, LastTake = -1;
    float Softest = 1, Low = 2, High = 0;
    for (int32 K = 0; K < 600; ++K)
    {
        const FSoundGate::FStart Start = Busy.Ask(EMotelSound::Wipe, K / 60.);
        if (!Start.Go) continue;
        ++Wipes;
        Repeats += Start.Take == LastTake;
        LastTake = Start.Take;
        Softest = FMath::Min(Softest, Start.Gain);
        Low = FMath::Min(Low, Start.Pitch);
        High = FMath::Max(High, Start.Pitch);
    }
    const float Wander = FSoundBook::Cue(EMotelSound::Wipe).Wander;
    CHECK(Wipes >= 30 && Wipes <= 42, "Ten seconds of scrubbing at 60 frames a second makes about four strokes a second, not sixty");
    CHECK(Repeats == 0, "The same take never plays twice running");
    CHECK(Softest >= FSoundGate::Softest && Softest < .7f, "A long run of the same sound gets softer, but never fades out");
    CHECK(Low >= 1 - Wander - 1e-4 && High <= 1 + Wander + 1e-4 && High - Low > Wander, "The pitch wanders within its limits");
    CHECK(Busy.Ask(EMotelSound::Wipe, 100).Gain == 1, "After a rest a sound is back at full loudness");
    FSoundGate News;
    CHECK(News.Ask(EMotelSound::LevelUp, 5).Go && !News.Ask(EMotelSound::Notice, 5.1).Go && News.Ask(EMotelSound::Notice, 7).Go,
        "The notice chime keeps quiet when the news has a sound of its own");
    CHECK(!News.Ask(EMotelSound::Count, 9).Go, "A sound that doesn't exist never starts");

    // Footsteps.
    FFootfall Feet;
    int32 Steps = 0;
    for (int32 K = 0; K < 600; ++K) Steps += Feet.Move(320.f / 60);
    CHECK(Steps >= 20 && Steps <= 23, "Walking for ten seconds makes about two steps a second");
    FFootfall Slow;
    int32 SlowSteps = 0;
    for (int32 K = 0; K < 200; ++K) SlowSteps += Slow.Move(320.f / 20);
    CHECK(FMath::Abs(SlowSteps - Steps) <= 1, "A slow machine hears the same number of steps");
    CHECK(!Feet.Move(900) && !Feet.Move(0), "Being moved by the game or standing still makes no step");
    int32 Landed = 0;
    for (float Pace = 0; Pace < 31.4f; Pace += .05f) Landed += FFootfall::Landed(Pace, Pace + .05f);
    CHECK(Landed >= 9 && Landed <= 10 && !FFootfall::Landed(1, 1), "A walking guest puts a foot down once every half turn of their pace");

    // The background where the owner stands.
    const FVector Lot(-900, 200, 90), Lobby(150, -400, 90), Walk(-100, -380, 90), Far(-100, 1700, 90), Room(200, 200, 90);
    CHECK(FSoundBook::LoopLevel(EMotelSound::Highway, Lot, false) == 1 && FSoundBook::LoopLevel(EMotelSound::Highway, Lobby, false) < .5f &&
        FSoundBook::LoopLevel(EMotelSound::Crickets, Room, true) < .5f && FSoundBook::LoopLevel(EMotelSound::Breeze, Room, true) > 0,
        "Walls muffle the outdoors without cutting it off");
    CHECK(FSoundBook::LoopLevel(EMotelSound::Radio, Lobby, false) == 1 && FSoundBook::LoopLevel(EMotelSound::Radio, Walk, false) > .2f &&
        FSoundBook::LoopLevel(EMotelSound::Radio, Walk, false) < 1 && FSoundBook::LoopLevel(EMotelSound::Radio, Far, false) == 0 &&
        FSoundBook::LoopLevel(EMotelSound::Radio, Room, true) == 0, "The radio plays in the lobby, leaks out of its door and is gone down the walkway");

    // The desk computer.
    CHECK(FSoundBook::Press(200, 150, "Paid $50. 2 boxes on the way to the lobby entrance.") == EMotelSound::Purchase &&
        FSoundBook::Press(200, 200, "Hired. $35 is paid each time you end the night.") == EMotelSound::Purchase, "Buying or hiring confirms");
    CHECK(FSoundBook::Press(200, 215, "Sold.") == EMotelSound::Register, "Selling something rings the till");
    CHECK(FSoundBook::Press(20, 20, "Not enough cash. You have $20.") == EMotelSound::Refused &&
        FSoundBook::Press(20, 20, "You already own the ice machine.") == EMotelSound::Refused &&
        FSoundBook::Press(20, 20, "Room 101 is already Western.") == EMotelSound::Refused &&
        FSoundBook::Press(20, 20, "The Haunted suite needs motel level 4. You are at level 1.") == EMotelSound::Refused &&
        FSoundBook::Press(20, 20, "Gold stars need motel level 4. You are at level 1.") == EMotelSound::Refused &&
        FSoundBook::Press(20, 20, "Room 101 is the Cowboy suite. Pick another room.") == EMotelSound::Refused &&
        FSoundBook::Press(20, 20, "Hire a housekeeper first.") == EMotelSound::Refused, "Being turned down has its own soft sound");
    CHECK(FSoundBook::Press(20, 20, "") == EMotelSound::Click && FSoundBook::Press(20, 20, "Price set to $3 an item.") == EMotelSound::Click &&
        FSoundBook::Press(20, 20, "The clerk has gone home.") == EMotelSound::Click, "Everything else is a plain click");
    CHECK(FSoundBook::Review(5) == EMotelSound::Happy && FSoundBook::Review(4) == EMotelSound::Count && FSoundBook::Review(3) == EMotelSound::Complaint &&
        FSoundBook::Review(1) == EMotelSound::Complaint, "A five-star guest leaves on a high note and an unhappy one on a low one");
    CHECK(FSoundBook::RunningLow(1, 0) && FSoundBook::RunningLow(0, 0) && !FSoundBook::RunningLow(1, 1) && !FSoundBook::RunningLow(2, 0),
        "The low stock warning waits for the last one and stays quiet when a box is coming");
}
