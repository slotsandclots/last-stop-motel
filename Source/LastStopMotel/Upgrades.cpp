#include "Upgrades.h"
#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

void AMotelSite::BuildCart()
{
    // Parked between the supply shelf and the potted plant, facing into the lobby.
    CartRig=Part(NewObject<USceneComponent>(this),{275,-785,0});
    USceneComponent* C=CartRig.Get();
    for(double X:{-32.,32.}) for(double Y:{-18.,18.})
    {
        Box({X,Y,6},{11,11,11},"2A2D31",NAME_None,C,Ball);
        Box({X*1.15,Y*1.1,50},{3,3,84},"9AA7A6",NAME_None,C,Tube);
    }
    for(double Z:{16.,52.,88.}) Box({0,0,Z},{80,46,4},"2F3E44",NAME_None,C);
    // Push handle on the end nearest the shelf.
    Box({-42,0,96},{3,3,20},"9AA7A6",NAME_None,C,Tube);
    Box({-42,0,106},{3,44,3},"D9A13B",NAME_None,C);
    // Bottom shelf: a mop bucket. Middle shelf: sheets and towels. Top: spray bottles.
    Box({16,0,30},{30,30,24},"F2C14E",NAME_None,C,Tube);
    Box({-18,0,30},{22,22,22},"57C5C5",NAME_None,C,Tube);
    for(int32 J=0;J<3;++J)
    {
        Box({-22,-10,60.+J*7},{28,22,6},J==1?"F7E7C8":"FFF0D3",NAME_None,C);
        Box({14,-10,60.+J*7},{28,22,6},"98CBB6",NAME_None,C);
    }
    for(double X:{-24.,-8.,8.})
    {
        Box({X,-8,98},{9,9,18},"278C9A",NAME_None,C,Tube);
        Box({X,-8,110},{5,5,6},"F5CC6A",NAME_None,C,Tube);
    }
    // Housekeeping bag hanging on the lobby side.
    Box({8,25,58},{56,4,52},"1F6E73",NAME_None,C);
    Label(TEXT("HOUSEKEEPING"),{8,27.5,66},6,"FFF1CA",90,C);
    ShowGroup(C,false);
}

void AMotelSite::ApplyTools()
{
    // Never shrink the bag below what it already holds.
    Bag.Capacity=FMath::Max3(Tools.BagCapacity(),Bag.Sheets,FMath::Max(Bag.Cleaner,Bag.Towels));
    if(CartRig) ShowGroup(CartRig,Tools.Has(Upgrade::Cart));
    ShowRefurbs();
    if(Cloth)
    {
        // A larger blue microfiber cloth replaces the teal terry rag in the vanity close-up; a save from
        // before the purchase brings the rag back.
        const bool Micro=Tools.Has(Upgrade::Cloth);
        const double Reach=Micro?FToolkit::ClothReach:1.;
        Cloth->SetRelativeScale3D(FVector(1.,Reach,Reach));
        const auto& Pieces=Cloth->GetAttachChildren();
        for(int32 J=0;J<Pieces.Num();++J)
            if(auto* Mesh=Cast<UStaticMeshComponent>(Pieces[J]))
                Mesh->SetMaterial(0,Color(Micro?(J<3?(J==1?TEXT("3F4FB8"):TEXT("6577E6")):J<6?TEXT("E6EAFF"):TEXT("7C8CF0")):
                    (J<3?(J==1?TEXT("19758A"):TEXT("57C5C5")):J<6?TEXT("FCE7AD"):TEXT("45AEAE"))));
    }
}

void AMotelSite::BuyUpgrade(int32 I)
{
    auto& S=Supplier;
    if(I<0 || I>=FToolkit::Count) return;
    if(Tools.Has(I))
    {
        S.Note=FString::Printf(TEXT("You already own the %s."),*FString(FToolkit::Title(I)).ToLower());
        return;
    }
    if(!Tools.Buy(I,Register))
    {
        S.Note=FString::Printf(TEXT("Not enough cash. This costs $%d and you can spend $%d.%s"),FToolkit::Price(I),Register.ProjectBudget(),*Register.ReserveWhy());
        return;
    }
    ApplyTools();
    S.Note=FString::Printf(TEXT("Paid $%d. %s"),FToolkit::Price(I),FToolkit::Ready(I));
}
