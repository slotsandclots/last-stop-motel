#include "Clerk.h"
#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
    // The clerk stands on the staff side of the counter, facing the guest who waits across it,
    // clear of the computer and of the spot the owner works the desk from.
    const FVector ClerkPost(332,-300+FReception::DeskShift,0);
    const FRotator ClerkFacing(0,180,0);
}

void AMotelSite::BuildClerk()
{
    const FString Skin=TEXT("D9A37C"), Hair=TEXT("5A3B2A"), Vest=TEXT("8E2F3A"), Shirt=TEXT("F4E9D2"), Trousers=TEXT("2B2F3A");
    const int32 Mark=BuiltParts.Num();
    auto* Body=Part(NewObject<USceneComponent>(this),ClerkPost);
    ClerkRig.Body=Body;
    Body->SetRelativeRotation(ClerkFacing);
    auto Round=[&](FVector P,FVector D,FString Tint,USceneComponent* Parent=nullptr)
    {
        return Box(P,D,Tint,NAME_None,Parent?Parent:Body,Ball,false);
    };
    auto Trim=[&](FVector P,FVector D,FString Tint,USceneComponent* Parent=nullptr)
    {
        return Box(P,D,Tint,NAME_None,Parent?Parent:Body,nullptr,false);
    };
    // A burgundy vest over a cream shirt, with a gold name tag, so the clerk never reads as a guest
    // or as the housekeeper in teal.
    Round({0,0,111},{34,50,68},Vest);
    Round({0,0,89},{31,45,31},Trousers);
    Trim({16.5,0,116},{2,14,40},Shirt);
    Trim({17.4,0,128},{1.5,6,10},"2B2F3A");
    Trim({17.6,-13,122},{1,10,4},"D9A13B");
    Round({0,0,140},{18,19,25},Skin);
    // The head sits on its own pivot at the neck, so it can nod forward for a nap.
    auto* Head=Part(NewObject<USceneComponent>(this),{0,0,140},Body);
    ClerkHead=Head;
    Round({0,0,17},{36,40,44},Skin,Head);
    Round({-5,0,27},{37,43,30},Hair,Head);
    Round({-13,0,16},{21,41,36},Hair,Head);
    Round({8,-8,31},{16,24,12},Hair,Head);
    for(int32 J=0;J<2;++J)
    {
        const double Side=J?1.:-1.;
        Round({1,19*Side,14},{7,5,10},Skin,Head);
        Round({16.4,Side*7.3,17},{3.8,4.6,6.1},"25202A",Head);
        Round({18.2,Side*7.3-.4,18.1},{.9,1.4,1.5},"FFF8DC",Head);
        auto* Leg=Part(NewObject<USceneComponent>(this),{0,Side*10,86},Body);
        ClerkRig.Legs[J]=Leg;
        Round({0,0,-21},{20,20,54},Trousers,Leg);
        Round({-.5,0,-57},{16,16,51},Trousers,Leg);
        Round({5,0,-79},{29,17,14},"2B2B2E",Leg);
        auto* Arm=Part(NewObject<USceneComponent>(this),{0,Side*23,130},Body);
        ClerkRig.Arms[J]=Arm;
        Round({0,0,-15},{17,16,44},Shirt,Arm);
        Round({2,0,-41},{14,14,36},Shirt,Arm)->SetRelativeRotation({12,0,0});
        Round({6,0,-60},{12,11,17},Skin,Arm);
    }
    Round({18,0,12},{6,5,5},Skin,Head);
    Round({15.65,0,6.3},{2,5,1.5},"783B34",Head);
    // Before the label below, which stays on show over the finished character.
    DressFigure(ClerkRig,TEXT("Clerk"),Mark,true);
    // Shown over the clerk's head during a nap. The text faces the lobby, as the clerk does.
    ClerkSnore=Label(TEXT("z z z"),{6,0,196},13,"FFF2CB",0,Body);
    Body->SetVisibility(false,true);
}

void AMotelSite::ShowClerk(bool Visible)
{
    if(!ClerkRig.Body) return;
    ClerkPace=0;
    ClerkRig.Body->SetRelativeLocationAndRotation(ClerkPost,ClerkFacing);
    for(int32 J=0;J<2;++J)
    {
        ClerkRig.Arms[J]->SetRelativeRotation(FRotator::ZeroRotator);
        ClerkRig.Legs[J]->SetRelativeRotation(FRotator::ZeroRotator);
    }
    ClerkHead->SetRelativeRotation(FRotator::ZeroRotator);
    ClerkRig.Body->SetVisibility(Visible,true);
    ClerkSnore->SetVisibility(false);
    Animate(ClerkRig,ClerkRig.Idle);
}

int32 AMotelSite::OwnerDoorway() const
{
    const UWorld* World=GetWorld();
    const APlayerController* PC=World?World->GetFirstPlayerController():nullptr;
    const APawn* OwnerPawn=PC?PC->GetPawn():nullptr;
    if(!OwnerPawn) return INDEX_NONE;
    const FVector P=GetActorTransform().InverseTransformPosition(OwnerPawn->GetActorLocation());
    return FDeskClerk::RoomHolding(P.X,P.Y);
}

bool AMotelSite::TickClerk(float Dt)
{
    if(!Clerk.Hired() || !ClerkRig.Body) return false;
    // The desk can't be worked while a guest is still walking away from it or the owner is using it.
    const bool Free=!Walking() && Hands.Task!=Chore::Reception && !ClerkWaits(Dt);
    const int32 Avoid=OwnerDoorway();
    const float Rate=FDeskClerk::ServeSeconds/FMath::Max(.1f,ClerkServeSeconds);
    Clerk.Saving=HoldsRoom();
    Clerk.Keep=Clerk.Saving?LateDesk.Keeps(Register,Rooms,Themes):INDEX_NONE;
    const FClerkTask Task=Clerk.Work(Dt*Rate,Register,Rooms,Avoid,Free,&Regulars,&Themes);
    if(Task.Job!=EClerkJob::None && Free)
    {
        // The figure at the counter is always the guest the desk is dealing with.
        if(VisibleGuest!=Register.Customer()) ShowCustomer();
        FString Line;
        if(Task.Job==EClerkJob::WakeUp)
        {
            if(Register.Answer(Task.Room,GuestAsk::WakeUp))
                Line=FString::Printf(TEXT("Clerk booked Room %d's wake-up call"),101+Task.Room);
        }
        else if(VisibleGuest!=INDEX_NONE)
        {
            // Short notices: the reasons behind a review are in the Tab panel and the day's summary.
            if(Task.Job==EClerkJob::Bill)
            {
                if(!CollectBill(Task.Room,true).IsEmpty())
                {
                    const FReceipt& Bill=Register.Receipts.Last();
                    Line=FString::Printf(TEXT("Clerk  /  %d paid $%d  /  %d of 5 stars"),101+Task.Room,Bill.Amount,Bill.Stars);
                }
            }
            else if(!CheckInGuest(Task.Room,true).IsEmpty())
            {
                const FStay& Stay=Register.Stays[Task.Room];
                // Over what they walked in hoping to pay: the clerk's charm at work.
                const bool Charmed=Stay.Rate>Stay.Budget-FDeskClerk::Charm;
                Line=FString::Printf(TEXT("Clerk  /  %s to Room %d%s"),FReception::Profile(Stay.Visitor).Name,101+Task.Room,
                    Charmed?TEXT("  /  charmed"):TEXT(""));
            }
        }
        if(!Line.IsEmpty()) DeskNews=Line;
    }
    if(Clerk.Naps!=ClerkNaps)
    {
        ClerkNaps=Clerk.Naps;
        DeskNews=TEXT("The clerk has nodded off at the desk");
    }
    // Head down and snoring through a nap; a small busy sway of the arms while serving.
    const bool Napping=Clerk.State==EClerkState::Napping;
    const bool Busy=Clerk.State==EClerkState::Serving && Free;
    ClerkPace=Busy||Napping?ClerkPace+Dt*(Napping?1.6f:6.f):0.f;
    Animate(ClerkRig,Napping?FName(TEXT("A_Nap")):Busy?FName(TEXT("A_Serve")):ClerkRig.Idle);
    ClerkHead->SetRelativeRotation(FMath::RInterpConstantTo(ClerkHead->GetRelativeRotation(),
        FRotator(Napping?-34.f+3.f*FMath::Sin(ClerkPace):0.f,0,0),Dt,90));
    ClerkSnore->SetVisibility(Napping);
    if(Napping) ClerkSnore->SetRelativeLocation({6,0,196+4*FMath::Sin(ClerkPace)});
    for(int32 J=0;J<2;++J)
        ClerkRig.Arms[J]->SetRelativeRotation(Busy?FRotator(-38+10*FMath::Sin(ClerkPace+J*1.7f),0,0):FRotator::ZeroRotator);
    return true;
}

FString AMotelSite::ClerkStatus() const
{
    if(Clerk.Hired() && Hands.Task==Chore::Reception && Clerk.State!=EClerkState::Napping)
        return TEXT("Standing by while you use the desk");
    if(Clerk.Hired() && Clerk.State!=EClerkState::Napping && (Hands.Task==Chore::Breakfast || (Kitchen.Ready(Register) && BreakfastShow.HeldDay==Register.Day && BreakfastShow.Held<FBreakfast::ClerkWaits)))
        return TEXT("Giving you time to make breakfast");
    return Clerk.Status(Register,Rooms,OwnerDoorway(),&Regulars);
}

FString AMotelSite::TakeDeskNews()
{
    if(!BreakfastNews.IsEmpty())
    {
        const FString Served=BreakfastNews;
        BreakfastNews.Empty();
        return Served;
    }
    FString Note=DeskNews;
    DeskNews.Empty();
    // The runner's news takes its turn after the clerk's.
    return Note.IsEmpty()?TakeRunnerNews():Note;
}

void AMotelSite::SendHome(uint8 Jobs)
{
    if((Jobs>>Crew::Handyman)&1)
    {
        Handyman.LetGo();
        ShowHandyman(false);
    }
    if((Jobs>>Crew::Clerk)&1)
    {
        Clerk.LetGo();
        ShowClerk(false);
    }
    if((Jobs>>Crew::Runner)&1) SendRunnerHome();
    if((Jobs>>Crew::Auditor)&1) ShowNightDesk();
    if((Jobs>>Crew::Housekeeper)&1)
    {
        Staff.LetGo();
        ShowKeeper(false);
    }
}

void AMotelSite::ClerkClick()
{
    auto& S=Supplier;
    if(Clerk.Hired())
    {
        Clerk.LetGo();
        Register.Dismiss(Crew::Clerk);
        ShowClerk(false);
        S.Note=(Register.Worked>>Crew::Clerk)&1?FString::Printf(TEXT("The clerk has gone home. Today's $%d is still paid tonight."),FDeskClerk::Wage):
            FString(TEXT("The clerk has gone home."));
        return;
    }
    if(!CanHireClerk())
    {
        S.Note=TEXT("Hire a housekeeper first. The desk is the next job to hand over after the rooms.");
        return;
    }
    const int32 Back=Register.BackPay;
    if(!Register.Employ(Crew::Clerk))
    {
        S.Note=Back?FString::Printf(TEXT("Not enough cash. They're owed $%d back pay first, then today's $%d. You can spend $%d.%s"),
                Back,FDeskClerk::Wage,Register.ProjectBudget(),*Register.ReserveWhy()):
            FString::Printf(TEXT("Not enough cash. Today's $%d wage is kept in the till, and you can spend $%d."),
                FDeskClerk::Wage,Register.Spendable());
        return;
    }
    // A new clerk's dice start from the day and the till they walked in on, so no two motels nap alike.
    if(!Clerk.Days)
    {
        Clerk.Seed^=uint32(Register.Day)*2654435761u^uint32(Register.Books.Cash)*40503u;
        if(!Clerk.Seed) Clerk.Seed=FDeskClerk{}.Seed;
    }
    Clerk.Hire();
    ClerkNaps=Clerk.Naps;
    ShowClerk(true);
    SetActorTickEnabled(true);
    S.Note=Back?FString::Printf(TEXT("Hired, with $%d back pay settled. $%d is paid each time you end the night."),Back,FDeskClerk::Wage):
        FString::Printf(TEXT("Hired. $%d is paid each time you end the night. They take over the front desk now."),FDeskClerk::Wage);
}
