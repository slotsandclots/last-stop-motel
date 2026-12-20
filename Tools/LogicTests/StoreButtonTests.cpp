#include "Supplier.h"
#include <cstdio>
const FTraveler& FReception::Profile(int32 I){ static FTraveler G[6]={}; return G[I]; }
int main(){ FSupplier S; int f=0;
 f+=S.Button({FSupplier::StaffTabX,FSupplier::TabY})!=FSupplier::StaffTab;
 f+=S.Button({FSupplier::UpgradesTabX,FSupplier::TabY})!=FSupplier::UpgradesTab;
 f+=S.Button({FSupplier::SuppliesTabX,FSupplier::TabY})!=FSupplier::SuppliesTab;
 f+=S.Button({FSupplier::BuyX,FSupplier::UpgradeTop})!=INDEX_NONE;
 S.StaffPage=true; f+=S.Button({FSupplier::BuyX,FSupplier::UpgradeTop})!=FSupplier::StaffButton;
 f+=S.Button({FSupplier::OrderX,FSupplier::OrderY})!=INDEX_NONE;
 S.StaffPage=false; S.UpgradesPage=true; f+=S.Button({FSupplier::BuyX,FSupplier::UpgradeTop})!=FSupplier::FirstUpgrade;
 printf(f?"FAIL %d\n":"BUTTONS OK\n",f); return f; }
