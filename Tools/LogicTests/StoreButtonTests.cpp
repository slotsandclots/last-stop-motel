#include "Supplier.h"
#include <cstdio>
const FTraveler& FReception::Profile(int32 I){ static FTraveler G[FReception::Count]={}; return G[I]; }
int main(){ FSupplier S; int f=0;
 f+=S.Button({FSupplier::StaffTabX,FSupplier::TabY})!=FSupplier::StaffTab;
 f+=S.Button({FSupplier::UpgradesTabX,FSupplier::TabY})!=FSupplier::UpgradesTab;
 f+=S.Button({FSupplier::SuppliesTabX,FSupplier::TabY})!=FSupplier::SuppliesTab;
 f+=S.Button({FSupplier::BuyX,FSupplier::UpgradeTop})!=INDEX_NONE;
 S.StaffPage=true; f+=S.Button({FSupplier::BuyX,FSupplier::UpgradeTop})!=FSupplier::StaffButton;
 f+=S.Button({FSupplier::OrderX,FSupplier::OrderY})!=INDEX_NONE;
 S.StaffPage=false; S.UpgradesPage=true; f+=S.Button({FSupplier::BuyX,FSupplier::UpgradeTop})!=FSupplier::FirstUpgrade;
 S.UpgradesPage=false; f+=S.Button({FSupplier::RoomsTabX,FSupplier::TabY})!=FSupplier::RoomsTab;
 S.RoomsPage=true; for(int i=0;i<4;i++) f+=S.Button({FSupplier::BuyX,FSupplier::RoomTop+i*FSupplier::RoomStep})!=FSupplier::FirstRoom+i;
 f+=S.Button({FSupplier::BuyX,FSupplier::RoomTop+FSupplier::RoomStep/2})!=INDEX_NONE;
 // Tabs never overlap each other.
 f+=FSupplier::UpgradesTabX-FSupplier::SuppliesTabX<2*FSupplier::TabHalfWidth || FSupplier::StaffTabX-FSupplier::UpgradesTabX<2*FSupplier::TabHalfWidth || FSupplier::RoomsTabX-FSupplier::StaffTabX<2*FSupplier::TabHalfWidth;
 printf(f?"FAIL %d\n":"BUTTONS OK\n",f); return f; }
