#include "MotelSite.h"

// Motel levels (Growth.h): tells the owner once when the motel reaches a new level and who it brings.
void AMotelSite::NoteLevel()
{
    const int32 Level=Register.Level();
    if(Level<=KnownLevel)
    {
        KnownLevel=Level;
        return;
    }
    const int32 Was=KnownLevel;
    KnownLevel=Level;
    LevelNews=FString::Printf(TEXT("Level %d: %s  /  %s now stop by"),Level,FMotelGrowth::Title(Level),FMotelGrowth::Brings(Level));
    // The level that lets the owner open the closed wing says so.
    if(Was<MotelPlan::WingLevel && Level>=MotelPlan::WingLevel && !Register.Wing) LevelNews+=TEXT("  /  The closed wing can open");
}

FString AMotelSite::TakeLevelNews()
{
    FString News=LevelNews;
    LevelNews.Empty();
    return News;
}

FString AMotelSite::LevelStatus() const
{
    const int32 Level=Register.Level(), Left=FMotelGrowth::ToNext(Register.LifetimeStars());
    // Kept short: the Tab panel has one narrow line for it.
    if(!Left) return FString::Printf(TEXT("Level %d  /  %s"),Level,FMotelGrowth::Title(Level));
    return FString::Printf(TEXT("Level %d  /  %d more review %s to level %d"),Level,Left,Left==1?TEXT("star"):TEXT("stars"),Level+1);
}
