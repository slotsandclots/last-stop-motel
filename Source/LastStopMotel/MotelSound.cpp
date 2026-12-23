#include "MotelSound.h"
#include "MotelSite.h"
#include "VoiceBook.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/WeakObjectPtr.h"

// Sound playback. The samples come from SoundBook.h and are handed to the engine as they are, through
// USoundWaveProcedural, so there is nothing to import. Such a wave plays whatever it is given and then silence
// until it is told to stop, so each voice is timed and stopped here, and the loops are topped up.

namespace
{
    TWeakObjectPtr<AMotelSound> LiveSound;

    AMotelSound* SoundFor(const UObject* Context)
    {
        AMotelSound* Found=LiveSound.Get();
        return Found && Context && Context->GetWorld()==Found->GetWorld()?Found:nullptr;
    }
    bool PlaytestRunning() { return FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")); }
    // The scripted playtest keeps its own setting, so it never changes the player's.
    FString SettingsSlot() { return PlaytestRunning()?TEXT("MotelCheckSettings"):TEXT("MotelSettings"); }
    // Longer than any session's loop, which tells the engine not to expect an end.
    constexpr float EndlessSeconds=10000.f;
    // Quiet enough not to hear, loud enough that the engine keeps a loop going.
    constexpr float BarelyThere=.0008f;
}

AMotelSound::AMotelSound()
{
    PrimaryActorTick.bCanEverTick=true;
    // The pause screen's own sounds have to finish too.
    PrimaryActorTick.bTickEvenWhenPaused=true;
}

void AMotelSound::BeginPlay()
{
    Super::BeginPlay();
    Scripted=PlaytestRunning();
    Volume=Scripted?FSoundVolume::Usual:StoredLevel();
    LiveSound=this;
}

void AMotelSound::EndPlay(const EEndPlayReason::Type Reason)
{
    Hush();
    if(LiveSound.Get()==this) LiveSound.Reset();
    Super::EndPlay(Reason);
}

int32 AMotelSound::StoredLevel()
{
    if(!UGameplayStatics::DoesSaveGameExist(SettingsSlot(),0)) return FSoundVolume::Usual;
    const auto* Saved=Cast<UMotelSettings>(UGameplayStatics::LoadGameFromSlot(SettingsSlot(),0));
    return Saved?FSoundVolume::Fix(Saved->SoundLevel):FSoundVolume::Usual;
}

int32 AMotelSound::VolumeLevel(const UObject* Context)
{
    const AMotelSound* Sound=SoundFor(Context);
    return Sound?FSoundVolume::Fix(Sound->Volume):FSoundVolume::Off;
}

float AMotelSound::Loudness(const UObject* Context)
{
    const AMotelSound* Sound=SoundFor(Context);
    return Sound && !Sound->Silent()?FSoundVolume::Scale(Sound->Volume):0.f;
}

FString AMotelSound::VolumeText(const UObject* Context)
{
    return FString::Printf(TEXT("Sound: %s"),FSoundVolume::Name(VolumeLevel(Context)));
}

int32 AMotelSound::Playing(const UObject* Context)
{
    const AMotelSound* Sound=SoundFor(Context);
    if(!Sound) return 0;
    int32 Many=Sound->Voices.Num();
    for(const FMotelVoice& Bed:Sound->Beds) Many+=Bed.Player!=nullptr;
    return Many;
}

FString AMotelSound::StepVolume(const UObject* Context)
{
    AMotelSound* Sound=SoundFor(Context);
    if(!Sound) return TEXT("Sound isn't available");
    Sound->Volume=FSoundVolume::Next(Sound->Volume);
    // Off stops everything now. Any other setting reaches new sounds at once and the loops as the game resumes.
    if(Sound->Silent()) Sound->Hush();
    // A line already being spoken carries on at the new level.
    else if(Sound->Talker.IsValid()) Sound->Talker->SetVolumeMultiplier(FVoiceBook::Gain*FSoundVolume::Scale(Sound->Volume));
    Play(Context,EMotelSound::Purchase);
    bool Kept=false;
    if(auto* Saved=Cast<UMotelSettings>(UGameplayStatics::CreateSaveGameObject(UMotelSettings::StaticClass())))
    {
        Saved->SoundLevel=Sound->Volume;
        Kept=UGameplayStatics::SaveGameToSlot(Saved,SettingsSlot(),0);
    }
    const FString Now=VolumeText(Context);
    return Kept?Now:Now+TEXT("  /  It couldn't be saved for next time");
}

void AMotelSound::Play(const UObject* Context,EMotelSound Sound,float Delay)
{
    if(AMotelSound* Player=SoundFor(Context)) Player->Ask(Sound,FVector::ZeroVector,false,Delay);
}

void AMotelSound::PlayAt(const AActor* Site,EMotelSound Sound,const FVector& Spot,float Delay)
{
    if(AMotelSound* Player=SoundFor(Site)) Player->Ask(Sound,Site->GetActorTransform().TransformPosition(Spot),true,Delay);
}

void AMotelSound::Walk(const AActor* Site,float Was,float Now,const FVector& Spot)
{
    if(FFootfall::Landed(Was,Now)) PlayAt(Site,EMotelSound::StepAway,Spot);
}

void AMotelSound::Ask(EMotelSound Sound,const FVector& Where,bool Placed,float Delay)
{
    const UWorld* World=GetWorld();
    if(Silent() || !World || FSoundBook::IsLoop(Sound)) return;
    // Setting up a loaded motel moves doors and guests about. That happens while paused or as the level starts.
    if(!FSoundBook::Cue(Sound).Screen && (World->IsPaused() || World->GetTimeSeconds()<.05)) return;
    // The phone and deliveries keep their own time, but the cinematic has the only sound while it plays.
    if(!FSoundBook::Cue(Sound).Screen && Motel.IsValid() && Motel->InOpening()) return;
    if(Delay>0) Queue.Add(FQueued{Sound,Where,Placed,Delay});
    else Start(Sound,Where,Placed);
}

const TArray<int16>& AMotelSound::Samples(EMotelSound Sound,int32 Take)
{
    TArray<int16>& Data=Made[int32(Sound)][FMath::Clamp(Take,0,FSoundBook::MostTakes-1)];
    if(Data.IsEmpty()) Data=FSoundBook::Pcm(Sound,Take);
    return Data;
}

USoundWaveProcedural* AMotelSound::NewWave()
{
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(FSoundBook::Rate,false);
    Wave->NumChannels=1;
    Wave->Duration=EndlessSeconds;
    Wave->bLooping=false;
    return Wave;
}

USoundAttenuation* AMotelSound::ReachOf(float Reach)
{
    const int32 Far=FMath::RoundToInt(Reach);
    if(const TObjectPtr<USoundAttenuation>* Found=Reaches.Find(Far)) return *Found;
    auto* Fall=NewObject<USoundAttenuation>(this);
    Fall->Attenuation.bAttenuate=true;
    Fall->Attenuation.bSpatialize=true;
    // Full loudness close by, then an even fall to nothing at the reach.
    const float Close=Reach*.12f;
    Fall->Attenuation.AttenuationShapeExtents=FVector(Close,0,0);
    Fall->Attenuation.FalloffDistance=Reach-Close;
    Reaches.Add(Far,Fall);
    return Fall;
}

void AMotelSound::Start(EMotelSound Sound,const FVector& Where,bool Placed)
{
    if(Voices.Num()>=MostVoices) return;
    const FSoundGate::FStart Go=Gate.Ask(Sound,FPlatformTime::Seconds());
    if(!Go.Go) return;
    const FSoundCue& Cue=FSoundBook::Cue(Sound);
    const TArray<int16>& Data=Samples(Sound,Go.Take);
    if(Data.IsEmpty()) return;
    FMotelVoice Voice;
    Voice.Wave=NewWave();
    Voice.Wave->QueueAudio(reinterpret_cast<const uint8*>(Data.GetData()),Data.Num()*int32(sizeof(int16)));
    const float Loud=FSoundBook::GainOf(Sound)*Go.Gain*FSoundVolume::Scale(Volume);
    if(Placed && Cue.Reach>0)
        Voice.Player=UGameplayStatics::SpawnSoundAtLocation(this,Voice.Wave,Where,FRotator::ZeroRotator,Loud,Go.Pitch,0.f,ReachOf(Cue.Reach),nullptr,true);
    else if(UAudioComponent* Flat=UGameplayStatics::CreateSound2D(this,Voice.Wave,Loud,Go.Pitch,0.f,nullptr,false,true))
    {
        // Only the screens' sounds go on while the game is paused.
        Flat->SetUISound(Cue.Screen);
        Flat->Play();
        Voice.Player=Flat;
    }
    // No sound card, or sound turned off for the whole engine: nothing to play it on.
    if(!Voice.Player) return;
    Voice.Screen=Cue.Screen;
    Voice.Left=float(Data.Num())/(FSoundBook::Rate*Go.Pitch)+.3f;
    Voices.Add(Voice);
}

void AMotelSound::Say(const AActor* Site,int32 Speaker,const FString& Text,const FVector& Spot)
{
    if(AMotelSound* Player=SoundFor(Site)) Player->Speak(Speaker,Text,Site->GetActorTransform().TransformPosition(Spot));
}

void AMotelSound::ForgetLine(const UObject* Context,bool Cut)
{
    AMotelSound* Player=SoundFor(Context);
    if(!Player) return;
    Player->Said.Empty();
    if(!Cut) return;
    if(Player->Talker.IsValid()) Player->Talker->Stop();
    Player->Lips.Reset();
}

void AMotelSound::FollowSpeaker(const AActor* Site,const FVector& Spot)
{
    const AMotelSound* Player=SoundFor(Site);
    if(Player && Player->Talker.IsValid()) Player->Talker->SetWorldLocation(Site->GetActorTransform().TransformPosition(Spot));
}

bool AMotelSound::Speaking(const UObject* Context,FMouthShape& Mouth)
{
    Mouth=FMouthShape{};
    const AMotelSound* Player=SoundFor(Context);
    if(!Player || Player->LipsAt*FFaceBook::PerSecond>=Player->Lips.Num()) return false;
    Mouth=FFaceBook::MouthAt(Player->Lips,Player->LipsAt);
    return true;
}

TArray<int16> AMotelSound::Recording(int32 Speaker,const FString& Text)
{
    const FString File=FVoiceBook::File(Speaker,Text);
    TArray<uint8> Bytes;
    if(File.IsEmpty() || !FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Voices")/File),FILEREAD_Silent)) return {};
    return FVoiceBook::Pcm(Bytes);
}

void AMotelSound::Speak(int32 Speaker,const FString& Text,const FVector& Where)
{
    const UWorld* World=GetWorld();
    if(Silent() || !World || World->IsPaused()) return;
    // Opening the desk again for the same guest doesn't make them repeat themselves.
    const FString Line=FVoiceBook::File(Speaker,Text);
    if(Line==Said) return;
    Said=Line;
    // Tick clears away a voice that was cut off once its time is up.
    if(Talker.IsValid()) Talker->Stop();
    Talker.Reset();
    Lips.Reset();
    const TArray<int16> Data=Recording(Speaker,Text);
    if(Data.IsEmpty()) return;
    FMotelVoice Voice;
    Voice.Wave=NewWave();
    Voice.Wave->QueueAudio(reinterpret_cast<const uint8*>(Data.GetData()),Data.Num()*int32(sizeof(int16)));
    Voice.Player=UGameplayStatics::SpawnSoundAtLocation(this,Voice.Wave,Where,FRotator::ZeroRotator,
        FVoiceBook::Gain*FSoundVolume::Scale(Volume),1.f,0.f,ReachOf(FVoiceBook::Reach),nullptr,true);
    if(!Voice.Player) return;
    Voice.Left=float(Data.Num())/FSoundBook::Rate+.3f;
    Talker=Voice.Player.Get();
    Lips=FFaceBook::Mouth(Data,FSoundBook::Rate);
    LipsAt=0;
    Voices.Add(Voice);
}

void AMotelSound::Hush()
{
    for(FMotelVoice& Voice:Voices) if(IsValid(Voice.Player)) Voice.Player->Stop();
    Voices.Reset();
    Lips.Reset();
    Queue.Reset();
    for(FMotelVoice& Bed:Beds)
    {
        if(IsValid(Bed.Player)) Bed.Player->Stop();
        Bed=FMotelVoice{};
    }
}

void AMotelSound::Tick(float Dt)
{
    Super::Tick(Dt);
    if(Silent()) return;
    const bool Paused=GetWorld()->IsPaused();
    for(int32 I=Voices.Num()-1;I>=0;--I)
    {
        FMotelVoice& Voice=Voices[I];
        // Everything but the screens stands still while the game is paused.
        if(!Paused || Voice.Screen) Voice.Left-=Dt;
        if(Voice.Left>0 && IsValid(Voice.Player)) continue;
        if(IsValid(Voice.Player)) Voice.Player->Stop();
        Voices.RemoveAt(I);
    }
    if(Paused) return;
    LipsAt+=Dt;
    for(int32 I=Queue.Num()-1;I>=0;--I)
    {
        Queue[I].Wait-=Dt;
        if(Queue[I].Wait>0) continue;
        const FQueued Due=Queue[I];
        Queue.RemoveAt(I);
        Start(Due.Sound,Due.Where,Due.Placed);
    }
    MakeNext();
    TickOwner(Dt);
}

// Makes one more sound's samples, so none has to be made at the moment it is needed.
void AMotelSound::MakeNext()
{
    // The background loops first: they are wanted from the start.
    for(int32 I=0;I<FSoundBook::Loops;++I)
    {
        if(!Made[FSoundBook::FirstLoop+I][0].IsEmpty()) continue;
        Samples(EMotelSound(FSoundBook::FirstLoop+I),0);
        return;
    }
    while(NextToMake<FSoundBook::Count*FSoundBook::MostTakes)
    {
        const EMotelSound Sound=EMotelSound(NextToMake/FSoundBook::MostTakes);
        const int32 Take=NextToMake%FSoundBook::MostTakes;
        ++NextToMake;
        if(Take>=FSoundBook::Cue(Sound).Takes || !Made[int32(Sound)][Take].IsEmpty()) continue;
        Samples(Sound,Take);
        return;
    }
}

// The owner's own footsteps, and how loud each loop is where they stand.
void AMotelSound::TickOwner(float Dt)
{
    if(!Motel.IsValid()) Motel=Cast<AMotelSite>(UGameplayStatics::GetActorOfClass(this,AMotelSite::StaticClass()));
    const APlayerController* PC=GetWorld()->GetFirstPlayerController();
    const APawn* Walker=PC?PC->GetPawn():nullptr;
    if(!Motel.IsValid() || !Walker) return;
    const FVector Here=Walker->GetActorLocation();
    const bool InRoom=Motel->InsideRoom(Here)!=INDEX_NONE;
    if(FeetKnown && Feet.Move(float(FVector::Dist2D(Here,FeetAt)))) Start(InRoom?EMotelSound::StepSoft:EMotelSound::Step,Here,false);
    FeetAt=Here;
    FeetKnown=true;
    const FVector Spot=Motel->GetActorTransform().InverseTransformPosition(Here);
    // The opening cinematic brings its own wind and road, so the beds fade away under it.
    const bool Film=Motel->InOpening();
    for(int32 I=0;I<FSoundBook::Loops;++I)
        TickBed(I,Film?0.f:FSoundBook::LoopLevel(EMotelSound(FSoundBook::FirstLoop+I),Spot,InRoom),Dt);
}

void AMotelSound::TickBed(int32 Which,float Want,float Dt)
{
    FMotelVoice& Bed=Beds[Which];
    const EMotelSound Sound=EMotelSound(FSoundBook::FirstLoop+Which);
    // Fades over a second or so, both as the game starts and as the owner walks in and out.
    Bed.Level=FMath::FInterpConstantTo(Bed.Level,Want,Dt,.8f);
    const float Loud=FMath::Max(BarelyThere,FSoundBook::GainOf(Sound)*Bed.Level*FSoundVolume::Scale(Volume));
    // Empty until MakeNext gets to it, a frame or so in.
    const TArray<int16>& Data=Made[int32(Sound)][0];
    const int32 Bytes=Data.Num()*int32(sizeof(int16));
    if(!Bytes) return;
    if(!IsValid(Bed.Player) || !Bed.Player->IsPlaying())
    {
        // Not started yet, or something stopped it. Try now and then, so a missing sound card costs nothing.
        const double Now=FPlatformTime::Seconds();
        if(Now<Bed.TryAt) return;
        Bed.TryAt=Now+5;
        if(IsValid(Bed.Player)) Bed.Player->Stop();
        Bed.Player=nullptr;
        Bed.Wave=NewWave();
        UAudioComponent* Loop=UGameplayStatics::CreateSound2D(this,Bed.Wave,Loud,1.f,0.f,nullptr,false,true);
        if(!Loop) { Bed.Wave=nullptr; return; }
        Loop->SetUISound(false);
        Bed.Wave->QueueAudio(reinterpret_cast<const uint8*>(Data.GetData()),Bytes);
        Loop->Play();
        Bed.Player=Loop;
        Bed.Set=Loud;
    }
    // Always at least one whole time round in hand.
    if(Bed.Wave && Bed.Wave->GetAvailableAudioByteCount()<Bytes)
        Bed.Wave->QueueAudio(reinterpret_cast<const uint8*>(Data.GetData()),Bytes);
    if(FMath::Abs(Bed.Set-Loud)>.0004f)
    {
        Bed.Set=Loud;
        Bed.Player->SetVolumeMultiplier(Loud);
    }
}
