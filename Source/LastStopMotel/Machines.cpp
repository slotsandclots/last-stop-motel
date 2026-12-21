#include "Machines.h"
#include "MotelSite.h"
#include "MotelSound.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

namespace
{
    // The drinks corner past Room 104 comes from DressingData.h. These match its two machines, whose
    // fronts face along the walkway (+Y): the red drinks machine and the white ice machine.
    const FVector VendingCentre(95,1885,90), VendingSize(86,74,180);
    const FVector IceCentre(205,1883,75), IceSize(84,70,150);
    // The vending machine's window: four shelves, six items across.
    constexpr double ShelfZ[4]={70,94,118,142};
    constexpr double WindowX=80, ItemSpacing=8;
}

void AMotelSite::BuildMachines()
{
    // A hidden box a little larger than each machine takes the aim, so the art stays as it is.
    for(int32 I=0;I<FVending::Count;++I)
    {
        const bool Ice=I==Machine::Ice;
        UStaticMeshComponent* Hit=Box(Ice?IceCentre:VendingCentre,(Ice?IceSize:VendingSize)+FVector(4,6,4),
            Ice?"D9DEDB":"B93F29",FName(*FString::Printf(TEXT("Machine%d"),I)));
        Hit->SetVisibility(false);
        Hit->SetCastShadow(false);
    }
    // Hand-written cards taped on each machine until it is bought.
    const FVector CardSpot[FVending::Count]={{205,1919.6,70},{WindowX,1924.2,125}};
    for(int32 I=0;I<FVending::Count;++I)
    {
        USceneComponent* Card=Part(NewObject<USceneComponent>(this),CardSpot[I]);
        Box({0,0,0},{40,.6,15},"F2EBD8",NAME_None,Card,nullptr,false)->SetCastShadow(false);
        Label(TEXT("OUT OF ORDER"),{0,.6,0},4.2f,"B23A26",90,Card);
        MachineCards[I]=Card;
    }
    // Stock behind the glass: cans on the two lower shelves, snack packets on the two upper ones.
    static const TCHAR* Cans[3]={TEXT("C62D2D"),TEXT("2E6FB0"),TEXT("E8B23A")};
    static const TCHAR* Snacks[3]={TEXT("F2A93B"),TEXT("7A4FB5"),TEXT("3FA05A")};
    for(int32 K=0;K<FVending::Capacity;++K)
    {
        // Fill one item per shelf in turn, so a part-stocked machine shows both cans and snacks.
        const int32 Row=K%4, Col=K/4;
        const double X=WindowX+(Col-2.5)*ItemSpacing;
        const bool Can=Row<2;
        UStaticMeshComponent* Item=Can?
            Box({X,1926.,ShelfZ[Row]+8},{6,6,14},Cans[Col%3],NAME_None,nullptr,Tube.Get(),false):
            Box({X,1924.6,ShelfZ[Row]+7},{7,2.5,12},Snacks[Col%3],NAME_None,nullptr,nullptr,false);
        Item->SetCastShadow(false);
        VendingItems[K]=Item;
    }
    VendingPrice=Label(TEXT("$2"),{122,1924.4,152},7.f,"FFF1CA",90);
    ShowMachines();
}

void AMotelSite::ShowMachines()
{
    for(int32 I=0;I<FVending::Count;++I)
        if(MachineCards[I]) MachineCards[I]->SetVisibility(!Vending.Runs(I),true);
    const bool On=Vending.Has(Machine::Vending);
    for(int32 K=0;K<FVending::Capacity;++K)
        if(VendingItems[K]) VendingItems[K]->SetVisibility(On && K<Vending.Stock);
    if(VendingPrice)
    {
        VendingPrice->SetVisibility(On);
        VendingPrice->SetText(FText::FromString(FString::Printf(TEXT("$%d"),Vending.ItemPrice)));
    }
}

void AMotelSite::MachineClick(int32 I)
{
    auto& S=Supplier;
    if(I<0 || I>=FVending::Count) return;
    if(Vending.Has(I))
    {
        if(I==Machine::Ice)
        {
            S.Note=TEXT("You already own the ice machine.");
            return;
        }
        // The vending machine's button orders a case of cans and snacks once it is owned.
        const int32 Have=BoxesOf(FVending::BoxItem);
        if(Have>=FVending::MaxBoxes)
        {
            S.Note=FString::Printf(TEXT("Up to %d cases at a time. %d already waiting or on the way."),FVending::MaxBoxes,Have);
            return;
        }
        if(FVending::CasePrice>Register.Spendable() || !Register.Buy(ELedger::Supplies,FVending::CasePrice))
        {
            S.Note=FString::Printf(TEXT("Not enough cash. A case costs $%d and you can spend $%d."),FVending::CasePrice,Register.Spendable());
            return;
        }
        FShipment Order;
        Order.Items.Add(FVending::BoxItem);
        Order.Arrives=GetWorld()->GetTimeSeconds()+Tools.DeliveryWait(DeliverySeconds);
        Shipments.Add(MoveTemp(Order));
        ScheduleDelivery();
        S.Note=FString::Printf(TEXT("Paid $%d. A case of cans and snacks is on the way to the lobby door."),FVending::CasePrice);
        return;
    }
    if(!Vending.Buy(I,Register))
    {
        S.Note=FString::Printf(TEXT("Not enough cash. This costs $%d and you can spend $%d."),FVending::Price(I),Register.Spendable());
        return;
    }
    ShowMachines();
    S.Note=I==Machine::Ice?FString::Printf(TEXT("Paid $%d. The ice machine is running past Room 104."),FVending::Price(I)):
        FString::Printf(TEXT("Paid $%d. The drinks machine is on. Order a case, then carry it past Room 104."),FVending::Price(I));
}

void AMotelSite::ChangePrice(int32 Step)
{
    auto& S=Supplier;
    if(!Vending.Has(Machine::Vending))
    {
        S.Note=TEXT("Buy the drinks machine to set its price.");
        return;
    }
    if(!Vending.SetPrice(Vending.ItemPrice+Step))
    {
        S.Note=FString::Printf(TEXT("Prices run from $%d to $%d."),FVending::LowestPrice,FVending::HighestPrice);
        return;
    }
    ShowMachines();
    S.Note=FString::Printf(TEXT("Price set to $%d an item."),Vending.ItemPrice);
}

FString AMotelSite::MachinePrompt(int32 I) const
{
    if(I<0 || I>=FVending::Count) return {};
    if(!Vending.Has(I))
        return FString::Printf(TEXT("%s  /  Out of order  /  Buy it on the desk computer"),
            I==Machine::Ice?TEXT("Ice machine"):TEXT("Drinks machine"));
    // A broken machine asks to be mended, unless the owner has come to load a case into it.
    if(HeldParcel==INDEX_NONE && Repairs.IsBroken(Fault::IceMachine+I)) return Repairs.Prompt(Fault::IceMachine+I);
    if(I==Machine::Ice) return FString::Printf(TEXT("Ice machine  /  Guests buy $%d bags overnight"),FVending::IcePrice);
    if(Carrying()==FVending::BoxItem)
        return Vending.CanLoad()?FString::Printf(TEXT("Load cans and snacks  /  +%d"),FVending::CaseUnits):
            FString::Printf(TEXT("Too full for a case  /  %d of %d inside"),Vending.Stock,FVending::Capacity);
    if(HeldParcel!=INDEX_NONE) return {};
    return FString::Printf(TEXT("Drinks machine  /  %d of %d left  /  $%d each"),Vending.Stock,FVending::Capacity,Vending.ItemPrice);
}

FString AMotelSite::UseMachine(int32 I)
{
    if(I<0 || I>=FVending::Count) return {};
    if(HeldParcel!=INDEX_NONE && (I!=Machine::Vending || Carrying()!=FVending::BoxItem))
        return TEXT("Hands full  /  Right mouse puts the box down");
    if(!Vending.Has(I))
        return FString::Printf(TEXT("Out of order  /  Buy the %s on the desk computer's Machines page"),
            I==Machine::Ice?TEXT("ice machine"):TEXT("drinks machine"));
    if(HeldParcel==INDEX_NONE && Repairs.IsBroken(Fault::IceMachine+I)) return Mend(Fault::IceMachine+I);
    if(HeldParcel==INDEX_NONE)
    {
        const FNightSales& L=Vending.Last;
        if(!L.Night) return MachinePrompt(I);
        return I==Machine::Ice?FString::Printf(TEXT("Night %d  /  %d %s of ice sold"),L.Night,L.IceBags,L.IceBags==1?TEXT("bag"):TEXT("bags")):
            FString::Printf(TEXT("Night %d  /  %d sold  /  %d of %d left"),L.Night,L.Items,Vending.Stock,FVending::Capacity);
    }
    if(!Vending.Load())
        return FString::Printf(TEXT("%d still inside  /  A case of %d fits once %d or fewer are left"),
            Vending.Stock,FVending::CaseUnits,FVending::Capacity-FVending::CaseUnits);
    Parcels[HeldParcel]=FParcel{};
    HeldParcel=INDEX_NONE;
    ShowParcels();
    ShowMachines();
    AMotelSound::Play(this,EMotelSound::Can);
    return FString::Printf(TEXT("Drinks machine stocked  /  %d of %d"),Vending.Stock,FVending::Capacity);
}
