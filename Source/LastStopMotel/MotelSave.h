#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MotelSave.generated.h"

// The save slot's contents. The motel itself is stored as checked text (see SaveState.h), so the
// rules for reading old or damaged saves live in one engine-free place that the logic tests cover.
UCLASS()
class UMotelSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 Version = 0;
    UPROPERTY() int32 Day = 0;
    UPROPERTY() FString Data;
};
