#include "MotelPlayer.h"
#include "MotelSite.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void AShiftHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* P=Cast<ACaretaker>(GetOwningPawn());
    if(!P || !P->Site || !Canvas) return;
    float S=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    float W=Canvas->SizeX/S, H=Canvas->SizeY/S;
    FLinearColor Navy(.008f,.027f,.035f,.91f), Cream(1,.92f,.72f), Gold(1,.52f,.105f), White(1,1,.94f);
    UFont* Font=GEngine->GetLargeFont();
    auto Panel=[&](float X,float Y,float Width,float Height,FLinearColor Tint)
    {
        DrawRect(Tint,X*S,Y*S,Width*S,Height*S);
    };
    auto Line=[&](FString Text,float X,float Y,float Height,FLinearColor Tint,bool Center=false)
    {
        float TW,TH;
        GetTextSize(Text,TW,TH,Font,1);
        float Scale=Height/FMath::Max(TH,1.f);
        DrawText(Text,Tint,(X-(Center?TW*Scale/2:0))*S,Y*S,Font,Scale*S);
    };
    if(P->Paused)
    {
        Panel(0,0,W,H,FLinearColor(0.01f,.018f,.025f,.76f));
        Line("LAST STOP MOTEL",W/2,H/2-67,25,Gold,true);
        Line("Shift paused",W/2,H/2-31,41,Cream,true);
        Line("Esc   Resume       /       Q   Quit",W/2,H/2+43,22,White,true);
        return;
    }
    const auto& Site=*P->Site;
    // Announce deliveries even during a close-up, so the notice is waiting when the player looks up.
    if(Site.Deliveries()!=P->SeenDeliveries)
    {
        P->SeenDeliveries=Site.Deliveries();
        const int32 N=Site.WaitingBoxes();
        P->Announce(FString::Printf(TEXT("Delivery arrived  /  %d %s at the lobby entrance"),N,N==1?TEXT("box"):TEXT("boxes")),4.f);
    }
    const FLinearColor Mint(.32f,.93f,.68f), Muted(.64f,.72f,.72f);
    if(Site.Working())
    {
        const auto& Job=Site.Work();
        const FVector2D Centre(W*.5f,H*.5f);
        auto Segment=[&](FVector2D A,FVector2D B,FLinearColor Color,float Weight=2.f)
        {
            A=(A+Centre)*S; B=(B+Centre)*S;
            DrawLine(A.X,A.Y,B.X,B.Y,Color,Weight*S);
        };
        auto Ring=[&](FVector2D Pos,float Radius,FLinearColor Color,int Step=1)
        {
            for(int k=0;k<40;k+=Step)
            {
                FVector2D V(Radius,0);
                Segment(Pos+V.GetRotated(9*k),Pos+V.GetRotated(9*(k+1)),Color,2.2f);
            }
        };
        if(Job.Task==Chore::Reception)
        {
            const FReception& D=Site.Desk();
            const int32 Due=D.Due(), Guest=D.Customer(), Hot=FReception::Button(Job.Cursor);
            const float CX=Centre.X+D.PanelX, CY=Centre.Y, L=CX-258;
            const auto Tile=FLinearColor(.024f,.069f,.074f,.98f);
            const bool Morning=D.ConfirmMorning;
            // While a guest walks off, the screen stays useful: it shows who is next and what they want,
            // and the next guest steps up here without the desk being closed.
            const bool Busy=Site.Walking();
            Panel(L-21,CY-309,558,614,FLinearColor(.008f,.027f,.035f,.975f));
            Panel(L-21,CY-309,558,5,Gold);
            Line(FString::Printf(TEXT("LAST STOP    /    DAY %02d"),D.Day),L,CY-287,19,Gold);
            if(!D.Receipts.IsEmpty())
                Line(FString::Printf(TEXT("Reviews %.1f"),D.Rating()),L+300,CY-287,19,Cream,true);
            Line(TEXT("Cash  ")+FLedger::Money(D.Books.Cash),L+430,CY-287,19,Mint,true);
            auto Cursor=[&]()
            {
                const FVector2D Point=Centre+Job.Cursor;
                Ring(Job.Cursor,8,Navy);
                Ring(Job.Cursor,6,White);
                Panel(Point.X-2,Point.Y-2,4,4,Navy);
            };
            if(D.Report)
            {
                // Day-end summary: every line comes from the ledger, so it always adds up to the cash change.
                const int32 Day=D.Report;
                const FLedger& B=D.Books;
                const int32 Opened=B.OpeningCash(Day), Net=B.DayNet(Day);
                const FLinearColor Loss(1,.45f,.32f);
                Line(FString::Printf(TEXT("Day %d summary"),Day),L,CY-253,34,White);
                Line(FString::Printf(TEXT("Opened with %s    /    Closed with %s"),*FLedger::Money(Opened),*FLedger::Money(Opened+Net)),L,CY-206,20,Cream);
                const int32 Running=-B.DayTotal(Day,ELedger::Running);
                const int32 Rooms=FMath::Max(0,(Running-FReception::NightlyBase)/FReception::NightlyPerRoom);
                struct FRow { FString Label; int32 Amount; };
                const FRow Rows[]={
                    {TEXT("Room payments"),B.DayTotal(Day,ELedger::RoomPayment)},
                    {TEXT("Tips"),B.DayTotal(Day,ELedger::Tip)},
                    {TEXT("Supplies + repairs"),B.DayTotal(Day,ELedger::Supplies)+B.DayTotal(Day,ELedger::Repairs)},
                    {TEXT("Upgrades"),B.DayTotal(Day,ELedger::Upgrade)},
                    {FString::Printf(TEXT("Running costs   ($%d + $%d x %d %s)"),FReception::NightlyBase,
                        FReception::NightlyPerRoom,Rooms,Rooms==1?TEXT("room"):TEXT("rooms")),-Running},
                    {D.StaffRooms.Contains(Day)?FString::Printf(TEXT("Staff wages   (Dot readied %d %s)"),D.StaffRooms[Day],
                        D.StaffRooms[Day]==1?TEXT("room"):TEXT("rooms")):FString(TEXT("Staff wages")),B.DayTotal(Day,ELedger::Wages)}};
                auto Money=[](int32 V){ return V<0?FString::Printf(TEXT("-$%d"),-V):V?FString::Printf(TEXT("+$%d"),V):FString(TEXT("$0")); };
                for(int32 I=0;I<int32(UE_ARRAY_COUNT(Rows));++I)
                {
                    const float Y=CY-164+I*26;
                    Line(Rows[I].Label,L+15,Y,18,Rows[I].Amount?Cream:Muted);
                    Line(Money(Rows[I].Amount),L+470,Y,18,Rows[I].Amount>0?Mint:Rows[I].Amount<0?Loss:Muted,true);
                }
                Panel(L+15,CY-6,486,1,Muted);
                Line("Net for the day",L+15,CY+4,22,White);
                Line(Money(Net),L+470,CY+4,22,Net>=0?Mint:Loss,true);
                const int32 Out=D.Checkouts(Day);
                int32 Stars=0;
                for(const auto& R:D.Receipts) if(R.Paid==Day) Stars+=R.Stars;
                Line(Out?FString::Printf(TEXT("%d checked out   /   %.1f stars   /   Tips $%d of $%d"),Out,float(Stars)/Out,
                        B.DayTotal(Day,ELedger::Tip),Out*FReception::TipAmount):FString(TEXT("No checkouts today")),
                    L+15,CY+42,18,Cream);
                TArray<FString> Tips;
                D.Advice(Day).ParseIntoArrayLines(Tips);
                for(int32 N=0;N<Tips.Num() && N<2;++N) Line(Tips[N],L+15,CY+72+N*22,17,Gold);
                Panel(L,CY+D.AcceptY-27,516,54,Hot==4?Cream:Gold);
                Line(FString::Printf(TEXT("Start day %d"),D.Day),CX,CY+D.AcceptY-13,23,Navy,true);
                int32 Leaving=0;
                for(const auto& Stay:D.Stays) Leaving+=Stay.Visitor!=INDEX_NONE && Stay.Night<D.Day;
                // Answers "why did I lose money?" on the first day: the money is waiting at checkout.
                Line(Leaving?FString::Printf(TEXT("This morning: %d %s to check out, about $%d expected."),Leaving,
                        Leaving==1?TEXT("guest"):TEXT("guests"),D.DueAtCheckout()):
                    FString(TEXT("This morning: walk-ins only.")),CX,CY+D.MorningY-11,18,Cream,true);
                Line("Right mouse   /   Leave desk",CX,CY+269,17,Muted,true);
                Cursor();
                return;
            }
            Line(Busy?Site.DeskStatus():Morning?TEXT("Finish the night?"):Due>=0?TEXT("Guest checkout"):Guest<0?TEXT("No vacancy"):TEXT("Assign a room"),
                L,CY-253,34,White);
            const FString Intro=Busy?(Guest>=0?FString::Printf(TEXT("%s steps up to the counter next."),FReception::Profile(Guest).Name):
                    FString(TEXT("Nobody else is waiting."))):
                Morning?(D.WagesTonight()?FString::Printf(TEXT("%d staying tonight. Tonight's bills: $%d running + $%d Dot."),D.Staying(),D.RunningCost(),D.WagesTonight()):
                    FString::Printf(TEXT("%d staying tonight. Tonight's running costs: $%d."),D.Staying(),D.RunningCost())):
                Due>=0?FString::Printf(TEXT("Room %d   /   One night   /   Payment due"),Due+101):
                Guest<0?TEXT("All four rooms are occupied."):TEXT("One night   /   Click a ready room to confirm the rate.");
            Line(Intro,L,CY-206,20,Cream);
            Line("ROOM",L+15,CY-160,16,Muted);
            Line("STATUS",L+118,CY-160,16,Muted);
            Line("NIGHTLY",L+424,CY-160,16,Muted);
            // Rooms can be compared and picked for the walk-in who is up next, even while a guest walks off.
            const bool Choosing=!Morning && Due<0 && Guest>=0;
            for(int I=0;I<4;++I)
            {
                const auto& R=Site.Status(I);
                const int V=D.Stays[I].Visitor;
                const float Y=CY+D.RowTop+I*D.RowStep;
                const bool Active=(!Busy && I==Due) || I==D.Selected;
                const bool Hover=Hot==I && Choosing && R.Available();
                Panel(L,Y-25,516,50,Active?FLinearColor(.055f,.22f,.17f):Hover?FLinearColor(.04f,.135f,.15f):Tile);
                if(Active || Hover) Panel(L,Y-25,5,50,Active?Mint:Gold);
                Line(FString::FromInt(101+I),L+15,Y-13,23,White);
                FString Info=Site.StatusText(I);
                if(V>=0) Info=FString::Printf(TEXT("%s   /   %s"),FReception::Profile(V).Name,D.Stays[I].Night<D.Day?TEXT("Due"):TEXT("In house"));
                else Info+=I>=2?TEXT("   /   Quiet end"):D.Quiet(I)?TEXT("   /   Soundproofed"):TEXT("   /   Near office");
                // How the guest at the counter would rate each ready room, before anything is clicked.
                FString Fit;
                FLinearColor FitTint=Mint;
                if(Choosing && R.Available())
                {
                    const FReview Guess=D.Review(Guest,I,D.Rate(I));
                    Fit=Guess.Stars==5?FString::Printf(TEXT("Good fit  /  5 stars + $%d tip"),FReception::TipAmount):
                        FString::Printf(TEXT("%s  /  %d stars, no tip"),Guess.Noisy&&Guess.Pricey?TEXT("Noisy + over budget"):
                            Guess.Noisy?TEXT("Too noisy"):TEXT("Over budget"),Guess.Stars);
                    if(Guess.Stars<5) FitTint=Gold;
                }
                const FLinearColor InfoTint=Active||R.Available()?Mint:Muted;
                if(Fit.IsEmpty()) Line(Info,L+118,Y-11,20,InfoTint);
                else
                {
                    Line(Info,L+118,Y-21,18,InfoTint);
                    Line(Fit,L+118,Y+1,16,FitTint);
                }
                Line(FString::Printf(TEXT("$%d"),D.Rate(I)),L+452,Y-12,22,White,true);
            }
            FString Note=D.Note;
            if(Note.IsEmpty()) Note=Due>=0?TEXT("Payment sends this room to housekeeping."):
                TEXT("Inspected rooms only. Guests will wait while you clean.");
            TArray<FString> NoteLines;
            Note.ParseIntoArrayLines(NoteLines);
            for(int32 N=0;N<NoteLines.Num() && N<2;++N)
                Line(NoteLines[N],L,CY+(NoteLines.Num()>1?80:91)+N*22,17,N?Cream:Gold);
            const bool Enabled=!Busy && (Morning || Due>=0 || D.Selected>=0);
            FString Primary=TEXT("Select a ready room");
            if(Busy) Primary=Guest>=0?FString::Printf(TEXT("%s steps up in %ds"),*FReception::FirstName(Guest),
                FMath::Max(1,FMath::CeilToInt(Site.WalkSecondsLeft()))):FString(TEXT("Guest on the way"));
            else if(Morning) Primary=TEXT("Confirm next morning");
            else if(Due>=0) Primary=FString::Printf(TEXT("Collect $%d and check out"),D.Stays[Due].Rate);
            else if(D.Selected>=0) Primary=FString::Printf(TEXT("Check in   /   Room %d   /   $%d"),D.Selected+101,D.Rate(D.Selected));
            else if(Guest<0) Primary=TEXT("No rooms available");
            Panel(L,CY+D.AcceptY-27,516,54,Enabled?(Hot==4?Cream:Gold):Tile);
            Line(Primary,CX,CY+D.AcceptY-13,23,Enabled?Navy:Muted,true);
            if(Due<0 && D.Staying() && !Busy)
            {
                Panel(L,CY+D.MorningY-23,516,46,Hot==5?FLinearColor(.05f,.2f,.21f):Tile);
                Line(Morning?TEXT("Cancel"):TEXT("Next morning"),CX,CY+D.MorningY-11,20,Cream,true);
            }
            Line("Right mouse   /   Leave desk",CX,CY+269,17,Muted,true);
            if(Guest>=0)
            {
                const auto& V=FReception::Profile(Guest);
                const float BX=Centre.X-576,BY=CY+123;
                Panel(BX,BY,539,132,Navy);
                Panel(BX,BY,5,132,Busy?Muted:Gold);
                Line(V.Name,BX+23,BY+15,28,Busy?Muted:White);
                Line(V.Kind,BX+397,BY+22,18,Gold,true);
                Line(Due>=0?TEXT("I'm ready to check out. Could I get my bill?"):V.Request,BX+23,BY+58,21,Cream);
                // Spell out what the guest values, so the request is a rule the player can plan around.
                const FString Wants=Due>=0?FString(Busy?TEXT("UP NEXT    /    DEPARTURE"):TEXT("DEPARTURE")):
                    FString::Printf(TEXT("%s    /    BUDGET $%d%s"),Busy?TEXT("UP NEXT"):TEXT("WALK-IN"),V.Budget,
                        V.Quiet?TEXT("    /    WANTS QUIET"):TEXT(""));
                Line(Wants,BX+23,BY+99,16,Mint);
            }
            const FVector2D Point=Centre+Job.Cursor;
            Ring(Job.Cursor,8,Navy);
            Ring(Job.Cursor,6,White);
            Panel(Point.X-2,Point.Y-2,4,4,Navy);
            return;
        }
        if(Job.Task==Chore::Computer)
        {
            // Supplier website, drawn over the monitor the camera is looking at.
            const FSupplier& Shop=Site.Shop();
            const FSupplyStock& Stock=Site.Stock();
            const int32 Hot=FSupplier::Button(Job.Cursor);
            const float CX=Centre.X, CY=Centre.Y;
            const FLinearColor Page(.95f,.96f,.95f,.99f), Ink(.04f,.08f,.09f), Soft(.36f,.42f,.43f);
            const FLinearColor Brand(.06f,.33f,.35f), RowTint(.87f,.91f,.9f), Key(.78f,.84f,.83f), Warn(.78f,.29f,.12f);
            Panel(CX-540,CY-290,1080,580,Page);
            Panel(CX-540,CY-290,1080,58,Brand);
            Line("ROADSIDE SUPPLY CO.",CX-515,CY-275,26,White);
            Line(TEXT("Your cash   ")+FLedger::Money(Site.Desk().Books.Cash),CX+420,CY-273,22,Gold,true);
            Line("Housekeeping supplies and motel upgrades   /   Free delivery to your lobby door",CX-515,CY-218,18,Soft);
            Line("PRODUCT",CX-495,CY-178,15,Soft);
            Line("YOUR STOCK",CX-310,CY-178,15,Soft);
            Line("PRICE",CX-88,CY-178,15,Soft,true);
            Line("QTY",CX+40,CY-178,15,Soft,true);
            for(int32 I=0;I<FSupplier::Products;++I)
            {
                const float Y=CY+FSupplier::RowTop+I*FSupplier::RowStep;
                Panel(CX-520,Y-33,650,FSupplier::RowHeight,RowTint);
                Panel(CX-520,Y-33,8,FSupplier::RowHeight,FLinearColor::FromSRGBColor(FColor::FromHex(FSupplier::Accent(I))));
                Line(FSupplier::Title(I),CX-495,Y-25,22,Ink);
                Line("Case of 4",CX-495,Y+3,17,Soft);
                Line(FString::Printf(TEXT("Shelf %d  /  Carton %d"),Stock.Rack[I],Stock.Cases[I]),CX-310,Y-11,18,
                    Stock.Rack[I]+Stock.Cases[I]==0?Warn:Ink);
                Line(FString::Printf(TEXT("$%d"),FSupplier::Price(I)),CX-88,Y-13,23,Ink,true);
                for(int32 Side=0;Side<2;++Side)
                {
                    const float BX=CX+(Side?FSupplier::PlusX:FSupplier::MinusX);
                    Panel(BX-22,Y-22,44,44,Hot==I+3*Side?Brand:Key);
                    Line(Side?TEXT("+"):TEXT("-"),BX,Y-17,26,Hot==I+3*Side?White:Ink,true);
                }
                Line(FString::FromInt(Shop.Cart[I]),CX+40,Y-14,24,Ink,true);
            }
            const float X0=CX+160;
            Panel(X0,CY-196,360,402,RowTint);
            Line("YOUR ORDER",X0+18,CY-182,17,Brand);
            const float Wait=Site.NextDelivery();
            if(Wait>=0)
            {
                const int32 Seconds=FMath::CeilToInt(Wait);
                Line(FString::Printf(TEXT("On the way: %d %s   /   %d:%02d"),Site.PendingBoxes(),
                    Site.PendingBoxes()==1?TEXT("box"):TEXT("boxes"),Seconds/60,Seconds%60),X0+18,CY-152,17,Brand);
            }
            int32 Lines=0;
            for(int32 I=0;I<FSupplier::Products;++I)
            {
                if(!Shop.Cart[I]) continue;
                const float Y=CY-112+Lines++*32;
                Line(FString::Printf(TEXT("%d  x  %s"),Shop.Cart[I],FSupplier::Title(I)),X0+18,Y,19,Ink);
                Line(FString::Printf(TEXT("$%d"),Shop.Cart[I]*FSupplier::Price(I)),X0+320,Y,19,Ink,true);
            }
            if(!Lines) Line("Nothing ordered yet.",X0+18,CY-112,19,Soft);
            Panel(X0+18,CY+78,324,1,Soft);
            Line("Total",X0+18,CY+88,23,Ink);
            Line(FString::Printf(TEXT("$%d"),Shop.Total()),X0+320,CY+88,23,Ink,true);
            Line("Delivery   Free, about 1 minute",X0+18,CY+120,16,Soft);
            const bool CanBuy=Shop.Boxes()>0 && (Shop.Total()<=Site.Desk().Books.Cash || Site.EmergencyOrder());
            Panel(CX+FSupplier::OrderX-170,CY+FSupplier::OrderY-30,340,60,CanBuy?(Hot==6?Gold:Brand):Key);
            Line(Shop.Boxes()?FString::Printf(TEXT("Place order   /   $%d"),Shop.Total()):FString(TEXT("Place order")),
                CX+FSupplier::OrderX,CY+FSupplier::OrderY-14,23,CanBuy?White:Soft,true);
            {
                // The first upgrade, listed with what it changes for guests and whether it can be bought now.
                const FReception& D=Site.Desk();
                const float Y=CY+FSupplier::UpgradeY;
                const int32 Target=D.UpgradeTarget();
                const int32 Left=D.UpgradesLeft();
                const bool Afford=D.Books.Cash>=FReception::SoundproofCost;
                const bool CanUpgrade=Left && Target!=INDEX_NONE && Afford;
                Panel(CX-520,Y-33,650,FSupplier::RowHeight,RowTint);
                Panel(CX-520,Y-33,8,FSupplier::RowHeight,FLinearColor::FromSRGBColor(FColor::FromHex(FSupplier::UpgradeAccent())));
                Line("Soundproofing",CX-495,Y-25,22,Ink);
                Line("Drapes + door seals",CX-495,Y+3,16,Soft);
                const FString For=!Left?FString(TEXT("101 + 102 done")):Target!=INDEX_NONE?
                    FString::Printf(TEXT("For Room %d"),101+Target):FString(TEXT("After checkout"));
                Line(For,CX-300,Y-25,18,Target!=INDEX_NONE||!Left?Ink:Warn);
                Line(FString::Printf(TEXT("Quiet 5 stars  /  +$%d a night"),FReception::SoundproofPremium),CX-300,Y+1,15,Soft);
                Line(FString::Printf(TEXT("$%d"),FReception::SoundproofCost),CX-88,Y-13,23,Ink,true);
                Panel(CX+FSupplier::BuyX-62,Y-24,124,48,CanUpgrade?(Hot==7?Gold:Brand):Key);
                Line(!Left?TEXT("Installed"):TEXT("Buy"),CX+FSupplier::BuyX,Y-15,22,CanUpgrade?White:Soft,true);
            }
            {
                // The housekeeping cart: carry four of each product instead of two.
                const auto& Bag=Site.Supplies();
                const float Y=CY+FSupplier::CartY;
                const bool Owned=Bag.HasCart();
                const bool CanCart=!Owned && Site.Desk().Books.Cash>=FSupplyBag::CartCost;
                Panel(CX-520,Y-33,650,FSupplier::RowHeight,RowTint);
                Panel(CX-520,Y-33,8,FSupplier::RowHeight,FLinearColor::FromSRGBColor(FColor::FromHex(FSupplier::CartAccent())));
                Line("Housekeeping cart",CX-495,Y-25,22,Ink);
                Line("Parks by the supply shelf",CX-495,Y+3,16,Soft);
                Line(FString::Printf(TEXT("Carry %d of each, not %d"),FSupplyBag::CartCapacity,FSupplyBag::BaseCapacity),CX-300,Y-25,18,Ink);
                Line("Fewer trips to the shelf",CX-300,Y+1,15,Soft);
                Line(FString::Printf(TEXT("$%d"),FSupplyBag::CartCost),CX-88,Y-13,23,Ink,true);
                Panel(CX+FSupplier::BuyX-62,Y-24,124,48,CanCart?(Hot==8?Gold:Brand):Key);
                Line(Owned?TEXT("Owned"):TEXT("Buy"),CX+FSupplier::BuyX,Y-15,22,CanCart?White:Soft,true);
            }
            if(!Shop.Note.IsEmpty())
                Line(Shop.Note,CX-515,CY+218,18,Shop.Note.StartsWith(TEXT("Paid"))?Brand:Warn);
            Line("Boxes arrive outside the lobby. Carry each one to the supply shelf.",CX-515,CY+242,17,Soft);
            Line("Right mouse   /   Leave computer",CX,CY+266,17,Soft,true);
            const FVector2D Point=Centre+Job.Cursor;
            Ring(Job.Cursor,8,Ink);
            Ring(Job.Cursor,6,White);
            Panel(Point.X-2,Point.Y-2,4,4,Ink);
            return;
        }
        Panel(26,23,279,79,Navy);
        Panel(26,23,4,79,Gold);
        const bool Supplies=Job.Task==Chore::Stockroom;
        Line(Supplies?Job.Title:FString::Printf(TEXT("%d   /   %s"),Job.Room+101,*Job.Title),45,32,20,Cream);
        Line(Job.Meter,45,58,18,Mint);
        Panel(45,84,241,5,FLinearColor(.12f,.23f,.23f,1.f));
        Panel(45,84,241*Job.Fraction,5,Mint);
        Panel(W-221,23,195,42,Navy);
        Line("Right mouse   Back",W-123,33,19,White,true);
        Panel(W*.5f-387,H-71,774,48,Navy);
        Line(Job.Hint,W*.5f,H-59,22,White,true);
        if(Supplies)
        {
            const float CX=W*.5f,CY=H*.5f;
            const auto& Stock=Site.Stock();
            const auto& Bag=Site.Supplies();
            Panel(CX+314,CY-162,268,324,Navy);
            Panel(CX+314,CY-162,268,4,Job.Grab>=0&&Job.Grab<3?Mint:Gold);
            Line(Bag.HasCart()?TEXT("HOUSEKEEPING CART"):TEXT("CLEANING BAG"),CX+448,CY-144,20,Gold,true);
            Line("Click a row to return one",CX+448,CY+123,17,Muted,true);
            Panel(CX+314,CY+173,268,54,Bag.Full()?Mint:Job.OverFill()?Cream:Gold);
            Line(FString(Bag.Full()?TEXT("Full"):TEXT("Fill"))+(Bag.HasCart()?TEXT(" cart"):TEXT(" bag")),CX+448,CY+186,24,Navy,true);
            Panel(CX-583,CY-164,263,328,Navy);
            Line("RESTOCK",CX-561,CY-140,20,Gold);
            Line("Click a carton to unpack.",CX-561,CY-98,19,White);
            Line("Click stock to pack one.",CX-561,CY-64,19,White);
            Line("You can also drag items",CX-561,CY-21,18,Muted);
            Line(Bag.HasCart()?TEXT("between shelf and cart."):TEXT("between shelf and bag."),CX-561,CY+4,18,Muted);
            Panel(CX-560,CY+49,218,1,Muted);
            Line("Order more cases on the",CX-561,CY+70,18,Cream);
            Line("front desk computer.",CX-561,CY+99,18,Cream);
            for(int I=0;I<3;++I)
            {
                const float X=CX+FSupplyStock::ShelfPoint(I).X;
                const float Y=CY+FSupplyStock::BagPoint(I).Y;
                const bool Match=Job.Grab>=3 && Job.Grab%3==I;
                const bool Picking=Job.Grab==I;
                const bool Hover=FMath::Abs(Job.Cursor.X-(X-CX))<76;
                const auto Tint=Match?Mint:Hover?Gold:Cream;
                Panel(X-74,CY-214,148,36,Navy);
                Line(FString::Printf(TEXT("%s   %d/4"),FSupplyStock::Name(I),Stock.Rack[I]),X,CY-207,19,Tint,true);
                if(Match || (Hover && Job.Cursor.Y<8 && Job.Cursor.Y>-193))
                {
                    Panel(X-72,CY-176,144,172,FLinearColor(.2f,.85f,.62f,.10f));
                    Panel(X-72,CY-5,144,3,Tint);
                }
                Panel(X-71,CY+196,142,35,Navy);
                Line(FString::Printf(TEXT("Case   %d/4"),Stock.Cases[I]),X,CY+204,18,Stock.Cases[I]?Cream:Gold,true);
                Panel(CX+330,Y-32,236,64,Picking?FLinearColor(.065f,.24f,.20f):FLinearColor(.025f,.065f,.077f));
                Line(FSupplyStock::Name(I),CX+346,Y-16,20,White);
                Line(FString::Printf(TEXT("%d / %d"),Bag.Item(I),Bag.Capacity),CX+500,Y-16,20,Bag.Item(I)==Bag.Capacity?Mint:Gold);
                // One segment per slot, so the cart's extra room shows at a glance.
                const float Slot=204.f/Bag.Capacity;
                for(int N=0;N<Bag.Capacity;++N) Panel(CX+346+Slot*N,Y+14,Slot-6,4,Bag.Item(I)>N?Mint:Muted);
            }
        }
        for(const auto& G:Job.Guides)
        {
            if(Job.Grab!=INDEX_NONE && Job.Grab!=G.Item) continue;
            const bool Near=(Job.Cursor-G.From).Size()<G.Radius;
            const bool Held=Job.Grab==G.Item;
            const FVector2D Dir=(G.To-G.From).GetSafeNormal();
            const float Distance=(G.To-G.From).Size();
            if(Distance>80)
            {
                for(float Along=28;Along<Distance-27;Along+=14)
                    Segment(G.From+Dir*Along,G.From+Dir*(Along+6),Cream);
                Segment(G.To,G.To-Dir.GetRotated(35)*15,Mint,3);
                Segment(G.To,G.To-Dir.GetRotated(-35)*15,Mint,3);
            }
            Ring(G.To,Held?40:24,Mint,2);
            if(!Held)
            {
                Ring(G.From,Near?24:20,Near?White:Gold);
                const auto At=Centre+G.From;
                const float Top=G.From.Y>196?At.Y-67:At.Y+30;
                Panel(At.X-59,Top,118,30,Navy);
                Line(G.Label,At.X,Top+5,18,Near?White:Gold,true);
            }
        }
        const auto Pt=Centre+Job.Cursor;
        if(Job.Task==Chore::Sink)
        {
            Ring(Job.Cursor,43,Job.Holding?Mint:Cream,2);
            for(const auto& Spot:Job.LastMarks) Ring(Spot,10,Gold,4);
        }
        Ring(Job.Cursor,8,Navy);
        Ring(Job.Cursor,6,Job.Holding?Gold:White);
        Panel(Pt.X-2,Pt.Y-2,4,4,White);
        return;
    }
    const int32 Inside=Site.InsideRoom(P->GetActorLocation());
    const bool Working=Inside!=INDEX_NONE && Site.Status(Inside).State()==ERoomState::Dirty;
    const float Left=W-436;
    // A room with a blown bulb gets one more checklist row.
    const bool Repair=Working && Site.Status(Inside).Expected(Chore::Repair);
    const float Height=Working?(Repair?262.f:235.f):139.f;
    Panel(Left,27,408,Height,Navy);
    Panel(Left,27,5,Height,Site.Done()?Mint:Gold);
    FString Title=FString::Printf(TEXT("MOTEL    /    DAY %02d    /    CASH %s"),Site.Desk().Day,*FLedger::Money(Site.Desk().Books.Cash));
    if(Working) Title=FString::Printf(TEXT("ROOM %d    /    HOUSEKEEPING"),101+Inside);
    Line(Title,Left+21,39,18,Site.Done()?Mint:Gold);
    Line(Site.Objective(Inside),Left+21,64,22,White);
    if(Working)
    {
        const auto& R=Site.Status(Inside);
        auto Row=[&](float Top, uint8 Task, const TCHAR* Job, const TCHAR* Where)
        {
            const bool Pending=R.Needs(Task);
            // A chore the last guest never made (a tidy guest leaves no trash) is "Not needed", not "Done".
            if(!R.Expected(Task))
            {
                Panel(Left+23,Top+10,10,2,Muted);
                Line(Job,Left+43,Top,19,Muted);
                Line(TEXT("Not needed"),Left+241,Top,18,Muted);
                return;
            }
            Panel(Left+23,Top+6,10,10,Pending?Gold:Mint);
            if(Pending) Panel(Left+25,Top+8,6,6,Navy);
            Line(Job,Left+43,Top,19,Pending?White:Mint);
            Line(Pending?Where:TEXT("Done"),Left+241,Top,18,Pending?Muted:Mint);
        };
        Row(99,Chore::Trash,TEXT("Clear trash"),TEXT("Bin by TV"));
        Row(126,Chore::Bed,TEXT("Change linens"),TEXT("Bed"));
        Row(153,Chore::Sink,TEXT("Scrub vanity"),TEXT("Sink + mirror"));
        Row(180,Chore::Towels,TEXT("Towels + soap"),TEXT("Wall shelf"));
        if(Repair) Row(207,Chore::Repair,TEXT("Replace bulb"),TEXT("Bedside lamp"));
    }
    else
    {
        for(int i=0;i<4;++i)
        {
            const auto& R=Site.Status(i);
            const float X0=Left+62+i*94;
            Line(FString::FromInt(101+i),X0,96,19,Cream,true);
            Line(Site.StatusText(i),X0,120,18,R.Available()?Mint:R.State()==ERoomState::Occupied?Muted:Gold,true);
        }
    }
    if(Working)
    {
        // The bulb row adds 27 px, so the inspection footer moves down with it.
        const float Foot=Repair?27.f:0.f;
        Panel(Left+22,211+Foot,365,1,Muted);
        Line(Site.Status(Inside).CanInspect()?"Final inspection due":"Inspection pending",Left+22,222+Foot,19,Gold);
        Line("By the exit",Left+241,222+Foot,18,Muted);
    }
    // The next thing to save for, with a bar that fills as cash comes in. Shown once the shift has begun.
    if(Site.Started())
    {
        FString Detail;
        float Fraction=0;
        const FString Goal=Site.Goal(Detail,Fraction);
        const float Top=27+Height+10;
        Panel(Left,Top,408,92,Navy);
        Panel(Left,Top,5,92,Fraction>=1?Mint:Gold);
        Line("NEXT GOAL",Left+21,Top+11,16,Gold);
        Line(Goal,Left+21,Top+33,19,White);
        Line(Detail,Left+21,Top+58,16,Muted);
        Panel(Left+21,Top+80,366,4,FLinearColor(.12f,.23f,.23f,1.f));
        // Money guests owe at checkout shows as a faint extension, so the bar doesn't seem to go
        // backwards when the night's running costs are paid before anyone has checked out.
        const FReception& D=Site.Desk();
        if(D.UpgradesLeft() && Fraction<1)
        {
            const float Owed=FMath::Clamp(float(D.Books.Cash+D.DueAtCheckout())/FReception::SoundproofCost,Fraction,1.f);
            Panel(Left+21+366*Fraction,Top+80,366*(Owed-Fraction),4,FLinearColor(Gold.R,Gold.G,Gold.B,.35f));
        }
        Panel(Left+21,Top+80,366*Fraction,4,Fraction>=1?Mint:Gold);
    }
    if(Site.Started() || Site.Supplies().Full())
    {
        const auto& Bag=Site.Supplies();
        const float Top=H-68;
        Panel(Left,Top,408,45,Navy);
        Line(Bag.HasCart()?TEXT("CART"):TEXT("BAG"),Left+18,Top+12,18,Gold);
        auto Count=[&](float Offset,const TCHAR* Label,int32 N)
        {
            Line(FString::Printf(TEXT("%s  %d"),Label,N),Left+Offset,Top+11,19,N?White:Muted);
        };
        Count(76,TEXT("Sheets"),Bag.Sheets);
        Count(178,TEXT("Cleaner"),Bag.Cleaner);
        Count(288,TEXT("Towels"),Bag.Towels);
    }
    FString Prompt=Site.Prompt(P->Focus());
    float X=W/2,Y=H/2;
    float R=Prompt.IsEmpty()?2:4;
    Panel(X-R-1,Y-R-1,2*R+2,2*R+2,Navy);
    Panel(X-R,Y-R,2*R,2*R,Prompt.IsEmpty()?White:Gold);
    if(!Prompt.IsEmpty())
    {
        // Widen the prompt to fit longer text, such as who is walking away from the desk.
        float TW,TH;
        GetTextSize(Prompt,TW,TH,Font,1);
        const float Half=FMath::Max(170.f,TW*22.f/FMath::Max(TH,1.f)/2+40);
        Panel(X-Half,Y+40,2*Half,48,Navy);
        Panel(X-Half+8,Y+48,34,32,Gold);
        Line(P->UseKey.GetDisplayName().ToString(),X-Half+25,Y+51,23,Navy,true);
        Line(Prompt,X+20,Y+51,22,Cream,true);
    }
    if(P->NoticeEnd>GetWorld()->GetTimeSeconds())
    {
        Panel(X-222,H-131,444,45,Navy);
        Line(P->Notice,X,H-120,22,Cream,true);
    }
    Panel(28,H-109,390,39,Navy);
    Line("DESK",42,H-99,17,Gold);
    Line(Site.DeskStatus(),112,H-101,20,Cream);
    const float Wait=Site.NextDelivery();
    const int32 Waiting=Site.WaitingBoxes();
    if(Wait>=0 || Waiting)
    {
        FString State;
        if(Wait>=0)
        {
            const int32 Seconds=FMath::CeilToInt(Wait);
            State=FString::Printf(TEXT("%d on the way  /  %d:%02d"),Site.PendingBoxes(),Seconds/60,Seconds%60);
        }
        if(Waiting) State+=FString::Printf(TEXT("%s%d to unpack"),State.IsEmpty()?TEXT(""):TEXT("   /   "),Waiting);
        Panel(28,H-158,390,39,Navy);
        Line("SUPPLY",42,H-148,17,Gold);
        Line(State,112,H-150,20,Cream);
    }
    // Sits in the left stack so the carried box in the lower centre stays visible.
    const int32 Carried=Site.Carrying();
    if(Carried!=INDEX_NONE)
    {
        const float Top=(Wait>=0 || Waiting)?H-207:H-158;
        Panel(28,Top,390,39,Navy);
        Panel(28,Top,5,39,FLinearColor::FromSRGBColor(FColor::FromHex(FSupplier::Accent(Carried))));
        Line("CARRY",42,Top+10,17,Gold);
        Line(FString::Printf(TEXT("%s  /  Right mouse puts it down"),FSupplyStock::Name(Carried)),112,Top+8,20,Cream);
    }
    // The housekeeper's state, so she never fails silently: busy, free, or what stops her.
    if(Site.Housekeeper().Hired)
    {
        const float Top=H-158-49.f*((Wait>=0 || Waiting)+(Carried!=INDEX_NONE));
        const bool Stuck=Site.Housekeeper().State==EStaffState::Blocked;
        Panel(28,Top,390,39,Navy);
        Panel(28,Top,5,39,Stuck?FLinearColor(1,.45f,.32f):FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("2F7F86"))));
        Line("DOT",42,Top+10,17,Gold);
        Line(Site.StaffStatus(),112,Top+8,20,Stuck?FLinearColor(1,.72f,.6f):Cream);
    }
    Panel(28,H-58,574,35,Navy);
    Line(FString::Printf(TEXT("WASD  Walk     Mouse  Look     %s  Use     Tab  Rooms + stock     Esc  Pause"),*P->UseKey.GetDisplayName().ToString()),42,H-51,18,White);
    if(P->InventoryOpen)
    {
        Panel(28,27,410,228,Navy);
        Panel(28,27,5,228,Gold);
        Line("SUPPLY COUNT",49,41,20,Gold);
        Line("Bag",191,77,18,Muted,true);
        Line("Shelf",280,77,18,Muted,true);
        Line("Carton",368,77,18,Muted,true);
        for(int I=0;I<3;++I)
        {
            float Top=104+I*33;
            Line(FSupplyStock::Name(I),49,Top,20,Cream);
            Line(FString::FromInt(Site.Supplies().Item(I)),191,Top,20,Mint,true);
            Line(FString::FromInt(Site.Stock().Rack[I]),280,Top,20,White,true);
            Line(FString::FromInt(Site.Stock().Cases[I]),368,Top,20,White,true);
        }
        Line("Order more cases on the desk computer.",49,216,18,Muted);
        const auto& D=Site.Desk();
        Panel(28,266,410,304,Navy);
        Panel(28,266,5,304,Mint);
        Line("ROOM LIST",49,281,20,Mint);
        Line(FString::Printf(TEXT("%d of 4 occupied"),D.Staying()),331,282,18,Muted,true);
        for(int I=0;I<4;++I)
        {
            const auto& Room=Site.Status(I);
            const auto& Stay=D.Stays[I];
            const float RowY=320+I*47;
            Panel(49,RowY-6,365,1,FLinearColor(.075f,.13f,.14f));
            Line(FString::FromInt(101+I),49,RowY+3,21,Cream);
            FString Info;
            FLinearColor Tint=Mint;
            if(Stay.Visitor>=0)
            {
                const bool Due=Stay.Night<D.Day;
                Info=FString::Printf(TEXT("%s   /   $%d %s"),FReception::Profile(Stay.Visitor).Name,
                    Stay.Rate,Due?TEXT("due"):TEXT("tonight"));
                Tint=Due?Gold:White;
            }
            else if(Room.Available()) Info=TEXT("Ready for check-in");
            else if(Room.CanInspect()) Info=TEXT("Final inspection");
            else
            {
                TArray<FString> Tasks;
                if(Room.Needs(Chore::Trash)) Tasks.Add(TEXT("Trash"));
                if(Room.Needs(Chore::Bed)) Tasks.Add(TEXT("Bed"));
                if(Room.Needs(Chore::Sink)) Tasks.Add(TEXT("Vanity"));
                if(Room.Needs(Chore::Towels)) Tasks.Add(TEXT("Towels"));
                if(Room.Needs(Chore::Repair)) Tasks.Add(TEXT("Lamp"));
                Info=FString::Join(Tasks,TEXT("  /  "));
                Tint=Gold;
            }
            Line(Info,109,RowY+4,19,Tint);
        }
        Panel(49,504,365,1,Muted);
        if(D.Receipts.IsEmpty()) Line("No payments collected yet.",49,523,18,Muted);
        else
        {
            const auto& Last=D.Receipts.Last();
            Line(FString::Printf(TEXT("Last: %d  /  $%d%s  /  %d of 5 stars"),101+Last.Room,Last.Amount,
                *(Last.Tip?FString::Printf(TEXT(" + $%d tip"),Last.Tip):FString()),Last.Stars),49,523,18,Cream);
            Line(FString::Printf(TEXT("\"%s\""),Last.Quote),49,546,16,Muted);
        }
    }
}



