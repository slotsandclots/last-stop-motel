#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

// A refurbished room: blackout curtains by the window, an upholstered headboard with reading lights,
// a potted plant and a brass DELUXE plaque beside the door outside. None of it blocks the aim dot.
void AMotelSite::BuildRefurb(int32 I)
{
    auto* G=Part(NewObject<USceneComponent>(this),{0,MotelPlan::RoomY(I),0});
    Fixtures[I].Refurb=G;
    auto Piece=[&](FVector P,FVector D,const TCHAR* Hex,UStaticMesh* Shape=nullptr)
    {
        return Box(P,D,Hex,NAME_None,G,Shape,false);
    };
    // Curtains either side of the front window, on a brass rail.
    for(double Y:{222.,398.})
    {
        Piece({12,Y,138},{4,44,156},TEXT("3A2E5C"));
        for(double Fold:{-12.,0.,12.}) Piece({14.2,Y+Fold,138},{.4,3,152},TEXT("4B3D73"));
    }
    Piece({14,310,222},{5,5,238},TEXT("C9A15B"),Tube)->SetRelativeRotation(FRotator(0,0,90));
    // Upholstered headboard and two reading lights above the bed.
    Piece({485,317,104},{6,196,72},TEXT("2F6E73"));
    for(double Y:{-60.,0.,60.}) for(double Z:{88.,120.}) Piece({481.5,317+Y,Z},{2,4,4},TEXT("1F4F53"),Ball);
    for(double Side:{-1.,1.})
    {
        Piece({484,317+Side*90,156},{8,10,8},TEXT("C9A15B"));
        Piece({478,317+Side*90,150},{12,16,14},TEXT("FFE7A8"),Ball);
    }
    // A plant in the back corner past the foot of the bed, clear of the art pass's chair by the window.
    Piece({466,432,20},{24,24,40},TEXT("B5603C"),Tube);
    Piece({466,432,56},{30,30,40},TEXT("4F7A4C"),Ball);
    Piece({466,432,80},{22,22,28},TEXT("658455"),Ball);
    // Brass plaque beside the door, on the walkway side.
    Piece({-12,17,172},{2,18,14},TEXT("C9A15B"));
    Label(TEXT("DELUXE"),{-13.5,17,172},4,TEXT("2A1E12"),180,G);
    G->SetVisibility(false,true);
}

void AMotelSite::ShowRefurbs()
{
    for(int32 I=0;I<MotelPlan::MaxRooms;++I)
        if(Fixtures[I].Refurb) Fixtures[I].Refurb->SetVisibility(Register.IsRefurbished(I),true);
}

void AMotelSite::RefurbishClick(int32 I)
{
    auto& S=Supplier;
    if(I<0 || I>=FReception::FirstRooms) return;
    if(Register.IsRefurbished(I))
    {
        S.Note=FString::Printf(TEXT("Room %d is already refurbished."),101+I);
        return;
    }
    if(!Register.Refurbish(I))
    {
        S.Note=FString::Printf(TEXT("Not enough cash. Refurbishing costs $%d and you can spend $%d.%s"),FReception::RefurbPrice,Register.ProjectBudget(),*Register.ReserveWhy());
        return;
    }
    ShowRefurbs();
    // Curtains in 101 or 102 make a quiet room, which can change who is next at the counter.
    if(!Walking()) ShowCustomer();
    S.Note=FString::Printf(TEXT("Paid $%d. Room %d is deluxe now: $%d a night from the next check-in."),FReception::RefurbPrice,101+I,Register.Price(I));
}
