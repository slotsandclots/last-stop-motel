#include "MotelSite.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    struct FStation
    {
        int32 Index=INDEX_NONE;
        FName Action;
        explicit FStation(FName Tag)
        {
            const FString Name=Tag.ToString();
            if (Name.Len()<2) return;
            const int32 N=Name[Name.Len()-1]-'0';
            if (N<0 || N>=4) return;
            Index=N;
            Action=FName(*Name.LeftChop(1));
        }
    };
}

void AMotelSite::BeginPlay()
{
    Super::BeginPlay();
    DisplayStock();
    Rooms[0].Occupy();
    Rooms[0].Checkout(Chore::Full);
    Rooms[1].Occupy();
    Rooms[1].Checkout(Chore::Light);
    Rooms[3].Occupy();
    Register.Stays[3]={5,FReception::BaseRate(3),1};
    ShowCustomer();
    ShowUpgrades();
    UpdateSign();
    for(int32 i=0;i<4;++i) Refresh(i);
}

void AMotelSite::ShowGroup(USceneComponent* Group, bool Visible)
{
    Group->SetVisibility(Visible,true);
    for(USceneComponent* C : Group->GetAttachChildren())
        if(auto* Mesh=Cast<UPrimitiveComponent>(C))
            Mesh->SetCollisionEnabled(Visible ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

bool AMotelSite::Done() const
{
    for(const auto& RoomState:Rooms)
        if(RoomState.State()==ERoomState::Dirty) return false;
    return true;
}

FString AMotelSite::StatusText(int32 I) const
{
    const auto& R=Rooms[I];
    if(R.Available()) return TEXT("Ready");
    if(R.State()==ERoomState::Occupied) return TEXT("Occupied");
    if(R.CanInspect()) return TEXT("Inspect");
    // Cleaning done and only the blown bulb left: say so on the door and the room list.
    return R.Needs(Chore::Repair) && !R.Needs(Chore::Full)?TEXT("Repair"):TEXT("Dirty");
}

void AMotelSite::Refresh(int32 I)
{
    const auto& R=Rooms[I];
    auto& F=Fixtures[I];
    UpdateTools(I);
    F.Sign->SetText(FText::FromString(StatusText(I).ToUpper()));
    F.Sign->SetTextRenderColor(R.Available()?FColor(110,248,185):
        R.State()==ERoomState::Occupied?FColor(255,169,141):FColor(255,212,115));
    F.Board->SetMaterial(0,Color(R.Available()?"167658":"DA7E37"));
    F.Privacy->SetCollisionEnabled(R.State()==ERoomState::Occupied ?
        ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

int32 AMotelSite::InsideRoom(FVector Visitor) const
{
    const FVector P=GetActorTransform().InverseTransformPosition(Visitor);
    if(P.X<0 || P.X>510 || P.Y<0 || P.Y>=1840) return INDEX_NONE;
    return FMath::FloorToInt(P.Y/460.);
}

FString AMotelSite::Objective(int32 Inside) const
{
    if(!HasKey) return TEXT("Meet your first guest at reception");
    if(HeldParcel!=INDEX_NONE) return TEXT("Carry the box to the supply shelf");
    // When a needed product is gone from the bag, shelf and carton, point at the next restock step.
    auto Restock=[&](const FRoomTurnover& R)->FString
    {
        for(int32 I=0;I<3;++I)
        {
            const uint8 Need=I==0?Chore::Bed:I==1?Chore::Sink:Chore::Towels;
            if(!R.Needs(Need) || Bag.Item(I) || Store.Rack[I] || Store.Cases[I]) continue;
            const FString What=FString(FSupplyStock::Name(I)).ToLower();
            if(BoxesOf(I,false)) return FString::Printf(TEXT("Stock the %s box from the entrance"),*What);
            if(BoxesOf(I)) return FString::Printf(TEXT("More %s is on the way"),*What);
            return FString::Printf(TEXT("Out of %s  /  Order at the desk PC"),*What);
        }
        return {};
    };

    if(Inside!=INDEX_NONE && Rooms[Inside].State()==ERoomState::Dirty)
    {
        const auto& R=Rooms[Inside];
        if(R.CanInspect()) return TEXT("Inspect at the clipboard by the door");
        if(Bag.ShortFor(R))
        {
            const FString Step=Restock(R);
            return Step.IsEmpty()?TEXT("Refill at the supply shelf in the lobby"):Step;
        }
        if(R.Needs(Chore::Repair) && !R.Needs(Chore::Full)) return TEXT("Fit a new bulb in the bedside lamp");
        return TEXT("Clean in any order");
    }
    if(Register.Due()!=INDEX_NONE) return TEXT("Check guests out at reception");
    // A walk-in is waiting and a room is ready for them: serving them beats more cleaning.
    if(Register.Customer()!=INDEX_NONE && !Walking())
    {
        // Point at a ready room only when it fully suits the guest; otherwise the desk advice (clean a
        // better room first) and the cleaning objective below take over.
        int32 Pick=INDEX_NONE, Stars=0;
        for(int32 i=0;i<4;++i)
        {
            if(!Rooms[i].Available()) continue;
            const int32 S=Register.Review(Register.Customer(),i,Register.Rate(i)).Stars;
            if(S==5 && S>Stars) { Pick=i; Stars=S; }
        }
        if(Pick!=INDEX_NONE)
            return FString::Printf(TEXT("Check in %s  /  %d is ready"),*FReception::FirstName(Register.Customer()),101+Pick);
    }
    if(Done()) return Register.Staying()==4?TEXT("Advance to morning at the desk"):TEXT("Check in a guest at reception");
    for(int32 i=0;i<4;++i)
    {
        const auto& R=Rooms[i];
        if(R.State()!=ERoomState::Dirty) continue;
        // Dot already has this one in hand.
        if(Staff.Busy() && Staff.Room==i) continue;
        if(Bag.ShortFor(R))
        {
            const FString Step=Restock(R);
            return Step.IsEmpty()?TEXT("Take supplies from the lobby shelf"):Step;
        }
        return FString::Printf(TEXT("%s Room %d"),R.CanInspect()?TEXT("Inspect"):R.Needs(Chore::Full)?TEXT("Clean"):TEXT("Fix the lamp in"),101+i);
    }
    return {};
}

FString AMotelSite::Goal(FString& Detail,float& Fraction) const
{
    const FReception& D=Register;
    const int32 Cash=D.Books.Cash;
    const int32 Cost=FReception::SoundproofCost;
    if(!D.UpgradesLeft() && !Bag.HasCart())
    {
        // With the rooms quiet, the next saving goes into the owner's own work.
        const int32 Price=FSupplyBag::CartCost;
        Fraction=FMath::Clamp(float(Cash)/Price,0.f,1.f);
        Detail=Cash<Price?FString::Printf(TEXT("%s to go  /  Carry %d of each, not %d"),*FLedger::Money(Price-Cash),
                FSupplyBag::CartCapacity,FSupplyBag::BaseCapacity):
            FString(TEXT("Affordable now  /  Buy it on the desk computer"));
        return FString::Printf(TEXT("Buy a housekeeping cart   $%d"),Price);
    }
    if(!D.UpgradesLeft() && !Staff.Hired)
    {
        // The milestone after the owner's own tools: someone else to turn rooms over.
        const int32 Cushion=3*FHousekeeper::Wage;
        Fraction=FMath::Clamp(float(Cash)/Cushion,0.f,1.f);
        Detail=Cash<Cushion?FString::Printf(TEXT("Aim for %s, three nights' wages  /  Board by the sofa"),*FLedger::Money(Cushion)):
            FString(TEXT("Help-wanted board by the sofa  /  She cleans while you work the desk"));
        return FString::Printf(TEXT("Hire a housekeeper   $%d a night"),FHousekeeper::Wage);
    }
    if(!D.UpgradesLeft())
    {
        // A countable target once both rooms are done, rather than an open-ended "do well".
        const int32 Best=D.FiveStarStays(), Aim=FReception::FiveStarGoal;
        Fraction=FMath::Clamp(float(Best)/Aim,0.f,1.f);
        if(Best>=Aim)
        {
            Detail=TEXT("That's all the upgrades in this build for now");
            return FString::Printf(TEXT("Goal met: %d five-star stays"),Aim);
        }
        Detail=FString::Printf(TEXT("%d of %d so far  /  Each one adds a $%d tip"),Best,Aim,FReception::TipAmount);
        return FString::Printf(TEXT("Earn %d five-star stays"),Aim);
    }
    const int32 Target=D.UpgradeTarget();
    const FString Title=D.UpgradesLeft()==2?TEXT("Soundproof Room 101 or 102"):
        FString::Printf(TEXT("Soundproof Room %d"),Target!=INDEX_NONE?101+Target:(D.Soundproofed[0]?102:101));
    Fraction=FMath::Clamp(float(Cash)/Cost,0.f,1.f);
    // Money already earned by guests in the rooms tonight, so the player can see when the goal lands.
    const int32 Coming=D.DueAtCheckout();
    if(Target==INDEX_NONE)
    {
        Detail=Cash<Cost?FString::Printf(TEXT("%s to go  /  Install after its guest checks out"),*FLedger::Money(Cost-Cash)):
            FString(TEXT("Install once its guest checks out"));
        Fraction=FMath::Min(Fraction,.99f);
    }
    else if(Cash<Cost)
        // Includes forecast tips, which guests leave but don't owe, hence "expected".
        Detail=Coming?FString::Printf(TEXT("%s to go  /  $%d expected at checkouts"),*FLedger::Money(Cost-Cash),Coming):
            FString::Printf(TEXT("%s to go  /  Quiet guests stop losing a star"),*FLedger::Money(Cost-Cash));
    else Detail=TEXT("Affordable now  /  Buy it on the desk computer");
    return FString::Printf(TEXT("%s   $%d"),*Title,Cost);
}

bool AMotelSite::ShowsSoundproofing(int32 Room) const
{
    const auto* Group=Room>=0 && Room<4?Fixtures[Room].Soundproofing.Get():nullptr;
    return Group && Group->IsVisible();
}

FString AMotelSite::Prompt(FName T) const
{
    const FString Tag=T.ToString();
    if(Tag.StartsWith(TEXT("Parcel")))
    {
        const int32 I=FCString::Atoi(*Tag.RightChop(6));
        if(HeldParcel!=INDEX_NONE || I<0 || I>=MaxParcels || Parcels[I].Item==INDEX_NONE) return {};
        return FString::Printf(TEXT("Pick up %s"),FSupplier::Title(Parcels[I].Item));
    }
    if(HeldParcel!=INDEX_NONE)
    {
        if(T=="Shelf") return FString::Printf(TEXT("Stock %s carton"),FSupplyStock::Name(Carrying()));
        if(!(FStation(T).Action=="Door")) return {};
    }
    if(T=="Hire") return Staff.Hired?FString::Printf(TEXT("Let Dot go  /  saves $%d a night"),FHousekeeper::Wage):
        FString::Printf(TEXT("Hire Dot, housekeeper  /  $%d a night"),FHousekeeper::Wage);
    if(T=="Computer") return TEXT("Supplies + upgrades");
    // While a guest walks off, the desk still opens; the prompt says who is on the move.
    if(T=="Desk") return Walking()?FString::Printf(TEXT("Use desk  /  %s"),*DeskStatus()):
        Register.Due()!=INDEX_NONE?TEXT("Handle checkout"):TEXT("Use reception desk");
    if(T=="Shelf") return TEXT("Manage supplies");
    FStation S(T);
    if(S.Index==INDEX_NONE) return {};
    const auto& R=Rooms[S.Index];
    if(S.Action=="Door")
    {
        const TCHAR* Verb=R.State()==ERoomState::Occupied?TEXT("Occupied"):
            Doors[S.Index].Open?TEXT("Close"):TEXT("Open");
        return FString::Printf(TEXT("%s  /  %d"),Verb,101+S.Index);
    }
    if(R.State()==ERoomState::Occupied) return {};
    if(S.Action=="Lamp" && R.Needs(Chore::Repair)) return FString::Printf(TEXT("Replace blown bulb  /  $%d"),FSupplyBag::BulbCost);
    if(S.Action=="Lamp") return Fixtures[S.Index].Lamp->IsVisible()?TEXT("Turn off lamp"):TEXT("Turn on lamp");
    if(S.Action=="Inspect") return R.CanInspect()?TEXT("Mark room ready"):TEXT("Inspect room");
    if(S.Action=="Bed" && R.Needs(Chore::Bed)) return TEXT("Change linens");
    if(S.Action=="Sink" && R.Needs(Chore::Sink)) return TEXT("Scrub sink and mirror");
    if(S.Action=="Trash" && R.Needs(Chore::Trash)) return TEXT("Pick up litter");
    if(S.Action=="Towels" && R.Needs(Chore::Towels)) return TEXT("Restock towels and soap");
    return {};
}

FString AMotelSite::Use(FName T,FVector Visitor)
{
    if(Working()) return {};
    const FString Tag=T.ToString();
    if(Tag.StartsWith(TEXT("Parcel"))) return PickUp(FCString::Atoi(*Tag.RightChop(6)));
    if(HeldParcel!=INDEX_NONE)
    {
        if(T=="Shelf") return ShelveParcel();
        if(!(FStation(T).Action=="Door")) return TEXT("Hands full  /  Right mouse puts the box down");
    }
    if(T=="Hire") return ToggleHire();
    if(T=="Computer")
    {
        // From the guest side the monitor is just part of the front desk.
        if(GetActorTransform().InverseTransformPosition(Visitor).X<240)
            return Use("Desk",Visitor);
        OpenComputer();
        return {};
    }
    if(T=="Desk")
    {
        if(!HasKey)
        {
            HasKey=true;
            ShowGroup(Key,false);
        }
        OpenReception();
        return {};
    }
    if(T=="Shelf")
    {
        OpenStock();
        return {};
    }
    const FStation S(T);
    const int32 I=S.Index;
    if(I==INDEX_NONE) return {};
    auto& R=Rooms[I];
    if(R.State()==ERoomState::Occupied) return TEXT("Occupied  /  Do not disturb");
    if(!HasKey) return TEXT("Get the master key at reception");
    if(S.Action=="Door")
    {
        auto& D=Doors[I];
        FVector Local=GetActorTransform().InverseTransformPosition(Visitor);
        if(D.Open && FMath::Abs(Local.X)<51 && FMath::Abs(Local.Y-100.-460*I)<104)
            return TEXT("Step clear of the doorway");
        D.Open=!D.Open;
        SetActorTickEnabled(true);
        return FString::Printf(TEXT("Room %d  /  %s"),101+I,*StatusText(I));
    }
    if(InsideRoom(Visitor)!=I) return TEXT("Step inside the room first");
    if(S.Action=="Lamp")
    {
        if(R.Needs(Chore::Repair))
        {
            BeginWork(I,Chore::Repair);
            return {};
        }
        auto& F=Fixtures[I];
        const bool On=!F.Lamp->IsVisible();
        F.Lamp->SetVisibility(On);
        F.Shade->SetMaterial(0,Color(On?"FFDC81":"BBBBA4"));
        return On?TEXT("Lamp on"):TEXT("Lamp off");
    }
    if(S.Action=="Inspect")
    {
        if(R.Available()) return TEXT("Ready for a guest");
        if(!R.Inspect()) return TEXT("Complete the remaining chores first");
        Refresh(I);
        return FString::Printf(TEXT("Room %d is ready for a guest"),101+I);
    }

    uint8 Task=0;
    if(S.Action=="Bed") Task=Chore::Bed;
    if(S.Action=="Sink") Task=Chore::Sink;
    if(S.Action=="Trash") Task=Chore::Trash;
    if(S.Action=="Towels") Task=Chore::Towels;
    if(!R.Needs(Task)) return {};
    if(Task==Chore::Bed && !Bag.Sheets) return TEXT("No sheets  /  Refill at reception");
    if(Task==Chore::Sink && !Bag.Cleaner) return TEXT("No cleaner  /  Refill at reception");
    if(Task==Chore::Towels && !Bag.Towels) return TEXT("No towel sets  /  Refill at reception");
    BeginWork(I,Task);
    return {};
}



FString AMotelSite::SignText() const
{
    // Read back from the sign itself, so a check proves the pylon was actually updated.
    if(!Vacancy || !RatingSign) return {};
    return Vacancy->Text.ToString()+TEXT("  /  ")+RatingSign->Text.ToString();
}

void AMotelSite::UpdateSign()
{
    if(!Vacancy || !RatingSign) return;
    const FReception& D=Register;
    const bool Full=D.Staying()==4;
    Vacancy->SetText(FText::FromString(Full?TEXT("NO VACANCY"):TEXT("VACANCY")));
    Vacancy->SetTextRenderColor(Full?FColor(255,104,77):FColor::FromHex(TEXT("FFDF84")));
    Vacancy->SetWorldSize(Full?27:33);
    RatingSign->SetText(FText::FromString(D.Receipts.IsEmpty()?FString(TEXT("NEW IN TOWN")):
        FString::Printf(TEXT("RATED %.1f / 5"),D.Rating())));
}
