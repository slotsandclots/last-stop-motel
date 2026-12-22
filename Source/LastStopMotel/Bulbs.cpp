#include "Bulbs.h"
#include "MotelSite.h"
#include "MotelSound.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Blown bedside bulbs in the world: the dark lamp, the owner's fitting of a new one and the line that points
// at it. The rules are in Bulbs.h, and the drag itself is with the other close-ups in HandWork.cpp.

// A blown bulb puts the lamp out and leaves the shade scorched, so it reads differently from one switched off.
void AMotelSite::ShowBulb(int32 I)
{
    if(!Bulbs.Dark(I)) return;
    Fixtures[I].Lamp->SetVisibility(false);
    SetShade(Fixtures[I],TEXT("77705F"));
}

void AMotelSite::LateNight(int32 I,int32 Visitor)
{
    // The scripted playtest counts cash and chores, so no bulb blows during it until it stages one.
    if(FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))) return;
    if(!Bulbs.CheckOut(I,Visitor,Register.Day)) return;
    ShowBulb(I);
    Regulars.News.Add(FLampBulbs::Sorry(Visitor,I));
}

FString AMotelSite::FitBulb()
{
    const int32 I=Hands.Room;
    const int32 Paid=Bulbs.Fit(I,Register);
    PutAway();
    if(Paid==INDEX_NONE) return {};
    // The new bulb lights up in the owner's hand: the lamp was left switched on.
    Fixtures[I].Lamp->SetVisibility(true);
    SetShade(Fixtures[I],TEXT("FFDC81"));
    AMotelSound::Play(this,EMotelSound::Lamp);
    AMotelSound::Play(this,EMotelSound::ChoreDone,.2f);
    return Paid>0?FString::Printf(TEXT("New bulb fitted  /  $%d"),Paid):FString(TEXT("New bulb fitted  /  No charge"));
}

FString AMotelSite::BulbLine() const
{
    const int32 I=Bulbs.ToFit(Register,Rooms);
    return I==INDEX_NONE?FString():FString::Printf(TEXT("Fit a new lamp bulb  /  Room %d"),101+I);
}

bool AMotelSite::LampLit(int32 I) const
{
    return I>=0 && I<MotelPlan::MaxRooms && Fixtures[I].Lamp && Fixtures[I].Lamp->IsVisible();
}

// Room 101, empty and ready, with its bulb blown. The staged clerk and housekeeper go home first, so nobody
// sells the room or stands in front of the lamp.
bool AMotelSite::StageBulb()
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")) || Working()) return false;
    Clerk=FDeskClerk{};
    ShowClerk(false);
    Staff=FHousekeeper{};
    ShowKeeper(false);
    // Nor does a guest already on the way there walk into the picture.
    Route.Reset();
    Destination=INDEX_NONE;
    ShowCustomer();
    Doors[0].Open=false;
    Register.Stays[0]=FStay{};
    Rooms[0].Restore(int32(ERoomState::Ready),0);
    Partial[0]=FWorkProgress{};
    Refresh(0);
    const bool Blown=Bulbs.Blow(0,Register.Day);
    ShowBulb(0);
    return Blown;
}
