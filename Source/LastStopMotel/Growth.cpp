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
    TArray<FString> Things;
    auto Add=[&Things](const TCHAR* Thing) { Things.Add(FString(Thing)); };
    if(Was<FBreakfast::GateLevel && Level>=FBreakfast::GateLevel && !Kitchen.Owned) Add(TEXT("a breakfast counter"));
    if(Was<MotelPlan::WingLevel && Level>=MotelPlan::WingLevel && !Register.Wing) Add(TEXT("the closed wing"));
    if(Was<FSiteWorks::Plan(SiteWork::Lot).Level && Level>=FSiteWorks::Plan(SiteWork::Lot).Level && !Register.HasWork(SiteWork::Lot)) Add(TEXT("a repaved lot"));
    if(Was<FSiteWorks::Plan(SiteWork::Sign).Level && Level>=FSiteWorks::Plan(SiteWork::Sign).Level && !Register.HasWork(SiteWork::Sign)) Add(TEXT("a neon sign"));
    if(Was<FSiteWorks::Plan(SiteWork::Donut).Level && Level>=FSiteWorks::Plan(SiteWork::Donut).Level && !Register.HasWork(SiteWork::Donut)) Add(TEXT("a giant donut"));
    if(Was<FSwimPool::Plan(0).Level && Level>=FSwimPool::Plan(0).Level && !SwimPool.Built && !SwimPool.Working()) Add(TEXT("a swimming pool"));
    // The suites are sold on the desk computer, not out on the property, but they are the biggest thing in there.
    int32 Grand=0;
    for(int32 S=0;S<Suite::Count;++S) Grand+=Was<FSuites::Plan(S).Level && Level>=FSuites::Plan(S).Level && !Themes.Built(S);
    if(Grand) Add(Grand==1?TEXT("a themed suite"):TEXT("themed suites"));
    // "a", "a and b" or "a, b and c".
    FString New;
    for(int32 I=0;I<Things.Num();++I)
    {
        if(I) New+=I==Things.Num()-1?TEXT(" and "):TEXT(", ");
        New+=Things[I];
    }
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
