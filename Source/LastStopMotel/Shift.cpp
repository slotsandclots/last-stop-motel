#include "MotelSite.h"
#include "MotelSound.h"
#include "QuietLine.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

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
            if (N<0 || N>=MotelPlan::MaxRooms) return;
            Index=N;
            Action=FName(*Name.LeftChop(1));
        }
    };
}

void AMotelSite::BeginPlay()
{
    Super::BeginPlay();
    StartTuning();
    ReadSlot();
    ApplyTools();
    DisplayStock();
    Rooms[0].Occupy();
    Rooms[0].Checkout(Chore::Full);
    // The last guest in 101 left something under the pillow, so the first bed change shows how finds work.
    Finds=FLostAndFound{};
    Finds.Finds.Add({6,0,INDEX_NONE,INDEX_NONE,EFindSpot::Pillow,EFindState::Hidden,0,1,0});
    Rooms[1].Occupy();
    Rooms[1].Checkout(Chore::Light);
    Rooms[3].Occupy();
    Register.Stays[3]={5,FReception::Rate(3),1,FReception::Profile(5).Budget};
    ShowCustomer();
    ShowWing();
    ShowPool();
    for(int32 i=0;i<MotelPlan::MaxRooms;++i) Refresh(i);
    // Carry on from the last save, so a new session never starts over by accident.
    ContinueSaved();
    // A new motel opens with the cinematic. The scripted playtest plays it at the end instead.
    if(!SavedDay && !FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))) PlayOpening();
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
    // A wing room behind its boards shows a grey CLOSED until the wing is opened.
    if(!Register.IsOpen(I))
    {
        F.Sign->SetText(FText::FromString(TEXT("CLOSED")));
        F.Sign->SetTextRenderColor(FColor(190,186,170));
        SetBoard(F,TEXT("5B5F63"));
        F.Privacy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return;
    }
    F.Sign->SetText(FText::FromString(StatusText(I).ToUpper()));
    F.Sign->SetTextRenderColor(R.Available()?FColor(110,248,185):
        R.State()==ERoomState::Occupied?FColor(255,169,141):FColor(255,212,115));
    SetBoard(F,R.Available()?TEXT("167658"):TEXT("DA7E37"));
    F.Privacy->SetCollisionEnabled(R.State()==ERoomState::Occupied ?
        ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

int32 AMotelSite::InsideRoom(FVector Visitor) const
{
    const FVector P=GetActorTransform().InverseTransformPosition(Visitor);
    if(P.X<0 || P.X>510) return INDEX_NONE;
    return MotelPlan::RoomAtY(P.Y);
}

FString AMotelSite::Objective(int32 Inside) const
{
    if(!HasKey) return TEXT("Meet your first guest at reception");
    if(HeldParcel!=INDEX_NONE)
        return Carrying()==FVending::BoxItem?TEXT("Carry the box to the drinks machine past Room 104"):TEXT("Carry the box to the supply shelf");
    // When a needed product is gone from the bag, shelf and carton, point at the next restock step.
    auto Restock=[&](const FRoomTurnover& R)->FString
    {
        for(int32 I=0;I<3;++I)
        {
            const uint8 Need=I==0?Chore::Bed:I==1?Chore::Sink:Chore::Towels;
            if(!R.Needs(Need) || Bag.Item(I) || Store.Rack[I] || Store.Cases[I]) continue;
            const FString What=FString(FSupplyStock::Name(I)).ToLower();
            if(Runner.Bringing(Parcels)==I) return FString::Printf(TEXT("The runner is bringing the %s box"),*What);
            if(BoxesOf(I,false)) return FString::Printf(TEXT("Stock the %s box from the entrance"),*What);
            if(BoxesOf(I)) return FString::Printf(TEXT("More %s is on the way"),*What);
            return FString::Printf(TEXT("Out of %s  /  Order on the desk computer"),*What);
        }
        return {};
    };

    // Standing by a dark lamp with the chores done. It comes before the inspection, since a room that passes
    // can be sold at once.
    if(Inside!=INDEX_NONE && Bulbs.Dark(Inside) && (Rooms[Inside].Available() || Rooms[Inside].CanInspect()))
        return TEXT("Fit a new bulb in the bedside lamp");
    if(Inside!=INDEX_NONE && Rooms[Inside].State()==ERoomState::Dirty)
    {
        const auto& R=Rooms[Inside];
        if(R.CanInspect()) return TEXT("Inspect at the clipboard by the door");
        if(Bag.ShortFor(R))
        {
            const FString Step=Restock(R);
            return Step.IsEmpty()?TEXT("Refill at the supply shelf in the lobby"):Step;
        }
        return TEXT("Clean in any order");
    }
    // What the ending still asks for, for the goals below.
    const FRoadToFive Ahead=RoadAhead();
    // A clerk on staff looks after bills, check-ins and wake-up calls, so those only come up here
    // when the clerk has no room to give the waiting guest.
    const bool DeskCovered=Clerk.Hired();
    // The clerk won't touch the bills until the owner has read the day's summary and started the day.
    if(DeskCovered && Register.Report) return TEXT("Start the day at the desk");
    if(DeskCovered && Clerk.NeedsDecision() && Register.Customer()!=INDEX_NONE)
    {
        const TCHAR* Guest=FReception::Profile(Register.Customer()).Name;
        if(Clerk.Hold==EClerkHold::Noise) return FString::Printf(TEXT("%s wants quiet  /  Ready Room 103 or 104"),Guest);
        return FString::Printf(TEXT("%s is waiting  /  Check them in yourself"),Guest);
    }
    // A regular is waiting for the room they wish for and none of those is left to clean: the owner decides.
    if(DeskCovered && Clerk.State==EClerkState::Stuck && Clerk.Hold==EClerkHold::Wish && Register.Customer()!=INDEX_NONE &&
        Regulars.RoomToReady(Register,Rooms)==INDEX_NONE && FVips::RoomToReady(Register,Rooms)==INDEX_NONE)
        return FString::Printf(TEXT("%s is waiting  /  Check them in yourself"),FReception::Profile(Register.Customer()).Name);
    // When the clerk is only waiting for a room, the cleaning steps below say what to do.
    // Breakfast is only ever offered beside the bills, never in their place.
    const FString Treat=BreakfastLine();
    if(!DeskCovered && Register.Due()!=INDEX_NONE) return Treat.IsEmpty()?FString(TEXT("Check guests out at reception")):TEXT("Check guests out  /  ")+Treat;
    if(DeskCovered && !Treat.IsEmpty() && BreakfastShow.HeldDay==Register.Day && BreakfastShow.Held<FBreakfast::ClerkWaits) return TEXT("The clerk is waiting  /  ")+Treat;
    // A guest's call comes before cleaning: it is quick and earns a tip.
    // The clerk books wake-up calls, which leaves the owner the towel runs.
    int32 Call=Register.FirstAsk();
    if(DeskCovered)
    {
        Call=INDEX_NONE;
        for(int32 I=Register.Rooms()-1;I>=0;--I) if(Register.Asking(I,GuestAsk::Towels)) Call=I;
    }
    if(Call!=INDEX_NONE)
    {
        if(Register.Stays[Call].Ask==GuestAsk::WakeUp)
            return FString::Printf(TEXT("Book Room %d's wake-up call at the desk"),101+Call);
        if(Bag.Towels) return FString::Printf(TEXT("Take towels to Room %d's door"),101+Call);
        if(Store.Rack[2] || Store.Cases[2]) return FString::Printf(TEXT("Pack towels at the shelf for Room %d"),101+Call);
        // No towels anywhere: the restock steps below say what to do.
    }
    // A dead sign or machine costs sales today, so it comes before the cleaning. A dripping tap waits
    // until the rooms are done, but comes before ending the night.
    if(const FString Urgent=MendLine(true); !Urgent.IsEmpty()) return Urgent;
    // A suite playing up costs its fans' tips, and takes one press to put right.
    if(const FString Odd=SuiteLine(); !Odd.IsEmpty()) return Odd;
    if(Done())
    {
        if(const FString Drip=MendLine(false); !Drip.IsEmpty()) return Drip;
        // A dark lamp costs nothing by itself, so it comes last.
        if(const FString Dim=BulbLine(); !Dim.IsEmpty()) return Dim;
        // Leaves in the pool only stop the swimming, so they come after that.
        if(const FString Net=PoolLine(); !Net.IsEmpty()) return Net;
    }
    // Once today's walk-ins are all in, the only thing left at the desk is the night. The same goes when the clerk is
    // keeping the last room for tonight's odd guest, whoever is still at the counter.
    const bool RoomKept=DeskCovered && Clerk.State==EClerkState::Stuck && Clerk.Hold==EClerkHold::Saved;
    if(Done() && !(DeskCovered && !RoomKept && (Register.Customer()!=INDEX_NONE || Register.Due()!=INDEX_NONE)))
    {
        if(Register.Customer()!=INDEX_NONE && !RoomKept) return TEXT("Check in a guest at reception");
        if(const FString Vip=Vips.ToDo(Register,Vending); !Vip.IsEmpty()) return Vip;
        // A weekend event: an offer to answer, something to set up, or what its day still needs.
        if(const FString Event=Events.ToDo(EventView()); !Event.IsEmpty()) return Event;
        if(RoomKept) return TEXT("Advance to morning  /  A room is kept for a 3 AM guest");
        // A quiet moment is when to say the motel has earned the wing and the till can pay for it.
        if(!Register.Wing && Register.WingEarned() && Register.ProjectBudget()>=MotelPlan::WingPrice)
            return FString::Printf(TEXT("Advance to morning  /  Or open the closed wing past the drinks corner: $%d"),MotelPlan::WingPrice);
        // The same goes for the giant donut, the biggest building work of all.
        if(!Register.HasWork(SiteWork::Donut) && Register.WorkEarned(SiteWork::Donut) && Register.ProjectBudget()>=FSiteWorks::Plan(SiteWork::Donut).Price)
            return FString::Printf(TEXT("Advance to morning  /  Or raise the giant donut by the lobby: $%d"),FSiteWorks::Plan(SiteWork::Donut).Price);
        // And for the next themed suite, sold on the computer.
        if(const int32 Grand=Themes.ToBuild(Register); Grand!=Suite::None)
            return FString::Printf(TEXT("Advance to morning  /  Or build the %s on the Themes page: $%d"),FSuites::Plan(Grand).Name,FSuites::Plan(Grand).Price);
        // Otherwise the day ends with the big thing the motel is saving for.
        return TEXT("Advance to morning  /  ")+FQuietLine::Goal(Register,Vending,Themes,&Ahead,&Kitchen);
    }
    // The housekeeper's room is theirs. The owner's own work comes first in this line.
    const int32 KeeperRoom=Staff.Hired()?Staff.Room:INDEX_NONE;
    for(int32 i=0;i<Register.Rooms();++i)
    {
        const auto& R=Rooms[i];
        if(R.State()!=ERoomState::Dirty || i==KeeperRoom) continue;
        if(Bag.ShortFor(R))
        {
            const FString Step=Restock(R);
            return Step.IsEmpty()?TEXT("Take supplies from the lobby shelf"):Step;
        }
        return FString::Printf(TEXT("%s Room %d"),R.CanInspect()?TEXT("Inspect"):TEXT("Clean"),101+i);
    }
    if(Staff.State==EStaffState::Blocked && Staff.Missing!=INDEX_NONE)
    {
        const int32 M=Staff.Missing;
        const FString What=FString(FSupplyStock::Name(M)).ToLower();
        if(Bag.Item(M)) return FString::Printf(TEXT("Housekeeper is out of %s  /  Put one from your bag on the shelf"),*What);
        if(Runner.Bringing(Parcels)==M) return FString::Printf(TEXT("The runner is bringing the %s box"),*What);
        if(BoxesOf(M,false)) return FString::Printf(TEXT("Shelve the %s box for the housekeeper"),*What);
        if(BoxesOf(M)) return FString::Printf(TEXT("More %s is on the way for the housekeeper"),*What);
        return FString::Printf(TEXT("Housekeeper is out of %s  /  Order on the desk computer"),*What);
    }
    if(Vending.Has(Machine::Vending) && !Vending.Stock)
    {
        if(Runner.Bringing(Parcels)==FVending::BoxItem) return TEXT("The runner is taking cans to the drinks machine");
        if(BoxesOf(FVending::BoxItem,false)) return TEXT("Take the cans and snacks box to the drinks machine");
        if(BoxesOf(FVending::BoxItem)) return TEXT("Cans and snacks are on the way");
        return TEXT("Drinks machine is empty  /  Order a case on the Machines page");
    }
    // The staff have the rest in hand: say who is busy with what, and what the motel could go for next.
    const FString Busy=KeeperRoom!=INDEX_NONE?FString::Printf(TEXT("Housekeeper is turning over Room %d"),101+KeeperRoom):
        DeskCovered?TEXT("Clerk: ")+ClerkStatus():FString(TEXT("Everything is in hand"));
    return Busy+TEXT("  /  ")+FQuietLine::Next(Register,Vending,Themes,&Ahead,&Kitchen);
}

FString AMotelSite::MendLine(bool Urgent) const
{
    // A handyman on staff walks to anything this line would point at.
    if(Handyman.Hired()) return {};
    for(int32 Thing:{Fault::Sign,Fault::DrinksMachine,Fault::IceMachine,0,1,2,3,Fault::WingTap,Fault::WingTap+1})
    {
        if(!Repairs.IsBroken(Thing) || FRepairs::IsTap(Thing)==Urgent) continue;
        // A tap in a guest's room waits until they check out, and one over a dirty vanity until it is scrubbed.
        if(const int32 TapRoom=FRepairs::TapRoom(Thing); TapRoom!=INDEX_NONE && (Rooms[TapRoom].State()==ERoomState::Occupied || Rooms[TapRoom].Needs(Chore::Sink))) continue;
        // Parts the till can't spare yet are no use pointing at.
        if(!Repairs.NextStep(Thing) && Register.ProjectBudget()<FRepairs::Parts(Thing)) continue;
        return FString::Printf(TEXT("Mend %s  /  %s"),*FRepairs::Name(Thing),*FRepairs::Cost(Thing));
    }
    return {};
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
    if(Tag.StartsWith(TEXT("Machine"))) return MachinePrompt(FCString::Atoi(*Tag.RightChop(7)));
    // A suite's centrepiece, while it plays up.
    if(Tag.StartsWith(TEXT("Suite"))) return HeldParcel==INDEX_NONE?SuitePrompt(FCString::Atoi(*Tag.RightChop(5))):FString();
    // A building work's sign board. Hands full of a box, the owner can't pay for one.
    if(Tag.StartsWith(TEXT("Work"))) return HeldParcel==INDEX_NONE?WorkPrompt(FCString::Atoi(*Tag.RightChop(4))):FString();
    if(Tag.StartsWith(TEXT("Event"))) return HeldParcel==INDEX_NONE?EventPrompt(Tag):FString();
    if(Tag.StartsWith(TEXT("Pool"))) return HeldParcel==INDEX_NONE?PoolPrompt(Tag):FString();
    if(Tag.StartsWith(TEXT("Breakfast"))) return HeldParcel==INDEX_NONE?BreakfastPrompt(T=="BreakfastSign"):FString();
    if(HeldParcel!=INDEX_NONE)
    {
        if(T=="Shelf") return Carrying()==FVending::BoxItem?FString(TEXT("Cans + snacks go in the drinks machine")):
            FString::Printf(TEXT("Stock %s carton"),FSupplyStock::Name(Carrying()));
        if(!(FStation(T).Action=="Door")) return {};
    }
    if(T=="Computer") return TEXT("Order supplies online");
    if(T=="Desk") return Clerk.State==EClerkState::Napping?TEXT("Wake the clerk"):Register.Due()!=INDEX_NONE?TEXT("Handle checkout"):TEXT("Use reception desk");
    if(T=="Shelf") return TEXT("Manage supplies");
    // The roadside sign only asks for attention while its letters flicker.
    if(T=="Sign") return Repairs.Prompt(Fault::Sign);
    if(T=="Finds")
    {
        const int32 InBox=Finds.Box().Num();
        return InBox?FString::Printf(TEXT("Lost and found  /  %d in the box"),InBox):FString(TEXT("Lost and found"));
    }
    if(T=="NightLog") return NightLogPrompt();
    if(T=="Fame") return FString::Printf(TEXT("Guest hall of fame  /  %d of %d"),Hall.Photos(),FHallOfFame::Count);
    FStation S(T);
    if(S.Index==INDEX_NONE) return {};
    // Everything about a boarded-up wing room is the offer to open the wing.
    if(!Register.IsOpen(S.Index)) return S.Action=="Door"?WingPrompt():FString();
    const auto& R=Rooms[S.Index];
    if(S.Action=="Door")
    {
        if(R.State()==ERoomState::Occupied && Register.Asking(S.Index,GuestAsk::Towels))
            return FString::Printf(TEXT("Hand over towels  /  %d"),101+S.Index);
        const TCHAR* Verb=R.State()==ERoomState::Occupied && !Doors[S.Index].Open?TEXT("Occupied"):
            Doors[S.Index].Open?TEXT("Close"):TEXT("Open");
        return FString::Printf(TEXT("%s  /  %d"),Verb,101+S.Index);
    }
    if(R.State()==ERoomState::Occupied) return {};
    if(S.Action=="Lamp" && Bulbs.Dark(S.Index)) return FString::Printf(TEXT("Fit a new bulb  /  %s"),*FLampBulbs::CostText(Register));
    if(S.Action=="Lamp") return Fixtures[S.Index].Lamp->IsVisible()?TEXT("Turn off lamp"):TEXT("Turn on lamp");
    if(S.Action=="Inspect") return R.CanInspect()?TEXT("Mark room ready"):TEXT("Inspect room");
    if(S.Action=="Bed" && R.Needs(Chore::Bed)) return TEXT("Change linens");
    if(S.Action=="Sink" && R.Needs(Chore::Sink)) return TEXT("Scrub sink and mirror");
    // Once the vanity is clean, a dripping tap can be mended. Cleaning never waits on a repair.
    if(S.Action=="Sink" && Repairs.IsBroken(FRepairs::TapOf(S.Index))) return Repairs.Prompt(FRepairs::TapOf(S.Index));
    if(S.Action=="Trash" && R.Needs(Chore::Trash)) return TEXT("Pick up litter");
    if(S.Action=="Towels" && R.Needs(Chore::Towels)) return TEXT("Restock towels and soap");
    return {};
}

FString AMotelSite::Use(FName T,FVector Visitor)
{
    if(Working()) return {};
    const FString Tag=T.ToString();
    if(Tag.StartsWith(TEXT("Parcel"))) return PickUp(FCString::Atoi(*Tag.RightChop(6)));
    if(Tag.StartsWith(TEXT("Machine"))) return UseMachine(FCString::Atoi(*Tag.RightChop(7)));
    if(Tag.StartsWith(TEXT("Suite")))
        return HeldParcel==INDEX_NONE?SettleSuite(FCString::Atoi(*Tag.RightChop(5)),Visitor):FString(TEXT("Hands full  /  Right mouse puts the box down"));
    if(Tag.StartsWith(TEXT("Work")))
        return HeldParcel==INDEX_NONE?WorkClick(FCString::Atoi(*Tag.RightChop(4))):FString(TEXT("Hands full  /  Right mouse puts the box down"));
    if(Tag.StartsWith(TEXT("Event")))
        return HeldParcel==INDEX_NONE?EventUse(Tag):FString(TEXT("Hands full  /  Right mouse puts the box down"));
    if(Tag.StartsWith(TEXT("Pool")))
        return HeldParcel==INDEX_NONE?PoolUse(Tag):FString(TEXT("Hands full  /  Right mouse puts the box down"));
    if(Tag.StartsWith(TEXT("Breakfast")))
        return HeldParcel==INDEX_NONE?UseBreakfast(T=="BreakfastSign"):FString(TEXT("Hands full  /  Right mouse puts the box down"));
    if(HeldParcel!=INDEX_NONE)
    {
        if(T=="Shelf") return ShelveParcel();
        if(!(FStation(T).Action=="Door")) return TEXT("Hands full  /  Right mouse puts the box down");
    }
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
        if(Walking()) return DeskStatus();
        // Coming to the desk wakes a napping clerk; the next press opens the desk as usual.
        if(Clerk.Wake())
        {
            AMotelSound::Play(this,EMotelSound::DeskBell);
            return TEXT("You tap the bell  /  The clerk jolts awake");
        }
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
    if(T=="Finds")
    {
        OpenFinds();
        return {};
    }
    if(T=="NightLog")
    {
        OpenNightLog();
        return {};
    }
    if(T=="Fame")
    {
        OpenFame();
        return {};
    }
    if(T=="Sign") return Mend(Fault::Sign);
    const FStation S(T);
    const int32 I=S.Index;
    if(I==INDEX_NONE) return {};
    if(!Register.IsOpen(I)) return S.Action=="Door"?WingClick():FString();
    auto& R=Rooms[I];
    if(R.State()==ERoomState::Occupied && S.Action=="Door" && Register.Asking(I,GuestAsk::Towels))
    {
        // A towel set from the owner's bag, handed over at the door.
        if(!Bag.Towels) return TEXT("No towel sets in your bag  /  Fill bag at the shelf");
        if(!Register.Answer(I,GuestAsk::Towels)) return {};
        --Bag.Towels;
        AMotelSound::Play(this,EMotelSound::Pat);
        AMotelSound::Play(this,EMotelSound::Happy,.35f);
        return FString::Printf(TEXT("Towels handed over  /  %d"),101+I);
    }
    // With a clerk selling rooms, the owner can be caught inside one as its guest arrives. They can
    // always let themselves out, and shut a guest's door that was left open.
    if(R.State()==ERoomState::Occupied && S.Action=="Door" && (Doors[I].Open || InsideRoom(Visitor)==I))
    {
        FVector Local=GetActorTransform().InverseTransformPosition(Visitor);
        if(Doors[I].Open && FMath::Abs(Local.X)<51 && FMath::Abs(Local.Y-MotelPlan::DoorY(I))<104)
            return TEXT("Step clear of the doorway");
        Doors[I].Open=!Doors[I].Open;
        // The guest's privacy screen in the doorway stands aside while their door is open.
        Fixtures[I].Privacy->SetCollisionEnabled(Doors[I].Open?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
        SetActorTickEnabled(true);
        return Doors[I].Open?TEXT("Excuse me  /  Just leaving"):FString::Printf(TEXT("Room %d  /  Occupied"),101+I);
    }
    if(R.State()==ERoomState::Occupied) return TEXT("Occupied  /  Do not disturb");
    if(!HasKey) return TEXT("Get the master key at reception");
    if(S.Action=="Door")
    {
        auto& D=Doors[I];
        FVector Local=GetActorTransform().InverseTransformPosition(Visitor);
        if(D.Open && FMath::Abs(Local.X)<51 && FMath::Abs(Local.Y-MotelPlan::DoorY(I))<104)
            return TEXT("Step clear of the doorway");
        D.Open=!D.Open;
        SetActorTickEnabled(true);
        return FString::Printf(TEXT("Room %d  /  %s"),101+I,*StatusText(I));
    }
    if(InsideRoom(Visitor)!=I) return TEXT("Step inside the room first");
    if(S.Action=="Lamp" && Bulbs.Dark(I))
    {
        BeginWork(I,Chore::Bulb);
        return {};
    }
    if(S.Action=="Lamp")
    {
        auto& F=Fixtures[I];
        const bool On=!F.Lamp->IsVisible();
        F.Lamp->SetVisibility(On);
        AMotelSound::Play(this,EMotelSound::Lamp);
        SetShade(F,On?TEXT("FFDC81"):TEXT("BBBBA4"));
        return On?TEXT("Lamp on"):TEXT("Lamp off");
    }
    if(S.Action=="Inspect")
    {
        if(R.Available()) return TEXT("Ready for a guest");
        if(!R.Inspect()) return TEXT("Complete the remaining chores first");
        RevealFind(I,0);
        ++OwnerInspections;
        AMotelSound::Play(this,EMotelSound::Inspected);
        Refresh(I);
        return FString::Printf(TEXT("Room %d is ready for a guest"),101+I);
    }

    if(S.Action=="Sink" && !R.Needs(Chore::Sink) && Repairs.IsBroken(FRepairs::TapOf(I))) return Mend(FRepairs::TapOf(I));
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


