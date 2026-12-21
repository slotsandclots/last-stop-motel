#pragma once
#include "CoreMinimal.h"
#include "Reception.h"
#include "Vip.h"

// The guest hall of fame: signed photos on the lobby wall beside the lost and found case. Every VIP who
// checks out with their wish granted (Vip.h) leaves one, the first time only; the rest are empty outlines.
// Guests are impressed by the wall, so each photo adds FReception::PhotoBudget to what everyone hopes to pay.
// This header holds only the rules and the sign-off lines; HallOfFame.cpp hangs the frames.
struct FHallOfFame
{
    static constexpr int32 Count = FVips::Count;
    // The day each VIP signed their photo, or 0 while the frame is empty.
    int32 Signed[Count] = {};

    bool Hung(int32 V) const { return V >= 0 && V < Count && Signed[V] > 0; }
    int32 Photos() const
    {
        int32 N = 0;
        for (int32 V = 0; V < Count; ++V) N += Hung(V);
        return N;
    }
    // Hangs a VIP's photo. False when there is no such VIP or theirs is already up.
    bool Hang(int32 V, int32 Day, FReception& Desk)
    {
        if (V < 0 || V >= Count || Hung(V)) return false;
        Signed[V] = FMath::Max(1, Day);
        Desk.Photos = Photos();
        return true;
    }
    // What they wrote on it.
    static const TCHAR* SignOff(int32 V)
    {
        static const TCHAR* const Lines[Count] = {
            TEXT("To the only motel that ever got me up. Rusty"),
            TEXT("Good beds. Your lobby could use a pie. Marge"),
            TEXT("(A paw print, and a small mustard stain.)"),
            TEXT("Track two is about you. All four Saints"),
            TEXT("Like, subscribe, and bring your own flamingo. Pip"),
            TEXT("No ghosts found. We'll keep looking. The crew"),
            TEXT("I was never here. Warmly, Norman"),
        };
        return Lines[FMath::Clamp(V, 0, Count - 1)];
    }
    // The notice when a photo goes up.
    static FString News(int32 V)
    {
        return FString::Printf(TEXT("%s left a signed photo for the wall. Guests will pay $%d more."), FVips::Name(V), FReception::PhotoBudget);
    }
    // What an empty frame is waiting for, without saying who.
    static FString Missing(int32 V)
    {
        const int32 Tier = FVips::Card(V).Tier, Stars = FVips::TierRating(Tier);
        return FString::Printf(TEXT("Someone who comes at %d.%d stars and motel level %d. Grant their wish."), Stars / 10, Stars % 10, FVips::TierLevel(Tier));
    }
    FString Summary() const
    {
        const int32 N = Photos();
        return !N ? FString(TEXT("Grant a VIP's wish and they leave a signed photo.")) :
            FString::Printf(TEXT("%s  /  Every guest hopes to pay $%d more."), N == Count ? TEXT("The wall is full!") : TEXT("Guests love the wall"), N * FReception::PhotoBudget);
    }

    // Saving. TSave is FSaveText (SaveState.h); a template so this header doesn't need that one.
    template <typename TSave>
    void Write(TSave& S) const
    {
        for (int32 V = 0; V < Count; ++V) S.Set(FString::Printf(TEXT("fame.%d.day"), V), Signed[V]);
    }
    // Desk and Vips must already be loaded. Only a VIP who left happy can have a photo up, and one who did
    // before the motel had this wall is given theirs, dated as closely as the save can tell.
    template <typename TSave>
    void Read(const TSave& S, FReception& Desk, const FVips& Vips)
    {
        *this = FHallOfFame{};
        for (int32 V = 0; V < Count; ++V)
        {
            const FVipMemory& M = Vips.Memory[V];
            if (M.Kept) Signed[V] = S.Get(FString::Printf(TEXT("fame.%d.day"), V), M.Due - FVips::HappyGap + 1, 1, Desk.Day);
        }
        Desk.Photos = Photos();
    }
};
