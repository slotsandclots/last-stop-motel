#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

namespace { constexpr double S=FSupplyStock::ShelfShift; }

void AMotelSite::BuildShelves()
{
    Box({119,-484+S,101},{184,6,199},"674332","Shelf");
    for(double X : {29.,89.,149.,209.})
        Box({X,-463+S,98},{5,53,196},"744630","Shelf");
    for(double Z : {19.,93.,164.,198.})
        Box({119,-463+S,Z},{188,54,5},"BA7846","Shelf");
    Box({119,-437+S,181},{184,6,29},"18515B","Shelf");
    Label("H O U S E K E E P I N G",{119,-433+S,181},13,"FFF1CA",90);
    for(int32 I=0;I<3;++I)
    {
        const double X=59.+I*60;
        auto& D=Bins[I];
        FString Accent=I==0?"C26C3B":I==1?"278C9A":"52826C";
        Box({X,-435+S,93},{57,5,14},Accent,"Shelf");
        D.Label=Label(FString(FSupplyStock::Name(I)).ToUpper(),{X,-432+S,93},8,"FFF7E5",90);
        D.Box=Part(NewObject<USceneComponent>(this),{X,-460+S,22});
        Box({0,0,20},{49,41,40},"CC8B4E","Shelf",D.Box);
        Box({0,0,40},{50,42,3},"E9AE70","Shelf",D.Box);
        Box({0,0,42},{8,42,1},"F7D897","Shelf",D.Box);
        Box({0,21,22},{38,2,20},"FFE3B8","Shelf",D.Box);
        Box({0,22.5,22},{29,1,9},Accent,"Shelf",D.Box);
        for(int32 J=0;J<=4;++J)
        {
            const bool Held=J==4;
            const double U=I==1?X+((J%2)*23-11.5):X;
            const double Z=I==1?110.+(J/2)*31:103.+J*15;
            auto* Unit=Part(NewObject<USceneComponent>(this),{U,-460+S,Z});
            if(Held) D.InHand=Unit; else D.Units[J]=Unit;
            if(I==1)
            {
                Box({0,0,-2},{18,18,23},Accent,"Shelf",Unit,Tube,!Held);
                Box({0,0,12},{9,9,6},"F5CC6A","Shelf",Unit,Tube,!Held);
                Box({0,9,-2},{12,1,9},"FFF2DA","Shelf",Unit,nullptr,!Held);
            }
            else
            {
                Box({0,0,0},{48,38,13},I==0?"FFF0D3":"98CBB6","Shelf",Unit,nullptr,!Held);
                Box({-14,0,0},{6,39,13.4},Accent,"Shelf",Unit,nullptr,!Held);
                Box({2,19,0},{39,1,1.5},I==0?"D6B584":"58968C","Shelf",Unit,nullptr,!Held);
            }
        }
    }
    DisplayStock();
}

void AMotelSite::DisplayStock()
{
    RefreshCart();
    for(int32 I=0;I<3;++I)
    {
        auto& D=Bins[I];
        for(int32 J=0;J<4;++J) ShowGroup(D.Units[J],J<Store.Rack[I]);
        ShowGroup(D.Box,Store.Cases[I]>0);
        D.Label->SetText(FText::FromString(FString::Printf(TEXT("%s  %d"),*FString(FSupplyStock::Name(I)).ToUpper(),Store.Rack[I])));
        const bool Held=Hands.Task==Chore::Stockroom && Hands.Dragged && Hands.Grab>=0 && Hands.Grab<9 && Hands.Grab%3==I;
        D.InHand->SetVisibility(Held,true);
        if(Held)
            D.InHand->SetRelativeLocation(Hands.AtDepth(Hands.Cursor,{119,-379+S,106}));
    }
}

void AMotelSite::OpenStock()
{
    Hands=FHandWork{};
    Hands.Task=Chore::Stockroom;
    Hands.Room=0;
    Hands.Frame({119,-227+S,103},{119,-460+S,103},610);
    Hands.Title=TEXT("SUPPLY ROOM");
    StockGuide();
}

void AMotelSite::StockGuide()
{
    Hands.Meter=FString::Printf(TEXT("%d / %d   Packed"),Bag.Sheets+Bag.Cleaner+Bag.Towels,3*Bag.Capacity);
    Hands.Fraction=(Bag.Sheets+Bag.Cleaner+Bag.Towels)/(3.f*Bag.Capacity);
    Hands.Hint=Bag.Full()?FString(Bag.HasCart()?TEXT("Cart full: enough for two rooms. Right-click to return."):TEXT("Bag full. Right-click to return to the motel.")):
        FString(Bag.HasCart()?TEXT("Click Fill cart for all supplies, or click individual items."):TEXT("Click Fill bag for all supplies, or click individual items."));
}

void AMotelSite::StockGrip(bool Pressed)
{
    auto& H=Hands;
    auto Near=[&](FVector2D Point,double Width,double Height)
    {
        auto Offset=H.Cursor-Point;
        return FMath::Abs(Offset.X)<=Width && FMath::Abs(Offset.Y)<=Height;
    };
    if(Pressed && H.OverFill())
    {
        H.Grab=9;
        return;
    }
    if(!Pressed && H.Grab==9)
    {
        H.Grab=INDEX_NONE;
        if(!H.OverFill()) return;
        for(int32 I=0;I<3;++I)
        {
            int32& Packed=Bag.Item(I);
            FSupplyStock::Transfer(Store.Rack[I],Packed,Bag.Capacity,Bag.Capacity);
            FSupplyStock::Transfer(Store.Cases[I],Packed,Bag.Capacity,Bag.Capacity);
        }
        StockGuide();
        if(!Bag.Full()) H.Hint=TEXT("Some stock ran out. Order more cases on the desk computer.");
        DisplayStock();
        return;
    }
    if(Pressed)
    {
        H.Grab=INDEX_NONE;
        StockGuide();
        for(int32 I=0;I<3;++I)
        {
            if(Near(FSupplyStock::ShelfPoint(I),77,112))
            {
                if(Store.Rack[I]==0) H.Hint=TEXT("Empty shelf. Click its carton below.");
                else if(Bag.Item(I)==Bag.Capacity) H.Hint=FString::Printf(TEXT("You already have %d of these."),Bag.Capacity);
                else { H.Grab=I; H.Hint=TEXT("Release over your bag to pack one unit."); }
            }
            else if(Near(FSupplyStock::CasePoint(I),77,94))
            {
                if(Store.Cases[I]==0) H.Hint=TEXT("Empty carton. Order a case on the desk computer.");
                else if(Store.Rack[I]==FSupplyStock::Limit) H.Hint=TEXT("This shelf is full.");
                else { H.Grab=3+I; H.Hint=TEXT("Release on the matching shelf to unpack as much as fits."); }
            }
            else if(Near(FSupplyStock::BagPoint(I),122,37) && Bag.Item(I)>0)
            {
                H.Grab=6+I;
                H.Hint=TEXT("Return this item to its shelf.");
            }
        }
    }
    else if(H.Grab>=0)
    {
        const int32 I=H.Grab%3;
        const bool Pack=H.Grab<3;
        const bool Unpack=H.Grab>=3 && H.Grab<6;
        int32 Moved=0;
        if(Pack && (!H.Dragged || Near({448.,0.},128,150)))
            Moved=FSupplyStock::Transfer(Store.Rack[I],Bag.Item(I),Bag.Capacity,1);
        if(!Pack && (!H.Dragged || Near(FSupplyStock::ShelfPoint(I),78,112)))
            Moved=FSupplyStock::Transfer(Unpack?Store.Cases[I]:Bag.Item(I),Store.Rack[I],FSupplyStock::Limit,Unpack?4:1);
        H.Grab=INDEX_NONE;
        StockGuide();
        if(!Moved) H.Hint=TEXT("No transfer. Try the highlighted destination with space.");
        else if(Unpack) H.Hint=FString::Printf(TEXT("%s  +%d on shelf.  Click to pack."),FSupplyStock::Name(I),Moved);
        else if(!Pack) H.Hint=TEXT("One unit returned to stock.");
    }
    DisplayStock();
}


// The housekeeping cart, parked against the end wall beside the shelf. Hidden until bought on the
// desk computer. Not solid, so a hidden cart never blocks the player.
void AMotelSite::BuildCart()
{
    CartProp=Part(NewObject<USceneComponent>(this),{285,-782,0});
    auto Piece=[&](FVector P,FVector Size,FString Hex,UStaticMesh* Shape=nullptr)
    {
        return Box(P,Size,Hex,NAME_None,CartProp,Shape,false);
    };
    // Frame: two shelves on four posts, a push handle at the open end.
    for(double X:{-52.,52.}) for(double Y:{-22.,22.})
    {
        Piece({X,Y,52},{4,4,88},"3B4447");
        Piece({X,Y,5},{9,9,9},"1E2324",Tube);
    }
    for(double Z:{18.,56.,94.}) Piece({0,0,Z},{110,48,4},"5D7F86");
    Piece({62,0,104},{4,44,4},"2A3133");
    for(double Y:{-20.,20.}) Piece({58,Y,100},{10,4,4},"2A3133");
    // Clean linen, towels and a spray bottle ride on the cart only while they are packed.
    for(int32 I=0;I<3;++I) CartLoad[I]=Part(NewObject<USceneComponent>(this),FVector::ZeroVector,CartProp);
    Box({-20,0,66},{50,40,16},"FFF0D3",NAME_None,CartLoad[0],nullptr,false);
    Box({-20,0,76},{50,40,4},"F2D9A6",NAME_None,CartLoad[0],nullptr,false);
    Box({28,0,64},{36,36,12},"98CBB6",NAME_None,CartLoad[2],nullptr,false);
    Box({28,0,72},{36,36,4},"7FB3A0",NAME_None,CartLoad[2],nullptr,false);
    Box({-30,-6,104},{10,10,18},"278C9A",NAME_None,CartLoad[1],Tube,false);
    Box({-30,-6,116},{5,5,6},"F5CC6A",NAME_None,CartLoad[1],Tube,false);
    Piece({20,0,28},{70,40,16},"CBB79A");
    Piece({0,25,37},{96,3,34},"2F5B60");
    Label(TEXT("HOUSEKEEPING"),{0,27,37},9,"FFE08A",90,CartProp);
    CartProp->SetVisibility(false,true);
}
