// The opening cinematic's timing (OpeningPlan.h) and its sound (OpeningSound.h).
static void OpeningChecks()
{
    Section("Opening cinematic");
    using P = FOpeningPlan;
    bool InOrder = true;
    for (int32 I = 0; I < OpeningShot::Count; ++I) InOrder &= P::Start(I + 1) - P::Start(I) >= 1.3;
    CHECK(InOrder && P::Start(0) == 0 && P::Start(OpeningShot::Count) == P::Length, "Every shot lasts at least a second and a third and they fill the whole length");
    CHECK(P::Length <= 60, "The cinematic is a minute at most");

    // The pickup only ever rolls forward, never jumps, and stops before the driver gets out.
    bool Forward = true, Smooth = true;
    for (double T = .01; T < 16; T += .01)
    {
        Forward &= P::ToGo(T) <= P::ToGo(T - .01) + 1e-6;
        Smooth &= FVector::Dist(P::Truck(T).Spot, P::Truck(T - .01).Spot) < 25;
    }
    CHECK(Forward && Smooth, "The pickup drives in without jumping or rolling back");
    CHECK(P::ToGo(P::Stopped) == 0 && P::Truck(P::Stopped).Door == 0 && P::Truck(12).Door > 50 && P::Truck(14).Door == 0, "It stops, the door opens, and the door is shut again");

    // Within a shot, nobody and nothing teleports. The time-lapse is meant to.
    bool Steady = true, Held = true;
    const FVector Eye(-1110, -195, 161), Look(-1013, -171, 161);
    for (double T = .01; T < P::Length; T += .01)
    {
        const FOpeningPose A = P::Owner(T - .01), B = P::Owner(T);
        if (P::ShotAt(T) == P::ShotAt(T - .01) && P::ShotAt(T) >= OpeningShot::Boots && P::ShotAt(T) < OpeningShot::FixUp)
            Steady &= FVector::Dist({A.X, A.Y, A.Z}, {B.X, B.Y, B.Z}) < 5;
        if (P::ViewAt(T) == P::ViewAt(T - .01))
            Held &= FVector::Dist(P::Camera(T, Eye, Look, 90).Eye, P::Camera(T - .01, Eye, Look, 90).Eye) < 12;
    }
    CHECK(Steady, "The new owner never jumps during a shot");
    // The modelled owner's clips: always one that exists, never past its end, and one take from boots to walk.
    bool Known = true, OneTake = true;
    for (double T = 0; T < P::Length; T += .01)
    {
        const FOpeningAct Act = P::Act(T);
        const FString Clip(Act.Clip);
        const double Long = Clip == TEXT("A_Drive") ? 10.4 : Clip == TEXT("A_Arrive") ? 22.4 : Clip == TEXT("A_Hammer") || Clip == TEXT("A_Ladder") ? .434 :
            Clip == TEXT("A_Pull") || Clip == TEXT("A_Pry") ? .867 : Clip == TEXT("A_Cheer") ? 5.7 : -1.;
        Known &= Act.Time >= 0 && Act.Time <= Long;
        if (T >= P::Start(OpeningShot::Boots) && T < P::Start(OpeningShot::FixUp)) OneTake &= Clip == TEXT("A_Arrive") && FMath::Abs(Act.Time - T + P::Start(OpeningShot::Boots)) < 1e-6;
    }
    CHECK(Known && OneTake, "The modelled owner always has a clip to play, in step with the shots");
    CHECK(P::ViewAt(P::Length) == P::ViewAt(P::CheerAt) && P::TruckHere(P::Length) && P::OwnerHere(P::Start(OpeningShot::Title) + 1) && !P::OwnerHere(P::Length),
        "The title carries on without a cut, the pickup stays put, and the owner is gone before the camera reaches them");
    CHECK(Held, "The camera only jumps at a cut, and the title carries on from the time-lapse");

    const FOpeningCamera End = P::Camera(P::Length, Eye, Look, 90);
    CHECK(FVector::Dist(End.Eye, Eye) < .01 && FVector::Dist((End.Look - End.Eye).GetSafeNormal(), (Look - Eye).GetSafeNormal()) < .001 && End.Fov == 90,
        "The last shot ends exactly in the owner's own eyes");

    // Everything broken is fixed by the title, and the light is the game's own again.
    bool Fixed = true, Broken = true;
    for (int32 I = 0; I < OpeningWreck::Count; ++I)
    {
        Fixed &= P::Broken(I, P::Start(OpeningShot::Title)) == 0;
        Broken &= P::Broken(I, P::Start(OpeningShot::FixUp)) == 1;
    }
    CHECK(Fixed && Broken, "Every run-down piece is there until the time-lapse and gone by the title");
    const P::FSun Sun = P::Sun(P::Start(OpeningShot::Title), 6, 1.4);
    CHECK(FMath::Abs(Sun.Pitch + 360 - P::DayPitch) < .01 && FMath::Abs(Sun.Yaw - P::DayYaw) < .01 && FMath::Abs(Sun.Strength - 6) < .01 && FMath::Abs(Sun.Sky - 1.4) < .01,
        "The sun is back where the game keeps it before the title");
    CHECK(P::Fade(0) == 1 && P::Fade(3) == 0 && P::Bars(P::Length) == 0 && P::Title(P::Length) == 0, "It fades up from black and leaves a clear screen");

    const TArray<int16> Track = FOpeningSound::Make();
    int32 Peak = 0;
    for (const int16 V : Track) Peak = FMath::Max(Peak, FMath::Abs(int32(V)));
    CHECK(Track.Num() >= int32(P::Length * FOpeningSound::Rate) && Peak > 8000 && Peak < 32000, "The sound runs the whole length, is loud enough and never clips");
    CHECK(FMath::Abs(int32(Track[Track.Num() - 1])) < 50, "The sound ends in silence");
}
