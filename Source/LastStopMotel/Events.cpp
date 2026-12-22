#include "Events.h"
#include "MotelSite.h"
#include "MotelSound.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Weekend events (Events.h): the events board by the lobby, where an offer is taken or turned down, three crates to
// set up out in the lot, and what each event brings on its day. All of it is built once and hidden until needed.
// The rules are in Events.h.

namespace
{
    constexpr double EventConfirmSeconds=8;
    constexpr double EventConfirmPause=.75;
    // Between the donut's board and the way guests walk out of the lobby.
    const FVector EventBoardAt(-292,-258,0);
    // The three places to set up, on the building side of the event ground, clear of the stalls, the parked wagon
    // and the guests' way out.
    const FVector EventSpotAt[FMotelEvents::Spots]={{-1000,250,-2},{-1000,700,-2},{-1000,1150,-2}};

    // Shows or hides a group. Only its tagged parts are solid, and only while it shows.
    void SwapEventGroup(USceneComponent* Group,bool Shown)
    {
        if(!Group) return;
        Group->SetVisibility(Shown,true);
        for(USceneComponent* C:Group->GetAttachChildren())
            if(auto* Mesh=Cast<UStaticMeshComponent>(C))
                if(Mesh->ComponentTags.Num()) Mesh->SetCollisionEnabled(Shown?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    }
}

void AMotelSite::BuildEvents()
{
    BuildEventBoard();
    BuildEventSets();
    BuildEventDays();
    ShowEvents();
}

void AMotelSite::BuildEventBoard()
{
    const FName Tag(TEXT("EventBoard"));
    // A sandwich board like the building works', in teal. It always stands: with nothing on offer it says what
    // organisers look for.
    USceneComponent* Board=Part(NewObject<USceneComponent>(this),EventBoardAt);
    Box({0,0,74},{6,74,84},TEXT("F2EBD8"),Tag,Board);
    Box({0,0,119},{8,78,6},TEXT("1D8283"),Tag,Board);
    for(double Side:{-1.,1.}) Box({0,Side*30,15},{6,6,34},TEXT("1D8283"),Tag,Board);
    EventPlaques=Part(NewObject<USceneComponent>(this),FVector::ZeroVector,Board);
    Box({0,-18,45},{9,33,15},TEXT("167658"),FName(TEXT("EventYes")),EventPlaques);
    Box({0,18,45},{9,33,15},TEXT("8A3B2A"),FName(TEXT("EventNo")),EventPlaques);
    for(int32 Face=0;Face<2;++Face)
    {
        const double X=Face?-3.4:3.4, Front=Face?-4.9:4.9;
        const float Yaw=Face?180.f:0.f;
        Label(TEXT("EVENTS"),{X,0,105},11,TEXT("B23A26"),Yaw,Board);
        EventBoardText[Face*3]=Label(TEXT(""),{X,0,90},3.9f,TEXT("2A1E12"),Yaw,Board);
        EventBoardText[Face*3+1]=Label(TEXT(""),{X,0,77},6.5f,TEXT("2A1E12"),Yaw,Board);
        EventBoardText[Face*3+2]=Label(TEXT(""),{X,0,64},4.2f,TEXT("2A1E12"),Yaw,Board);
        Label(TEXT("YES"),{Front,-18,45},6.5f,TEXT("FFF5C8"),Yaw,EventPlaques);
        Label(TEXT("NO THANKS"),{Front,18,45},4.6f,TEXT("FFF5C8"),Yaw,EventPlaques);
    }
}

void AMotelSite::BuildEventSets()
{
    USceneComponent* Group=nullptr;
    // Nothing in a finished set-up is solid: it goes up right where the owner is standing.
    auto Piece=[this,&Group](FVector P,FVector D,const TCHAR* Hex,UStaticMesh* Shape=nullptr)
    {
        return Box(P,D,Hex,NAME_None,Group,Shape,false);
    };
    auto Say=[this,&Group](const TCHAR* Text,FVector P,float Height,const TCHAR* Hex)
    {
        // Lettered on both faces of a board P.X in front of and behind its middle.
        Label(Text,{P.X,P.Y,P.Z},Height,Hex,0,Group);
        Label(Text,{-P.X,P.Y,P.Z},Height,Hex,180,Group);
    };
    auto Set=[this,&Group](int32 Kind,int32 Spot)
    {
        Group=Part(NewObject<USceneComponent>(this),EventSpotAt[Spot]);
        EventSets[Kind*FMotelEvents::Spots+Spot]=Group;
    };
    for(int32 I=0;I<FMotelEvents::Spots;++I)
    {
        const FName Tag(*FString::Printf(TEXT("Event%d"),I));
        // A crate with a card on a stick that says what is in it.
        USceneComponent* Crate=Part(NewObject<USceneComponent>(this),EventSpotAt[I]);
        EventCrates[I]=Crate;
        Box({0,0,28},{70,70,56},TEXT("B98A54"),Tag,Crate);
        for(double Z:{8.,48.}) Box({0,0,Z},{73,73,7},TEXT("8A5634"),Tag,Crate);
        // The stick stops at the card, so it never shows through the lettering.
        Box({0,0,76},{4,4,40},TEXT("8A5634"),Tag,Crate);
        Box({0,0,112},{4,86,32},TEXT("F2EBD8"),Tag,Crate);
        for(int32 Face=0;Face<2;++Face)
        {
            const double X=Face?-2.4:2.4;
            const float Yaw=Face?180.f:0.f;
            Label(TEXT("SET UP"),{X,0,120},9,TEXT("B23A26"),Yaw,Crate);
            EventCrateText[I*2+Face]=Label(TEXT(""),{X,0,106},7,TEXT("2A1E12"),Yaw,Crate);
        }
        // What the convention leaves: a heap of cans and paper.
        USceneComponent* Heap=Part(NewObject<USceneComponent>(this),EventSpotAt[I]);
        EventHeaps[I]=Heap;
        Box({0,0,10},{74,66,22},TEXT("A98B63"),Tag,Heap,Ball);
        const TCHAR* Cans[]={TEXT("B93F29"),TEXT("C9D1CF"),TEXT("1D8283"),TEXT("F7B451")};
        for(int32 K=0;K<9;++K)
        {
            const double Turn=K*2.4, Out=K%3*13.+8;
            UStaticMeshComponent* Can=Box({Out*FMath::Cos(Turn),Out*FMath::Sin(Turn),22-K%3*5.},{7,7,12},Cans[K%4],Tag,Heap,Tube);
            Can->SetRelativeRotation(FRotator(70,K*47.,0));
            Can->SetCastShadow(false);
        }
    }

    // The wedding: a flower arch, two rows of chairs and the cake.
    Set(MotelEvent::Wedding,0);
    for(double Side:{-1.,1.}) Piece({0,Side*72,110},{8,8,220},TEXT("FFF8EC"));
    Piece({0,0,221},{8,152,8},TEXT("FFF8EC"));
    for(int32 K=0;K<17;++K)
    {
        // Up one post, over the top and down the other.
        const double Along=K<5?-72.:K<12?-72.+(K-4)*18.:72.;
        const double Up=K<5?60.+K*40.:K<12?224.:220.-(K-12)*40.;
        Piece({K%2?5.:-5.,Along,Up},{24,24,24},K%3==0?TEXT("F29BB5"):K%3==1?TEXT("FFF0D0"):TEXT("658455"),Ball);
    }
    Set(MotelEvent::Wedding,1);
    for(int32 K=0;K<8;++K)
    {
        const double X=K<4?-38.:44., Y=(K%4-1.5)*58;
        Piece({X,Y,44},{38,38,4},TEXT("FFF8EC"));
        Piece({X,Y,21},{30,30,42},TEXT("E9DCC3"));
        Piece({X+18,Y,68},{4,38,44},TEXT("FFF8EC"));
    }
    Set(MotelEvent::Wedding,2);
    Piece({0,0,36},{96,96,72},TEXT("FFF8EC"),Tube);
    Piece({0,0,84},{58,58,24},TEXT("FFF0D0"),Tube);
    Piece({0,0,106},{42,42,20},TEXT("FFF8EC"),Tube);
    Piece({0,0,124},{26,26,17},TEXT("FFF0D0"),Tube);
    for(double Z:{73.,97.}) Piece({0,0,Z},{Z<80?61.:45.,Z<80?61.:45.,3},TEXT("F29BB5"),Tube);
    for(double Side:{-1.,1.})
    {
        Piece({0,Side*5,138},{7,7,12},Side<0?TEXT("2B2A33"):TEXT("FFFFFF"));
        Piece({0,Side*5,147},{6,6,6},TEXT("C98F6B"),Ball);
    }

    // The convention: a board to put your face through, the evidence, and the famous photo.
    Set(MotelEvent::Bigfoot,0);
    Piece({0,0,104},{5,150,204},TEXT("3F6B52"));
    Piece({0,0,92},{9,74,104},TEXT("6B4630"));
    for(double Side:{-1.,1.})
    {
        Piece({0,Side*46,96},{8,20,96},TEXT("6B4630"));
        Piece({0,Side*20,26},{8,28,52},TEXT("5A3A27"));
    }
    Piece({0,0,162},{10,50,56},TEXT("6B4630"),Ball);
    Piece({0,0,162},{12,24,28},TEXT("1E1A18"),Ball);
    Say(TEXT("BE THE EVIDENCE"),{3.4,0,197},12,TEXT("FFEECE"));
    Set(MotelEvent::Bigfoot,1);
    Piece({0,0,73},{76,190,6},TEXT("8A5634"));
    for(double X:{-30.,30.}) for(double Y:{-86.,86.}) Piece({X,Y,35},{6,6,70},TEXT("5E3828"));
    for(int32 K=0;K<3;++K)
    {
        // Plaster footprints, each with its toes.
        const double Y=-58+K*56.;
        Piece({4,Y,79},{40,20,7},TEXT("F2EBD8"),Ball);
        for(int32 Toe=0;Toe<4;++Toe) Piece({-18,Y-9+Toe*6.,79},{8,6,6},TEXT("F2EBD8"),Ball);
    }
    Piece({30,0,86},{3,70,18},TEXT("FFEECE"));
    Label(TEXT("ALL LEFT FEET"),{31.8,0,86},8,TEXT("B23A26"),0,Group);
    Set(MotelEvent::Bigfoot,2);
    for(double Side:{-1.,1.}) Piece({0,Side*44,75},{5,5,150},TEXT("8A5634"));
    Piece({0,0,128},{5,132,92},TEXT("D8B98A"));
    Piece({0,0,130},{7,120,72},TEXT("7E8C86"));
    Piece({0,14,122},{9,26,52},TEXT("4A4038"),Ball);
    Piece({0,12,152},{9,18,18},TEXT("4A4038"),Ball);
    Piece({0,-34,112},{9,44,36},TEXT("5C6E60"),Ball);
    Say(TEXT("PROBABLY HIM"),{3.6,0,88},8,TEXT("2A1E12"));

    // The car show: the winners' steps, a rope line and the pies.
    Set(MotelEvent::CarShow,0);
    Piece({0,0,35},{64,64,70},TEXT("F7B451"));
    Piece({0,-64,23},{64,64,46},TEXT("C9D1CF"));
    Piece({0,64,15},{64,64,30},TEXT("CD7342"));
    Say(TEXT("1"),{32.6,0,44},26,TEXT("2A1E12"));
    Say(TEXT("2"),{32.6,-64,24},22,TEXT("2A1E12"));
    Say(TEXT("3"),{32.6,64,15},18,TEXT("2A1E12"));
    Piece({0,0,74},{20,20,8},TEXT("5E3828"),Tube);
    Piece({0,0,86},{6,6,18},TEXT("FFC93C"),Tube);
    Piece({0,0,102},{22,22,24},TEXT("FFC93C"),Ball);
    Set(MotelEvent::CarShow,1);
    for(int32 K=0;K<4;++K)
    {
        const double Y=-150+K*100.;
        Piece({0,Y,46},{7,7,92},TEXT("D9A13B"),Tube);
        Piece({0,Y,2},{28,28,4},TEXT("D9A13B"),Tube);
        Piece({0,Y,95},{11,11,11},TEXT("D9A13B"),Ball);
        if(K<3) Piece({0,Y+50,80},{4,96,4},TEXT("B23A26"));
    }
    Set(MotelEvent::CarShow,2);
    Piece({0,0,44},{64,180,88},TEXT("FFF0D0"));
    Piece({0,0,90},{74,190,5},TEXT("8A5634"));
    for(double Side:{-1.,1.}) Piece({0,Side*88,150},{5,5,118},TEXT("FFF0D0"));
    for(int32 K=0;K<5;++K) Piece({0,-80+K*40.,212},{100,40,5},K%2?TEXT("FFF0D0"):TEXT("B93F29"));
    for(int32 K=0;K<4;++K)
    {
        const double Y=-60+K*40.;
        Piece({0,Y,95},{30,30,6},TEXT("C9D1CF"),Tube);
        Piece({0,Y,99},{27,27,6},K%2?TEXT("8E2F3C"):TEXT("D9A13B"),Tube);
    }
    Say(TEXT("PIE"),{32.8,0,50},40,TEXT("B23A26"));
}

void AMotelSite::BuildEventDays()
{
    USceneComponent* Group=nullptr;
    auto Piece=[this,&Group](FVector P,FVector D,const TCHAR* Hex,UStaticMesh* Shape=nullptr)
    {
        return Box(P,D,Hex,NAME_None,Group,Shape,false);
    };
    // Things too big to walk through. They let the aim dot past, so a box put down there earlier can still be
    // picked up.
    auto Solid=[this,&Group](FVector P,FVector D,const TCHAR* Hex,UStaticMesh* Shape=nullptr)
    {
        UStaticMeshComponent* C=Box(P,D,Hex,FName(TEXT("Prop")),Group,Shape);
        C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
        return C;
    };
    // A ridged roof on four posts, or straight on the ground when Wall is 0. The ridge runs along Y.
    auto Tent=[&Piece,&Solid](FVector At,double Wide,double Long,double Wall,double Slope,const TCHAR* Hex)
    {
        const double A=FMath::DegreesToRadians(Slope), Rise=Wide/2*FMath::Tan(A), Slab=Wide/2/FMath::Cos(A)+6;
        for(double Side:{-1.,1.})
        {
            Piece(At+FVector(Side*Wide/4,0,Wall+Rise/2),{Slab,Long,4},Hex)->SetRelativeRotation(FRotator(-Side*Slope,0,0));
            if(Wall>0) for(double End:{-1.,1.}) Solid(At+FVector(Side*(Wide/2-6),End*(Long/2-8),Wall/2),{7,7,Wall},TEXT("FFF8EC"));
        }
    };
    auto Banner=[this,&Group,&Piece](const TCHAR* Text)
    {
        Piece({-1180,700,322},{4,440,56},TEXT("FFEECE"));
        Label(Text,{-1177,700,322},28,TEXT("B23A26"),0,Group);
        Label(Text,{-1183,700,322},28,TEXT("B23A26"),180,Group);
    };

    // Bunting along both sides of the ground, whatever the event.
    Group=EventBunting=Part(NewObject<USceneComponent>(this),FVector::ZeroVector);
    const TCHAR* Flags[]={TEXT("B93F29"),TEXT("FFF0D0"),TEXT("1D8283"),TEXT("F7B451")};
    for(double X:{-1180.,-1660.})
    {
        Solid({X,100,150},{9,9,300},TEXT("FFF0D0")); Solid({X,1300,150},{9,9,300},TEXT("FFF0D0"));
        for(int32 Half=0;Half<2;++Half)
        {
            Piece({X,400+Half*600.,284},{2,600,2},TEXT("5E3828"))->SetCastShadow(false);
            for(int32 K=0;K<9;++K)
            {
                UStaticMeshComponent* Flag=Piece({X,160+Half*600.+K*60.,274},{1.5,17,17},Flags[(K+Half)%4]);
                Flag->SetRelativeRotation(FRotator(0,0,45));
                Flag->SetCastShadow(false);
            }
        }
    }

    // The back row has one post in the middle. The front has one at each end of the banner, clear of what is behind it.
    Solid({-1660,700,150},{9,9,300},TEXT("FFF0D0"));
    for(double Y:{480.,920.}) Solid({-1180,Y,150},{9,9,300},TEXT("FFF0D0"));

    // The wedding: a white tent over a dance floor, two long tables, and the couple. They are cardboard until their models are imported.
    Group=EventDays[MotelEvent::Wedding]=Part(NewObject<USceneComponent>(this),FVector::ZeroVector);
    Banner(TEXT("JUST MARRIED"));
    Tent({-1420,700,-2},340,760,235,24,TEXT("FFF8EC"));
    Piece({-1420,700,-.5},{300,420,1.4},TEXT("C9A06A"));
    for(double Y:{420.,980.})
    {
        Solid({-1420,Y,37},{220,64,74},TEXT("FFF8EC"));
        for(int32 K=0;K<3;++K)
        {
            Piece({-1490+K*70.,Y,80},{9,9,14},TEXT("79A3A8"),Tube);
            Piece({-1490+K*70.,Y,93},{20,20,18},K%2?TEXT("FFF0D0"):TEXT("F29BB5"),Ball);
        }
    }
    for(double Side:{-1.,1.})
    {
        const double Y=700+Side*24;
        const bool Suit=Side<0;
        const int32 Mark=BuiltParts.Num();
        Piece({-1530,Y,58},{4,Suit?34.:58.,116},Suit?TEXT("2B2A33"):TEXT("FFFFFF"));
        Piece({-1530,Y,134},{5,36,40},Suit?TEXT("2B2A33"):TEXT("FFFFFF"));
        Piece({-1530,Y,168},{6,26,32},TEXT("C98F6B"),Ball);
        Piece({-1530,Y,181},{7,29,15},Suit?TEXT("472E2A"):TEXT("8A4A22"),Ball);
        // Turned a little toward each other.
        FTravelerRig& Rig=Couple[Suit?0:1];
        Rig.Body=Part(NewObject<USceneComponent>(this),{-1530,700+Side*36,.2},Group);
        Rig.Body->SetRelativeRotation(FRotator(0,-Side*12,0));
        DressFigure(Rig,Suit?TEXT("Groom"):TEXT("Bride"),Mark,false);
    }

    // The convention: two small tents, a cold campfire, and Bigfoot in cardboard, walking away three times.
    Group=EventDays[MotelEvent::Bigfoot]=Part(NewObject<USceneComponent>(this),FVector::ZeroVector);
    Banner(TEXT("BIGFOOT CONVENTION"));
    Tent({-1400,360,-2},230,260,0,50,TEXT("4F7A4C"));
    Tent({-1400,1040,-2},230,260,0,50,TEXT("CD7342"));
    for(int32 K=0;K<5;++K)
        Piece({-1400,700,8},{12,74,12},TEXT("5E3828"))->SetRelativeRotation(FRotator(0,K*36.,0));
    for(double Y:{610.,790.}) Solid({-1400,Y,20},{44,44,40},TEXT("8A5634"),Tube);
    for(int32 K=0;K<3;++K)
    {
        const double Y=300+K*400.;
        const TCHAR* Fur=K==1?TEXT("5A3A27"):TEXT("6B4630");
        Piece({-1590,Y,122},{5,62,96},Fur);
        Piece({-1590,Y+8,186},{6,42,48},Fur,Ball);
        Piece({-1590,Y-34,110},{5,18,88},Fur)->SetRelativeRotation(FRotator(0,0,16));
        Piece({-1590,Y+36,114},{5,18,88},Fur)->SetRelativeRotation(FRotator(0,0,-20));
        Piece({-1590,Y-16,38},{5,22,80},Fur)->SetRelativeRotation(FRotator(0,0,12));
        Piece({-1590,Y+18,38},{5,22,80},Fur)->SetRelativeRotation(FRotator(0,0,-12));
    }

    // The car show: four polished cars nose to the building.
    Group=EventDays[MotelEvent::CarShow]=Part(NewObject<USceneComponent>(this),FVector::ZeroVector);
    Banner(TEXT("CHROME + PIE CAR SHOW"));
    const TCHAR* Paints[]={TEXT("B93F29"),TEXT("1D8283"),TEXT("F7B451"),TEXT("3E4F7A")};
    for(int32 K=0;K<4;++K)
    {
        const double Y=K<2?260+K*240.:900+(K-2)*240.;
        const TCHAR* Coat=Paints[K];
        Solid({-1420,Y,52},{430,170,46},Coat);
        Solid({-1450,Y,95},{190,146,44},TEXT("2B3A44"));
        Piece({-1450,Y,119},{196,152,6},K%2?TEXT("FFF0D0"):Coat);
        Piece({-1420,Y,56},{434,174,5},TEXT("E9E4D6"));
        for(double Side:{-1.,1.})
        {
            // Bumpers, tail fins, lights and wheels.
            Piece({-1420+Side*219,Y,36},{12,176,14},TEXT("D9DEDC"));
            Piece({-1590,Y+Side*78,86},{90,8,24},Coat);
            Piece({-1203,Y+Side*62,60},{8,24,24},TEXT("FFF3C4"),Ball);
            Piece({-1637,Y+Side*70,62},{6,14,14},TEXT("B32A1E"),Ball);
            for(double End:{-1.,1.})
            {
                Piece({-1420+End*138,Y+Side*78,31},{62,62,22},TEXT("1E1F23"),Tube)->SetRelativeRotation(FRotator(0,0,90));
                Piece({-1420+End*138,Y+Side*90,31},{34,34,2},TEXT("D9DEDC"),Tube)->SetRelativeRotation(FRotator(0,0,90));
            }
        }
    }
}

// Everything follows from the rules' own state, so it can be called after any change.
void AMotelSite::ShowEvents()
{
    const bool On=Events.Today(Register);
    for(int32 I=0;I<FMotelEvents::Spots;++I)
    {
        SwapEventGroup(EventCrates[I],Events.Booked() && !Events.SetUpDone(I));
        SwapEventGroup(EventHeaps[I],Events.HeapAt(I));
        const FText What=FText::FromString(FString(FMotelEvents::Plan(Events.Which).Spots[I]).ToUpper());
        for(int32 Face=0;Face<2;++Face) if(EventCrateText[I*2+Face]) EventCrateText[I*2+Face]->SetText(What);
        for(int32 Kind=0;Kind<FMotelEvents::Count;++Kind)
            SwapEventGroup(EventSets[Kind*FMotelEvents::Spots+I],Events.Booked() && Events.Which==Kind && Events.SetUpDone(I));
    }
    for(int32 Kind=0;Kind<FMotelEvents::Count;++Kind) SwapEventGroup(EventDays[Kind],On && Events.Which==Kind);
    for(FTravelerRig& Rig:Couple) Animate(Rig,Rig.Idle);
    SwapEventGroup(EventBunting,On);
    SwapEventGroup(EventPlaques,Events.Offered());
    FString Lines[3]={TEXT("NOTHING BOOKED"),FString::Printf(TEXT("LEVEL %d"),FMotelEvents::HostLevel),
        FString::Printf(TEXT("%d.%d STARS, %d STAFF"),FMotelEvents::HostRating/10,FMotelEvents::HostRating%10,FMotelEvents::HostCrew)};
    if(Events.Offered() || Events.Booked())
    {
        Lines[0]=FString(Events.Name()).ToUpper();
        Lines[1]=On?FString(TEXT("TODAY")):FString::Printf(TEXT("DAY %d"),Events.Date);
        Lines[2]=Events.Booked()?FString(TEXT("BOOKED")):FString::Printf(TEXT("$%d UP FRONT"),FMotelEvents::Plan(Events.Which).UpFront);
    }
    for(int32 I=0;I<6;++I) if(EventBoardText[I]) EventBoardText[I]->SetText(FText::FromString(Lines[I%3]));
}

FString AMotelSite::EventPrompt(const FString& Tag) const
{
    const FMotelEventPlan& Plan=FMotelEvents::Plan(Events.Which);
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
    if(Tag==TEXT("EventBoard"))
    {
        if(Events.Offered()) return FString::Printf(TEXT("%s?  /  Pick yes or no"),Plan.Organiser);
        if(Events.Booked()) return Events.Today(Register)?FString::Printf(TEXT("The %s is today"),Plan.Short):FString::Printf(TEXT("The %s is on day %d"),Plan.Short,Events.Date);
        const FString Needs=FMotelEvents::Missing(Register);
        return Needs.IsEmpty()?FString(TEXT("Events  /  Nothing on offer today")):Needs;
    }
    if(Tag==TEXT("EventYes"))
    {
        if(!Events.Offered()) return {};
        if(!Events.CanPay(Register)) return FString::Printf(TEXT("Needs $%d  /  Can spend $%d"),Plan.UpFront,Register.ProjectBudget());
        return Now<EventConfirmUntil && EventAnswer==1?FString::Printf(TEXT("Press again to pay $%d"),Plan.UpFront):
            FString::Printf(TEXT("Say yes  /  $%d up front"),Plan.UpFront);
    }
    if(Tag==TEXT("EventNo"))
    {
        if(!Events.Offered()) return {};
        return Now<EventConfirmUntil && EventAnswer==2?TEXT("Press again to say no"):TEXT("Politely say no  /  Free");
    }
    for(int32 I=0;I<FMotelEvents::Spots;++I)
    {
        if(Tag!=FString::Printf(TEXT("Event%d"),I)) continue;
        if(Events.HeapAt(I)) return FString::Printf(TEXT("Clear the cans  /  $%d deposit"),FMotelEvents::HeapPays);
        if(Events.Booked() && !Events.SetUpDone(I)) return FString::Printf(TEXT("Set up the %s"),Plan.Spots[I]);
    }
    return {};
}

FString AMotelSite::EventUse(const FString& Tag)
{
    const FMotelEventPlan& Plan=FMotelEvents::Plan(Events.Which);
    if(Tag==TEXT("EventBoard"))
    {
        if(Events.Offered()) return TEXT("Aim at YES or NO THANKS under the offer");
        if(Events.Booked()) return FString::Printf(TEXT("%s  /  Tab shows the list"),Events.Name());
        const FString Needs=FMotelEvents::Missing(Register);
        return Needs.IsEmpty()?FString(TEXT("Organisers ask every couple of weeks")):FString::Printf(TEXT("Hosting events  /  %s"),*Needs);
    }
    const bool Yes=Tag==TEXT("EventYes");
    if(Yes || Tag==TEXT("EventNo"))
    {
        if(!Events.Offered()) return {};
        const FString Short=FString::Printf(TEXT("Needs $%d up front  /  You can spend $%d"),Plan.UpFront,Register.ProjectBudget());
        if(Yes && !Events.CanPay(Register))
        {
            AMotelSound::Play(this,EMotelSound::Refused);
            return Short;
        }
        // As at the other boards: the first press asks, and a second one a moment later answers.
        const int32 Answer=Yes?1:2;
        const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
        if(Now>=EventConfirmUntil || Now<EventConfirmFrom || EventAnswer!=Answer)
        {
            if(Now>=EventConfirmUntil || EventAnswer!=Answer) EventConfirmFrom=Now+EventConfirmPause;
            EventAnswer=Answer;
            EventConfirmUntil=Now+EventConfirmSeconds;
            return Yes?FString::Printf(TEXT("Host the %s for $%d?  /  Press again"),Plan.Short,Plan.UpFront):FString::Printf(TEXT("Turn down the %s?  /  Press again"),Plan.Short);
        }
        EventAnswer=0;
        EventConfirmUntil=0;
        if(!Yes)
        {
            Events.Decline(Register);
            ShowEvents();
            return FString::Printf(TEXT("%s understands  /  Maybe next time"),Plan.Organiser);
        }
        if(!Events.Accept(Register)) return Short;
        AMotelSound::Play(this,EMotelSound::Purchase);
        ShowEvents();
        return FString::Printf(TEXT("Booked for day %d  /  Three crates wait in the lot"),Events.Date);
    }
    for(int32 I=0;I<FMotelEvents::Spots;++I)
    {
        if(Tag!=FString::Printf(TEXT("Event%d"),I)) continue;
        if(Events.ClearHeap(I,Register))
        {
            AMotelSound::Play(this,EMotelSound::Can);
            ShowEvents();
            return FString::Printf(TEXT("Cans cleared  /  +$%d deposit"),FMotelEvents::HeapPays);
        }
        if(!Events.SetUp(I)) return {};
        AMotelSound::Play(this,EMotelSound::BoxDown);
        ShowEvents();
        return FString::Printf(TEXT("Set up: %s  /  %d of %d"),Plan.Spots[I],Events.SpotsDone(),FMotelEvents::Spots);
    }
    return {};
}

bool AMotelSite::StageEvent(int32 Kind)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")) || Kind<0 || Kind>=FMotelEvents::Count) return false;
    Events=FMotelEvents{};
    Events.Which=Kind;
    Events.Stage=EMotelEventStage::Booked;
    Events.Date=Register.Day;
    ShowEvents();
    return true;
}
