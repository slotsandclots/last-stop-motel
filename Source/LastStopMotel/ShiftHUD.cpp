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
        const int32 Saved=P->Site->SaveDay();
        Line(Saved?FString::Printf(TEXT("S   Save now       /       L   Load day %02d       /       N   Start over"),Saved):
            FString(TEXT("S   Save now       /       N   Start over")),W/2,H/2+81,20,Cream,true);
        Line("The motel also saves itself each time you close a night.",W/2,H/2+113,17,FLinearColor(.64f,.72f,.72f),true);
        if(!P->PauseNote.IsEmpty()) Line(P->PauseNote,W/2,H/2+151,22,FLinearColor(.32f,.93f,.68f),true);
        return;
    }
    // Said once, after the game carried on from a save.
    const FString Welcome=P->Site->TakeWelcome();
    if(!Welcome.IsEmpty()) P->Announce(Welcome,6.f);
    const auto& Site=*P->Site;
    // Announce deliveries even during a close-up, so the notice is waiting when the player looks up.
    if(Site.Deliveries()!=P->SeenDeliveries)
    {
        P->SeenDeliveries=Site.Deliveries();
        const int32 N=Site.WaitingBoxes();
        P->Announce(FString::Printf(TEXT("Delivery arrived  /  %d %s at the lobby entrance"),N,N==1?TEXT("box"):TEXT("boxes")),4.f);
    }
    const FLinearColor Mint(.32f,.93f,.68f), Muted(.64f,.72f,.72f);
    // A new find gets its own card, and the night's calls their notice, once the owner steps back from any close-up.
    const FLostAndFound& Lost=Site.LostFound();
    if(!Site.Working())
    {
        if(Lost.Revealed!=P->SeenFinds)
        {
            if(Lost.Revealed>P->SeenFinds && Lost.Finds.IsValidIndex(Lost.LastFound))
            {
                P->RevealFind=Lost.LastFound;
                P->RevealEnd=GetWorld()->GetTimeSeconds()+5.f;
            }
            P->SeenFinds=Lost.Revealed;
        }
        const FString News=P->Site->TakeFindNews();
        if(!News.IsEmpty()) P->Announce(News,6.f);
    }
    auto TierTint=[](EFindTier Tier) { return FLinearColor::FromSRGBColor(FColor::FromHex(FLostAndFound::TierColor(Tier))); };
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
            Panel(L-21,CY-309,558,614,FLinearColor(.008f,.027f,.035f,.975f));
            Panel(L-21,CY-309,558,5,Gold);
            Line(FString::Printf(TEXT("LAST STOP    /    DAY %02d"),D.Day),L,CY-287,19,Gold);
            Line(FString::Printf(TEXT("Cash  $%d"),D.Books.Cash),L+430,CY-287,19,Mint,true);
            const int32 Closed=D.Report;
            Line(Closed?*FString::Printf(TEXT("Day %02d closed"),Closed):Morning?TEXT("Finish the night?"):
                Due>=0?TEXT("Guest checkout"):Guest<0?TEXT("No vacancy"):TEXT("Assign a room"),L,CY-253,34,White);
            const int32 Short=D.OwedPower+D.OwedWages;
            const FString Intro=Closed?(Short?FString::Printf(TEXT("The till was $%d short. It comes out of this morning's first bill."),Short):
                D.CarriedDay==Closed&&D.Carried?FString::Printf(TEXT("Includes $%d of power and wages left over from the night before."),D.Carried):
                FString(TEXT("Guests pay at checkout. Last night's rooms pay this morning."))):
                Morning?FString::Printf(TEXT("%d staying tonight. Cleaning progress will carry over."),D.Staying()):
                Due>=0?FString::Printf(TEXT("Room %d   /   One night   /   Payment due"),Due+101):
                Guest<0?TEXT("All four rooms are occupied."):TEXT("One night   /   Click a ready room to confirm the rate.");
            Line(Intro,L,CY-206,Closed?18:20,Cream);
            if(Closed)
            {
                // Every figure comes from the ledger entries dated with the day that just ended.
                const FLedger& B=D.Books;
                const int32 Rooms=B.DayTotal(Closed,ELedger::RoomPayment), Stock=B.DayTotal(Closed,ELedger::Supplies);
                const int32 Bought=B.DayTotal(Closed,ELedger::Upgrades);
                const int32 Running=B.DayTotal(Closed,ELedger::Operating), Paid=B.DayTotal(Closed,ELedger::Wages);
                // Taken from the balances, so every kind of entry counts even if a row is missing.
                const int32 Net=B.Closing(Closed)-B.Opening(Closed);
                auto Money=[](int32 Amount,bool Signed=true)
                {
                    return FString::Printf(TEXT("%s$%d"),Amount<0?TEXT("-"):Signed&&Amount>0?TEXT("+"):TEXT(""),FMath::Abs(Amount));
                };
                auto Row=[&](const TCHAR* Label,FString Value,float Y,FLinearColor Tint,float Size=20)
                {
                    Line(Label,L+15,CY+Y,Size,Tint);
                    Line(Value,L+452,CY+Y,Size,Tint,true);
                };
                Panel(L,CY-177,516,294,Tile);
                Row(TEXT("Opening cash"),Money(B.Opening(Closed),false),-169,Muted,19);
                Row(TEXT("Room payments"),Money(Rooms),-145,Rooms?Mint:Muted,19);
                Row(TEXT("Supplies ordered"),Money(Stock),-121,Stock?Cream:Muted,19);
                Row(TEXT("Tools and upgrades"),Money(Bought),-97,Bought?Cream:Muted,19);
                const FString WageLabel=D.StaffRoomsClosed?FString::Printf(TEXT("Housekeeper wages  /  %d %s ready"),
                    D.StaffRoomsClosed,D.StaffRoomsClosed==1?TEXT("room"):TEXT("rooms")):FString(TEXT("Housekeeper wages"));
                Row(*WageLabel,Money(Paid),-73,Paid?Cream:Muted,19);
                Row(TEXT("Power and water"),Money(Running),-49,Cream,19);
                Panel(L+15,CY-23,486,1,Muted);
                Row(Net<0?TEXT("Day's loss"):TEXT("Day's profit"),Money(Net),-16,Net<0?Gold:Mint,23);
                Row(TEXT("Closing cash"),Money(B.Closing(Closed),false),16,White);
                Panel(L+15,CY+46,486,1,Muted);
                Row(TEXT("Rooms occupied overnight"),FString::Printf(TEXT("%d of 4"),D.Sold(Closed)),52,Cream,18);
                Row(TEXT("Bills to collect this morning"),Money(D.Owed()),74,Mint,18);
                // Tips for things sent back overnight and sales of unclaimed ones, already in the profit above.
                const int32 Found=B.DayTotal(Closed,ELedger::LostAndFound), Back=Lost.ReturnedOn(Closed);
                const FString FoundLabel=Back?FString::Printf(TEXT("Lost and found  /  %d sent back"),Back):FString(TEXT("Lost and found tips and sales"));
                Row(*FoundLabel,Money(Found),96,Found?Mint:Muted,18);
            }
            else
            {
                Line("ROOM",L+15,CY-160,16,Muted);
                Line("STATUS",L+118,CY-160,16,Muted);
                Line("NIGHTLY",L+424,CY-160,16,Muted);
                for(int I=0;I<4;++I)
                {
                    const auto& R=Site.Status(I);
                    const int V=D.Stays[I].Visitor;
                    const float Y=CY+D.RowTop+I*D.RowStep;
                    const bool Active=I==Due || I==D.Selected;
                    const bool Hover=Hot==I && !Morning && Due<0 && R.Available();
                    Panel(L,Y-25,516,50,Active?FLinearColor(.055f,.22f,.17f):Hover?FLinearColor(.04f,.135f,.15f):Tile);
                    if(Active || Hover) Panel(L,Y-25,5,50,Active?Mint:Gold);
                    Line(FString::FromInt(101+I),L+15,Y-13,23,White);
                    FString Info=Site.StatusText(I);
                    if(V>=0) Info=FString::Printf(TEXT("%s   /   %s"),FReception::Profile(V).Name,D.Stays[I].Night<D.Day?TEXT("Due"):TEXT("In house"));
                    else if(R.Available()) Info+=I<2?TEXT("   /   Near office"):TEXT("   /   Quiet end");
                    Line(Info,L+118,Y-11,20,Active||R.Available()?Mint:Muted);
                    Line(FString::Printf(TEXT("$%d"),FReception::Rate(I)),L+452,Y-12,22,White,true);
                }
                Line(D.Note.IsEmpty()?(Due>=0?TEXT("Payment sends this room to housekeeping."):TEXT("Only inspected rooms can be sold.")):D.Note,L,CY+101,18,Gold);
            }
            const bool Enabled=Closed || Morning || Due>=0 || D.Selected>=0;
            FString Primary=TEXT("Select a ready room");
            if(Closed) Primary=FString::Printf(TEXT("Start day %02d"),D.Day);
            else if(Morning) Primary=TEXT("Confirm next morning");
            else if(Due>=0) Primary=FString::Printf(TEXT("Collect $%d and check out"),D.Stays[Due].Rate);
            else if(D.Selected>=0) Primary=FString::Printf(TEXT("Check in   /   Room %d   /   $%d"),D.Selected+101,FReception::Rate(D.Selected));
            else if(Guest<0) Primary=TEXT("No rooms available");
            Panel(L,CY+D.AcceptY-27,516,54,Enabled?(Hot==4?Cream:Gold):Tile);
            Line(Primary,CX,CY+D.AcceptY-13,23,Enabled?Navy:Muted,true);
            if(!Closed && Due<0 && D.Staying())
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
                Panel(BX,BY,5,132,Gold);
                Line(V.Name,BX+23,BY+15,28,White);
                Line(V.Kind,BX+397,BY+22,18,Gold,true);
                Line(Due>=0?TEXT("I'm ready to check out. Could I get my bill?"):V.Request,BX+23,BY+58,21,Cream);
                Line(Due>=0?TEXT("DEPARTURE"):TEXT("WALK-IN    /    ONE NIGHT"),BX+23,BY+99,16,Mint);
            }
            const FVector2D Point=Centre+Job.Cursor;
            Ring(Job.Cursor,8,Navy);
            Ring(Job.Cursor,6,White);
            Panel(Point.X-2,Point.Y-2,4,4,Navy);
            return;
        }
        if(Job.Task==Chore::Finds)
        {
            // The lost and found box on the left, the display case as a collection board on the right.
            const int32 Hot=FLostAndFound::Button(Job.Cursor);
            const float CX=Centre.X, CY=Centre.Y;
            const FLinearColor Page(.96f,.94f,.89f,.99f), Ink(.1f,.07f,.05f), Soft(.42f,.38f,.33f);
            const FLinearColor Wood(.42f,.25f,.19f), Tile(.9f,.86f,.78f), Gap(.84f,.81f,.75f), Key(.8f,.76f,.7f), Brand(.06f,.33f,.35f);
            Panel(CX-560,CY-290,1120,580,Page);
            Panel(CX-560,CY-290,1120,58,Wood);
            Line("LOST AND FOUND",CX-535,CY-275,26,White);
            Line(FString::Printf(TEXT("Collection  %d / %d"),Lost.Collected(),FLostAndFound::Items),CX+440,CY-273,22,Gold,true);
            Line("IN THE BOX",CX-540,CY-215,17,Wood);
            Line(FString::Printf(TEXT("Guests have %d nights to call. Then display it or sell it."),FLostAndFound::HoldNights),CX-540,CY-194,15,Soft);
            const TArray<int32> Box=Lost.Box();
            for(int32 R=0;R<FLostAndFound::BoxRows;++R)
            {
                const float Y=CY+FLostAndFound::BoxTop+R*FLostAndFound::BoxStep;
                Panel(CX-560,Y-33,570,66,Tile);
                if(R>=Box.Num())
                {
                    if(R==0) Line("Empty. Things turn up while you clean rooms.",CX-540,Y-10,18,Soft);
                    continue;
                }
                const FFind& F=Lost.Finds[Box[R]];
                const FFindItem& What=FLostAndFound::Item(F.Item);
                const bool Waiting=F.State==EFindState::Waiting;
                Panel(CX-560,Y-33,7,66,TierTint(What.Tier));
                Line(What.Name,CX-542,Y-29,18,Ink);
                const FString From=F.Guest==INDEX_NONE?FString::Printf(TEXT("Room %d"),101+F.Room):
                    FString::Printf(TEXT("%s, Room %d"),FReception::Profile(F.Guest).Name,101+F.Room);
                Line(FString::Printf(TEXT("%s   /   %s"),FLostAndFound::TierName(What.Tier),*From),CX-542,Y-6,15,Soft);
                Line(Waiting?FString::Printf(TEXT("Waiting for a call   /   night %d of %d"),F.Nights+1,FLostAndFound::HoldNights):
                    FString(TEXT("Unclaimed   /   yours to keep or sell")),CX-542,Y+13,15,Waiting?Wood:Brand);
                for(int32 Side=0;Side<2;++Side)
                {
                    const FVector2D At=FLostAndFound::RowButton(R,Side==1);
                    const int32 Id=(Side?FLostAndFound::FirstSell:FLostAndFound::FirstDisplay)+R;
                    const bool InCase=!Side && Lost.InCase(F.Item)!=INDEX_NONE;
                    const bool Live=!Waiting && !InCase;
                    const float HalfW=FLostAndFound::ButtonHalfWidth, HalfH=FLostAndFound::ButtonHalfHeight;
                    Panel(CX+At.X-HalfW,CY+At.Y-HalfH,2*HalfW,2*HalfH,Live?(Hot==Id?Gold:Brand):Key);
                    Line(Side?FString::Printf(TEXT("Sell $%d"),What.Value):FString(InCase?TEXT("In case"):TEXT("Display")),
                        CX+At.X,CY+At.Y-10,17,Live?White:Soft,true);
                }
            }
            if(Box.Num()>FLostAndFound::BoxRows)
                Line(FString::Printf(TEXT("+%d more in the box"),Box.Num()-FLostAndFound::BoxRows),CX-540,CY+190,16,Soft);
            Line("DISPLAY CASE",CX+FLostAndFound::BoardLeft,CY-215,17,Wood);
            Line("One spot for each find. Gaps show what's still out there.",CX+FLostAndFound::BoardLeft,CY-194,15,Soft);
            for(int32 I=0;I<FLostAndFound::Items;++I)
            {
                const FFindItem& What=FLostAndFound::Item(I);
                const FVector2D C=FLostAndFound::Cell(I);
                const float Left=CX+C.X-FLostAndFound::CellWidth/2, Top=CY+C.Y-FLostAndFound::CellHeight/2;
                const bool Have=Lost.InCase(I)!=INDEX_NONE;
                Panel(Left,Top,FLostAndFound::CellWidth,FLostAndFound::CellHeight,Have?Tile:Gap);
                Panel(Left,Top,FLostAndFound::CellWidth,5,TierTint(What.Tier));
                if(!Have)
                {
                    Line("?",CX+C.X,Top+16,30,Soft,true);
                    Line(FLostAndFound::TierName(What.Tier),CX+C.X,Top+62,13,Soft,true);
                    continue;
                }
                // Up to three short lines, so long names fit the spot.
                TArray<FString> Words;
                FString(What.Name).ParseIntoArray(Words,TEXT(" "));
                TArray<FString> Rows;
                for(const FString& Word:Words)
                {
                    if(!Rows.Num() || Rows.Last().Len()+1+Word.Len()>15) Rows.Add(Word);
                    else Rows.Last()+=TEXT(" ")+Word;
                }
                for(int32 J=0;J<Rows.Num() && J<3;++J) Line(Rows[J],CX+C.X,Top+10+J*16,13,Ink,true);
                const FVector2D SellAt=FLostAndFound::CaseSellButton(I);
                const int32 Id=FLostAndFound::FirstCaseSell+I;
                Panel(CX+SellAt.X-FLostAndFound::CaseSellHalfWidth,CY+SellAt.Y-FLostAndFound::CaseSellHalfHeight,
                    2*FLostAndFound::CaseSellHalfWidth,2*FLostAndFound::CaseSellHalfHeight,Hot==Id?Gold:Brand);
                Line(FString::Printf(TEXT("Sell $%d"),What.Value),CX+SellAt.X,CY+SellAt.Y-8,14,White,true);
            }
            const FString& Note=Site.FindsPanelNote();
            if(!Note.IsEmpty()) Line(Note,CX-540,CY+214,18,Note.StartsWith(TEXT("Hold"))||Note.StartsWith(TEXT("A "))?Wood:Brand);
            Line("Right mouse   /   Leave the lost and found",CX,CY+258,17,Soft,true);
            const FVector2D Point=Centre+Job.Cursor;
            Ring(Job.Cursor,8,Ink);
            Ring(Job.Cursor,6,White);
            Panel(Point.X-2,Point.Y-2,4,4,Ink);
            return;
        }
        if(Job.Task==Chore::Computer)
        {
            // Supplier website, drawn over the monitor the camera is looking at.
            const FSupplier& Shop=Site.Shop();
            const FSupplyStock& Stock=Site.Stock();
            const int32 Hot=Shop.Button(Job.Cursor);
            const FToolkit& Tools=Site.Toolkit();
            // Purchases keep tonight's power and water money in the till.
            // Supply orders may use the power and water money while no guest is staying.
            const int32 Cash=Shop.UpgradesPage||Shop.StaffPage?Site.Desk().Spendable():Site.Desk().Budget(ELedger::Supplies);
            const float CX=Centre.X, CY=Centre.Y;
            const FLinearColor Page(.95f,.96f,.95f,.99f), Ink(.04f,.08f,.09f), Soft(.36f,.42f,.43f);
            const FLinearColor Brand(.06f,.33f,.35f), RowTint(.87f,.91f,.9f), Key(.78f,.84f,.83f), Warn(.78f,.29f,.12f);
            Panel(CX-540,CY-290,1080,580,Page);
            Panel(CX-540,CY-290,1080,58,Brand);
            Line("ROADSIDE SUPPLY CO.",CX-515,CY-275,26,White);
            // With no guest staying, supplies may use the power and water money, so say what the figure is for.
            const bool Reserve=!Shop.UpgradesPage && !Shop.StaffPage && Cash>Site.Desk().Spendable();
            Line(FString::Printf(Reserve?TEXT("Supplies budget $%d"):TEXT("You can spend $%d"),Cash),CX+425,CY-273,22,Gold,true);
            // Page tabs. The open page's tab joins the page below it.
            for(int32 Tab=0;Tab<3;++Tab)
            {
                const int32 OpenTab=Shop.StaffPage?2:Shop.UpgradesPage?1:0;
                const bool Open=Tab==OpenTab;
                const bool Over=Hot==(Tab==2?FSupplier::StaffTab:Tab?FSupplier::UpgradesTab:FSupplier::SuppliesTab);
                const float TX=CX+(Tab==2?FSupplier::StaffTabX:Tab?FSupplier::UpgradesTabX:FSupplier::SuppliesTabX);
                const float Half=FSupplier::TabHalfWidth;
                Panel(TX-Half,CY+FSupplier::TabY-22,2*Half,Open?51.f:44.f,Open?Page:Over?FLinearColor(.12f,.45f,.47f):FLinearColor(.035f,.24f,.26f));
                Line(Tab==2?TEXT("Staff"):Tab?TEXT("Tools + upgrades"):TEXT("Supplies"),TX,CY+FSupplier::TabY-11,18,Open?Brand:White,true);
            }
            if(Shop.StaffPage)
            {
                const FHousekeeper& K=Site.Keeper();
                const bool Hired=K.Hired();
                const FReception& Desk=Site.Desk();
                // Hiring is possible when today's wage fits in what can be spent, or today is already paid for.
                const bool Afford=Hired || (Site.CanHire() && (Desk.WagesDue>=FHousekeeper::Wage || FHousekeeper::Wage<=Cash));
                const bool Over=Hot==FSupplier::StaffButton;
                const float Y=CY+FSupplier::UpgradeTop;
                Line("Hire help for the motel   /   Wages are paid when you end each night",CX-515,CY-218,18,Soft);
                Panel(CX-520,Y-44,1040,88,RowTint);
                Panel(CX-520,Y-44,8,88,FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("1F6E73"))));
                Line("Housekeeper",CX-495,Y-37,22,Ink);
                Line("Turns over dirty rooms one at a time with stock from the lobby shelf.",CX-495,Y-7,17,Soft);
                const int32 Seconds=FMath::Max(1,FMath::RoundToInt(Site.StaffChoreSeconds));
                Line(FString::Printf(TEXT("About %d %s a chore, then inspects and marks the room ready."),
                    Seconds,Seconds==1?TEXT("second"):TEXT("seconds")),CX-495,Y+16,17,Brand);
                Line(FString::Printf(TEXT("$%d a night"),FHousekeeper::Wage),CX+250,Y-21,23,Ink,true);
                Line("Paid for any day you hire, even late",CX+250,Y+10,14,Soft,true);
                Panel(CX+FSupplier::BuyX-90,Y-28,180,56,Hired?(Over?Gold:FLinearColor(.75f,.92f,.84f)):Afford?(Over?Gold:Brand):Key);
                Line(Hired?TEXT("Let go"):TEXT("Hire"),CX+FSupplier::BuyX,Y-13,23,Hired?Brand:Afford?White:Soft,true);
                // What the housekeeper is doing right now.
                Panel(CX-520,Y+60,1040,120,RowTint);
                Line("STATUS",CX-495,Y+72,15,Soft);
                Line(Site.StaffStatus(),CX-495,Y+94,22,K.State==EStaffState::Blocked?Warn:Ink);
                if(Hired)
                    Line(FString::Printf(TEXT("Rooms made ready since hiring   %d"),K.Turned),CX-495,Y+132,18,Soft);
                else if(!Site.CanHire())
                    Line("Turn over one room yourself first, so you know the job you're handing over.",CX-495,Y+132,18,Soft);
                if(K.State==EStaffState::Blocked)
                    Line("Order more on the Supplies page, then stock the box on the lobby shelf.",CX-495,Y+152,17,Warn);
                if(!Shop.Note.IsEmpty())
                    Line(Shop.Note,CX-515,CY+150,18,Shop.Note.StartsWith(TEXT("Not enough"))?Warn:Brand);
                Line("The housekeeper uses the shelf and its carton. Your own bag is never touched.",CX-515,CY+190,17,Soft);
                Line("Right mouse   /   Leave computer",CX,CY+258,17,Soft,true);
                const FVector2D Point=Centre+Job.Cursor;
                Ring(Job.Cursor,8,Ink);
                Ring(Job.Cursor,6,White);
                Panel(Point.X-2,Point.Y-2,4,4,Ink);
                return;
            }
            if(Shop.UpgradesPage)
            {
                Line("Tools and services for the motel   /   Each one is bought once and works right away",CX-515,CY-218,18,Soft);
                for(int32 I=0;I<FToolkit::Count;++I)
                {
                    const float Y=CY+FSupplier::UpgradeTop+I*FSupplier::UpgradeStep;
                    const bool Owned=Tools.Has(I);
                    const bool Afford=FToolkit::Price(I)<=Cash;
                    const bool Over=Hot==FSupplier::FirstUpgrade+I;
                    Panel(CX-520,Y-44,1040,88,RowTint);
                    Panel(CX-520,Y-44,8,88,FLinearColor::FromSRGBColor(FColor::FromHex(FToolkit::Accent(I))));
                    Line(FToolkit::Title(I),CX-495,Y-37,22,Ink);
                    Line(FToolkit::Pitch(I),CX-495,Y-7,17,Soft);
                    Line(FToolkit::Effect(I),CX-495,Y+16,17,Brand);
                    Line(FString::Printf(TEXT("$%d"),FToolkit::Price(I)),CX+250,Y-13,23,Owned?Soft:Ink,true);
                    Panel(CX+FSupplier::BuyX-90,Y-28,180,56,Owned?FLinearColor(.75f,.92f,.84f):Afford?(Over?Gold:Brand):Key);
                    Line(Owned?TEXT("Owned"):TEXT("Buy"),CX+FSupplier::BuyX,Y-13,23,Owned?Brand:Afford?White:Soft,true);
                }
                if(!Shop.Note.IsEmpty())
                    Line(Shop.Note,CX-515,CY+150,18,Shop.Note.StartsWith(TEXT("Paid"))?Brand:Warn);
                Line("Your tools stay with the motel and are kept in your save.",CX-515,CY+190,17,Soft);
                Line("Right mouse   /   Leave computer",CX,CY+258,17,Soft,true);
                const FVector2D Point=Centre+Job.Cursor;
                Ring(Job.Cursor,8,Ink);
                Ring(Job.Cursor,6,White);
                Panel(Point.X-2,Point.Y-2,4,4,Ink);
                return;
            }
            const bool Express=Tools.Has(Upgrade::Express);
            Line(Express?TEXT("Wholesale housekeeping supplies   /   Free express delivery to your lobby door in about 20 seconds"):
                TEXT("Wholesale housekeeping supplies   /   Free delivery to your lobby door in about a minute"),CX-515,CY-218,18,Soft);
            Line("PRODUCT",CX-495,CY-178,15,Soft);
            Line("YOUR STOCK",CX-310,CY-178,15,Soft);
            Line("PRICE",CX-88,CY-178,15,Soft,true);
            Line("QTY",CX+40,CY-178,15,Soft,true);
            for(int32 I=0;I<FSupplier::Products;++I)
            {
                const float Y=CY+FSupplier::RowTop+I*FSupplier::RowStep;
                Panel(CX-520,Y-38,650,76,RowTint);
                Panel(CX-520,Y-38,8,76,FLinearColor::FromSRGBColor(FColor::FromHex(FSupplier::Accent(I))));
                Line(FSupplier::Title(I),CX-495,Y-27,22,Ink);
                Line("Case of 4",CX-495,Y+5,17,Soft);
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
            if(!Lines) Line("Your cart is empty.",X0+18,CY-112,19,Soft);
            Panel(X0+18,CY+78,324,1,Soft);
            Line("Total",X0+18,CY+88,23,Ink);
            Line(FString::Printf(TEXT("$%d"),Shop.Total()),X0+320,CY+88,23,Ink,true);
            Line(Express?TEXT("Delivery   Free express, about 20 seconds"):TEXT("Delivery   Free, about 1 minute"),X0+18,CY+120,16,Soft);
            const bool CanBuy=Shop.Boxes()>0 && Shop.Total()<=Cash;
            Panel(CX+FSupplier::OrderX-170,CY+FSupplier::OrderY-30,340,60,CanBuy?(Hot==6?Gold:Brand):Key);
            Line(Shop.Boxes()?FString::Printf(TEXT("Place order   /   $%d"),Shop.Total()):FString(TEXT("Place order")),
                CX+FSupplier::OrderX,CY+FSupplier::OrderY-14,23,CanBuy?White:Soft,true);
            if(!Shop.Note.IsEmpty())
                Line(Shop.Note,CX-515,CY+150,18,Shop.Note.StartsWith(TEXT("Paid"))?Brand:Warn);
            Line("Boxes arrive outside the lobby. Carry each one to the supply shelf.",CX-515,CY+190,17,Soft);
            Line("Right mouse   /   Leave computer",CX,CY+258,17,Soft,true);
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
            Line("CLEANING BAG",CX+448,CY-144,20,Gold,true);
            Line("Click a row to return one",CX+448,CY+123,17,Muted,true);
            Panel(CX+314,CY+173,268,54,Bag.Full()?Mint:Job.OverFill()?Cream:Gold);
            Line(Bag.Full()?"Bag full":"Fill bag",CX+448,CY+186,24,Navy,true);
            Panel(CX-583,CY-164,263,328,Navy);
            Line("RESTOCK",CX-561,CY-140,20,Gold);
            Line("Click a carton to unpack.",CX-561,CY-98,19,White);
            Line("Click stock to pack one.",CX-561,CY-64,19,White);
            Line("You can also drag items",CX-561,CY-21,18,Muted);
            Line("between shelf and bag.",CX-561,CY+4,18,Muted);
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
                const float Slot=(198.f-6*(Bag.Capacity-1))/Bag.Capacity;
                for(int N=0;N<Bag.Capacity;++N) Panel(CX+346+(Slot+6)*N,Y+14,Slot,4,Bag.Item(I)>N?Mint:Muted);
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
            Ring(Job.Cursor,float(Site.Toolkit().WipeRadius(43.)),Job.Holding?Mint:Cream,2);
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
    const float Height=Working?235.f:139.f;
    Panel(Left,27,408,Height,Navy);
    Panel(Left,27,5,Height,Site.Done()?Mint:Gold);
    FString Title=FString::Printf(TEXT("MOTEL    /    DAY %02d    /    CASH $%d"),Site.Desk().Day,Site.Desk().Books.Cash);
    if(Working) Title=FString::Printf(TEXT("ROOM %d    /    HOUSEKEEPING"),101+Inside);
    Line(Title,Left+21,39,18,Site.Done()?Mint:Gold);
    Line(Site.Objective(Inside),Left+21,64,22,White);
    if(Working)
    {
        const auto& R=Site.Status(Inside);
        auto Row=[&](float Top, uint8 Task, const TCHAR* Job, const TCHAR* Where)
        {
            const bool Pending=R.Needs(Task);
            Panel(Left+23,Top+6,10,10,Pending?Gold:Mint);
            if(Pending) Panel(Left+25,Top+8,6,6,Navy);
            Line(Job,Left+43,Top,19,Pending?White:Mint);
            Line(Pending?Where:TEXT("Done"),Left+241,Top,18,Pending?Muted:Mint);
        };
        Row(99,Chore::Trash,TEXT("Clear trash"),TEXT("Bin by TV"));
        Row(126,Chore::Bed,TEXT("Change linens"),TEXT("Bed"));
        Row(153,Chore::Sink,TEXT("Scrub vanity"),TEXT("Sink + mirror"));
        Row(180,Chore::Towels,TEXT("Towels + soap"),TEXT("Wall shelf"));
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
        Panel(Left+22,211,365,1,Muted);
        Line(Site.Status(Inside).CanInspect()?"Final inspection due":"Inspection pending",Left+22,222,19,Gold);
        Line("By the exit",Left+241,222,18,Muted);
    }
    if(Site.Started() || Site.Supplies().Full())
    {
        const auto& Bag=Site.Supplies();
        const float Top=H-68;
        Panel(Left,Top,408,45,Navy);
        Line("BAG",Left+18,Top+12,18,Gold);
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
        Panel(X-170,Y+40,340,48,Navy);
        Panel(X-162,Y+48,34,32,Gold);
        Line(P->UseKey.GetDisplayName().ToString(),X-145,Y+51,23,Navy,true);
        Line(Prompt,X+20,Y+51,22,Cream,true);
    }
    if(P->NoticeEnd>GetWorld()->GetTimeSeconds())
    {
        Panel(X-222,H-131,444,45,Navy);
        Line(P->Notice,X,H-120,22,Cream,true);
    }
    // Something a guest left behind just turned up: a card at the top, coloured by how rare it is.
    if(P->RevealEnd>GetWorld()->GetTimeSeconds() && Lost.Finds.IsValidIndex(P->RevealFind))
    {
        const FFind& F=Lost.Finds[P->RevealFind];
        const FFindItem& What=FLostAndFound::Item(F.Item);
        const FLinearColor Tier=TierTint(What.Tier);
        const float CardX=W/2-196, CardY=24;
        Panel(CardX,CardY,392,146,Navy);
        Panel(CardX,CardY,392,6,Tier);
        Line(FString::Printf(TEXT("FOUND %s   /   ROOM %d"),*FString(FLostAndFound::SpotName(F.Spot)).ToUpper(),101+F.Room),CardX+18,CardY+16,15,Tier);
        Line(What.Name,CardX+18,CardY+38,24,White);
        Line(FString::Printf(TEXT("%s   /   worth about $%d"),FLostAndFound::TierName(What.Tier),What.Value),CardX+18,CardY+72,17,Tier);
        Line(What.Note,CardX+18,CardY+96,15,Cream);
        Line("Waiting in the lost and found case in the lobby",CardX+18,CardY+120,14,Muted);
    }
    Panel(28,H-109,390,39,Navy);
    Line("DESK",42,H-99,17,Gold);
    Line(Site.DeskStatus(),112,H-101,20,Cream);
    // Rows stack upward from the desk row: supply news, the housekeeper, then a carried box.
    float Stack=H-158;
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
        Panel(28,Stack,390,39,Navy);
        Line("SUPPLY",42,Stack+10,17,Gold);
        Line(State,112,Stack+8,20,Cream);
        Stack-=49;
    }
    if(Site.Keeper().Hired())
    {
        const bool Stuck=Site.Keeper().State==EStaffState::Blocked;
        Panel(28,Stack,390,39,Navy);
        if(Stuck) Panel(28,Stack,5,39,Gold);
        Line("STAFF",42,Stack+10,17,Gold);
        Line(Site.StaffStatus(),112,Stack+8,20,Stuck?Gold:Cream);
        Stack-=49;
    }
    // Sits in the left stack so the carried box in the lower centre stays visible.
    const int32 Carried=Site.Carrying();
    if(Carried!=INDEX_NONE)
    {
        Panel(28,Stack,390,39,Navy);
        Panel(28,Stack,5,39,FLinearColor::FromSRGBColor(FColor::FromHex(FSupplier::Accent(Carried))));
        Line("CARRY",42,Stack+10,17,Gold);
        Line(FString::Printf(TEXT("%s  /  Right mouse puts it down"),FSupplyStock::Name(Carried)),112,Stack+8,20,Cream);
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
                Info=FString::Join(Tasks,TEXT("  /  "));
                Tint=Gold;
            }
            if(Site.Keeper().Hired() && Site.Keeper().Room==I && !Room.Available())
                Info=TEXT("Housekeeper is on it");
            Line(Info,109,RowY+4,19,Tint);
        }
        Panel(49,504,365,1,Muted);
        if(D.Receipts.IsEmpty()) Line("No payments collected yet.",49,523,18,Muted);
        else
        {
            const auto& Last=D.Receipts.Last();
            Line(FString::Printf(TEXT("Last checkout    /    %d    /    $%d    /    %d of 5 stars"),
                101+Last.Room,Last.Amount,Last.Stars),49,523,18,Cream);
        }
    }
}



