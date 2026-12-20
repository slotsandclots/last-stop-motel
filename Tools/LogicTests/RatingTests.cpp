#include "Reception.h"
#include <cstdio>
const FTraveler& FReception::Profile(int32 I){ static FTraveler G[6]={}; for(int i=0;i<6;i++){G[i].Turnover=Chore::Full;G[i].Budget=79;} return G[I]; }
int fails=0;
#define CHECK(c) do{ if(!(c)){printf("FAIL line %d: %s\n",__LINE__,#c);++fails;} }while(0)
int main(){
  FReception D; FRoomTurnover R[4];
  // Five happy stays in Room 101 ($65), then the motel is rated 5.0 and guests pay $10 more.
  for(int n=0;n<5;n++){ CHECK(D.CheckIn(0,R[0])); CHECK(D.EndDay()); CHECK(D.Collect(0,R[0])); R[0]=FRoomTurnover{}; }
  CHECK(D.Rating10()==50 && D.WordOfMouth()==10 && D.WillPay(0)==89);
  // Room 104 at $80 is now within an $89 budget: no star lost.
  CHECK(D.CheckIn(3,R[3]) && D.EndDay() && D.Collect(3,R[3]) && D.Receipts.Last().Stars==5);
  // Rounding: 4,5,5,5,5 = 4.8.
  FReception E; for(int s:{4,5,5,5,5}) E.Receipts.Add({0,0,65,1,s}); CHECK(E.Rating10()==48 && E.WordOfMouth()==8);
  FReception F; for(int s:{3,3,3,4,4}) F.Receipts.Add({0,0,65,1,s}); CHECK(F.Rating10()==34 && F.WordOfMouth()==-6 && F.WillPay(1)==73);
  printf(fails?"FAILED %d\n":"RATING OK\n",fails); return fails;
}
