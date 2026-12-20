#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"

// Milestone 6: the first employee. One housekeeper who takes dirty rooms from a small queue,
// cleans them with stock from the lobby shelf and leaves repairs to the owner.
enum class EStaffState : uint8 { Off, Idle, Blocked, ToRoom, Cleaning, Returning };

struct FHousekeeper
{
    // Paid each night she is on staff, shown on the help-wanted board before hiring.
    static constexpr int32 Wage = 35;
    static constexpr float Speed = 300.f;
    static const TCHAR* Name() { return TEXT("Dot"); }

    bool Hired = false;
    EStaffState State = EStaffState::Off;
    int32 Room = INDEX_NONE;
    float Timer = 0.f;
    int32 RoomsDone = 0;
    // What stops her, such as an empty shelf, so she never fails silently.
    FString Blocker;
    // The outcome of her last room, shown for a few seconds after she leaves it.
    FString Note;
    double NoteUntil = 0.0;
    // A dirty room she is leaving alone because the owner is cleaning it.
    int32 Yielded = INDEX_NONE;

    // Seconds inside a room: a short look round plus a few seconds per chore still to do.
    static float CleanTime(const FRoomTurnover& Room)
    {
        float Seconds = 4.f;
        for (uint8 Task : {Chore::Trash, Chore::Bed, Chore::Sink, Chore::Towels}) Seconds += Room.Needs(Task) ? 3.f : 0.f;
        return Seconds;
    }
    TArray<FVector> Route;
    float Pace = 0.f;
    // Letting her go takes a second press within a few seconds, so a stray click never fires her.
    double ConfirmUntil = 0.0;
    // A door she has to shut once the owner steps out of the doorway.
    int32 PendingShut = INDEX_NONE;

    bool Busy() const { return State == EStaffState::ToRoom || State == EStaffState::Cleaning; }

    // Products a turnover uses, in shelf order: sheets for the bed, cleaner for the vanity, towels.
    static uint8 ChoreFor(int32 Item) { return Item == 0 ? Chore::Bed : Item == 1 ? Chore::Sink : Chore::Towels; }
    // The first product this room still needs that the shelf and its cartons have run out of.
    static int32 MissingFor(const FRoomTurnover& Room, const FSupplyStock& Stock)
    {
        for (int32 I = 0; I < 3; ++I)
            if (Room.Needs(ChoreFor(I)) && !Stock.Rack[I] && !Stock.Cases[I]) return I;
        return INDEX_NONE;
    }
};
