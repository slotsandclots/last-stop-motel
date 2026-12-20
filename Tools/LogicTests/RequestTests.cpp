#include "SaveState.h"
#include <cstdio>
const FTraveler& FReception::Profile(int32 I){ static FTraveler G[FReception::Count]={}; for(int i=0;i<FReception::Count;i++){G[i].Turnover=Chore::Full;G[i].Budget=90;G[i].Ask=i%3==0?GuestAsk::Towels:i%3==1?GuestAsk::WakeUp:GuestAsk::None;} return G[I]; }
int fails=0;
#define CHECK(c) do{ if(!(c)){printf("FAIL line %d: %s\n",__LINE__,#c);++fails;} }while(0)
int main(){
  FReception D; FRoomTurnover R[4];
  CHECK(D.CheckIn(0,R[0]) && D.Stays[0].Ask==GuestAsk::Towels); // visitor 0
  CHECK(D.CheckIn(1,R[1]) && D.Stays[1].Ask==GuestAsk::WakeUp); // visitor 1
  CHECK(D.CheckIn(2,R[2]) && D.Stays[2].Ask==GuestAsk::None);   // visitor 2
  CHECK(D.FirstAsk()==-1 && !D.Raise(2) && D.Raise(1) && D.FirstAsk()==1 && !D.Answer(1,GuestAsk::Towels));
  CHECK(D.Answer(1,GuestAsk::WakeUp) && D.FirstAsk()==-1);
  CHECK(D.Raise(0) && D.FirstAsk()==0);
  // Save mid-night keeps the call waiting.
  FMotelSnapshot A; A.Desk=D; for(int i=0;i<4;i++) A.Rooms[i]=R[i];
  FMotelSnapshot B; CHECK(B.Read(A.Write()) && B.Desk.Asking(0,GuestAsk::Towels) && B.Desk.Stays[1].AskState==EAskState::Answered && B.Desk.Stays[2].Ask==GuestAsk::None);
  CHECK(D.EndDay() && D.Stays[2].AskState==EAskState::Dropped && D.FirstAsk()==-1);
  CHECK(D.Collect(0,R[0]) && D.Receipts.Last().Stars==4 && !D.Receipts.Last().Tip);
  CHECK(D.Collect(1,R[1]) && D.Receipts.Last().Stars==5 && D.Receipts.Last().Tip==8 && D.Books.Total(ELedger::RoomPayment)==65+70+8);
  CHECK(D.Collect(2,R[2]) && D.Receipts.Last().Stars==5);
  FMotelSnapshot C; C.Desk=D; FMotelSnapshot E; CHECK(E.Read(C.Write()) && E.Desk.Receipts[1].Tip==8 && E.Desk.Books.Cash==D.Books.Cash);
  // An old save without request keys: guests in house won't call.
  FMotelSnapshot O; CHECK(O.Read(TEXT("version=1\nday=2\nstay.0.visitor=1\nstay.0.night=2\n")) && O.Desk.Stays[0].Ask==GuestAsk::None && !O.Desk.Raise(0));
  printf(fails?"FAILED %d\n":"REQUESTS OK\n",fails); return fails;
}
