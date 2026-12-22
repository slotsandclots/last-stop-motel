#include "NightDesk.h"
#include "MotelSite.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// The night desk (NightDesk.h): the log on the staff side of the front desk, what the night auditor leaves about the
// place, and the thermos for a full log. The auditor comes on after the owner has gone to bed and is home before the
// summary is read, so nobody ever sees them: a lit lamp, a warm mug and a jacket on the stool say someone was up.
namespace
{
    // The top of the front desk.
    constexpr double NightTop=107.5;
    const FVector BookSpot(262,-425,NightTop);
    const FVector MugSpot(268,-390,NightTop);
    const FVector LampSpot(266,-466,NightTop);
    const FVector ThermosSpot(225,-462,NightTop);
    // The seat of the stool behind the desk.
    const FVector JacketSpot(450,-210,69.5);
}

void AMotelSite::BuildNightDesk()
{
    auto Piece=[&](USceneComponent* Group,FVector P,FVector D,const TCHAR* Tint,UStaticMesh* Shape=nullptr)
    {
        return Box(P,D,Tint,NAME_None,Group,Shape,false);
    };
    UStaticMesh* Round=Tube.Get();
    UStaticMesh* Soft=Ball.Get();
    const FName Tag(TEXT("NightLog"));

    // A navy ledger, closed, its spine to the reader's left, with a ribbon and a paper label.
    NightBook=Part(NewObject<USceneComponent>(this),BookSpot);
    NightBook->SetRelativeRotation(FRotator(0,7,0));
    NightBookAim[0]=Box({0,0,2.3},{17,23.4,2.8},TEXT("F4E9D2"),Tag,NightBook);
    NightBookAim[1]=Box({0,0,4.2},{18,25,1},TEXT("2B3350"),Tag,NightBook);
    Piece(NightBook,{0,0,.5},{18,25,1},TEXT("2B3350"));
    Piece(NightBook,{0,12.3,2.3},{18,.9,4.6},TEXT("232A42"));
    Piece(NightBook,{10,3,2.4},{4,1.4,.3},TEXT("B93F29"));
    Piece(NightBook,{2,0,4.8},{7,18,.3},TEXT("F4E9D2"));
    Piece(NightBook,{-5,0,4.8},{4.4,4.4,.3},TEXT("D9A13B"),Round);
    Label(TEXT("NIGHT LOG"),{2,0,5.1},2.8f,TEXT("2B3350"),0,NightBook)->SetRelativeRotation(FRotator(90,0,0));

    // The mug on its coaster, a green reading lamp, and the jacket dropped over the stool with its sleeves hanging.
    NightKit=Part(NewObject<USceneComponent>(this),MugSpot);
    Piece(NightKit,{0,0,.3},{11,11,.6},TEXT("8F4A2E"),Round);
    Piece(NightKit,{0,0,5.2},{8.4,8.4,9.2},TEXT("B93F29"),Round);
    Piece(NightKit,{0,0,9.8},{7.2,7.2,.4},TEXT("3A231A"),Round);
    for(double Z:{3.2,7.4}) Piece(NightKit,{0,5.2,Z},{1.3,3.2,1.3},TEXT("B93F29"));
    Piece(NightKit,{0,6.6,5.3},{1.3,1.3,5.5},TEXT("B93F29"));
    const FVector Lamp=LampSpot-MugSpot;
    Piece(NightKit,Lamp+FVector(0,0,1),{15,15,2},TEXT("B8863B"),Round);
    Piece(NightKit,Lamp+FVector(0,0,12.5),{1.8,1.8,22},TEXT("B8863B"),Round);
    Piece(NightKit,Lamp+FVector(0,0,26),{26,15,11},TEXT("2F6B4F"),Soft);
    Piece(NightKit,Lamp+FVector(0,0,21.6),{12,7,4},TEXT("FFE9A8"),Soft);
    Piece(NightKit,Lamp+FVector(6,0,17.5),{.5,.5,7},TEXT("D9A13B"),Round);
    const FVector Coat=JacketSpot-MugSpot;
    Piece(NightKit,Coat+FVector(0,0,3),{39,35,9},TEXT("3D4A66"),Soft);
    Piece(NightKit,Coat+FVector(9,0,6.6),{12,24,5},TEXT("2F3950"),Soft);
    for(double Side:{-1.,1.})
    {
        Piece(NightKit,Coat+FVector(-18.5,9*Side,-9),{9,10,32},TEXT("3D4A66"),Soft);
        Piece(NightKit,Coat+FVector(-18.5,9*Side,-23),{8.4,9.2,4},TEXT("2F3950"),Soft);
    }
    NightGlow=Glow(LampSpot+FVector(4,0,17),70,95,FColor(255,226,170));

    // A gold thermos on a wooden block, for whoever fills the log.
    NightThermos=Part(NewObject<USceneComponent>(this),ThermosSpot);
    Piece(NightThermos,{0,0,2},{13,13,4},TEXT("5A3426"));
    Piece(NightThermos,{-6.6,0,2},{.4,11,2.8},TEXT("F5D27A"));
    Label(TEXT("NIGHT OWL"),{-7,0,2},1.7f,TEXT("5A3426"),180,NightThermos);
    Piece(NightThermos,{0,0,12.5},{8,8,17},TEXT("E0AE3B"),Round);
    Piece(NightThermos,{0,0,21},{8,8,5},TEXT("E0AE3B"),Soft);
    Piece(NightThermos,{0,0,24.6},{6.2,6.2,5.6},TEXT("F5D27A"),Round);
    for(double Z:{6.2,18.4}) Piece(NightThermos,{0,0,Z},{8.4,8.4,1.4},TEXT("B8863B"),Round);
    for(double Z:{9.6,15.8}) Piece(NightThermos,{0,5.2,Z},{1.4,3.4,1.4},TEXT("B8863B"));
    Piece(NightThermos,{0,6.8,12.7},{1.4,1.4,7.6},TEXT("B8863B"));
    ShowNightDesk();
}

void AMotelSite::ShowNightDesk()
{
    if(!NightBook) return;
    const bool Kept=LateDesk.Started(Register), Auditor=Register.Employs(Crew::Auditor);
    NightBook->SetVisibility(Kept,true);
    for(UStaticMeshComponent* Aim:NightBookAim)
        if(Aim) Aim->SetCollisionEnabled(Kept?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    if(NightKit) NightKit->SetVisibility(Auditor,true);
    if(NightGlow) NightGlow->SetVisibility(Auditor);
    if(NightThermos) NightThermos->SetVisibility(LateDesk.Complete(),true);
}

bool AMotelSite::OddNight() const
{
    return LateDesk.Coming(Register,Register.Day,Events.Today(Register),Events.Booked() && Events.Date==Register.Day+1);
}

bool AMotelSite::HoldsRoom() const
{
    return LateDesk.Hold && !LateDesk.Complete() && Register.Employs(Crew::Auditor) && OddNight();
}

FString AMotelSite::NightEve() const
{
    if(!Register.Employs(Crew::Auditor) || !OddNight()) return {};
    bool Ready=false;
    for(int32 I=0;I<Register.Rooms();++I) Ready|=Rooms[I].Available();
    return FNightDesk::Eve(Register.Staying(),Ready);
}

// Runs as a night closes, after the morning's regulars, VIPs and events are known and before the game is saved.
void AMotelSite::SettleNight()
{
    int32 Units[FSupplier::Products];
    for(int32 I=0;I<FSupplier::Products;++I) Units[I]=Bag.Item(I)+Store.Rack[I]+Store.Cases[I]+BoxesOf(I)*FSupplyStock::Limit;
    const int32 Closed=Register.Day-1;
    const FNightView View{Register,Rooms,Regulars,Themes,Vending,Units,Events.Last.Day==Closed,Events.Today(Register)};
    if(LateDesk.Close(View))
    {
        if(const int32 Where=LateDesk.Last.Room; LateDesk.Last.End==ENightEnd::LetIn && Register.IsOpen(Where))
        {
            Partial[Where]=FWorkProgress{};
            Fixtures[Where].Lamp->SetVisibility(false);
            SetShade(Fixtures[Where],TEXT("BBBBA4"));
            ShowBulb(Where);
            Doors[Where].Open=false;
            Refresh(Where);
            SetActorTickEnabled(true);
        }
        // The line at the top of the summary is about the till on a night it ran short, so this one waits its turn.
        if(Register.WalkedOut || Register.OwedPower || Register.OwedWages || (Register.CarriedDay==Closed && Register.Carried))
            Regulars.News.Add(LateDesk.Summary(Closed));
        if(const FString Entry=LateDesk.News(); !Entry.IsEmpty()) Regulars.News.Add(Entry);
    }
    if(Register.Employs(Crew::Auditor) && OddNight()) Regulars.News.Add(FString(FNightDesk::Feeling()));
    ShowNightDesk();
}

void AMotelSite::OpenNightLog()
{
    // The same kind of page as the hall of fame, with nothing to click.
    Hands=FHandWork{};
    Hands.Room=0;
    Hands.Task=Chore::Finds;
    Hands.NightLog=true;
    Hands.Frame(BookSpot+FVector(62,0,52),BookSpot,700);
}

FString AMotelSite::NightLogPrompt() const
{
    return FString::Printf(TEXT("Read the night log  /  %d of %d"),LateDesk.Entries(),FNightDesk::Count);
}

FString AMotelSite::AuditorStatus() const
{
    return LateDesk.Status(Register,OddNight());
}

void AMotelSite::AuditorClick(int32 Button)
{
    auto& S=Supplier;
    if(Button==FSupplier::AuditorHold)
    {
        LateDesk.Hold=!LateDesk.Hold;
        S.Note=LateDesk.Hold?TEXT("The clerk keeps one clean room back on nights the auditor has a feeling about."):
            TEXT("The clerk sells every clean room. Keep one yourself if you want a late guest.");
        return;
    }
    if(Register.Employs(Crew::Auditor))
    {
        Register.Dismiss(Crew::Auditor);
        ShowNightDesk();
        S.Note=(Register.Worked>>Crew::Auditor)&1?FString::Printf(TEXT("The night auditor won't be in. Today's $%d is still paid tonight."),FNightDesk::Wage):
            FString(TEXT("The night auditor won't be in."));
        return;
    }
    if(!CanHireAuditor())
    {
        S.Note=FString::Printf(TEXT("Hire a %s first. The small hours are the last job to hand over."),FNightDesk::AfterText());
        return;
    }
    const int32 Back=Register.AuditorBackPay;
    if(!Register.Employ(Crew::Auditor))
    {
        S.Note=Back?FString::Printf(TEXT("Not enough cash. They're owed $%d back pay first, then today's $%d. You can spend $%d.%s"),
                Back,FNightDesk::Wage,Register.ProjectBudget(),*Register.ReserveWhy()):
            FString::Printf(TEXT("Not enough cash. Today's $%d wage is kept in the till, and you can spend $%d."),
                FNightDesk::Wage,Register.Spendable());
        return;
    }
    ShowNightDesk();
    S.Note=Back?FString::Printf(TEXT("Hired, with $%d back pay settled. $%d is paid each time you end the night."),Back,FNightDesk::Wage):
        FString::Printf(TEXT("Hired. $%d is paid each time you end the night. Their first shift is tonight."),FNightDesk::Wage);
}

// For the scripted playtest: the auditor on the books and a log with every kind of page in it, for nothing. Full fills it.
bool AMotelSite::StageNight(bool Full)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")) || Register.Day<2) return false;
    Register.OnBooks|=uint8(1<<Crew::Auditor);
    Register.Worked|=uint8(1<<Crew::Auditor);
    Register.Payroll=FReception::Wages(Register.OnBooks);
    Register.WagesDue=FReception::Wages(Register.Worked);
    LateDesk=FNightDesk{};
    for(int32 W=0;W<FNightDesk::Count;++W)
        if(Full || W%3!=2)
        {
            LateDesk.Since[W]=1;
            LateDesk.Visits[W]=1+W%2;
        }
    LateDesk.DroveOn=3;
    LateDesk.Settled=Register.Day-1;
    LateDesk.Last=FNightVisit{Register.Day-1,7,ENightEnd::LetIn,2,FNightDesk::NightRate,INDEX_NONE,true,true,false};
    ShowNightDesk();
    return true;
}
