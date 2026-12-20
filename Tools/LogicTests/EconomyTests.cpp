#include "Supplier.h"
#include <cstdio>
const FTraveler& FReception::Profile(int32 I){ static FTraveler G[FReception::Count]={}; for(auto&g:G){g.Turnover=Chore::Full;g.Budget=90;} return G[I]; }
int fails=0;
#define CHECK(c) do{ if(!(c)){printf("FAIL line %d: %s\n",__LINE__,#c);++fails;} }while(0)
int main(){
  // Reviewer's case: empty motel, every room dirty, no stock, $65 in the till.
  FReception E; FRoomTurnover R[4]; E.Books.Cash=65;
  const int32 Kit=FSupplier::Price(0)+FSupplier::Price(1)+FSupplier::Price(2);
  CHECK(E.Spendable()<Kit && E.Budget(ELedger::Supplies)==65 && E.Budget(ELedger::Upgrades)==45);
  CHECK(E.Buy(ELedger::Supplies,Kit) && E.Books.Cash==17);
  CHECK(E.CheckIn(0,R[0]) && E.Spendable()==0 && !E.Buy(ELedger::Supplies,1));
  CHECK(E.EndDay() && E.Books.Cash==0 && E.OwedPower==3 && E.Books.Closing(1)==0);
  CHECK(E.Spendable()==0);
  CHECK(E.Collect(0,R[0]) && E.Books.Cash==FReception::Rate(0)-3 && !E.OwedPower && E.Books.Total(ELedger::Operating)==-20);
  // Wages short too.
  FReception W; FRoomTurnover WR[4]; W.Books.Cash=60; CHECK(W.Employ(Crew::Housekeeper)); CHECK(W.CheckIn(1,WR[1]));
  W.Books.Spend(1,ELedger::Supplies,30); // as if spent before the guest arrived
  CHECK(W.EndDay() && W.Books.Cash==0 && W.OwedPower==0 && W.OwedWages==25);
  CHECK(W.Collect(1,WR[1]) && W.Books.Cash==FReception::Rate(1)-25 && W.Books.Total(ELedger::Wages)==-35);
  // Upgrades never use the power money.
  FToolkit K; FReception U; U.Books.Cash=FToolkit::Price(Upgrade::Cloth)+10; CHECK(!K.Buy(Upgrade::Cloth,U));
  printf(fails?"FAILED %d\n":"ECONOMY OK\n",fails); return fails;
}
