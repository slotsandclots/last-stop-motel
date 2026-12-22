#include "SaveState.h"
#include <cstdio>
const FTraveler& FReception::Profile(int32 I){ static FTraveler G[FReception::Count]={}; for(int i=0;i<FReception::Count;i++){G[i].Turnover=Chore::Full;G[i].Budget=i==1?85:79;G[i].Quiet=i==1;} return G[I]; }
int fails=0;
#define CHECK(c) do{ if(!(c)){printf("FAIL line %d: %s\n",__LINE__,#c);++fails;} }while(0)
int main(){
  FReception D; FRoomTurnover R[4]; D.Books.Cash=157;
  // Nobody is staying, so $20 is kept for the night and $48 for supplies.
  CHECK(!D.Refurbish(0) && D.ProjectBudget()==89);
  D.Books.Cash=158; CHECK(D.Refurbish(0) && D.Books.Cash==68 && D.ProjectBudget()==0 && !D.Refurbish(0) && !D.Refurbish(4) && !D.Refurbish(-1));
  CHECK(D.Price(0)==75 && D.Price(1)==70 && D.IsRefurbished(0) && !D.Noisy(0) && D.Noisy(1) && !D.Noisy(2));
  D.Next=1; CHECK(D.CheckIn(0,R[0]) && D.Stays[0].Rate==75);  // quiet guest, budget 85, in deluxe 101
  CHECK(D.CheckIn(1,R[1]));  // next guest, not quiet
  CHECK(D.EndDay() && D.Collect(0,R[0]) && D.Receipts.Last().Stars==5);
  // Saved and loaded
  FMotelSnapshot A; A.Desk=D; FMotelSnapshot B; CHECK(B.Read(A.Write()) && B.Desk.IsRefurbished(0) && !B.Desk.IsRefurbished(1) && B.Desk.Price(0)==75);
  FMotelSnapshot O; CHECK(O.Read(TEXT("version=1\nday=1\nrefurbished=99\n")) && O.Desk.Refurbished==15);
  // A quiet guest in an ordinary Room 102 still loses a star.
  FReception Q; FRoomTurnover QR[4]; Q.Next=1; CHECK(Q.CheckIn(1,QR[1]) && Q.EndDay() && Q.Collect(1,QR[1]) && Q.Receipts.Last().Stars==4);
  printf(fails?"FAILED %d\n":"REFURB OK\n",fails); return fails;
}
