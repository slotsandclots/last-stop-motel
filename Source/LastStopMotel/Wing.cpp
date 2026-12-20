#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

// The closed wing: Rooms 105 and 106, past the drinks corner. They stand boarded up from the first day.
// Once the motel has the level and the rating (Growth.h), the owner opens the wing at either boarded
// door: one press says the price, a second within a few seconds pays. The rules are in Reception.h.

namespace
{
    // Seconds the owner has to press again and pay after the first press named the price.
    constexpr double ConfirmSeconds=8;
}

// Planks across a wing room's door and window and a hand-lettered card, all on the walkway side.
void AMotelSite::BuildBoards(int32 I)
{
    auto* G=Part(NewObject<USceneComponent>(this),{0,MotelPlan::RoomY(I),0});
    Fixtures[I].Boards=G;
    const FName DoorId(*FString::Printf(TEXT("Door%d"),I));
    auto Plank=[&](FVector P,FVector D,float Tilt)
    {
        UStaticMeshComponent* Wood=Box(P,D,TEXT("8A5634"),DoorId,G);
        Wood->SetRelativeRotation(FRotator(0,0,Tilt));
        // A nail head at each end.
        for(double Side:{-1.,1.}) Box(P+FVector(-2.4,Side*(D.Y/2-9),0),{1,4,4},TEXT("3B3A3D"),NAME_None,G,Ball,false);
    };
    // Door planks stop short of the porch lamp; window planks sit just proud of the blinds.
    Plank({-21,100,158},{4,148,17},7);
    Plank({-21,100,74},{4,148,17},-6);
    Plank({-31,310,186},{4,226,17},-4);
    Plank({-31,310,122},{4,226,17},5);
    // The card is taped to the door itself and reads between the two planks.
    Box({-10,100,116},{1,64,42},TEXT("F2EBD8"),DoorId,G);
    Label(TEXT("CLOSED WING"),{-11,100,127},7.5f,TEXT("B23A26"),180,G);
    Label(FString::Printf(TEXT("$%d TO OPEN"),MotelPlan::WingPrice),{-11,100,114},5.5f,TEXT("2A1E12"),180,G);
    Label(FString::Printf(TEXT("LEVEL %d + %d.%d STARS"),MotelPlan::WingLevel,MotelPlan::WingRating/10,MotelPlan::WingRating%10),
        {-11,100,103},3.6f,TEXT("2A1E12"),180,G);
}

// Shows the boards while the wing is closed and takes them down, with their collision, once it is open.
void AMotelSite::ShowWing()
{
    const bool Closed=!Register.Wing;
    for(int32 I=MotelPlan::FirstRooms;I<MotelPlan::MaxRooms;++I)
    {
        USceneComponent* G=Fixtures[I].Boards;
        if(!G) continue;
        G->SetVisibility(Closed,true);
        for(USceneComponent* C:G->GetAttachChildren())
            if(auto* Mesh=Cast<UStaticMeshComponent>(C))
                Mesh->SetCollisionEnabled(Closed && Mesh->ComponentTags.Num()?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    }
}

FString AMotelSite::WingPrompt() const
{
    if(Register.Wing) return {};
    if(!Register.WingEarned())
        return FString::Printf(TEXT("Closed  /  Level %d and %d.%d stars"),MotelPlan::WingLevel,MotelPlan::WingRating/10,MotelPlan::WingRating%10);
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
    if(Now<WingConfirmUntil) return FString::Printf(TEXT("Pay $%d  /  Press again"),MotelPlan::WingPrice);
    return FString::Printf(TEXT("Open the wing  /  $%d"),MotelPlan::WingPrice);
}

FString AMotelSite::WingClick()
{
    if(Register.Wing) return {};
    if(!Register.WingEarned())
    {
        const int32 Rated=Register.Rating();
        return FString::Printf(TEXT("The wing opens at motel level %d with %d.%d stars  /  Now level %d with %d.%d"),MotelPlan::WingLevel,
            MotelPlan::WingRating/10,MotelPlan::WingRating%10,Register.Level(),Rated/10,Rated%10);
    }
    if(Register.Spendable()<MotelPlan::WingPrice)
        return FString::Printf(TEXT("The wing costs $%d  /  You can spend $%d"),MotelPlan::WingPrice,Register.Spendable());
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
    if(Now>=WingConfirmUntil)
    {
        // A big purchase is never one stray press: the first names the price, the second pays.
        WingConfirmUntil=Now+ConfirmSeconds;
        return FString::Printf(TEXT("Rooms 105 and 106  /  $%d to open  /  Press again to pay"),MotelPlan::WingPrice);
    }
    WingConfirmUntil=0;
    if(!Register.OpenWing(Rooms)) return {};
    ShowWing();
    for(int32 I=MotelPlan::FirstRooms;I<MotelPlan::MaxRooms;++I)
    {
        Partial[I]=FWorkProgress{};
        Doors[I].Open=false;
        Refresh(I);
    }
    ShowCustomer();
    // The housekeeper, if hired, heads for the new rooms.
    SetActorTickEnabled(true);
    return FString::Printf(TEXT("Wing open  /  Rooms 105 and 106 need a first clean  /  Paid $%d"),MotelPlan::WingPrice);
}
