#include "Suites.h"
#include "MotelSite.h"
#include "MotelSound.h"
#include "SuiteData.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// The themed suites in the world: their scenery, the Suites sheet of the desk computer's Themes page and the
// centrepieces that play up now and then. The rules are in Suites.h and Themes.h, and the pieces in
// SuiteData.h (written by Tools/Art/room_themes.py).

static_assert(MotelSuites::Suites==Suite::Count,"Tools/Art/room_themes.py needs scenery for every suite in Suites.h");
static_assert(MotelSuites::Moods==FSuites::Moods,"Suites.h keeps one group for each mood in SuiteData.h");

namespace
{
    // A second click pays, but not one so quick that it was the same double click.
    constexpr double SuiteAskPause=.75;
}

// There is one of each suite, so each is built once, hidden, at Room 101's place. ShowSuites moves it to the
// room that has it. None of it has collision, except the panel that takes the aim while it plays up.
void AMotelSite::BuildSuites()
{
    using namespace MotelSuites;
    for(int32 S=0;S<Suite::Count;++S)
    {
        USceneComponent* Rig=Part(NewObject<USceneComponent>(this),{0,MotelPlan::RoomY(0),0});
        SuiteRigs[S]=Rig;
        for(int32 M=0;M<FSuites::Moods;++M) SuiteGroups[S*FSuites::Moods+M]=Part(NewObject<USceneComponent>(this),{0,0,0},Rig);
        // Signs and lamps say which mood they belong to with Only, and are always there without one.
        auto Group=[&](int32 Only)->USceneComponent* { return SuiteGroups[S*FSuites::Moods+(Only>0?Only:0)].Get(); };
        for(int32 K=PieceStart[S];K<PieceStart[S+1];++K)
        {
            const FPiece& P=Pieces[K];
            UStaticMesh* Shape=Cube.Get();
            if(P.Shape==ShapeTube) Shape=Tube.Get();
            else if(P.Shape==ShapeBall) Shape=Ball.Get();
            UStaticMeshComponent* C=Box(FVector(P.X,P.Y,P.Z),FVector(P.SizeX,P.SizeY,P.SizeZ),FString(P.Hex),NAME_None,Group(P.Parent),Shape,false);
            if(P.Pitch!=0.f || P.Yaw!=0.f || P.Roll!=0.f) C->SetRelativeRotation(FRotator(P.Pitch,P.Yaw,P.Roll));
            C->SetCastShadow(P.Shadow);
        }
        for(int32 K=SignStart[S];K<SignStart[S+1];++K)
        {
            const FSign& L=Signs[K];
            Label(FString(L.Text),FVector(L.X,L.Y,L.Z),L.Height,FString(L.Hex),L.Yaw,Group(L.Only));
        }
        for(int32 K=LampStart[S];K<LampStart[S+1];++K)
        {
            const FLamp& L=Lamps[K];
            UPointLightComponent* Wash=NewObject<UPointLightComponent>(this);
            Wash->SetCastShadows(false);
            Wash->SetLightColor(FColor(L.R,L.G,L.B));
            Wash->SetIntensity(L.Strength);
            Wash->SetAttenuationRadius(L.Radius);
            Part(Wash,FVector(L.X,L.Y,L.Z),Group(L.Only));
        }
        // The centrepiece stands on the luggage rack. This hidden panel only answers the aim dot, and only
        // while there is something to put right, so it never gets in the way of the cleaning.
        UStaticMeshComponent* Panel=Box({215,430,90},{60,34,90},"164850",FName(*FString::Printf(TEXT("Suite%d"),S)),Rig);
        Panel->SetCastShadow(false);
        Panel->SetCollisionResponseToAllChannels(ECR_Ignore);
        Panel->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        SuitePanels[S]=Panel;
    }
    ShowSuites();
}

void AMotelSite::ShowSuites()
{
    for(int32 S=0;S<Suite::Count;++S)
    {
        USceneComponent* Rig=SuiteRigs[S].Get();
        if(!Rig) continue;
        const int32 In=Themes.RoomOf(S);
        const bool Odd=Themes.PlayingUp(S);
        if(In!=INDEX_NONE) Rig->SetRelativeLocation(FVector(0,MotelPlan::RoomY(In),0));
        for(int32 M=0;M<FSuites::Moods;++M)
            SuiteGroups[S*FSuites::Moods+M]->SetVisibility(In!=INDEX_NONE && (M==MotelSuites::Always || (M==MotelSuites::Acting)==Odd),true);
        SuitePanels[S]->SetVisibility(false);
        SuitePanels[S]->SetCollisionEnabled(Odd?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    }
}

// The Suites sheet: its tab, and one button a suite. The first click says what it costs and what goes with it,
// and a second one a moment later pays.
void AMotelSite::SuiteClick(int32 Button)
{
    auto& Page=Supplier;
    if(Button==FSupplier::SuitesTab)
    {
        Page.SuitesPage=!Page.SuitesPage;
        Page.SuiteAsked=INDEX_NONE;
        Page.Note.Empty();
        return;
    }
    const int32 S=Button-FSupplier::FirstSuite, In=Page.ThemeRoom;
    if(S<0 || S>=Suite::Count || !Register.IsOpen(In)) return;
    const ESuiteSale Can=Themes.CheckSuite(In,S,Register);
    if(Can!=ESuiteSale::Done)
    {
        Page.SuiteAsked=INDEX_NONE;
        Page.Note=Themes.SuiteRefusal(Can,In,S,Register);
        return;
    }
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
    if(Page.SuiteAsked!=S)
    {
        Page.SuiteAsked=S;
        SuiteAskFrom=Now+SuiteAskPause;
        Page.Note=Themes.SuiteAsk(In,S);
        return;
    }
    if(Now<SuiteAskFrom) return;
    const int32 Cost=Themes.SuiteCost(S);
    Page.SuiteAsked=INDEX_NONE;
    if(Themes.BuySuite(In,S,Register)!=ESuiteSale::Done) return;
    ShowThemes();
    Page.Note=Themes.SuiteDone(S,Cost,Register);
    // A suite is part of the road to five stars.
    NoteFame();
}

FString AMotelSite::SuitePrompt(int32 S) const
{
    if(!Themes.PlayingUp(S) || Rooms[Themes.RoomOf(S)].State()==ERoomState::Occupied) return {};
    return FString(FSuites::Plan(S).Verb);
}

FString AMotelSite::SettleSuite(int32 S,FVector Visitor)
{
    if(!Themes.PlayingUp(S)) return {};
    const int32 In=Themes.RoomOf(S);
    if(Rooms[In].State()==ERoomState::Occupied) return TEXT("Occupied  /  Do not disturb");
    if(InsideRoom(Visitor)!=In) return TEXT("Step inside the room first");
    Themes.Settle(S);
    AMotelSound::Play(this,EMotelSound::ChoreDone);
    ShowSuites();
    return FString(FSuites::Plan(S).Fixed);
}

FString AMotelSite::SuiteLine() const
{
    const int32 S=Themes.ToSettle(Register);
    if(S==Suite::None) return {};
    return FString::Printf(TEXT("%s  /  Room %d"),FSuites::Plan(S).Verb,101+Themes.RoomOf(S));
}

int32 AMotelSite::StageSuite(int32 S)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")) || S<0 || S>=Suite::Count || Themes.Built(S)) return INDEX_NONE;
    for(int32 I=0;I<Register.Rooms();++I)
    {
        if(Register.Stays[I].Visitor!=INDEX_NONE || Themes.SuiteIn(I)!=Suite::None) continue;
        Themes.Rooms[I]=RoomTheme::FirstSuite+S;
        Themes.Quirks|=uint8(1<<S);
        Themes.Tell(Register);
        ShowThemes();
        return I;
    }
    return INDEX_NONE;
}
