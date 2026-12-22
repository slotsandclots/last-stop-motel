#include "GoldStars.h"
#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Gold star rooms (GoldStars.h) in the world: the star beside each finished room's door, the Gold stars sheet of the
// desk computer's Rooms page, and the scripted playtest's picture of the road to five stars (RoadToFive.h).

namespace
{
    // A second click pays, but not one so quick that it was the same double click.
    constexpr double StarAskPause=.75;
}

// One star for each room, hidden until it is paid for. It hangs over the DELUXE and theme plaques, on the walkway
// side of the wall, and nothing in it is solid.
void AMotelSite::BuildGoldStars()
{
    for(int32 I=0;I<MotelPlan::MaxRooms;++I)
    {
        USceneComponent* G=Part(NewObject<USceneComponent>(this),{0,MotelPlan::RoomY(I),0});
        GoldRigs[I]=G;
        Box({-12,17,198},{2,20,20},TEXT("FFC93C"),NAME_None,G,nullptr,false);
        Box({-12,17,198},{3,20,20},TEXT("FFC93C"),NAME_None,G,nullptr,false)->SetRelativeRotation(FRotator(0,0,45));
        Box({-13.5,17,198},{2,9,9},TEXT("FFF0B8"),NAME_None,G,Ball,false);
        G->SetVisibility(false,true);
    }
}

void AMotelSite::ShowGoldStars()
{
    for(int32 I=0;I<MotelPlan::MaxRooms;++I)
        if(GoldRigs[I]) GoldRigs[I]->SetVisibility(GoldRooms.In(I),true);
}

// The Gold stars sheet: its tab, and one button a room. The first click says what it costs, and a second one a
// moment later pays.
void AMotelSite::StarClick(int32 Button)
{
    auto& Page=Supplier;
    if(Button==FSupplier::StarsTab)
    {
        Page.StarsPage=!Page.StarsPage;
        Page.StarAsked=INDEX_NONE;
        Page.Note.Empty();
        return;
    }
    const int32 In=Button-FSupplier::FirstStar;
    if(In<0 || In>=FReception::MaxRooms) return;
    const EGoldSale Can=GoldRooms.Check(In,Register);
    if(Can!=EGoldSale::Done)
    {
        Page.StarAsked=INDEX_NONE;
        Page.Note=GoldRooms.Refusal(Can,In,Register);
        return;
    }
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
    if(Page.StarAsked!=In)
    {
        Page.StarAsked=In;
        StarAskFrom=Now+StarAskPause;
        Page.Note=GoldRooms.Ask(In);
        return;
    }
    if(Now<StarAskFrom) return;
    const int32 Cost=GoldRooms.Price();
    Page.StarAsked=INDEX_NONE;
    if(GoldRooms.Buy(In,Register)!=EGoldSale::Done) return;
    ShowGoldStars();
    Page.Note=GoldRooms.Done(In,Cost);
    // The last star can be the one that makes the motel famous.
    NoteFame();
}

FRoadToFive AMotelSite::RoadAhead() const
{
    return FRoadToFive::Of(Register,Themes,GoldRooms,Fame.Hosted,SwimPool);
}

// For the playtest's pictures: a star by one room's door for nothing, and a motel that isn't famous yet, so the Tab
// panel shows the whole road. Does nothing in the real game.
bool AMotelSite::StageRoad()
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))) return false;
    GoldRooms.Rooms|=1;
    ShowGoldStars();
    Fame=FFame{};
    EndFameShow();
    return true;
}
