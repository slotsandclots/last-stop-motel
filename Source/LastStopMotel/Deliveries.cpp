#include "MotelSite.h"
#include "MotelSound.h"
#include "Rescue.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

namespace
{
    // Delivery spots outside the lobby's left window, under the canopy. Nearest the entrance first;
    // the outer row is only used for very large orders.
    const FVector DropZone[FSupplier::MaxBoxes+FVending::MaxBoxes]={
        {-70,-575,0},{-135,-575,0},{-70,-640,0},{-135,-640,0},
        {-70,-705,0},{-135,-705,0},{-70,-770,0},{-135,-770,0},
        {-200,-575,0},{-200,-640,0},{-200,-705,0},{-200,-770,0},
        {-265,-575,0},{-265,-640,0}};

    bool IsParcel(const FName& Tag) { return Tag.ToString().StartsWith(TEXT("Parcel")); }
}

void AMotelSite::BuildParcels()
{
    for(int32 I=0;I<MaxParcels;++I)
    {
        const FName Tag(*FString::Printf(TEXT("Parcel%d"),I));
        auto& Rig=ParcelRigs[I];
        Rig.Root=Part(NewObject<USceneComponent>(this),DropZone[I]);
        Box({0,0,17},{42,52,34},"C99A62",Tag,Rig.Root);
        Box({0,0,34.3},{8,52,.8},"E7C690",Tag,Rig.Root);
        for(int32 S=0;S<2;++S)
            Rig.Stripes[S]=Box({0,S?26.2:-26.2,17},{36,.8,9},"C26C3B",Tag,Rig.Root);
        Rig.Labels[0]=Label(TEXT("SHEETS"),{0,26.8,26},7,"2E2117",90,Rig.Root);
        Rig.Labels[1]=Label(TEXT("SHEETS"),{0,-26.8,26},7,"2E2117",-90,Rig.Root);
        Rig.Labels[2]=Label(TEXT("SHEETS"),{-21.4,0,24},7,"2E2117",180,Rig.Root);
        // Readable from above, facing the parking lot.
        Rig.Labels[3]=Label(TEXT("SHEETS"),{-11,0,35},8,"2E2117",180,Rig.Root);
        Rig.Labels[3]->SetRelativeRotation(FRotator(90,180,0));
        ShowGroup(Rig.Root,false);
    }
}

void AMotelSite::ShowParcels()
{
    for(int32 I=0;I<MaxParcels;++I)
    {
        const FParcel& P=Parcels[I];
        auto& Rig=ParcelRigs[I];
        const bool Visible=P.Item!=INDEX_NONE && I!=HeldParcel && I!=Runner.Carry;
        ShowGroup(Rig.Root,Visible);
        if(!Visible) continue;
        Rig.Root->SetRelativeLocationAndRotation(P.Spot,FRotator(0,P.Yaw,0));
        for(UStaticMeshComponent* Stripe:Rig.Stripes) Stripe->SetMaterial(0,Color(FSupplier::Accent(P.Item)));
        const FText Name=FText::FromString(FString(FSupplyStock::Name(P.Item)).ToUpper());
        for(UTextRenderComponent* Text:Rig.Labels) Text->SetText(Name);
    }
}

int32 AMotelSite::PendingBoxes() const
{
    int32 N=0;
    for(const auto& Order:Shipments) N+=Order.Items.Num();
    return N;
}

int32 AMotelSite::WaitingBoxes() const
{
    int32 N=0;
    for(int32 I=0;I<MaxParcels;++I) N+=Parcels[I].Item!=INDEX_NONE && I!=HeldParcel && I!=Runner.Carry;
    return N;
}

int32 AMotelSite::BoxesOf(int32 Item,bool Shipped) const
{
    int32 N=0;
    for(int32 I=0;I<MaxParcels;++I) N+=Parcels[I].Item==Item;
    if(Shipped)
        for(const auto& Order:Shipments)
            for(int32 Each:Order.Items) N+=Each==Item;
    return N;
}

float AMotelSite::NextDelivery() const
{
    if(Shipments.IsEmpty() || !GetWorld()) return -1.f;
    double Soonest=Shipments[0].Arrives;
    for(const auto& Order:Shipments) Soonest=FMath::Min(Soonest,Order.Arrives);
    return FMath::Max(0.f,float(Soonest-GetWorld()->GetTimeSeconds()));
}

void AMotelSite::OpenComputer()
{
    Hands=FHandWork{};
    Hands.Room=0;
    Hands.Task=Chore::Computer;
    Supplier.Note.Empty();
    Supplier.SuiteAsked=INDEX_NONE;
    Supplier.StarAsked=INDEX_NONE;
    // The Themes page offers every open room.
    Supplier.ThemeRooms=Register.Rooms();
    Supplier.ThemeRoom=FMath::Clamp(Supplier.ThemeRoom,0,Supplier.ThemeRooms-1);
    const double Y=-137+FReception::DeskShift;
    Hands.Frame({300,Y,150},{236,Y,140},880);
}

FString AMotelSite::ShopClick(int32 Button)
{
    auto& S=Supplier;
    if(Button==FSupplier::SuitesTab || (Button>=FSupplier::FirstSuite && Button<FSupplier::FirstSuite+Suite::Count))
    {
        SuiteClick(Button);
        return {};
    }
    if(Button==FSupplier::StarsTab || (Button>=FSupplier::FirstStar && Button<FSupplier::FirstStar+FReception::MaxRooms))
    {
        StarClick(Button);
        return {};
    }
    // Anything else calls off a suite or a gold star that was only asked about.
    if(S.SuiteAsked!=INDEX_NONE || S.StarAsked!=INDEX_NONE) S.Note.Empty();
    S.SuiteAsked=INDEX_NONE;
    S.StarAsked=INDEX_NONE;
    if(Button==FSupplier::SuppliesTab || Button==FSupplier::UpgradesTab || Button==FSupplier::StaffTab || Button==FSupplier::RoomsTab ||
        Button==FSupplier::MachinesTab || Button==FSupplier::ThemesTab)
    {
        S.UpgradesPage=Button==FSupplier::UpgradesTab;
        S.StaffPage=Button==FSupplier::StaffTab;
        S.RunnerPage=false;
        S.AuditorPage=false;
        S.SuitesPage=false;
        S.StarsPage=false;
        S.RoomsPage=Button==FSupplier::RoomsTab;
        S.MachinesPage=Button==FSupplier::MachinesTab;
        S.ThemesPage=Button==FSupplier::ThemesTab;
        S.Note.Empty();
        return {};
    }
    if(FSupplier::PickOf(Button)!=INDEX_NONE)
    {
        if(!Register.IsOpen(FSupplier::PickOf(Button))) return {};
        S.ThemeRoom=FSupplier::PickOf(Button);
        S.Note.Empty();
        return {};
    }
    if(Button>=FSupplier::FirstTheme && Button<FSupplier::FirstTheme+FRoomThemes::Count)
    {
        ThemeClick(Button-FSupplier::FirstTheme);
        return {};
    }
    if(Button>=FSupplier::FirstMachine && Button<FSupplier::FirstMachine+FVending::Count)
    {
        MachineClick(Button-FSupplier::FirstMachine);
        return {};
    }
    if(Button==FSupplier::PriceDown || Button==FSupplier::PriceUp)
    {
        ChangePrice(Button==FSupplier::PriceUp?1:-1);
        return {};
    }
    if(Button==FSupplier::StaffButton)
    {
        StaffClick();
        return {};
    }
    if(Button==FSupplier::ClerkButton)
    {
        ClerkClick();
        return {};
    }
    if(Button==FSupplier::HandymanButton)
    {
        HandymanClick();
        return {};
    }
    if(Button==FSupplier::RunnerTab || Button==FSupplier::RunnerButton || Button==FSupplier::RunnerOrders)
    {
        RunnerClick(Button);
        return {};
    }
    if(Button==FSupplier::AuditorButton || Button==FSupplier::AuditorHold)
    {
        AuditorClick(Button);
        return {};
    }
    if(Button>=FSupplier::FirstRoom && Button<FSupplier::FirstRoom+4)
    {
        RefurbishClick(Button-FSupplier::FirstRoom);
        return {};
    }
    if(Button>=FSupplier::FirstUpgrade && Button<FSupplier::FirstUpgrade+FToolkit::Count)
    {
        BuyUpgrade(Button-FSupplier::FirstUpgrade);
        return {};
    }
    if(Button<0 || Button>6) return {};
    if(Button<3)
    {
        if(S.Cart[Button]>0) --S.Cart[Button];
        S.Note.Empty();
        return {};
    }
    if(Button<6)
    {
        const int32 I=Button-3;
        const int32 Have=BoxesOf(I);
        if(S.Cart[I]+Have>=FSupplier::MaxPerProduct)
            S.Note=Have?FString::Printf(TEXT("Up to %d %s boxes at a time. %d already waiting or on the way."),
                    FSupplier::MaxPerProduct,FSupplier::Title(I),Have):
                FString::Printf(TEXT("Limit %d cases of each product per order."),FSupplier::MaxPerProduct);
        else
        {
            ++S.Cart[I];
            S.Note.Empty();
        }
        return {};
    }
    if(!S.Boxes())
    {
        S.Note=TEXT("Add a case to your cart first.");
        return {};
    }
    const int32 Cost=S.Total();
    if(!Register.Buy(ELedger::Supplies,Cost))
    {
        S.Note=!Register.Staying()?FString::Printf(TEXT("Not enough cash. You have $%d."),Register.Books.Cash):
            Register.WagesDue?FString::Printf(TEXT("Not enough cash. $%d is kept for tonight's power, water and wages."),FReception::NightlyCost+Register.WagesDue):
            FString::Printf(TEXT("Not enough cash. $%d is kept for tonight's power and water."),FReception::NightlyCost);
        return {};
    }
    FShipment Order;
    for(int32 I=0;I<FSupplier::Products;++I)
        for(int32 N=0;N<S.Cart[I];++N) Order.Items.Add(I);
    Order.Arrives=GetWorld()->GetTimeSeconds()+Tools.DeliveryWait(DeliverySeconds);
    const int32 Count=Order.Items.Num();
    Shipments.Add(MoveTemp(Order));
    // Empty the cart but stay on this page.
    for(int32& Cases:S.Cart) Cases=0;
    S.Note=FString::Printf(TEXT("Paid $%d. %d %s on the way to the lobby entrance."),Cost,Count,Count==1?TEXT("box"):TEXT("boxes"));
    ScheduleDelivery();
    return {};
}

FString AMotelSite::SendRescue()
{
    if(Working() || Register.Report || !GetWorld()) return {};
    int32 Boxes[FSupplier::Products];
    for(int32 I=0;I<FSupplier::Products;++I) Boxes[I]=BoxesOf(I);
    const uint8 Mask=FSupplyRescue::Needed(Register,Rooms,Bag,Store,Boxes);
    if(!Mask) return {};
    FShipment Order;
    for(int32 I=0;I<FSupplier::Products;++I) if((Mask>>I)&1) Order.Items.Add(I);
    Order.Arrives=GetWorld()->GetTimeSeconds()+Tools.DeliveryWait(DeliverySeconds);
    Shipments.Add(MoveTemp(Order));
    ScheduleDelivery();
    return FSupplyRescue::News(Mask);
}

FString AMotelSite::TakeStoreNews()
{
    // The scripted playtest counts its boxes, so none comes unasked during it.
    if(FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))) return {};
    return SendRescue();
}

void AMotelSite::ScheduleDelivery()
{
    auto& Timers=GetWorldTimerManager();
    const float Wait=NextDelivery();
    if(Wait<0) { Timers.ClearTimer(DeliveryTimer); return; }
    Timers.SetTimer(DeliveryTimer,this,&AMotelSite::Deliver,FMath::Max(.05f,Wait),false);
}

void AMotelSite::Deliver()
{
    const double Now=GetWorld()->GetTimeSeconds();
    auto SpotFor=[&](int32 Box)
    {
        for(const FVector& Spot:DropZone)
        {
            bool Taken=false;
            for(int32 I=0;I<MaxParcels && !Taken;++I)
                Taken=I!=Box && I!=HeldParcel && Parcels[I].Item!=INDEX_NONE && FVector::Dist2D(Parcels[I].Spot,Spot)<45;
            if(!Taken) return Spot;
        }
        return DropZone[Box];
    };
    int32 Count=0;
    for(int32 K=0;K<Shipments.Num();)
    {
        FShipment& Order=Shipments[K];
        if(Order.Arrives>Now+.01) { ++K; continue; }
        while(Order.Items.Num())
        {
            int32 Free=INDEX_NONE;
            for(int32 I=0;I<MaxParcels && Free==INDEX_NONE;++I)
                if(Parcels[I].Item==INDEX_NONE) Free=I;
            if(Free==INDEX_NONE) break;
            Parcels[Free].Spot=SpotFor(Free);
            Parcels[Free].Item=Order.Items[0];
            Parcels[Free].Yaw=(Free%3-1)*7.f;
            Order.Items.RemoveAt(0);
            ++Count;
        }
        // The order cap normally guarantees space; otherwise try again shortly.
        if(Order.Items.Num()) { Order.Arrives=Now+5; ++K; }
        else Shipments.RemoveAt(K);
    }
    if(Count)
    {
        ++Delivered;
        LastDelivery=Count;
        ShowParcels();
        AMotelSound::PlayAt(this,EMotelSound::Delivery,DropZone[0]);
    }
    ScheduleDelivery();
}

FString AMotelSite::PickUp(int32 Index)
{
    if(HeldParcel!=INDEX_NONE) return TEXT("Hands full");
    if(Index<0 || Index>=MaxParcels || Parcels[Index].Item==INDEX_NONE || Index==Runner.Carry) return {};
    HeldParcel=Index;
    ShowParcels();
    AMotelSound::Play(this,EMotelSound::BoxLift);
    return FString::Printf(TEXT("Picked up %s"),FSupplier::Title(Parcels[Index].Item));
}

FString AMotelSite::ShelveParcel()
{
    const int32 Item=Carrying();
    if(Item==INDEX_NONE) return {};
    if(Item==FVending::BoxItem) return TEXT("Cans and snacks go in the drinks machine past Room 104");
    if(Store.Cases[Item]>0)
        return FString::Printf(TEXT("%s carton still has %d  /  Use it up first"),FSupplyStock::Name(Item),Store.Cases[Item]);
    Store.Cases[Item]=FSupplyStock::Limit;
    Parcels[HeldParcel]=FParcel{};
    HeldParcel=INDEX_NONE;
    ShowParcels();
    DisplayStock();
    AMotelSound::Play(this,EMotelSound::BoxDown);
    return FString::Printf(TEXT("%s carton restocked  /  +%d"),FSupplyStock::Name(Item),FSupplyStock::Limit);
}

FString AMotelSite::DropParcel(const AActor* Who,FRotator Facing)
{
    if(HeldParcel==INDEX_NONE || !Who) return {};
    FVector Dir=Facing.Vector();
    Dir.Z=0;
    if(!Dir.Normalize()) return {};
    const FVector From=Who->GetActorLocation();
    const FVector Ahead=From+Dir*75;
    const FQuat Turn=FRotator(0,Dir.Rotation().Yaw,0).Quaternion();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(MotelDrop),false,Who);
    FHitResult Hit;
    const FString Blocked=TEXT("No room to put the box down here");
    if(GetWorld()->SweepSingleByChannel(Hit,From,Ahead,Turn,ECC_Visibility,FCollisionShape::MakeBox(FVector(22,27,40)),Params))
        return Blocked;
    if(!GetWorld()->LineTraceSingleByChannel(Hit,Ahead,Ahead-FVector(0,0,400),ECC_Visibility,Params) || Hit.ImpactNormal.Z<.7f)
        return Blocked;
    // Boxes are not stacked, so picking one up never leaves another floating.
    if(Hit.GetActor()==this && Hit.GetComponent() && Hit.GetComponent()->ComponentTags.Num() &&
        IsParcel(Hit.GetComponent()->ComponentTags[0]))
        return Blocked;
    // The exact space the box will fill, down to just above the floor, so it never rests on
    // litter or overlaps another box.
    if(GetWorld()->OverlapBlockingTestByChannel(Hit.ImpactPoint+FVector(0,0,19),Turn,ECC_Visibility,
        FCollisionShape::MakeBox(FVector(20,25,16)),Params))
        return Blocked;
    const FVector Local=GetActorTransform().InverseTransformPosition(Hit.ImpactPoint);
    // Guest rooms can be locked by a guest overnight, which would trap the box.
    if(Local.X>0 && Local.Y>0) return TEXT("Keep delivery boxes out of the guest rooms");
    if((SwimPool.Built || SwimPool.Working()) && FPoolPlace::InPlot(Local.X-FPoolPlace::CentreX,Local.Y-FPoolPlace::CentreY,FPoolPlace::Body))
        return TEXT("Keep delivery boxes away from the pool");
    FParcel& P=Parcels[HeldParcel];
    P.Spot=Local;
    P.Yaw=Dir.Rotation().Yaw-GetActorRotation().Yaw;
    HeldParcel=INDEX_NONE;
    ShowParcels();
    AMotelSound::Play(this,EMotelSound::BoxDown);
    return TEXT("Box put down");
}
