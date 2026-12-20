#include "SaveState.h"
#include <cstdio>
const FTraveler& FReception::Profile(int32 I){ static FTraveler G[FReception::Count]={}; for(auto&g:G){g.Turnover=Chore::Full;g.Budget=90;} return G[I]; }
int fails=0;
#define CHECK(c) do{ if(!(c)){printf("FAIL line %d: %s\n",__LINE__,#c);++fails;} }while(0)
int main(){
  // Play a little: a guest, a checkout, an order, an upgrade, a hire.
  FMotelSnapshot A; FReception& D=A.Desk;
  CHECK(D.CheckIn(2,A.Rooms[2]) && D.EndDay() && D.Collect(2,A.Rooms[2]));
  CHECK(D.CheckIn(0,A.Rooms[0]));
  CHECK(A.Tools.Buy(Upgrade::Cart,D)); A.Bag.Capacity=A.Tools.BagCapacity();
  CHECK(D.Employ(Crew::Housekeeper)); A.Hired=true; A.Turned=3; A.OwnerInspections=2; A.HasKey=true;
  A.Rooms[2].Complete(Chore::Bed); A.Bag.Sheets=4; A.Bag.Cleaner=1; A.Stock.Rack[1]=0; A.Stock.Cases[2]=0;
  A.Boxes.Add({1,-70,-575,7,-2}); D.CarriedDay=2; D.Carried=3; D.StaffRoomsClosed=2; A.ShipItems.Add(0); A.ShipSeconds.Add(42);
  const FString Text=A.Write();
  FMotelSnapshot B; CHECK(B.Read(Text));
  CHECK(B.Desk.Day==2 && B.Desk.Books.Cash==D.Books.Cash && B.Desk.Books.Entries.Num()==D.Books.Entries.Num());
  CHECK(B.Desk.Books.Closing(1)==D.Books.Closing(1) && B.Desk.Receipts.Num()==1 && B.Desk.Receipts[0].Amount==FReception::Rate(2));
  CHECK(B.Rooms[0].State()==ERoomState::Occupied && B.Desk.Stays[0].Visitor==D.Stays[0].Visitor && B.Desk.Stays[0].Night==2);
  CHECK(B.Rooms[2].State()==ERoomState::Dirty && !B.Rooms[2].Needs(Chore::Bed) && B.Rooms[2].Needs(Chore::Sink));
  CHECK(B.Rooms[1].Available() && B.Rooms[3].Available());
  CHECK(B.Tools.Has(Upgrade::Cart) && B.Bag.Capacity==4 && B.Bag.Sheets==4 && B.Bag.Cleaner==1 && B.Stock.Rack[1]==0 && B.Stock.Cases[2]==0);
  CHECK(B.Hired && B.Desk.Payroll==35 && B.Desk.WagesDue==35 && B.Turned==3 && B.OwnerInspections==2 && B.HasKey);
  CHECK(B.Boxes.Num()==1 && B.Boxes[0].Item==1 && B.Boxes[0].Yaw==7 && B.ShipItems.Num()==1 && B.ShipSeconds[0]==42);
  CHECK(B.Boxes[0].Z==-2 && B.Desk.CarriedDay==2 && B.Desk.Carried==3 && B.Desk.StaffRoomsClosed==2);
  CHECK(B.Desk.Next==D.Next && B.Write()==Text);
  // Not a save at all
  FMotelSnapshot C; C.Desk.Day=9; CHECK(!C.Read(TEXT("hello world")) && C.Desk.Day==9);
  // An old save with only a few keys still loads with defaults
  FMotelSnapshot O; CHECK(O.Read(TEXT("version=1\nday=3\nroom.1.state=1\n")));
  CHECK(O.Desk.Day==3 && O.Desk.Books.Cash==FLedger::StartingCash && O.Rooms[0].State()==ERoomState::Dirty && O.Rooms[0].Needs(Chore::Full));
  CHECK(O.Rooms[1].State()==ERoomState::Dirty); // occupied without a guest becomes dirty, never ready
  // Damaged values are clamped or dropped
  FMotelSnapshot X; CHECK(X.Read(TEXT("version=1\nday=2\nshelf.0.units=99\nbag.1.units=-5\nstay.1.visitor=3\nstay.2.visitor=3\nledger=1\nledger.0.kind=77\nledger.0.amount=5000\nboxes=1\nbox.0.item=9\nupgrades=255\nnext=3\njunk line\nday2=x\n")));
  CHECK(X.Stock.Rack[0]==4 && X.Bag.Cleaner==0 && X.Rooms[1].State()==ERoomState::Occupied && X.Desk.Stays[2].Visitor==-1);
  CHECK(X.Desk.Books.Entries.Num()==0 && X.Boxes.Num()==0 && X.Tools.Owned==7 && X.Desk.Next!=3);
  // A ledger that would leave cash below zero is refused
  FMotelSnapshot N; CHECK(!N.Read(TEXT("version=1\nday=2\nledger=1\nledger.0.kind=1\nledger.0.amount=-500\n")));
  // Too many boxes of one product are dropped
  FMotelSnapshot M; FString Many=TEXT("version=1\nday=1\nboxes=6\n"); for(int i=0;i<6;i++) Many+=FString::Printf(TEXT("box.%d.item=0\n"),i);
  CHECK(M.Read(Many) && M.Boxes.Num()==4);
  printf(fails?"FAILED %d\n":"SAVE OK\n",fails); return fails;
}
