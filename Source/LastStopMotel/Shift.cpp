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
    Register.Stays[3]={5,FReception::Rate(3),1};
    ShowCustomer();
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
    return R.CanInspect() ? TEXT("Inspect") : TEXT("Dirty");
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

    if(Inside!=INDEX_NONE && Rooms[Inside].State()==ERoomState::Dirty)
    {
        const auto& R=Rooms[Inside];
        if(R.CanInspect()) return TEXT("Inspect at the clipboard by the door");
        if(Bag.ShortFor(R)) return TEXT("Refill at reception, left of the desk");
        return TEXT("Clean in any order");
    }
    if(Register.Due()!=INDEX_NONE) return TEXT("Check guests out at reception");
    if(Done()) return Register.Staying()==4?TEXT("Advance to morning at the desk"):TEXT("Check in a guest at reception");
    for(int32 i=0;i<4;++i)
    {
        const auto& R=Rooms[i];
        if(R.State()!=ERoomState::Dirty) continue;
        if(Bag.ShortFor(R)) return TEXT("Take supplies left of the front desk");
        return FString::Printf(TEXT("%s Room %d"),R.CanInspect()?TEXT("Inspect"):TEXT("Clean"),101+i);
    }
    return {};
}

FString AMotelSite::Prompt(FName T) const
{
    if(T=="Desk") return Register.Due()!=INDEX_NONE?TEXT("Handle checkout"):TEXT("Use reception desk");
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
    if(T=="Desk")
    {
        if(Walking()) return DeskStatus();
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


