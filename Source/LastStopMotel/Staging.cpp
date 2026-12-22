#include "MotelSite.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Scenes the scripted playtest sets up at its very end, to take pictures of a grown motel that a short run can't
// earn: the stock runner passing a guest, a full staff, the fullest day summary, and the donut beside the five-star
// banner. Each does nothing in the real game.

namespace
{
    bool StagingAllowed() { return FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")); }
}

// A guest at the counter with nobody to serve them, bare towel shelves, and a box for the runner to bring past them.
bool AMotelSite::StageRunner()
{
    if(!StagingAllowed() || HeldParcel!=INDEX_NONE) return false;
    // The last staged event would stand in the way of the pictures.
    Events=FMotelEvents{};
    ShowEvents();
    Register.Report=0;
    Register.Walkins=0;
    if(!Walking()) ShowCustomer();
    Store.Rack[2]=Store.Cases[2]=0;
    DisplayStock();
    for(FParcel& P:Parcels) P=FParcel{};
    Parcels[0].Item=2;
    Parcels[0].Spot=FVector(-70,-575,0);
    ShowParcels();
    // Without automatic orders the runner goes straight for the box and spends nothing.
    Runner.Hire();
    Runner.Orders=false;
    ShowRunner(true);
    SetActorTickEnabled(true);
    return VisibleGuest!=INDEX_NONE;
}

FVector AMotelSite::RunnerSpot() const
{
    return RunnerRig.Body?RunnerRig.Body->GetRelativeLocation()*FVector(1,1,0):FVector::ZeroVector;
}

// Everyone on the books and on their feet, for nothing.
bool AMotelSite::StageCrew()
{
    if(!StagingAllowed()) return false;
    Register.OnBooks=Register.Worked=uint8((1<<Crew::Count)-1);
    Register.Payroll=Register.WagesDue=FReception::Wages(Register.OnBooks);
    Staff.Hire();
    ShowKeeper(true);
    Clerk.Hire();
    ShowClerk(true);
    Handyman.Hire();
    ShowHandyman(true);
    Runner.Hire();
    ShowRunner(true);
    ShowNightDesk();
    SetActorTickEnabled(true);
    return true;
}

// The desk open on a day summary with every row in it, an event's result and a critic's column.
bool AMotelSite::StageSummary()
{
    if(!StagingAllowed() || Register.Day<2) return false;
    const int32 Night=Register.Day-1;
    for(const ELedger Kind:{ELedger::Machines,ELedger::Souvenirs,ELedger::Events,ELedger::LostAndFound,ELedger::NightDesk})
        Register.Books.Record(Night,Kind,Kind==ELedger::Events?450:50);
    Register.StaffRoomsClosed=6;
    Register.DeskServedClosed=12;
    Register.StaffMendsClosed=2;
    Register.BoxesRunClosed=8;
    Register.TrippersClosed=10;
    Vending.Last=FNightSales{};
    Vending.Last.Night=Night;
    Vending.Last.Items=12;
    Vending.Last.IceBags=6;
    Repairs.DripDay=Night;
    Repairs.DripBill=5;
    Events.Last=FMotelEventResult{};
    Events.Last.Day=Night;
    Events.Last.Which=MotelEvent::CarShow;
    Events.Last.Marks=7;
    Events.Last.Grade=1;
    Events.Last.Fee=450;
    FReceipt Bill{0,1,60,Night-1,2};
    Bill.Noisy=true;
    Bill.Over=15;
    Bill.Critic=CriticNote::All;
    Register.Receipts.Add(Bill);
    Register.Report=Night;
    OpenReception();
    return true;
}

// The donut as it looks once it is bought, without buying it.
bool AMotelSite::StageDonut()
{
    if(!StagingAllowed() || !WorkDone[SiteWork::Donut]) return false;
    WorkDone[SiteWork::Donut]->SetVisibility(true,true);
    return true;
}
