#include "Staff.h"
#include "Reception.h"
#include "Upgrades.h"
#include <cstdio>
const FTraveler& FReception::Profile(int32 I){ static FTraveler G[FReception::Count]={}; for(auto&g:G){g.Turnover=Chore::Full;g.Budget=90;} return G[I]; }
int fails=0;
#define CHECK(c) do{ if(!(c)){printf("FAIL line %d: %s\n",__LINE__,#c);++fails;} else printf("pass: %s\n",#c);}while(0)
int main(){
  // Wages
  FReception D; D.Books.Cash=150;
  CHECK(D.Spendable()==130);
  CHECK(D.Employ(Crew::Housekeeper) && D.Payroll==35 && D.WagesDue==35 && D.Spendable()==95);
  CHECK(!D.Employ(Crew::Housekeeper));
  FRoomTurnover R[4]; CHECK(D.CheckIn(0,R[0]));
  CHECK(D.EndDay() && D.Books.Cash==150-20-35 && D.Books.DayTotal(1,ELedger::Wages)==-35 && D.WagesDue==35);
  D.Dismiss(Crew::Housekeeper); CHECK(D.Payroll==0 && D.WagesDue==35);
  CHECK(D.Employ(Crew::Housekeeper) && D.WagesDue==35); // rehire same day is free
  D.Dismiss(Crew::Housekeeper);
  CHECK(D.Collect(0,R[0]) && D.CheckIn(1,R[1]) && D.EndDay() && D.WagesDue==0 && D.Books.DayTotal(2,ELedger::Wages)==-35);
  FReception Poor; Poor.Books.Cash=54; CHECK(!Poor.Employ(Crew::Housekeeper) && !Poor.Payroll); Poor.Books.Cash=55; CHECK(Poor.Employ(Crew::Housekeeper) && Poor.Spendable()==0);
  // Closing always reconciles
  CHECK(D.Books.Closing(2)-D.Books.Opening(2)==D.Books.DayTotal(2,ELedger::RoomPayment)+D.Books.DayTotal(2,ELedger::Operating)+D.Books.DayTotal(2,ELedger::Wages));
  // Housekeeper
  FHousekeeper K; FSupplyStock S; FRoomTurnover Rooms[4];
  CHECK(!K.Work(1,Rooms,4,S,-1,0,true));
  K.Hire(); CHECK(K.Hired() && K.State==EStaffState::Idle);
  K.Work(1,Rooms,4,S,-1,0,false); CHECK(K.State==EStaffState::Idle && K.Room==-1);
  Rooms[1].Occupy(); Rooms[1].Checkout(Chore::Full); Rooms[2].Occupy(); Rooms[2].Checkout(Chore::Light);
  K.Work(1,Rooms,4,S,1,Chore::Bed,false); CHECK(K.Room==2 && K.State==EStaffState::Walking); // avoids owner's room
  K.LetGo(); K.Hire();
  K.Work(1,Rooms,4,S,-1,0,false); CHECK(K.Room==1 && K.State==EStaffState::Walking);
  int Racks=S.Rack[0]+S.Cases[0];
  bool changed=false; for(int i=0;i<10;i++) changed|=K.Work(1,Rooms,4,S,-1,0,true);
  CHECK(changed && !Rooms[1].Needs(Chore::Trash) && Rooms[1].Needs(Chore::Bed) && S.Rack[0]+S.Cases[0]==Racks);
  for(int i=0;i<10;i++) K.Work(1,Rooms,4,S,-1,0,true);
  CHECK(!Rooms[1].Needs(Chore::Bed) && S.Rack[0]+S.Cases[0]==Racks-1);
  // owner takes the vanity: housekeeper skips to towels
  for(int i=0;i<10;i++) K.Work(1,Rooms,4,S,1,Chore::Sink,true);
  CHECK(Rooms[1].Needs(Chore::Sink) && !Rooms[1].Needs(Chore::Towels));
  for(int i=0;i<5;i++) K.Work(1,Rooms,4,S,1,Chore::Sink,true);
  CHECK(K.State==EStaffState::Cleaning && K.Task==0 && Rooms[1].Needs(Chore::Sink));
  // run out of cleaner: room 102 still has work they can do, so they move there
  S.Rack[1]=0; S.Cases[1]=0;
  K.Work(1,Rooms,4,S,-1,0,true); CHECK(K.Room==2 && K.State==EStaffState::Walking);
  for(int i=0;i<40;i++) K.Work(1,Rooms,4,S,-1,0,true);
  CHECK(!Rooms[2].Needs(Chore::Bed) && !Rooms[2].Needs(Chore::Towels) && Rooms[2].Needs(Chore::Sink));
  CHECK(K.State==EStaffState::Blocked && K.Missing==1 && K.Room==2);
  CHECK(Rooms[1].Needs(Chore::Sink) && !Rooms[1].Available() && !Rooms[2].Available()); // never claims it done
  S.Cases[1]=2;
  for(int i=0;i<14;i++) K.Work(1,Rooms,4,S,-1,0,true);
  CHECK(Rooms[2].Available() && S.Cases[1]==1 && K.Turned==1);
  K.Work(1,Rooms,4,S,-1,0,false); CHECK(K.Room==1);
  for(int i=0;i<14;i++) K.Work(1,Rooms,4,S,-1,0,true);
  CHECK(Rooms[1].Available() && K.Turned==2 && K.Room==-1);
  // the owner walks into the target room before the housekeeper arrives
  S.Cases[1]=4; Rooms[3].Occupy(); Rooms[3].Checkout(Chore::Light);
  K.Work(1,Rooms,4,S,-1,0,false); CHECK(K.Room==3);
  K.Work(1,Rooms,4,S,3,0,false); CHECK(K.Room==-1 && K.State==EStaffState::Idle);
  for(int i=0;i<40;i++) K.Work(1,Rooms,4,S,-1,0,true); // owner leaves; they go and finish it
  CHECK(Rooms[3].Available());
  // first missing product doesn't stall other chores in the same room
  FHousekeeper K2; K2.Hire(); FSupplyStock S2; S2.Rack[0]=0; S2.Cases[0]=0; FRoomTurnover R2[4]; R2[0].Occupy(); R2[0].Checkout(Chore::Full);
  for(int i=0;i<60;i++) K2.Work(1,R2,4,S2,-1,0,i>0);
  CHECK(R2[0].Needs(Chore::Bed) && !R2[0].Needs(Chore::Trash) && !R2[0].Needs(Chore::Sink) && !R2[0].Needs(Chore::Towels) && K2.State==EStaffState::Blocked && K2.Missing==0);
  // next room; the owner finishes it while the housekeeper walks
  Rooms[0].Occupy(); Rooms[0].Checkout(Chore::Light);
  K.Work(1,Rooms,4,S,-1,0,false); CHECK(K.Room==0);
  for(uint8 c:{Chore::Bed,Chore::Sink,Chore::Towels}) Rooms[0].Complete(c);
  CHECK(Rooms[0].Inspect());
  K.Work(1,Rooms,4,S,-1,0,false); CHECK(K.Room==-1 && K.State==EStaffState::Idle);
  K.LetGo(); CHECK(!K.Hired() && !K.Work(1,Rooms,4,S,-1,0,true));
  printf(fails?"FAILED %d\n":"ALL PASSED\n",fails); return fails;
}
