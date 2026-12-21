#include "Growth.h"
#include "MotelSite.h"
#include "MotelSound.h"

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
    // A level that lets the owner buy something new out on the property says so, briefly.
    FString New;
    auto Add=[&New](const TCHAR* Thing) { New+=(New.IsEmpty()?TEXT(""):TEXT(" and "))+FString(Thing); };
    if(Was<MotelPlan::WingLevel && Level>=MotelPlan::WingLevel && !Register.Wing) Add(TEXT("the closed wing"));
    if(Was<FSiteWorks::Plan(SiteWork::Lot).Level && Level>=FSiteWorks::Plan(SiteWork::Lot).Level && !Register.HasWork(SiteWork::Lot)) Add(TEXT("a repaved lot"));
    if(Was<FSiteWorks::Plan(SiteWork::Sign).Level && Level>=FSiteWorks::Plan(SiteWork::Sign).Level && !Register.HasWork(SiteWork::Sign)) Add(TEXT("a neon sign"));
    if(Was<FSiteWorks::Plan(SiteWork::Donut).Level && Level>=FSiteWorks::Plan(SiteWork::Donut).Level && !Register.HasWork(SiteWork::Donut)) Add(TEXT("a giant donut"));
    // Kept to one line: the title gives way to what there is to buy.
    if(!New.IsEmpty()) LevelNews=FString::Printf(TEXT("Level %d  /  %s now stop by  /  New to buy: %s"),Level,FMotelGrowth::Brings(Level),*New);
}

FString AMotelSite::TakeLevelNews()
{
    FString News=LevelNews;
    LevelNews.Empty();
    if(!News.IsEmpty()) AMotelSound::Play(this,EMotelSound::LevelUp);
    return News;
}

FString AMotelSite::LevelStatus() const
{
    const int32 Level=Register.Level(), Left=FMotelGrowth::ToNext(Register.LifetimeStars());
    // Kept short: the Tab panel has one narrow line for it.
    if(!Left) return FString::Printf(TEXT("Level %d  /  %s"),Level,FMotelGrowth::Title(Level));
    return FString::Printf(TEXT("Level %d  /  %d more review %s to level %d"),Level,Left,Left==1?TEXT("star"):TEXT("stars"),Level+1);
}
