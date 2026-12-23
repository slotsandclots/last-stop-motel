#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "SoundBook.h"
#include "FaceBook.h"
#include "MotelSound.generated.h"

class AMotelSite;
class UAudioComponent;
class USoundAttenuation;
class USoundWaveProcedural;

// What the owner set on the pause screen. Kept in its own slot, so it stays put when the motel is
// saved, loaded or started over.
UCLASS()
class UMotelSettings : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 SoundLevel = FSoundVolume::Usual;
};

// One sound playing now.
USTRUCT()
struct FMotelVoice
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<UAudioComponent> Player;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Wave;
    // Seconds until it has finished and can be cleared away.
    float Left = 0;
    bool Screen = false;
    // Loops only: how loud it is where the owner stands, the volume last set and when to try again if it stopped.
    float Level = 0;
    float Set = 0;
    double TryAt = 0;
};

// Plays the sounds in SoundBook.h. The game mode adds one to every level. The rest of the game only calls the
// static functions, and those do nothing when there is no sound: with it off, during the scripted playtest or
// on a machine that can't play any.
UCLASS()
class AMotelSound : public AActor
{
    GENERATED_BODY()
public:
    AMotelSound();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
    // Plays a sound the same everywhere, after Delay seconds.
    static void Play(const UObject* Context, EMotelSound Sound, float Delay = 0);
    // Plays a sound at a place given in the motel's own space.
    static void PlayAt(const AActor* Site, EMotelSound Sound, const FVector& Spot, float Delay = 0);
    // A walking figure's footsteps: Was and Now are its pace before and after this frame.
    static void Walk(const AActor* Site, float Was, float Now, const FVector& Spot);
    // Someone speaks a line at a place in the motel's own space, if it has a recording (VoiceBook.h). One voice at a
    // time: a new line cuts off the last. The same line twice running is said once, until ForgetLine.
    static void Say(const AActor* Site, int32 Speaker, const FString& Text, const FVector& Spot);
    // Lets the last line be said again, for when its speaker leaves the counter. Cut also stops them mid-word.
    static void ForgetLine(const UObject* Context, bool Cut = false);
    // The voice goes along with whoever is talking as they walk off.
    static void FollowSpeaker(const AActor* Site, const FVector& Spot);
    // Whether someone is speaking right now, and the shape of their mouth.
    static bool Speaking(const UObject* Context, FMouthShape& Mouth);
    // The samples of a line's recording, or nothing when there isn't one.
    static TArray<int16> Recording(int32 Speaker, const FString& Text);
    // Steps the volume through off, low, medium and high, remembers it and returns a line for the pause screen.
    static FString StepVolume(const UObject* Context);
    static FString VolumeText(const UObject* Context);
    // For the scripted playtest: the setting, the setting as read back from disk, and how many sounds are playing.
    static int32 VolumeLevel(const UObject* Context);
    static int32 StoredLevel();
    // How loud a sound played some other way should be: 0 when the sound is off or the playtest is running.
    static float Loudness(const UObject* Context);
    static int32 Playing(const UObject* Context);

private:
    struct FQueued
    {
        EMotelSound Sound;
        FVector Where;
        bool Placed;
        float Wait;
    };
    // More than this at once is only noise, so further sounds are skipped.
    static constexpr int32 MostVoices = 16;
    int32 Volume = FSoundVolume::Usual;
    bool Scripted = false;
    FSoundGate Gate;
    FFootfall Feet;
    FVector FeetAt = FVector::ZeroVector;
    bool FeetKnown = false;
    TArray<FQueued> Queue;
    // Finished samples for every sound and take. One is made each frame at the start.
    TArray<int16> Made[FSoundBook::Count][FSoundBook::MostTakes];
    int32 NextToMake = 0;
    UPROPERTY() TArray<FMotelVoice> Voices;
    UPROPERTY() FMotelVoice Beds[FSoundBook::Loops];
    UPROPERTY() TMap<int32, TObjectPtr<USoundAttenuation>> Reaches;
    TWeakObjectPtr<AMotelSite> Motel;
    // Whoever spoke last, and the recording they were given.
    TWeakObjectPtr<UAudioComponent> Talker;
    TArray<FMouthShape> Lips;
    float LipsAt = 0;
    FString Said;

    bool Silent() const { return Scripted || FSoundVolume::Fix(Volume) == FSoundVolume::Off; }
    void Ask(EMotelSound Sound, const FVector& Where, bool Placed, float Delay);
    void Start(EMotelSound Sound, const FVector& Where, bool Placed);
    const TArray<int16>& Samples(EMotelSound Sound, int32 Take);
    USoundWaveProcedural* NewWave();
    USoundAttenuation* ReachOf(float Reach);
    void MakeNext();
    void TickOwner(float DeltaSeconds);
    void TickBed(int32 Which, float Want, float DeltaSeconds);
    void Speak(int32 Speaker, const FString& Text, const FVector& Where);
    void Hush();
};
