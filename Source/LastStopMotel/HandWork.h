#pragma once
#include "CoreMinimal.h"

// Partial work belongs to the room. Leaving a close-up only puts the tool away.
struct FWorkProgress
{
    TSet<int32> Wiped;
    uint8 Collected=0;
    uint8 Placed=0;
    float Strip=0;
    float Spread=0;
    float Lift=0;
};

struct FHandGuide
{
    FVector2D From,To;
    FString Label;
    float Radius;
    int32 Item;
};

// Coordinates are relative to the centre of a 1280 x 720 reference view.
// The camera and HUD use the same focal length, even on ultrawide displays.
struct FHandWork
{
    int32 Room=INDEX_NONE;
    // A Chore value. Chore::Bulb needs more than eight bits.
    uint16 Task=0;
    // With Task Chore::Finds: the hall of fame beside the lost and found case, which only has a list to read.
    bool Fame=false;
    // The same for the night log on the front desk (NightDesk.h).
    bool NightLog=false;
    FVector Eye=FVector::ZeroVector;
    FRotator Aim=FRotator::ZeroRotator;
    float Focal=600;
    FVector2D Cursor=FVector2D::ZeroVector;
    bool Holding=false;
    bool Dragged=false;
    bool Near(FVector2D Point,double HalfWidth,double HalfHeight) const
    {
        return FMath::Abs(Cursor.X-Point.X)<=HalfWidth && FMath::Abs(Cursor.Y-Point.Y)<=HalfHeight;
    }
    bool OverFill() const { return Near({448,200},134,27); }
    bool OverBin() const { return Near({0,-65},112,144); }
    float Flight[2]={1,1};
    FVector TossFrom[2]={FVector::ZeroVector,FVector::ZeroVector};
    int32 Grab=INDEX_NONE;
    FVector2D Down=FVector2D::ZeroVector;
    float StartAmount=0;
    int32 Spots=0;
    FString Title;
    FString Hint;
    FString Meter;
    float Fraction=0;
    TArray<FHandGuide> Guides;
    TArray<FVector2D> LastMarks;
    void Frame(FVector Position,FVector Target,float Pixels)
    {
        Eye=Position;
        Aim=(Target-Eye).Rotation();
        Focal=Pixels;
    }
    FVector2D Project(FVector P) const
    {
        const FVector V=Aim.UnrotateVector(P-Eye);
        return FVector2D(V.Y,-V.Z)*(Focal/FMath::Max(V.X,1.));
    }
    FVector Ray(FVector2D At) const
    {
        return Aim.RotateVector(FVector(1.,At.X/Focal,-At.Y/Focal));
    }
    FVector AtDepth(FVector2D At,FVector Centre) const
    {
        return Eye+Ray(At)*Aim.UnrotateVector(Centre-Eye).X;
    }
};

