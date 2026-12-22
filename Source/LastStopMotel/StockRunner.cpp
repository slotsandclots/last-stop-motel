#include "StockRunner.h"
#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
    // The runner waits just inside the lobby entrance, clear of the doorway, the shelf and the desk walkway.
    const FVector RunnerHome(55,-530,0);
    // Beside the supply shelf, by the cart, so the owner's view of the shelf stays clear.
    const FVector ShelfSide(245,-715,0);
    const FVector ShelfCentre(119,-790,0);
    // In front of the drinks machine past Room 104, a step back from where the handyman mends it.
    const FVector MachineFront(45,1985,0);
    // Lobby side of the entrance, the walkway outside it, and where the walkway meets the drinks corner.
    const FVector LobbyIn(150,-381,0), WalkOut(-100,-381,0);
    const FVector CornerOut(-100,1985,0), SouthOut(-100,-900,0);
    // Round the lobby end of the front desk, for a box left on the staff side.
    const FVector DeskFront(150,-540,0), DeskBack(330,-540,0);
    // The victory lap: once round the roadside sign.
    const FVector LapPoints[]={{-180,-330,0},{-400,-330,0},{-400,-660,0},{-180,-660,0},{-180,-330,0}};
    constexpr int32 LapCount=UE_ARRAY_COUNT(LapPoints);

    // The parts of the property the runner crosses between: the open walkway and lot, the lobby, the drinks
    // corner, and the strip south of the building. Boxes are never left in guest rooms.
    enum class EGround : uint8 { Open, Lobby, Corner, South };
    EGround GroundAt(const FVector& P)
    {
        return P.X<=0?EGround::Open:P.Y>0?EGround::Corner:P.Y<-827?EGround::South:EGround::Lobby;
    }
    bool BehindDesk(const FVector& P) { return P.X>190 && P.Y>-500; }
    // Where a box that no longer fits is put down: along the lobby's window wall, or beside the ice machine.
    FVector PutDownSpot(int32 Item)
    {
        return Item==FVending::BoxItem?FVector(285,1965,0):FVector(45,-600-55*Item,0);
    }
}

void AMotelSite::BuildRunner()
{
    const FString Skin=TEXT("8A5638"), Hair=TEXT("1F1A1C"), Vest=TEXT("E3C52B"), Shirt=TEXT("2C4A7A"), Shorts=TEXT("4A4F57");
    const int32 Mark=BuiltParts.Num();
    auto* Body=Part(NewObject<USceneComponent>(this),RunnerHome);
    RunnerRig.Body=Body;
    auto Round=[&](FVector P,FVector D,FString Tint,USceneComponent* Parent=nullptr)
    {
        return Box(P,D,Tint,NAME_None,Parent?Parent:Body,Ball,false);
    };
    auto Trim=[&](FVector P,FVector D,FString Tint,USceneComponent* Parent=nullptr)
    {
        return Box(P,D,Tint,NAME_None,Parent?Parent:Body,nullptr,false);
    };
    // A bright yellow work vest over a blue shirt, grey shorts and a cream sweatband, so the runner never reads as
    // a guest, one of the other staff.
    Round({0,0,111},{34,50,68},Vest);
    Round({0,0,89},{31,45,31},Shorts);
    Trim({16.5,0,112},{2,36,5},"FFF1CA");
    Trim({16.5,0,98},{2,34,5},"FFF1CA");
    Round({0,0,140},{18,19,25},Skin);
    Round({0,0,157},{36,40,44},Skin);
    Round({-5,0,168},{36,43,28},Hair);
    Round({-14,0,157},{20,40,34},Hair);
    Round({0,0,169},{38.5,43.5,8},"FFF1CA");
    for(int32 J=0;J<2;++J)
    {
        const double Side=J?1.:-1.;
        Round({1,19*Side,154},{7,5,10},Skin);
        Round({16.4,Side*7.3,157},{3.8,4.6,6.1},"25202A");
        Round({18.2,Side*7.3-.4,158.1},{.9,1.4,1.5},"FFF8DC");
        auto* Leg=Part(NewObject<USceneComponent>(this),{0,Side*10,86},Body);
        RunnerRig.Legs[J]=Leg;
        Round({0,0,-21},{20,20,54},Shorts,Leg);
        Round({-.5,0,-57},{15,15,51},Skin,Leg);
        Round({5,0,-79},{29,17,14},"D23C32",Leg);
        auto* Arm=Part(NewObject<USceneComponent>(this),{0,Side*23,130},Body);
        RunnerRig.Arms[J]=Arm;
        Round({0,0,-15},{17,16,44},Shirt,Arm);
        Round({2,0,-41},{14,14,36},Skin,Arm)->SetRelativeRotation({12,0,0});
        Round({6,0,-60},{12,11,17},Skin,Arm);
    }
    Round({18,0,152},{6,5,5},Skin);
    Round({15.65,0,146.3},{2,7,1.5},"783B34");
    // Before the box is built, so the box stays in view when the modelled runner takes over.
    DressFigure(RunnerRig,TEXT("Runner"),Mark,true);
    // The box between the runner's hands, with the same coloured stripes as the ones at the door.
    RunnerBox=Part(NewObject<USceneComponent>(this),{45,0,108},Body);
    Box({0,0,0},{34,40,28},"C99A62",NAME_None,RunnerBox,nullptr,false);
    Box({0,0,14.3},{7,40,.8},"E7C690",NAME_None,RunnerBox,nullptr,false);
    for(int32 J=0;J<2;++J)
        RunnerStripes[J]=Box({0,J?20.3:-20.3,0},{30,.8,8},"C26C3B",NAME_None,RunnerBox,nullptr,false);
    Body->SetVisibility(false,true);
}

void AMotelSite::ShowRunner(bool Visible)
{
    if(!RunnerRig.Body) return;
    RunnerRoute.Reset();
    RunnerGoal=ERunnerGoal::Home;
    RunnerAim=RunnerHome;
    RunnerPace=0;
    RunnerRig.Body->SetRelativeLocationAndRotation(RunnerHome,FRotator(0,-30,0));
    for(int32 J=0;J<2;++J)
    {
        RunnerRig.Arms[J]->SetRelativeRotation(FRotator::ZeroRotator);
        RunnerRig.Legs[J]->SetRelativeRotation(FRotator::ZeroRotator);
    }
    RunnerRig.Body->SetVisibility(Visible,true);
    ShowRunnerBox();
}

void AMotelSite::ShowRunnerBox()
{
    if(!RunnerBox) return;
    const bool Held=Runner.Hired() && Runner.Carry!=INDEX_NONE;
    if(Held)
        for(UStaticMeshComponent* Stripe:RunnerStripes) Stripe->SetMaterial(0,Color(FSupplier::Accent(Parcels[Runner.Carry].Item)));
    RunnerBox->SetVisibility(Held,true);
}

FRunnerView AMotelSite::RunnerView() const
{
    return FRunnerView{Register,Store,Vending,Parcels,MaxParcels,HeldParcel,Shipments,Supplier.Cart,
        Hands.Task==Chore::Stockroom,Hands.Task==Chore::Computer};
}

FVector AMotelSite::RunnerPlace() const
{
    switch(Runner.Goal)
    {
    case ERunnerGoal::Box:
        return Runner.Target!=INDEX_NONE?FVector(Parcels[Runner.Target].Spot.X,Parcels[Runner.Target].Spot.Y,0):RunnerHome;
    case ERunnerGoal::Shelf: return ShelfSide;
    case ERunnerGoal::Machine: return MachineFront;
    case ERunnerGoal::Lap: return LapPoints[LapCount-1];
    // Wherever they are: no need to go anywhere.
    case ERunnerGoal::Here: return RunnerAim;
    default: return RunnerHome;
    }
}

void AMotelSite::RouteRunner()
{
    RunnerAim=RunnerPlace();
    RunnerGoal=Runner.Goal;
    RunnerRoute.Reset();
    if(RunnerGoal==ERunnerGoal::Here || !RunnerRig.Body) return;
    const bool Lap=RunnerGoal==ERunnerGoal::Lap;
    const FVector Here=RunnerRig.Body->GetRelativeLocation()*FVector(1,1,0);
    const FVector To=Lap?LapPoints[0]:RunnerAim;
    const EGround From=GroundAt(Here), Into=GroundAt(To);
    if(From!=Into)
    {
        // Out to the walkway by the nearest way, along it, then in where the job is.
        if(From==EGround::Lobby)
        {
            if(BehindDesk(Here)) { RunnerRoute.Add(DeskBack); RunnerRoute.Add(DeskFront); }
            RunnerRoute.Add(LobbyIn);
            RunnerRoute.Add(WalkOut);
        }
        else if(From==EGround::Corner) RunnerRoute.Add(CornerOut);
        else if(From==EGround::South) RunnerRoute.Add(SouthOut);
        if(Into==EGround::Lobby)
        {
            RunnerRoute.Add(WalkOut);
            RunnerRoute.Add(LobbyIn);
            if(BehindDesk(To)) { RunnerRoute.Add(DeskFront); RunnerRoute.Add(DeskBack); }
        }
        else if(Into==EGround::Corner) RunnerRoute.Add(CornerOut);
        else if(Into==EGround::South) RunnerRoute.Add(SouthOut);
    }
    else if(From==EGround::Lobby && BehindDesk(Here)!=BehindDesk(To))
    {
        RunnerRoute.Add(BehindDesk(Here)?DeskBack:DeskFront);
        RunnerRoute.Add(BehindDesk(Here)?DeskFront:DeskBack);
    }
    if(Lap)
    {
        for(const FVector& Point:LapPoints) RunnerRoute.Add(Point);
        return;
    }
    if(RunnerGoal!=ERunnerGoal::Box) { RunnerRoute.Add(To); return; }
    // Stop at arm's length from a box, on the side the runner comes from.
    const FVector Before=RunnerRoute.Num()?RunnerRoute.Last():Here;
    const FVector Back=Before-To;
    if(Back.Size()>50) RunnerRoute.Add(To+Back.GetSafeNormal()*50);
}

bool AMotelSite::TickRunner(float Dt)
{
    if(!Runner.Hired() || !RunnerRig.Body) return false;
    auto* Root=RunnerRig.Body.Get();
    const bool There=RunnerRoute.IsEmpty() && RunnerGoal==Runner.Goal && RunnerAim.Equals(RunnerPlace(),1.);
    const bool WasLap=Runner.OnLap;
    const FRunnerTask Task=Runner.Work(Dt,RunnerView(),There);
    bool Clear=true;
    if(Task.Job==ERunnerJob::PutDown)
    {
        // Never set a box down on the owner's toes: wait until they step away.
        const APlayerController* PC=GetWorld()->GetFirstPlayerController();
        const APawn* OwnerPawn=PC?PC->GetPawn():nullptr;
        if(OwnerPawn)
            Clear=FVector::Dist2D(GetActorTransform().InverseTransformPosition(OwnerPawn->GetActorLocation()),PutDownSpot(Task.Item))>90;
    }
    if(Task.Job!=ERunnerJob::None && Clear && Runner.Do(Task,Register,Store,Vending,Parcels,PutDownSpot(Task.Item)))
    {
        if(Task.Job==ERunnerJob::Order)
        {
            FShipment Order;
            Order.Items.Add(Task.Item);
            Order.Arrives=GetWorld()->GetTimeSeconds()+Tools.DeliveryWait(DeliverySeconds);
            Shipments.Add(MoveTemp(Order));
            ScheduleDelivery();
            // Every dollar spent is told, even when several orders go in while the owner is busy up close.
            ++RunnerCases;
            RunnerSpent+=FStockRunner::CasePrice(Task.Item);
            RunnerNews=RunnerCases==1?FString::Printf(TEXT("Runner ordered %s  /  $%d"),FStockRunner::Lower(Task.Item),RunnerSpent):
                FString::Printf(TEXT("Runner ordered %d cases  /  $%d"),RunnerCases,RunnerSpent);
        }
        else
        {
            if(Task.Job==ERunnerJob::Load)
            {
                ShowMachines();
                if(RunnerNews.IsEmpty()) RunnerNews=FString::Printf(TEXT("Runner filled the drinks machine  /  %d"),Vending.Stock);
            }
            DisplayStock();
            ShowParcels();
            ShowRunnerBox();
        }
    }
    if(Runner.OnLap && !WasLap && RunnerNews.IsEmpty()) RunnerNews=TEXT("Box shelved!  /  Victory lap round the sign");
    // Head for the next job, or for a box that has been moved since setting off.
    if(RunnerGoal!=Runner.Goal || !RunnerAim.Equals(RunnerPlace(),1.)) RouteRunner();

    const bool Holding=Runner.Carry!=INDEX_NONE;
    const bool Cheering=Runner.State==ERunnerState::Lapping;
    // Arms forward round a box, up in the air on a victory lap, one at the ear on the phone.
    auto Reach=[&](int32 J,float Swing)
    {
        const float Pitch=Holding?70.f:Cheering?160.f+12.f*Swing:Runner.State==ERunnerState::Ordering && J==1?140.f:-Swing*24.f;
        RunnerRig.Arms[J]->SetRelativeRotation(FRotator(Pitch,0,0));
    };
    const FVector Here=Root->GetRelativeLocation()*FVector(1,1,0);
    if(RunnerRoute.Num())
    {
        const FVector Dir=RunnerRoute[0]-Here;
        const FRotator Facing=Dir.IsNearlyZero(.1)?Root->GetRelativeRotation():
            FMath::RInterpConstantTo(Root->GetRelativeRotation(),Dir.Rotation(),Dt,540);
        const bool Turning=!Dir.IsNearlyZero(.1) && FMath::Abs(FRotator::NormalizeAxis(Dir.Rotation().Yaw-Facing.Yaw))>45;
        const float Travel=Turning?0.f:(Holding?FStockRunner::CarrySpeed:FStockRunner::JogSpeed)*Dt;
        const FVector Pos=Here+Dir.GetClampedToMaxSize(Travel);
        RunnerPace+=Travel*UE_PI/88.f;
        Root->SetRelativeLocationAndRotation(Pos+FVector(0,0,RunnerRig.Mesh?0.:4*FMath::Abs(FMath::Sin(RunnerPace))),Facing);
        RunnerRig.Gait=Holding?TEXT("A_Carry"):Cheering?TEXT("A_Cheer"):TEXT("A_Walk");
        Stride(RunnerRig,RunnerPace*88.f/UE_PI);
        for(int32 J=0;J<2;++J)
        {
            const float Swing=(J?1.f:-1.f)*FMath::Sin(RunnerPace);
            RunnerRig.Legs[J]->SetRelativeRotation(FRotator(34*Swing,0,0));
            Reach(J,Swing);
        }
        if(Pos.Equals(RunnerRoute[0],.1)) RunnerRoute.RemoveAt(0);
        return true;
    }
    // Standing still: face the work, with a small busy sway while stocking the shelf.
    const FRotator Now=Root->GetRelativeRotation();
    FRotator Goal=Now;
    if(RunnerGoal==ERunnerGoal::Home) Goal=FRotator(0,-30,0);
    else if(RunnerGoal==ERunnerGoal::Machine) Goal=FRotator(0,-90,0);
    else if(RunnerGoal==ERunnerGoal::Shelf) Goal=(ShelfCentre-Here).Rotation();
    else if(RunnerGoal==ERunnerGoal::Box && !(RunnerAim-Here).IsNearlyZero(1.)) Goal=(RunnerAim-Here).Rotation();
    Root->SetRelativeLocationAndRotation(Here,FMath::RInterpConstantTo(Now,Goal,Dt,360));
    const bool Busy=Runner.State==ERunnerState::Refilling;
    RunnerPace=Busy?RunnerPace+Dt*7.f:0.f;
    Animate(RunnerRig,Busy?FName(TEXT("A_Stock")):Holding?FName(TEXT("A_Hold")):
        Runner.State==ERunnerState::Ordering?FName(TEXT("A_Phone")):RunnerRig.Idle);
    for(int32 J=0;J<2;++J)
    {
        RunnerRig.Legs[J]->SetRelativeRotation(FRotator::ZeroRotator);
        if(Busy) RunnerRig.Arms[J]->SetRelativeRotation(FRotator(60+14*FMath::Sin(RunnerPace+J*1.7f),0,0));
        else Reach(J,0.f);
    }
    return true;
}

FString AMotelSite::RunnerStatus() const
{
    return Runner.Status(RunnerView());
}

FString AMotelSite::TakeRunnerNews()
{
    FString Note=RunnerNews;
    RunnerNews.Empty();
    RunnerCases=RunnerSpent=0;
    return Note;
}

void AMotelSite::SendRunnerHome()
{
    // A box in the runner's hands goes back where it was picked up.
    Runner.LetGo();
    ShowRunner(false);
    ShowParcels();
}

void AMotelSite::RunnerClick(int32 Button)
{
    auto& S=Supplier;
    if(Button==FSupplier::RunnerTab)
    {
        S.RunnerPage=!S.RunnerPage;
        S.Note.Empty();
        return;
    }
    if(Button==FSupplier::RunnerOrders)
    {
        Runner.Orders=!Runner.Orders;
        S.Note=Runner.Orders?TEXT("Automatic orders are on. They're paid from what you can spend."):
            TEXT("Automatic orders are off. The runner still carries whatever you order.");
        return;
    }
    if(Runner.Hired())
    {
        SendRunnerHome();
        Register.Dismiss(Crew::Runner);
        S.Note=(Register.Worked>>Crew::Runner)&1?FString::Printf(TEXT("The runner has gone home. Today's $%d is still paid tonight."),FStockRunner::Wage):
            FString(TEXT("The runner has gone home."));
        return;
    }
    if(!CanHireRunner())
    {
        S.Note=FString::Printf(TEXT("Hire a %s first. Stock is the next job to hand over after that."),FStockRunner::AfterText());
        return;
    }
    const int32 Back=Register.RunnerBackPay;
    if(!Register.Employ(Crew::Runner))
    {
        S.Note=Back?FString::Printf(TEXT("Not enough cash. They're owed $%d back pay first, then today's $%d. You can spend $%d."),
                Back,FStockRunner::Wage,Register.Spendable()):
            FString::Printf(TEXT("Not enough cash. Today's $%d wage is kept in the till, and you can spend $%d."),
                FStockRunner::Wage,Register.Spendable());
        return;
    }
    // A new runner's dice start from the day and the till they jogged in on, like the clerk's.
    if(!Runner.Days)
    {
        Runner.Seed^=uint32(Register.Day)*2654435761u^uint32(Register.Books.Cash)*40503u;
        if(!Runner.Seed) Runner.Seed=FStockRunner{}.Seed;
    }
    Runner.Hire();
    ShowRunner(true);
    SetActorTickEnabled(true);
    S.Note=Back?FString::Printf(TEXT("Hired, with $%d back pay settled. $%d is paid each time you end the night."),Back,FStockRunner::Wage):
        FString::Printf(TEXT("Hired. $%d is paid each time you end the night. They start on the boxes now."),FStockRunner::Wage);
}
