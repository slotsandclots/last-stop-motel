#include "HandWork.h"
#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"

namespace
{
    const FVector BinTop(148,412,57);
    const FVector Litter[2]={{198,345,11},{97,345,9}};
    const FVector OnTray[2]={{300,82,76},{380,82,76}};
    const FVector OnShelf[2]={{310,28,112},{372,28,112}};
    // Bedside lamp: the socket under the shade, and the spare bulb waiting on the nightstand.
    const FVector Socket(457,173,118);
    const FVector SpareBulb(440,145,83);
    int32 CountPair(uint8 Flags) { return (Flags&1)+((Flags>>1)&1); }

    double DistanceToStroke(FVector2D P,FVector2D A,FVector2D B)
    {
        const FVector2D V=B-A;
        double T=FMath::Clamp(FVector2D::DotProduct(P-A,V)/FMath::Max(.0001,V.SizeSquared()),0.,1.);
        return (P-A-V*T).Size();
    }
}

void AMotelSite::BeginWork(int32 I,uint8 Task)
{
    Hands=FHandWork{};
    Hands.Room=I;
    Hands.Task=Task;
    if(Task==Chore::Sink)
    {
        Hands.Frame({337,110,176},{474,68,145},489);
        Hands.Title=TEXT("VANITY");
        Hands.Spots=Fixtures[I].Grime->GetAttachChildren().Num();
        Hands.Cursor={-12,20};
    }
    else if(Task==Chore::Bed)
    {
        Hands.Frame({182,317,258},{341,317,66},655);
        Hands.Title=TEXT("BED LINEN");
    }
    else if(Task==Chore::Repair)
    {
        Hands.Frame({318,128,168},{452,166,104},760);
        Hands.Title=TEXT("BEDSIDE LAMP");
    }
    else if(Task==Chore::Trash)
    {
        Hands.Frame({148,210,178},{148,378,45},775);
        Hands.Title=TEXT("WASTE BIN");
    }
    else
    {
        Hands.Frame({340,240,151},{340,40,107},695);
        Hands.Title=TEXT("BATH SUPPLIES");
    }
    UpdateGuide();
    UpdateTools(I);
}

void AMotelSite::PutAway()
{
    if(!Working()) return;
    const int32 I=Hands.Room;
    const bool AtDesk=Hands.Task==Chore::Reception || Hands.Task==Chore::Computer;
    const bool Stockroom=Hands.Task==Chore::Stockroom;
    Hands=FHandWork{};
    if(AtDesk) return;
    if(Stockroom) { DisplayStock(); return; }
    Cloth->SetVisibility(false,true);
    UpdateTools(I);
}

FString AMotelSite::FinishWork()
{
    const int32 I=Hands.Room;
    const uint8 Task=Hands.Task;
    FString Message;
    if(Rooms[I].Complete(Task))
    {
        switch(Task)
        {
        case Chore::Bed: --Bag.Sheets; Message=TEXT("Fresh sheets fitted"); break;
        case Chore::Trash: Message=TEXT("Trash removed"); break;
        case Chore::Towels: --Bag.Towels; Message=TEXT("Fresh towels and soap set out"); break;
        case Chore::Sink: --Bag.Cleaner; Message=TEXT("Sink and mirror cleaned"); break;
        case Chore::Repair:
        {
            // A bulb is cheap and never blocks the room, so it is paid even when cash has run out.
            Register.Books.Record(Register.Day,ELedger::Repairs,-FSupplyBag::BulbCost);
            auto& F=Fixtures[I];
            F.Lamp->SetVisibility(true);
            F.Shade->SetMaterial(0,Color("FFDC81"));
            Message=FString::Printf(TEXT("New bulb fitted  /  $%d"),FSupplyBag::BulbCost);
            break;
        }
        }
    }
    RefreshCart();
    PutAway();
    Refresh(I);
    return Message;
}

void AMotelSite::UpdateGuide()
{
    FHandWork& H=Hands;
    H.Guides.Reset();
    const FWorkProgress& P=Partial[H.Room];
    if(H.Task==Chore::Sink)
    {
        H.Fraction=float(P.Wiped.Num())/FMath::Max(1,H.Spots);
        H.LastMarks.Reset();
        if(H.Fraction>.85f)
        {
            const auto& Marks=Fixtures[H.Room].Grime->GetAttachChildren();
            for(int32 J=0;J<Marks.Num();++J)
                if(!P.Wiped.Contains(J)) H.LastMarks.Add(H.Project(Marks[J]->GetRelativeLocation()));
        }
        H.Hint=TEXT("Hold left mouse and wipe the marks on the glass and counter");
        H.Meter=FString::Printf(TEXT("%d%% clean"),FMath::FloorToInt(100*H.Fraction));
        return;
    }
    if(H.Task==Chore::Bed)
    {
        const bool Strip=P.Strip<1;
        H.Hint=Strip?TEXT("Drag the used covers down to the foot of the bed"):
            TEXT("Pull the fresh sheet up to the headboard");
        H.Meter=Strip?TEXT("1 / 2    Strip bed"):TEXT("2 / 2    Fit sheet");
        H.Fraction=.5f*(P.Strip+P.Spread);
        const FVector2D Head=H.Project({427,317,85}),Foot=H.Project({263,317,86});
        const FVector2D Handle=Strip?FMath::Lerp(Head,Foot,P.Strip):FMath::Lerp(Foot,Head,P.Spread);
        H.Guides.Add({Handle,Strip?Foot:Head,Strip?TEXT("Pull down"):TEXT("Pull up"),88,0});
        return;
    }
    if(H.Task==Chore::Repair)
    {
        H.Hint=TEXT("Drag the new bulb from the nightstand up into the lamp");
        H.Meter=TEXT("Replace bulb");
        H.Fraction=0;
        H.Guides.Add({H.Project(SpareBulb),H.Project(Socket),TEXT("New bulb"),80,0});
        return;
    }
    const bool Trash=H.Task==Chore::Trash;
    const uint8 Flags=Trash?P.Collected:P.Placed;
    if(Trash && Flags==3)
    {
        const FVector2D Start=H.Project(BinTop);
        H.Guides.Add({Start-FVector2D(0,P.Lift*100),Start-FVector2D(0,100),TEXT("Lift"),102,2});
        H.Fraction=(2+P.Lift)/3;
        H.Hint=TEXT("Click the bin or pull up to remove the full liner");
        H.Meter=TEXT("Lift out bag");
        return;
    }
    H.Hint=Trash?TEXT("Click the can and box to toss them, or drag them onto the bin"):
        TEXT("Drag the towels and soap from the tray to their shelf spaces");
    H.Fraction=float(CountPair(Flags))/(Trash?3:2);
    H.Meter=FString::Printf(TEXT("%d / 2    %s"),CountPair(Flags),Trash?TEXT("Collected"):TEXT("Placed"));
    for(int32 J=0;J<2;++J)
    {
        if(Flags&(1<<J)) continue;
        const FVector2D A=H.Project(Trash?Litter[J]:OnTray[J]);
        const FVector2D B=H.Project(Trash?BinTop:OnShelf[J]);
        const TCHAR* Name=Trash?(J?TEXT("Box"):TEXT("Can")):(J?TEXT("Soap"):TEXT("Towels"));
        H.Guides.Add({A,B,Name,Trash?93.f:89.f,J});
    }
}

void AMotelSite::CancelGrip()
{
    if(!Working()) return;
    Hands.Grab=INDEX_NONE;
    Hands.Holding=false;
    if(Hands.Task==Chore::Reception || Hands.Task==Chore::Computer) return;
    if(Hands.Task==Chore::Stockroom) DisplayStock();
    else UpdateTools(Hands.Room);
}

void AMotelSite::Toss(int32 Item)
{
    auto& H=Hands;
    const auto& F=Fixtures[H.Room];
    H.TossFrom[Item]=(Item==0?F.Can:F.Carton)->GetRelativeLocation()-FVector(0,H.Room*460.,0);
    H.Flight[Item]=0;
    Partial[H.Room].Collected|=1<<Item;
    H.Grab=INDEX_NONE;
    UpdateGuide();
    SetActorTickEnabled(true);
}

bool AMotelSite::TickTrash(float Dt)
{
    if(Hands.Task!=Chore::Trash) return false;
    bool Active=false;
    for(float& T:Hands.Flight)
        if(T<1) { T=FMath::Min(1.f,T+Dt/.38f); Active=true; }
    if(Active) UpdateTools(Hands.Room);
    return Active;
}

FString AMotelSite::Grip(bool Pressed)
{
    if(!Working() || Hands.Holding==Pressed) return {};
    FHandWork& H=Hands;
    H.Holding=Pressed;
    if(Pressed) { H.Down=H.Cursor; H.Dragged=false; }
    if(H.Task==Chore::Reception)
    {
        const int32 Button=FReception::Button(H.Cursor);
        // A press on Confirm or Next morning during a walk is ignored, so releasing it after the next
        // guest steps up cannot charge or check them in by accident.
        if(Pressed) H.Grab=Walking() && Button>=4?INDEX_NONE:Button;
        else if(H.Grab!=INDEX_NONE && Button==H.Grab)
        {
            const FString Result=DeskClick(Button);
            UpdateSign();
            return Result;
        }
        return {};
    }
    if(H.Task==Chore::Computer)
    {
        const int32 Button=FSupplier::Button(H.Cursor);
        if(Pressed) H.Grab=Button;
        else if(H.Grab!=INDEX_NONE && Button==H.Grab)
        {
            H.Grab=INDEX_NONE;
            return ShopClick(Button);
        }
        return {};
    }
    if(H.Task==Chore::Stockroom) { StockGrip(Pressed); return {}; }
    if(!Pressed && H.Task==Chore::Trash && H.Grab!=INDEX_NONE && !H.Dragged)
    {
        if(H.Grab==2) return FinishWork();
        Toss(H.Grab);
    }
    H.Grab=INDEX_NONE;
    if(Pressed)
    {
        H.Down=H.Cursor;
        for(const auto& G:H.Guides)
        {
            if((G.From-H.Cursor).Size()>G.Radius && !(H.Task==Chore::Trash && G.Item==2 && H.OverBin())) continue;
            H.Grab=G.Item;
            H.Down=H.Cursor;
            const auto& P=Partial[H.Room];
            H.StartAmount=H.Task==Chore::Bed?(P.Strip<1?P.Strip:P.Spread):P.Lift;
            break;
        }
    }
    UpdateTools(H.Room);
    return {};
}

void AMotelSite::Wipe(FVector2D From,FVector2D To)
{
    const int32 I=Hands.Room;
    const auto& Marks=Fixtures[I].Grime->GetAttachChildren();
    auto& Cleaned=Partial[I].Wiped;
    for(int32 J=0;J<Marks.Num();++J)
    {
        if(Cleaned.Contains(J)) continue;
        const FVector P=Marks[J]->GetRelativeLocation();
        const double Radius=P.Z>105?45.:50.;
        if(DistanceToStroke(Hands.Project(P),From,To)<=Radius) Cleaned.Add(J);
    }
}

FString AMotelSite::MoveTool(FVector2D Delta)
{
    if(!Working()) return {};
    auto& H=Hands;
    const FVector2D Previous=H.Cursor;
    H.Cursor.X=FMath::Clamp(H.Cursor.X+Delta.X,-614.,614.);
    H.Cursor.Y=FMath::Clamp(H.Cursor.Y+Delta.Y,-337.,337.);
    if((Previous-H.Cursor).IsNearlyZero()) return {};
    if(H.Holding && (H.Down-H.Cursor).Size()>12.) H.Dragged=true;
    if(H.Task==Chore::Reception || H.Task==Chore::Computer) return {};
    if(H.Task==Chore::Stockroom)
    {
        if(H.Grab!=INDEX_NONE) DisplayStock();
        return {};
    }
    FWorkProgress& P=Partial[H.Room];
    if(H.Holding && H.Task==Chore::Sink)
    {
        Wipe(Previous,H.Cursor);
        if(P.Wiped.Num()==H.Spots) return FinishWork();
    }
    else if(H.Grab!=INDEX_NONE && H.Task==Chore::Repair)
    {
        if(DistanceToStroke(H.Project(Socket),Previous,H.Cursor)<50) return FinishWork();
    }
    else if(H.Grab!=INDEX_NONE)
    {
        if(H.Task==Chore::Bed || (H.Task==Chore::Trash && H.Grab==2))
        {
            const bool Bed=H.Task==Chore::Bed;
            const bool Strip=Bed && P.Strip<1;
            float& Amount=Bed?(Strip?P.Strip:P.Spread):P.Lift;
            const double Distance=Bed?
                (H.Project({263,317,86})-H.Project({427,317,85})).Size():100.;
            const float Pull=(H.Cursor.Y-H.Down.Y)*(Strip?1:-1)/Distance;
            Amount=FMath::Clamp(H.StartAmount+Pull,0.f,1.f);
            if(Amount>=.89f)
            {
                Amount=1;
                if(!Strip) return FinishWork();
                H.Grab=INDEX_NONE;
            }
        }
        else
        {
            const bool Trash=H.Task==Chore::Trash;
            const FVector2D Target=H.Project(Trash?BinTop:OnShelf[H.Grab]);
            if(Trash)
            {
                if(H.OverBin() || DistanceToStroke({0,-55},Previous,H.Cursor)<=96)
                    Toss(H.Grab);
            }
            else if(DistanceToStroke(Target,Previous,H.Cursor)<62)
            {
                P.Placed|=1<<H.Grab;
                H.Grab=INDEX_NONE;
                if(P.Placed==3) return FinishWork();
            }
        }
    }
    if(H.Holding) UpdateGuide();
    UpdateTools(H.Room);
    return {};
}

// Position the actual room objects. Props held in front of the lens do not block the player.
void AMotelSite::UpdateTools(int32 I)
{
    auto& F=Fixtures[I];
    const auto& R=Rooms[I];
    const auto& P=Partial[I];
    const auto& H=Hands;
    const FVector Origin(0,I*460.,0);
    // Only a room chore counts as work in this room; the desk, store and shelf screens also set
    // Hands.Room, and must not stop room 101's props from refreshing after a checkout.
    const uint8 Task=I==H.Room && (H.Task&(Chore::Full|Chore::Repair))?H.Task:0;
    const bool Idle=Task==0;
    if(Idle || Task==Chore::Sink)
    {
        const auto& Marks=F.Grime->GetAttachChildren();
        F.Grime->SetVisibility(R.Needs(Chore::Sink));
        for(int32 J=0;J<Marks.Num();++J)
        {
            auto* M=CastChecked<UPrimitiveComponent>(Marks[J]);
            const bool Visible=R.Needs(Chore::Sink)&&!P.Wiped.Contains(J);
            if(M->IsVisible()!=Visible) M->SetVisibility(Visible);
            if(M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)
                M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
        if(Task==Chore::Sink)
        {
            const FVector Ray=H.Ray(H.Cursor);
            const FVector Glass=H.Eye+Ray*((484-H.Eye.X)/FMath::Max(.1,Ray.X));
            const bool Counter=Glass.Z<107;
            FVector Pos=Counter?H.Eye+Ray*((96.5-H.Eye.Z)/FMath::Min(-.01,Ray.Z)):Glass;
            const bool InRange=Pos.Y>4 && Pos.Y<133 && Pos.Z<226 && Pos.X>410;
            Cloth->SetVisibility(H.Holding&&InRange,true);
            if(H.Holding && InRange)
            {
                const float Roll=FMath::Clamp(float(H.Cursor.X)*.09f,-18.f,18.f);
                Cloth->SetRelativeLocationAndRotation(Origin+Pos,FRotator(Counter?-90:0,0,Roll));
            }
        }
    }
    if(Idle || Task==Chore::Bed)
    {
        const bool Dirty=R.Needs(Chore::Bed);
        const float Remaining=FMath::Max(.05f,1-P.Strip);
        F.Laundry->SetRelativeScale3D({Remaining,1.,1.+P.Strip});
        F.Laundry->SetRelativeLocation(Origin+FVector(259+90*Remaining,317,74));
        ShowGroup(F.Laundry,Dirty && P.Strip<1);
        const float Length=Dirty?.12f+.88f*P.Spread:1.f;
        F.CleanBed->SetRelativeLocation(Origin+FVector(250.5+116.5*Length,317,72));
        F.CleanBed->SetRelativeScale3D({Length,1.,1.});
        ShowGroup(F.CleanBed,!Dirty || P.Strip==1);
    }
    if(Idle || Task==Chore::Trash)
    {
        const bool Dirty=R.Needs(Chore::Trash);
        F.Trash->SetRelativeLocation(Origin+FVector(148,412,32*P.Lift));
        ShowGroup(F.Trash,Dirty);
        for(int32 J=0;J<2;++J)
        {
            auto* Item=J?F.Carton.Get():F.Can.Get();
            const bool Held=Task==Chore::Trash && H.Grab==J;
            const bool Collected=(P.Collected&(1<<J))!=0;
            const float T=Task==Chore::Trash?H.Flight[J]:1.f;
            FVector Pos=Litter[J];
            if(Held)
            {
                const FVector2D Offset=H.Cursor-H.Down;
                const double Lift=FMath::Min(24.,Offset.Size()*.35);
                Pos=H.AtDepth(H.Project(Pos)+Offset,Pos-H.Aim.Vector()*Lift);
                Pos.Z=FMath::Max(Pos.Z,11.);
            }
            else if(Collected)
            {
                FVector End(148+(J?-12.:11.),410,75+32*P.Lift);
                Pos=FMath::Lerp(H.TossFrom[J],End,T);
                Pos.Z+=4.*T*(1.-T)*39.;
            }
            Item->SetRelativeLocationAndRotation(Origin+Pos,FRotator(Collected && !J?T*66.:0.,Collected?T*16.:0.,0.));
            ShowGroup(Item,Dirty);
            if(Held || Collected) for(USceneComponent* C:Item->GetAttachChildren())
                CastChecked<UPrimitiveComponent>(C)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
    }
    if(Idle || Task==Chore::Repair)
    {
        // A blown bulb keeps the lamp dark until it is replaced.
        if(R.Needs(Chore::Repair) && F.Lamp->IsVisible())
        {
            F.Lamp->SetVisibility(false);
            F.Shade->SetMaterial(0,Color("77705F"));
        }
        const bool InUse=Task==Chore::Repair;
        F.Bulb->SetVisibility(InUse);
        if(InUse)
            F.Bulb->SetRelativeLocation(Origin+(H.Grab==0?H.AtDepth(H.Cursor,SpareBulb):SpareBulb));
    }
    if(Idle || Task==Chore::Towels)
    {
        const bool InUse=Task==Chore::Towels;
        F.Tray->SetVisibility(InUse,true);
        for(int32 J=0;J<2;++J)
        {
            auto* Item=J?F.Soap.Get():F.Stack.Get();
            const bool Placed=!R.Needs(Chore::Towels) || (P.Placed&(1<<J));
            const bool Held=InUse && H.Grab==J;
            const FVector Position=Held?H.AtDepth(H.Cursor,OnTray[J]):(Placed?OnShelf[J]:OnTray[J]);
            Item->SetRelativeLocation(Origin+Position);
            ShowGroup(Item,Placed || InUse);
            if(!Placed) for(USceneComponent* C:Item->GetAttachChildren())
                CastChecked<UPrimitiveComponent>(C)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
    }
}

