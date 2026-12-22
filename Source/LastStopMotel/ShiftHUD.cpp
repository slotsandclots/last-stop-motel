#include "MotelPlayer.h"
#include "MotelSite.h"
#include "MotelSound.h"
#include "HudLayout.h"
#include "OpeningPlan.h"
#include "Misc/ScopeExit.h"
#include "VoiceBook.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void AShiftHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* P=Cast<ACaretaker>(GetOwningPawn());
    if(!P || !P->Site || !Canvas) return;
    // Last, over whatever else is drawn below.
    ON_SCOPE_EXIT { DrawDebug(*P); };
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
    // How wide a line is at a height, and the height that keeps it within a width.
    auto Wide=[&](const FString& Text,float Height)
    {
        float TW,TH;
        GetTextSize(Text,TW,TH,Font,1);
        return TW*Height/FMath::Max(TH,1.f);
    };
    auto Fit=[&](const FString& Text,float Height,float Room) { return Height*FMath::Min(1.f,Room/FMath::Max(Wide(Text,Height),1.f)); };
    // A line that shrinks rather than run past a width.
    auto Snug=[&](const FString& Text,float X,float Y,float Height,float Room,FLinearColor Tint) { Line(Text,X,Y,Fit(Text,Height,Room),Tint); };
    if(P->Paused)
    {
        Panel(0,0,W,H,FLinearColor(0.01f,.018f,.025f,.76f));
        Line("LAST STOP MOTEL",W/2,H/2-67,25,Gold,true);
        Line("Shift paused",W/2,H/2-31,41,Cream,true);
        Line(FString::Printf(TEXT("Esc   Resume       /       M   %s       /       Q   Quit"),*AMotelSound::VolumeText(this)),W/2,H/2+43,22,White,true);
        const int32 Saved=P->Site->SaveDay();
        Line(Saved?FString::Printf(TEXT("S   Save now       /       L   Load day %02d       /       N   Start over"),Saved):
            FString(TEXT("S   Save now       /       N   Start over")),W/2,H/2+81,20,Cream,true);
        Line("The motel also saves itself each time you close a night.",W/2,H/2+113,17,FLinearColor(.64f,.72f,.72f),true);
        if(!P->Site->InOpening()) Line("O   Watch the opening again",W/2,H/2+140,17,FLinearColor(.64f,.72f,.72f),true);
#if !UE_BUILD_SHIPPING
        Line("F8   Debug menu",W/2,H/2+206,17,FLinearColor(.64f,.72f,.72f),true);
#endif
        if(!P->PauseNote.IsEmpty()) Line(P->PauseNote,W/2,H/2+172,22,FLinearColor(.32f,.93f,.68f),true);
        return;
    }
    if(P->Site->InOpening())
    {
        // The opening cinematic: bars, captions, title and a way past it. None of the game's own panels.
        const double T=P->Site->OpeningClock();
        const float Bar=float(FMath::Max(0.,(H-W/2.39)/2.)*FOpeningPlan::Bars(T));
        const FLinearColor Black(0,0,0,1);
        Panel(0,0,W,Bar,Black);
        Panel(0,H-Bar,W,Bar,Black);
        auto Shadowed=[&](const TCHAR* Text,float Y,float Height,FLinearColor Tint)
        {
            Line(Text,W/2+2,Y+2,Height,FLinearColor(0,0,0,.65f*Tint.A),true);
            Line(Text,W/2,Y,Height,Tint,true);
        };
        const TCHAR* Caption=FOpeningPlan::Caption(T);
        // In the lower bar, clear of everybody's hands.
        if(*Caption) Shadowed(Caption,H-Bar/2-17,30,Cream);
        const float Title=float(FOpeningPlan::Title(T));
        if(Title>.01f)
        {
            // The motel's sign has the name on it. This is the line under it, between two gold rules.
            const float Y=H-Bar/2-19, Rule=130*Title;
            const FLinearColor Paint(Gold.R,Gold.G,Gold.B,Title);
            Shadowed(TEXT("Opening day"),Y-4,46,FLinearColor(Cream.R,Cream.G,Cream.B,Title));
            Panel(W/2-Rule-155,Y+18,Rule,2,Paint);
            Panel(W/2+155,Y+18,Rule,2,Paint);
        }
        const float Dark=float(FOpeningPlan::Fade(T));
        if(Dark>.004f) Panel(0,0,W,H,FLinearColor(0,0,0,Dark));
        if(T<FOpeningPlan::Start(OpeningShot::Title)) Line("E   Skip",W-112,H-39,18,FLinearColor(.64f,.72f,.72f,.8f));
        return;
    }
    // Black clears quickly after a skip, over the game's own panels.
    ON_SCOPE_EXIT
    {
        if(P->SkipFade<=0) return;
        Panel(0,0,W,H,FLinearColor(0,0,0,FMath::Min(1.f,P->SkipFade/.5f)));
        P->SkipFade-=GetWorld()->GetDeltaSeconds();
    };
    // The five-star ending's card covers everything until E closes it (Fame.h). Other notices wait behind it.
    if(P->Site->FameCardUp())
    {
        P->InventoryOpen=false;
        const FFameStory& Run=P->Site->FameTale();
        const float Now=GetWorld()->GetTimeSeconds();
        // A guest's line cut short by the card goes back in the queue, to be said once the card is closed.
        P->Site->NextRegularNews(FString(),Now,0);
        Panel(0,0,W,H,FLinearColor(.01f,.018f,.025f,.62f));
        const FLinearColor Paper[3]={Gold,FLinearColor(.95f,.12f,.4f),FLinearColor(.1f,.75f,.6f)};
        for(int32 I=0;I<60;++I)
            Panel(W*FMath::Frac(I*.618f)+12*FMath::Sin(Now*2+I),(H+20)*FMath::Frac(I*.755f+Now*(.08f+.05f*FMath::Frac(I*.37f)))-20,8,I%2?5:11,Paper[I%3]);
        const float X=W/2-380, Y=H/2-265;
        Panel(X,Y,760,530,FLinearColor(.008f,.027f,.035f,.97f));
        Panel(X,Y,760,6,Gold);
        Panel(X,Y+524,760,6,Gold);
        Line(TEXT("FIVE STARS"),W/2,Y+30,26,Gold,true);
        Line(TEXT("Last Stop Motel is famous"),W/2,Y+68,46,Cream,true);
        Line(FString::Printf(TEXT("It happened on day %d"),Run.Day),W/2,Y+128,22,White,true);
        Panel(W/2-150,Y+168,300,1,Gold);
        const TArray<FString> Tale=FFame::Lines(Run);
        for(int32 I=0;I<Tale.Num();++I) Line(Tale[I],W/2,Y+190+I*36,20,White,true);
        // What it took: a tick for every line of the road to five stars. A motel that was famous before there was one
        // shows the lines it has done since.
        const FRoadToFive Took=P->Site->RoadAhead();
        const float TickSize=15, TickGap=22;
        float Across=0;
        for(int32 I=0;I<RoadStep::Count;++I) if(Took.Met(I)) Across+=Wide(FRoadToFive::Name(I),TickSize)+15+TickGap;
        const float Shrink=FMath::Min(1.f,(720.f+TickGap)/FMath::Max(Across,1.f));
        float TickX=W/2-(Across-TickGap)*Shrink/2;
        for(int32 I=0;I<RoadStep::Count;++I)
        {
            if(!Took.Met(I)) continue;
            Panel(TickX,Y+408,9*Shrink,9*Shrink,FLinearColor(.32f,.93f,.68f));
            Line(FRoadToFive::Name(I),TickX+15*Shrink,Y+404,TickSize*Shrink,Cream);
            TickX+=(Wide(FRoadToFive::Name(I),TickSize)+15+TickGap)*Shrink;
        }
        Line(FFame::Closing(Run.Day),W/2,Y+438,21,Gold,true);
        Line(FString::Printf(TEXT("%s   Keep running the motel"),*P->UseKey.GetDisplayName().ToString()),W/2,Y+480,20,FLinearColor(.32f,.93f,.68f),true);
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
    if(Site.CallCount()!=P->SeenCalls)
    {
        P->SeenCalls=Site.CallCount();
        P->Announce(Site.CallText(),5.f);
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
        // What the clerk just did at the desk while the owner was elsewhere. One notice a frame, so
        // neither replaces the other.
        // What broke overnight and the clerk's doings each wait for the notice before them to finish.
        // The objective line keeps pointing at anything broken after its notice has gone.
        else if(const FString RepairNews=P->NoticeEnd<=GetWorld()->GetTimeSeconds()?P->Site->TakeRepairNews():FString(); !RepairNews.IsEmpty())
            P->Announce(RepairNews,7.f);
        else if(const FString DeskNews=P->NoticeEnd<=GetWorld()->GetTimeSeconds()?P->Site->TakeDeskNews():FString(); !DeskNews.IsEmpty())
            P->Announce(DeskNews,5.f);
        // The store helps out an owner who can't buy what a room needs (Rescue.h).
        else if(const FString StoreNews=P->NoticeEnd<=GetWorld()->GetTimeSeconds()?P->Site->TakeStoreNews():FString(); !StoreNews.IsEmpty())
            P->Announce(StoreNews,7.f);
        // What the handyman just mended, in its turn like the others.
        else if(const FString Mended=P->NoticeEnd<=GetWorld()->GetTimeSeconds()?P->Site->TakeHandymanNews():FString(); !Mended.IsEmpty())
            P->Announce(Mended,5.f);
        // A new motel level waits its turn, so it never replaces a notice that is still showing.
        else if(P->NoticeEnd<=GetWorld()->GetTimeSeconds() && P->LevelNotice.IsEmpty())
        {
            P->LevelNotice=P->Site->TakeLevelNews();
            P->LevelNoticeLeft=7.f;
        }
        // The level notice gets its full time on screen: if another notice or a close-up cut it short, it
        // comes back for the seconds it still has.
        if(!P->LevelNotice.IsEmpty())
        {
            const float Now=GetWorld()->GetTimeSeconds();
            if(P->Notice==P->LevelNotice && P->NoticeEnd>Now)
            {
                P->LevelNoticeLeft-=GetWorld()->GetDeltaSeconds();
                if(P->LevelNoticeLeft<=.25f) P->LevelNotice.Empty();
            }
            else if(P->NoticeEnd<=Now) P->Announce(P->LevelNotice,P->LevelNoticeLeft,false);
        }
    }
    // A regular's line waits its turn, and comes back if a chore or another notice cut it short.
    {
        const FString Regular=P->Site->NextRegularNews(P->Notice,GetWorld()->GetTimeSeconds(),P->NoticeEnd);
        if(!Regular.IsEmpty()) P->Announce(Regular,FRegulars::NewsSeconds);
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
            const int32 Due=D.Due(), Guest=D.Customer(), Open=D.Rooms(), Match=FDeskOffer::Shown(D,&Site.Guestbook()), Hot=FReception::Button(Job.Cursor,Open,Match>0);
            const float CX=Centre.X+D.PanelX, CY=Centre.Y, L=CX-258;
            const auto Tile=FLinearColor(.024f,.069f,.074f,.98f);
            const bool Morning=D.ConfirmMorning;
            Panel(L-21,CY-309,558,614,FLinearColor(.008f,.027f,.035f,.975f));
            Panel(L-21,CY-309,558,5,Gold);
            Line(FString::Printf(TEXT("LAST STOP    /    DAY %02d"),D.Day),L,CY-287,19,Gold);
            Line(FString::Printf(TEXT("Cash  $%d"),D.Books.Cash),L+430,CY-287,19,Mint,true);
            const int32 Rated=D.Rating();
            Line(FString::Printf(TEXT("Rated %d.%d"),Rated/10,Rated%10),L+300,CY-287,19,Rated>=38?Mint:Gold,true);
            const int32 Closed=D.Report;
            // This morning's road report: local news that changes who stops today (RoadReport.h).
            const FRoadReport& Radio=D.Road();
            Line(Closed?*FString::Printf(TEXT("Day %02d closed"),Closed):Morning?TEXT("Finish the night?"):
                Due>=0?TEXT("Guest checkout"):Guest<0?(D.Staying()>=Open?TEXT("No vacancy"):TEXT("No more guests today")):
                TEXT("Assign a room"),L,CY-253,34,White);
            const int32 Short=D.OwedPower+D.OwedWages;
            // Staff the till couldn't pay in full went home when the night closed. With more than one the line is shorter.
            const bool Several=(D.WalkedOut&(D.WalkedOut-1))!=0;
            const FString Left=!D.WalkedOut?FString():
                Short&&Several?FString::Printf(TEXT("Till $%d short, first bill pays. The %s went home."),Short,*Crew::Names(D.WalkedOut)):
                Short?FString::Printf(TEXT("Till $%d short: the first bill covers it. The %s went home unpaid."),Short,*Crew::Names(D.WalkedOut)):
                FString::Printf(TEXT("The till couldn't pay the %s in full, so they went home."),*Crew::Names(D.WalkedOut));
            // Who turned up at 3 AM last night, and what the auditor expects of the coming one (NightDesk.h).
            const FString Late=Closed?Site.NightLog().Summary(Closed):Morning?Site.NightEve():FString();
            const FString Intro=Closed&&!Left.IsEmpty()?Left:Closed?(Short?FString::Printf(TEXT("The till was $%d short. It comes out of this morning's first bill."),Short):
                D.CarriedDay==Closed&&D.Carried?FString::Printf(TEXT("Includes $%d of power and wages left over from the night before."),D.Carried):
                !Late.IsEmpty()?Late:FString(TEXT("Guests pay at checkout. Last night's rooms pay this morning."))):
                Morning&&!Late.IsEmpty()?Late:Morning?FString::Printf(TEXT("%d staying tonight. Cleaning progress will carry over."),D.Staying()):
                Due>=0?FString::Printf(TEXT("Room %d   /   One night   /   Payment due"),Due+101):
                Guest<0?(D.Staying()>=Open?FString::Printf(TEXT("All %s rooms are occupied."),Open>FReception::FirstRooms?TEXT("six"):TEXT("four")):FString::Printf(TEXT("All %d of today's guests are in. %s"),D.Walkins,D.NoMoreWhy())):
                Radio.Ordinary()?FString::Printf(TEXT("Guest %d of %d today   /   Click a ready room to offer it."),D.Walkins+1,D.Arrivals()):
                FString::Printf(TEXT("Guest %d of %d today   /   Road report: %s"),D.Walkins+1,D.Arrivals(),Radio.Title);
            Snug(Intro,L,CY-206,Closed?18:20,516,Cream);
            // On a day the road report changes, its effect stays in view while a guest is waiting for a room.
            if(!Closed && !Morning && Due<0 && Guest>=0 && !Radio.Ordinary()) Line(D.RoadEffect(),L,CY-182,15,Gold);
            if(Closed)
            {
                // Every figure comes from the ledger entries dated with the day that just ended.
                const FLedger& B=D.Books;
                // A 3 AM guest pays at the desk before the summary, in the same row as the other rooms.
                const int32 Odd=B.DayTotal(Closed,ELedger::NightDesk);
                const int32 Rooms=B.DayTotal(Closed,ELedger::RoomPayment)+Odd, Stock=B.DayTotal(Closed,ELedger::Supplies);
                const int32 Bought=B.DayTotal(Closed,ELedger::Upgrades);
                const int32 Running=B.DayTotal(Closed,ELedger::Operating), Paid=B.DayTotal(Closed,ELedger::Wages);
                const int32 Vended=B.DayTotal(Closed,ELedger::Machines);
                // Taken from the balances, so every kind of entry counts even if a row is missing.
                const int32 Net=B.Closing(Closed)-B.Opening(Closed);
                auto Money=[](int32 Amount,bool Signed=true)
                {
                    return FString::Printf(TEXT("%s$%d"),Amount<0?TEXT("-"):Signed&&Amount>0?TEXT("+"):TEXT(""),FMath::Abs(Amount));
                };
                // What day-trippers paid for donut souvenirs, and what a weekend event cost or brought in. Each adds a
                // money row, and the rows close up to make room (HudLayout.h).
                const int32 Gifts=B.DayTotal(Closed,ELedger::Souvenirs), Hosted=B.DayTotal(Closed,ELedger::Events);
                const int32 MoneyRows=FSummaryLayout::AlwaysRows+(Gifts?1:0)+(Hosted?1:0);
                auto Entry=[&](const FString& Label,const FString& Value,float Y,FLinearColor Tint,float Size)
                {
                    Snug(Label,L+FSummaryLayout::LabelX,CY+Y,Size,FSummaryLayout::LabelRoom(Wide(Value,Size)),Tint);
                    Line(Value,L+FSummaryLayout::FigureX,CY+Y,Size,Tint,true);
                };
                int32 MoneyRow=0, NoteRow=0;
                auto Row=[&](const FString& Label,const FString& Value,FLinearColor Tint)
                {
                    Entry(Label,Value,FSummaryLayout::MoneyY(MoneyRow++,MoneyRows),Tint,FSummaryLayout::Size(MoneyRows));
                };
                auto Note=[&](const FString& Label,const FString& Value,FLinearColor Tint)
                {
                    Entry(Label,Value,FSummaryLayout::NoteY(NoteRow++),Tint,FSummaryLayout::NoteSize);
                };
                Panel(L,CY+FSummaryLayout::Top,516,FSummaryLayout::Bottom-FSummaryLayout::Top,Tile);
                Row(TEXT("Opening cash"),Money(B.Opening(Closed),false),Muted);
                Row(Odd?FString::Printf(TEXT("Room payments  /  $%d of it at 3 AM"),Odd):FString(TEXT("Room payments")),Money(Rooms),Rooms?Mint:Muted);
                // Ice and vending takings, with how many items and bags of ice the guests bought.
                const FNightSales& Vend=Site.Machines().Last;
                const FString VendLabel=Vended&&Vend.Night==Closed?FString::Printf(TEXT("Ice and vending  /  %d sold, %d ice"),
                    Vend.Items,Vend.IceBags):FString(TEXT("Ice and vending"));
                Row(VendLabel,Money(Vended),Vended?Mint:Muted);
                if(Gifts) Row(FString::Printf(TEXT("Donut souvenirs  /  %d day-trippers"),D.TrippersClosed),Money(Gifts),Mint);
                const FMotelEventResult& Party=Site.EventBook().Last;
                if(Hosted)
                {
                    // An event's own day names it. Before that it is the money up front, and the day after the
                    // convention it is the deposit on its cans.
                    const FString HostLabel=Party.Day==Closed?FString(FMotelEvents::Title(Party.Which,Party.Before)):
                        Hosted<0?FString(TEXT("Event booked, paid up front")):FString(TEXT("Deposit on the convention's cans"));
                    Row(HostLabel,Money(Hosted),Hosted<0?Cream:Mint);
                }
                // Breakfast's ingredients share the supplies' row, so the summary never outgrows its box.
                const int32 Batter=B.DayTotal(Closed,ELedger::Breakfast);
                Row(Batter?FString::Printf(TEXT("Supplies ordered  /  $%d on breakfast"),-Batter):FString(TEXT("Supplies ordered")),Money(Stock+Batter),Stock+Batter?Cream:Muted);
                Row(TEXT("Upgrades and rooms"),Money(Bought),Bought?Cream:Muted);
                // What the staff got done for their pay: rooms the housekeeper made ready, guests the clerk saw to.
                FString WageLabel=TEXT("Staff wages");
                if(D.StaffRoomsClosed) WageLabel+=FString::Printf(TEXT("  /  %d %s ready"),D.StaffRoomsClosed,D.StaffRoomsClosed==1?TEXT("room"):TEXT("rooms"));
                if(D.DeskServedClosed) WageLabel+=FString::Printf(TEXT("  /  %d at the desk"),D.DeskServedClosed);
                // With repairs or boxes to count as well, the line drops a few words so it still fits.
                if(D.StaffMendsClosed || D.BoxesRunClosed) WageLabel=FStockRunner::WagesLine(D);
                Row(WageLabel,Money(Paid),Paid?Cream:Muted);
                // A dripping tap is why the water cost more than usual.
                const bool Dripped=Site.Faults().DripDay==Closed && Site.Faults().DripBill>0;
                Row(Dripped?TEXT("Power and water  /  a tap is dripping"):TEXT("Power and water"),Money(Running),Cream);
                Panel(L+15,CY+FSummaryLayout::RuleY,486,1,Muted);
                Entry(Net<0?TEXT("Day's loss"):TEXT("Day's profit"),Money(Net),FSummaryLayout::ResultY,Net<0?Gold:Mint,FSummaryLayout::ResultSize);
                Entry(TEXT("Closing cash"),Money(B.Closing(Closed),false),FSummaryLayout::ClosingY,White,FSummaryLayout::ClosingSize);
                Panel(L+15,CY+FSummaryLayout::NoteRuleY,486,1,Muted);
                Note(TEXT("Rooms occupied overnight"),FString::Printf(TEXT("%d of %d"),D.Sold(Closed),Open),Cream);
                Note(TEXT("Bills to collect this morning"),Money(Site.RoomThemes().Owed(D)+Site.VipBook().Owed(D)+Site.Breakfast().Owed(D)),Mint);
                // The rating moves with this morning's reviews; it sets how many walk in and what they'll pay.
                FString Expect=FString::Printf(TEXT("Motel rating  /  up to %d %s today"),D.Arrivals(),D.Arrivals()==1?TEXT("guest"):TEXT("guests"));
                if(D.DonutDrew()) Expect+=FString::Printf(TEXT(", %d for the donut"),D.DonutDrew());
                Note(Expect,FString::Printf(TEXT("%d.%d stars"),Rated/10,Rated%10),Rated>=38?Mint:Gold);
                // Tips for things sent back overnight and sales of unclaimed ones, already in the profit above.
                const int32 Found=B.DayTotal(Closed,ELedger::LostAndFound), Back=Lost.ReturnedOn(Closed);
                const FString FoundLabel=Back?FString::Printf(TEXT("Lost and found  /  %d sent back"),Back):FString(TEXT("Lost and found tips and sales"));
                Note(FoundLabel,Money(Found),Found?Mint:Muted);
            }
            else
            {
                Line("ROOM",L+15,CY-160,16,Muted);
                Line("STATUS",L+118,CY-160,16,Muted);
                Line("NIGHTLY",L+424,CY-160,16,Muted);
                // Four rows as always, or six closer together once the wing is open.
                const bool Tight=Open>FReception::FirstRooms;
                const float RowH=FReception::RowHalf(Open);
                for(int I=0;I<Open;++I)
                {
                    const auto& R=Site.Status(I);
                    const int V=D.Stays[I].Visitor;
                    const float Y=CY+FReception::RowY(I,Open);
                    const bool Active=I==Due || I==D.Selected;
                    const bool Hover=Hot==FReception::RowButton(I) && !Morning && ((Due<0 && R.Available() && Guest>=0) || D.Asking(I,GuestAsk::WakeUp));
                    Panel(L,Y-RowH,516,2*RowH,Active?FLinearColor(.055f,.22f,.17f):Hover?FLinearColor(.04f,.135f,.15f):Tile);
                    if(Active || Hover) Panel(L,Y-RowH,5,2*RowH,Active?Mint:Gold);
                    Line(FString::FromInt(101+I),L+15,Y-(Tight?11:13),Tight?20:23,White);
                    FString Info=Site.StatusText(I);
                    if(V>=0) Info=FString::Printf(TEXT("%s   /   %s"),FReception::Profile(V).Name,D.Stays[I].Night<D.Day?TEXT("Due"):
                        D.Asking(I,GuestAsk::WakeUp)?TEXT("Book wake-up"):D.Asking(I,GuestAsk::Towels)?TEXT("Wants towels"):TEXT("In house"));
                    // A ready room with a theme shows it, so guests can be matched to it. The row has no room for
                    // more than a word after it: whether the room is quiet (the far end, or refurbished) or hears the office.
                    else if(R.Available() && Site.RoomThemes().In(I)!=RoomTheme::None)
                        Info+=FString::Printf(TEXT("   /   %s, %s"),FRoomThemes::Kit(Site.RoomThemes().In(I)).Short,D.Noisy(I)?TEXT("office"):TEXT("quiet"));
                    else if(R.Available()) Info+=D.IsRefurbished(I)?(I<2?TEXT("   /   Deluxe"):TEXT("   /   Deluxe, quiet end")):I<2?TEXT("   /   Near office"):TEXT("   /   Quiet end");
                    const bool Calling=V>=0 && D.Stays[I].AskState==EAskState::Waiting && D.Stays[I].Night==D.Day;
                    // A long name with a request after it shrinks to stay clear of the - button.
                    Line(Info,L+118,Y-(Tight?9:11),Fit(Info,Tight?18:20,253),Calling?Gold:Active||R.Available()?Mint:Muted);
                    // Tonight's rate with - and + either side. A guest already staying pays the rate they
                    // checked in at, shown in its place.
                    const float MX=CX+D.MinusX-D.PanelX, PX=CX+D.PlusX-D.PanelX, Half=FReception::ArrowHalfFor(Open);
                    for(int32 Side=0;Side<2;++Side)
                    {
                        const float AX=Side?PX:MX;
                        const bool Over=!Morning && Hot==(Side?FReception::PlusButton(I):FReception::MinusButton(I));
                        Panel(AX-Half,Y-Half,2*Half,2*Half,Over?Gold:FLinearColor(.06f,.16f,.17f));
                        Line(Side?TEXT("+"):TEXT("-"),AX,Y-(Tight?12:13),Tight?22:24,Over?Navy:Cream,true);
                    }
                    Line(FString::Printf(TEXT("$%d"),V>=0?D.Stays[I].Rate:D.Price(I)),(MX+PX)/2,Y-(Tight?10:12),Tight?20:22,
                        V<0 && Guest>=0 && Due<0 && D.TooDear(I)?Gold:White,true);
                }
                int32 WakeUp=INDEX_NONE;
                for(int32 I=0;I<Open;++I) if(D.Asking(I,GuestAsk::WakeUp)) WakeUp=I;
                // With a clerk on staff, say that the desk's routine is theirs once the owner steps away.
                const bool Covered=Site.DeskClerk().Hired() && (Due>=0 || Guest>=0 || WakeUp>=0);
                // What a VIP at the counter wants comes first: it is worth the most.
                const int32 Famous=FVips::Waiting(D);
                const FString Hint=Famous>=0?FVips::Pitch(D,Famous):Covered?FString(TEXT("Your clerk takes over when you step away (right mouse).")):
                    WakeUp>=0?FString::Printf(TEXT("Click Room %d to book its wake-up call."),101+WakeUp):
                    FString(Due>=0?TEXT("Payment sends this room to housekeeping."):TEXT("Use - and + to change a room's nightly rate."));
                Line(D.Note.IsEmpty()?Hint:D.Note,L,CY+101,18,Gold);
            }
            const bool Refused=!Closed && !Morning && Due<0 && D.Selected>=0 && D.TooDear(D.Selected);
            const bool Enabled=Closed || Morning || Due>=0 || (D.Selected>=0 && !Refused);
            FString Primary=TEXT("Select a ready room");
            if(Closed) Primary=FString::Printf(TEXT("Start day %02d"),D.Day);
            else if(Morning) Primary=TEXT("Confirm next morning");
            else if(Due>=0)
            {
                // The bill with any thank-you for an answered call and any tip for a theme the guest loves.
                const int32 Tips=(D.Stays[Due].AskState==EAskState::Answered?FReception::ThankYouTip:0)+Site.RoomThemes().TipDue(D,Due)+Site.VipBook().TipDue(D,Due)+Site.Breakfast().TipDue(D,Due);
                Primary=Tips?FString::Printf(TEXT("Collect $%d with tip and check out"),D.Stays[Due].Rate+Tips):
                    FString::Printf(TEXT("Collect $%d and check out"),D.Stays[Due].Rate);
            }
            else if(Refused) Primary=FString::Printf(TEXT("They won't pay $%d"),D.Price(D.Selected));
            else if(D.Selected>=0) Primary=FString::Printf(TEXT("Check in   /   Room %d   /   $%d"),D.Selected+101,D.Price(D.Selected));
            else if(Guest<0) Primary=D.Staying()>=Open?TEXT("No rooms available"):TEXT("No more guests today");
            // With a room picked for a guest, a second button offers it at their own budget for this stay only (Offer.h).
            const float AcceptW=Match?FReception::AcceptShort:FReception::AcceptWide;
            Panel(L,CY+D.AcceptY-27,AcceptW,54,Enabled?(Hot==4?Cream:Gold):Tile);
            Line(Primary,L+AcceptW/2,CY+D.AcceptY-13,Fit(Primary,23,AcceptW-20),Enabled?Navy:Muted,true);
            if(Match)
            {
                const float MatchX=L+FReception::MatchLeft-FReception::AcceptLeft;
                Panel(MatchX,CY+D.AcceptY-27,FReception::MatchWide,54,Hot==FReception::MatchButton?Cream:Mint);
                Line(FDeskOffer::Label(D,Match),MatchX+FReception::MatchWide/2,CY+D.AcceptY-19,20,Navy,true);
                Line(TEXT("for this stay only"),MatchX+FReception::MatchWide/2,CY+D.AcceptY+5,13,Navy,true);
            }
            if(!Closed && Due<0 && D.Staying())
            {
                Panel(L,CY+D.MorningY-23,516,46,Hot==5?FLinearColor(.05f,.2f,.21f):Tile);
                Line(Morning?TEXT("Cancel"):TEXT("Next morning"),CX,CY+D.MorningY-11,20,Cream,true);
            }
            if(Closed)
            {
                // The summary has no Next morning button, so the radio's road report for the new day goes there.
                const bool Plain=Radio.Ordinary();
                Panel(L,CY+192,516,64,Tile);
                Panel(L,CY+192,5,64,Plain?Muted:Gold);
                Line(TEXT("THIS MORNING'S ROAD REPORT"),L+15,CY+196,13,Muted);
                Snug(Radio.Headline,L+15,CY+213,15,486,Plain?Muted:Cream);
                Snug(D.RoadEffect(),L+15,CY+233,15,486,Plain?Muted:Gold);
                // How yesterday's weekend event went, above where a critic's column goes (Events.h).
                const FMotelEventResult& Party=Site.EventBook().Last;
                if(Party.Day==Closed)
                {
                    const FMotelEventPlan& Plan=FMotelEvents::Plan(Party.Which);
                    const float EX=Centre.X-576, EY=CY-309;
                    Panel(EX,EY,539,187,Navy);
                    Panel(EX,EY,5,187,Party.Grade==2?Mint:Gold);
                    Line(FString(FMotelEvents::Title(Party.Which,Party.Before)).ToUpper(),EX+23,EY+12,16,Gold);
                    Line(FMotelEvents::GradeName(Party.Grade),EX+23,EY+34,26,White);
                    Snug(FString::Printf(TEXT("\"%s\""),Plan.Review[FMath::Clamp(Party.Grade,0,2)]),EX+23,EY+68,16,493,Cream);
                    // Every line of its checklist, green if it was done.
                    for(int32 I=0;I<Plan.Needs;++I)
                    {
                        const bool Did=((Party.Marks>>I)&1)!=0;
                        const float TX=EX+23+(I%3)*170, TY=EY+94+(I/3)*21;
                        Panel(TX,TY+4,9,9,Did?Mint:Gold);
                        if(!Did) Panel(TX+2,TY+6,5,5,Navy);
                        Snug(FMotelEvents::Word(Plan.List[I]),TX+17,TY,15,148,Did?Mint:Muted);
                    }
                    Snug(FMotelEvents::Money(Party),EX+23,EY+139,17,493,Mint);
                    Snug(FMotelEvents::After(Party),EX+23,EY+162,15,493,Muted);
                }
                // The morning after an undercover critic checked out, their column lies beside the summary (Critics.h).
                const int32 Printed=FCritics::Column(D,Closed);
                if(Printed!=INDEX_NONE)
                {
                    const FReceipt& Critique=D.Receipts[Printed];
                    const float NX=Centre.X-576, NY=CY-112;
                    const FLinearColor Paper(.93f,.9f,.82f,.98f), Ink(.05f,.045f,.04f), Faded(.15f,.13f,.105f);
                    Panel(NX,NY,539,222,Paper);
                    Panel(NX+20,NY+34,499,2,Ink);
                    Line(TEXT("THE ROADSIDE GAZETTE   /   UNDERCOVER CRITIC"),NX+23,NY+13,15,Faded);
                    Snug(FCritics::Headline(Critique),NX+23,NY+45,23,493,Ink);
                    Snug(FString::Printf(TEXT("\"%s\""),FCritics::Verdict(Critique)),NX+23,NY+77,16,493,Ink);
                    Line(FString::Printf(TEXT("%s, Room %d   /   %d of 5 stars"),FReception::Profile(Critique.Visitor).Name,101+Critique.Room,Critique.Stars),
                        NX+23,NY+105,17,Faded);
                    const TArray<FString> Marked=FCritics::Complaints(Critique);
                    for(int32 I=0;I<Marked.Num() && I<3;++I) Snug(Marked[I],NX+23,NY+130+I*19,16,493,Ink);
                    Snug(FCritics::Effect(Critique),NX+23,NY+195,15,493,Faded);
                }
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
                // A regular says hello according to how their last stay went.
                const int32 Regular=Due>=0?INDEX_NONE:FRegulars::Waiting(D);
                // So does a VIP, whose card also says how famous they are.
                const int32 Vip=FVips::Waiting(D);
                // The same words they say out loud.
                Line(FVoiceBook::Card(D,Site.Guestbook(),Site.VipBook()),BX+23,BY+58,21,Cream);
                // Say the number behind every review: what this guest hopes to pay at today's rating, and with a
                // themed suite selected, what they would pay for that.
                const int32 Hopes=D.WillPayIn(Guest,D.Selected);
                Line(Due>=0?FString(TEXT("DEPARTURE")):Regular>=0?FString::Printf(TEXT("REGULAR  /  VISIT %d%s  /  HOPES TO PAY ABOUT $%d"),
                    Site.Guestbook().Memory[Regular].Visits+1,Site.Guestbook().Mood(Regular),Hopes):
                    Vip>=0?FString::Printf(TEXT("VIP  /  %s  /  HOPES TO PAY ABOUT $%d"),FVips::TierName(FVips::Card(Vip).Tier),Hopes):
                    FString::Printf(TEXT("WALK-IN    /    ONE NIGHT    /    HOPES TO PAY ABOUT $%d"),Hopes),
                    BX+23,BY+99,16,Mint);
                // What a walk-in is carrying. It is the one tell an undercover critic has (Critics.h).
                const FString Luggage=Site.CriticBook().Carrying(D);
                if(!Luggage.IsEmpty()) Line(Luggage,BX+23,BY+81,14,Muted);
            }
            const FVector2D Point=Centre+Job.Cursor;
            Ring(Job.Cursor,8,Navy);
            Ring(Job.Cursor,6,White);
            Panel(Point.X-2,Point.Y-2,4,4,Navy);
            return;
        }
        if(Job.Task==Chore::Finds && Job.Fame)
        {
            // The hall of fame: one row a VIP, with who signed, when and what they wrote.
            const FHallOfFame& Hall=Site.FameWall();
            const float CX=Centre.X, CY=Centre.Y;
            const FLinearColor Page(.96f,.94f,.89f,.99f), Ink(.03f,.02f,.015f), Soft(.12f,.1f,.08f), Wood(.16f,.06f,.035f);
            const FLinearColor Tile(.9f,.86f,.78f), Gap(.84f,.81f,.75f);
            Panel(CX-560,CY-290,1120,580,Page);
            Panel(CX-560,CY-290,1120,58,Wood);
            Line("GUEST HALL OF FAME",CX-535,CY-275,26,White);
            Line(FString::Printf(TEXT("Photos  %d / %d"),Hall.Photos(),FHallOfFame::Count),CX+450,CY-273,22,Gold,true);
            Line(Hall.Summary(),CX-540,CY-220,17,Wood);
            for(int32 V=0;V<FHallOfFame::Count;++V)
            {
                const float Y=CY-188+V*61;
                const bool Have=Hall.Hung(V);
                const FTraveler& Who=FReception::Profile(FVips::Visitor(V));
                Panel(CX-540,Y,1080,55,Have?Tile:Gap);
                Panel(CX-540,Y,8,55,Have?FLinearColor::FromSRGBColor(FColor::FromHex(Who.Coat)):Soft);
                Line(Have?FString(Who.Name):FString(TEXT("Empty frame")),CX-520,Y+7,20,Have?Ink:Soft);
                Line(Have?FString(Who.Kind):FString(FVips::TierName(FVips::Card(V).Tier)),CX-520,Y+32,15,Soft);
                if(Have) Line(FString::Printf(TEXT("Day %02d"),Hall.Signed[V]),CX-235,Y+18,18,Wood);
                Line(Have?FString::Printf(TEXT("\"%s\""),FHallOfFame::SignOff(V)):FHallOfFame::Missing(V),CX-140,Y+18,Have?19:16,Have?Ink:Soft);
            }
            Line("Right mouse   /   Leave the hall of fame",CX,CY+258,17,Soft,true);
            return;
        }
        if(Job.Task==Chore::Finds && Job.NightLog)
        {
            // The night log: a card for each odd guest, with a hint on the blanks.
            const FNightDesk& Log=Site.NightLog();
            const float CX=Centre.X, CY=Centre.Y;
            const FLinearColor Page(.96f,.94f,.89f,.99f), Ink(.03f,.02f,.015f), Soft(.12f,.1f,.08f), Cover(.024f,.033f,.08f);
            const FLinearColor Tile(.9f,.86f,.78f), Gap(.84f,.81f,.75f);
            Panel(CX-560,CY-290,1120,580,Page);
            Panel(CX-560,CY-290,1120,58,Cover);
            Line("THE NIGHT LOG",CX-535,CY-275,26,White);
            Line(FString::Printf(TEXT("Entries  %d / %d"),Log.Entries(),FNightDesk::Count),CX+450,CY-273,22,Gold,true);
            Snug(Log.Tally(),CX-540,CY-221,16,420,Cover);
            Snug(FNightDesk::Line(Log.Last),CX-100,CY-221,16,640,Soft);
            for(int32 V=0;V<FNightDesk::Count;++V)
            {
                const float X=CX+(V%2?6:-540), Y=CY-194+(V/2)*73;
                const bool Have=Log.Logged(V);
                const FNightCaller& Who=FNightDesk::Caller(V);
                Panel(X,Y,534,67,Have?Tile:Gap);
                Panel(X,Y,6,67,Have?Gold:Soft);
                Line(Have?FString(Who.Name):FString(TEXT("Blank page")),X+18,Y+5,19,Have?Ink:Soft);
                if(!Have)
                {
                    Snug(Who.Hint,X+18,Y+34,15,504,Soft);
                    continue;
                }
                const FString When=Log.When(V);
                Line(When,X+522-Wide(When,14),Y+8,14,Cover);
                Snug(Who.Entry[0],X+18,Y+28,15,504,Ink);
                Snug(Who.Entry[1],X+18,Y+46,15,504,Ink);
            }
            Line("Right mouse   /   Close the log",CX,CY+260,17,Soft,true);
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
            // Purchases keep tonight's power, water and wages in the till, and an empty motel's next supplies too.
            // Supply orders may use the power and water money while no guest is staying.
            const bool SuppliesPage=!Shop.UpgradesPage && !Shop.StaffPage && !Shop.RoomsPage && !Shop.MachinesPage && !Shop.ThemesPage;
            const bool Suites=Shop.ThemesPage && Shop.SuitesPage;
            const bool Stars=Shop.RoomsPage && Shop.StarsPage;
            const int32 Cash=SuppliesPage?Site.Desk().Budget(ELedger::Supplies):Shop.StaffPage?Site.Desk().Spendable():Site.Desk().ProjectBudget();
            // Why those pages offer less than the till holds, in the space for the answer to a click.
            const FString Kept=Site.Desk().ReserveNote();
            const float CX=Centre.X, CY=Centre.Y;
            // Every pair of text and background here keeps a contrast of 4.5 to 1 or better (HudLayout.h).
            const FLinearColor Page=FPagePaint::Page(), Ink=FPagePaint::Ink(), Soft=FPagePaint::Soft(), Owns=FPagePaint::Owned();
            const FLinearColor Brand=FPagePaint::Brand(), RowTint=FPagePaint::Row(), Key=FPagePaint::Key(), Warn=FPagePaint::Warn();
            Panel(CX-540,CY-290,1080,580,Page);
            Panel(CX-540,CY-290,1080,58,Brand);
            Line("ROADSIDE SUPPLY CO.",CX-515,CY-275,26,White);
            // With no guest staying, supplies may use the power and water money, so say what the figure is for.
            const bool Reserve=SuppliesPage && Cash>Site.Desk().Spendable();
            // Under the header bar, at the right, clear of the page tabs.
            Line(Reserve?FString::Printf(TEXT("Supplies budget $%d"),Cash):FString::Printf(TEXT("You can spend $%d"),Cash),CX+430,CY-220,21,Brand,true);
            // Page tabs. The open page's tab joins the page below it.
            const int32 OpenTab=Shop.ThemesPage?5:Shop.MachinesPage?4:Shop.RoomsPage?3:Shop.StaffPage?2:Shop.UpgradesPage?1:0;
            static const TCHAR* TabNames[6]={TEXT("Supplies"),TEXT("Tools"),TEXT("Staff"),TEXT("Rooms"),TEXT("Machines"),TEXT("Themes")};
            const int32 TabIds[6]={FSupplier::SuppliesTab,FSupplier::UpgradesTab,FSupplier::StaffTab,FSupplier::RoomsTab,FSupplier::MachinesTab,FSupplier::ThemesTab};
            const double TabXs[6]={FSupplier::SuppliesTabX,FSupplier::UpgradesTabX,FSupplier::StaffTabX,FSupplier::RoomsTabX,FSupplier::MachinesTabX,FSupplier::ThemesTabX};
            for(int32 Tab=0;Tab<6;++Tab)
            {
                const bool Open=Tab==OpenTab;
                const bool Over=Hot==TabIds[Tab];
                const float TX=CX+TabXs[Tab];
                const float Half=FSupplier::TabHalfWidth;
                Panel(TX-Half,CY+FSupplier::TabY-22,2*Half,Open?51.f:44.f,Open?Page:Over?FPagePaint::TabOver():FPagePaint::Tab());
                Line(TabNames[Tab],TX,CY+FSupplier::TabY-11,18,Open?Brand:White,true);
            }
            if(Shop.ThemesPage)
            {
                // The button between the kits and the Suites sheet.
                const float SX=CX+FSupplier::RunnerTabX, SY=CY+FSupplier::RunnerTabY;
                Panel(SX-FSupplier::RunnerTabHalfWidth,SY-FSupplier::RunnerTabHalfHeight,2*FSupplier::RunnerTabHalfWidth,
                    2*FSupplier::RunnerTabHalfHeight,Hot==FSupplier::SuitesTab?Gold:Key);
                Line(Suites?TEXT("<   Decor kits"):TEXT("Themed suites   >"),SX,SY-9,17,Ink,true);
                // Pick a room along the top, then a decor kit for it from the rows below.
                const FReception& Desk=Site.Desk();
                const FRoomThemes& Decor=Site.RoomThemes();
                // Four room buttons, or six a little narrower once the wing is open.
                const int32 Offered=FMath::Clamp(Shop.ThemeRooms,FReception::FirstRooms,FReception::MaxRooms);
                const int32 Room=FMath::Clamp(Shop.ThemeRoom,0,Offered-1);
                const float PickW=FSupplier::PickHalf(Offered);
                Line("Restyle room",CX-515,CY+FSupplier::PickY-10,19,Soft);
                for(int32 I=0;I<Offered;++I)
                {
                    const float BX=CX+FSupplier::PickX(I,Offered);
                    const bool Picked=I==Room;
                    const bool Over=Hot==FSupplier::PickButton(I);
                    const int32 Wears=Decor.In(I);
                    Panel(BX-PickW,CY+FSupplier::PickY-FSupplier::PickHalfHeight,2*PickW,2*FSupplier::PickHalfHeight,
                        Picked?Brand:Over?Gold:Key);
                    Line(FString::Printf(TEXT("%d  %s"),101+I,Wears==RoomTheme::None?TEXT("Plain"):FRoomThemes::Kit(Wears).Short),
                        BX,CY+FSupplier::PickY-(Offered>4?8:9),Offered>4?15:17,Picked?White:Ink,true);
                }
                const bool Guest=Desk.Stays[Room].Visitor!=INDEX_NONE;
                if(Suites)
                {
                    // One row a suite. Its button builds it in the room picked above, or moves it there.
                    for(int32 I=0;I<Suite::Count;++I)
                    {
                        const FSuitePlan& Plan=FSuites::Plan(I);
                        const float Y=CY+FSupplier::SuiteTop+I*FSupplier::SuiteStep;
                        const ESuiteSale Sale=Decor.CheckSuite(Room,I,Desk);
                        const bool Here=Sale==ESuiteSale::Here, Can=Sale==ESuiteSale::Done, Asked=Can && Shop.SuiteAsked==I;
                        const bool Over=Hot==FSupplier::FirstSuite+I;
                        Panel(CX-520,Y-38,1040,76,RowTint);
                        Panel(CX-520,Y-38,8,76,FLinearColor::FromSRGBColor(FColor::FromHex(Plan.Accent)));
                        Line(FString::Printf(TEXT("%s   /   %s"),Plan.Name,Plan.Fans),CX-495,Y-33,20,Ink);
                        Line(Plan.Pitch,CX-495,Y-6,16,Soft);
                        Line(FString::Printf(TEXT("Every guest pays up to $%d more for the room. Fans add a $%d tip."),Plan.Extra,Plan.Tip),CX-495,Y+15,16,Brand);
                        Line(FString::Printf(TEXT("$%d"),Decor.SuiteCost(I)),CX+250,Y-24,23,Here?Soft:Ink,true);
                        Line(Decor.SuiteTag(Room,I,Desk),CX+250,Y+7,14,Can||Here?Soft:Warn,true);
                        Panel(CX+FSupplier::BuyX-90,Y-26,180,52,Here?Owns:Can?(Over||Asked?Gold:Brand):Key);
                        Line(Here?FString::Printf(TEXT("In Room %d"),101+Room):Asked?FString::Printf(TEXT("Pay $%d?"),Decor.SuiteCost(I)):
                            FString(Decor.Built(I)?TEXT("Move here"):TEXT("Build")),CX+FSupplier::BuyX,Y-12,22,Here?Brand:Can?(Over||Asked?Ink:White):Soft,true);
                    }
                    if(!Shop.Note.IsEmpty())
                        Snug(Shop.Note,CX-515,CY+122,18,1030,Shop.Note.StartsWith(TEXT("Paid"))||Shop.SuiteAsked!=INDEX_NONE?Brand:Warn);
                    else if(!Kept.IsEmpty()) Snug(Kept,CX-515,CY+122,17,1030,Soft);
                    Line(FSuites::Terms(),CX-515,CY+168,17,Soft);
                    Line(FSuites::MoreTerms(),CX-515,CY+190,17,Soft);
                    Line("Now and then a suite plays up. Press E on it, or its fans keep their tip.",CX-515,CY+212,17,Soft);
                }
                else for(int32 I=0;I<FRoomThemes::Count;++I)
                {
                    const FThemeKit& Kit=FRoomThemes::Kit(I);
                    const float Y=CY+FSupplier::ThemeTop+I*FSupplier::ThemeStep;
                    const bool Up=Decor.In(Room)==I;
                    const bool Can=!Up && !Guest && Decor.SuiteIn(Room)==Suite::None && Kit.Price<=Cash;
                    const bool Over=Hot==FSupplier::FirstTheme+I;
                    Panel(CX-520,Y-32,1040,64,RowTint);
                    Panel(CX-520,Y-32,8,64,FLinearColor::FromSRGBColor(FColor::FromHex(Kit.Accent)));
                    Line(FString::Printf(TEXT("%s   /   %s"),Kit.Name,Kit.Fans),CX-495,Y-27,20,Ink);
                    Line(Kit.Pitch,CX-495,Y+2,17,Brand);
                    Line(FString::Printf(TEXT("$%d"),Kit.Price),CX+250,Y-13,23,Up?Soft:Ink,true);
                    Panel(CX+FSupplier::BuyX-90,Y-26,180,52,Up?Owns:Can?(Over?Gold:Brand):Key);
                    Line(Up?FString::Printf(TEXT("In Room %d"),101+Room):FString(TEXT("Decorate")),CX+FSupplier::BuyX,Y-12,22,Up?Brand:FPagePaint::ButtonText(Can,Over),true);
                }
                if(!Suites)
                {
                    if(!Shop.Note.IsEmpty())
                        Snug(Shop.Note,CX-515,CY+158,18,1030,Shop.Note.StartsWith(TEXT("Paid"))?Brand:Warn);
                    else if(Decor.SuiteIn(Room)!=Suite::None)
                        Line(FString::Printf(TEXT("Room %d is the %s. A kit would have to go somewhere else."),101+Room,FRoomThemes::Kit(Decor.In(Room)).Name),CX-515,CY+158,18,Soft);
                    else if(Guest)
                        Line(FString::Printf(TEXT("Room %d has a guest. Redecorate after they check out."),101+Room),CX-515,CY+158,18,Soft);
                    else if(!Kept.IsEmpty()) Snug(Kept,CX-515,CY+158,17,1030,Soft);
                    Line("One theme per room; a new one replaces the old. Fans tip, and forgive office noise or a missed call.",CX-515,CY+190,17,Soft);
                }
                Line("Right mouse   /   Leave computer",CX,CY+258,17,Soft,true);
                const FVector2D Point=Centre+Job.Cursor;
                Ring(Job.Cursor,8,Ink);
                Ring(Job.Cursor,6,White);
                Panel(Point.X-2,Point.Y-2,4,4,Ink);
                return;
            }
            if(Shop.RoomsPage)
            {
                const FReception& Desk=Site.Desk();
                // The button between refurbishing and the Gold stars sheet.
                const float SX=CX+FSupplier::RunnerTabX, SY=CY+FSupplier::RunnerTabY;
                Panel(SX-FSupplier::RunnerTabHalfWidth,SY-FSupplier::RunnerTabHalfHeight,2*FSupplier::RunnerTabHalfWidth,
                    2*FSupplier::RunnerTabHalfHeight,Hot==FSupplier::StarsTab?Gold:Key);
                Line(Stars?TEXT("<   Refurbish"):TEXT("Gold stars   >"),SX,SY-9,17,Ink,true);
                Snug(Stars?TEXT("Finish every room   /   One gold star each, by the door"):TEXT("Refurbish a room once   /   Higher rate, and quiet guests sleep well"),
                    CX-515,CY-218,18,550,Soft);
                if(Stars)
                {
                    // One row a room, the wing's two included. Every star costs more than the one before.
                    const FGoldStars& Book=Site.GoldBook();
                    for(int32 I=0;I<FReception::MaxRooms;++I)
                    {
                        const float Y=CY+FSupplier::StarTop+I*FSupplier::StarStep;
                        const EGoldSale Sale=Book.Check(I,Desk);
                        const bool Here=Sale==EGoldSale::Here, Can=Sale==EGoldSale::Done, Asked=Can && Shop.StarAsked==I;
                        const bool Over=Hot==FSupplier::FirstStar+I;
                        Panel(CX-520,Y-26,1040,52,RowTint);
                        Panel(CX-520,Y-26,8,52,Gold);
                        Line(FString::Printf(TEXT("Room %d"),101+I),CX-495,Y-22,20,Ink);
                        Line(FGoldStars::Extra(I),CX-495,Y+3,16,Brand);
                        if(!Here) Line(FString::Printf(TEXT("$%d"),Book.Price()),CX+250,Y-23,21,Ink,true);
                        Line(Book.Tag(I,Desk),CX+250,Here?Y-8.f:Y+4.f,14,Can||Here?Soft:Warn,true);
                        Panel(CX+FSupplier::BuyX-90,Y-FSupplier::StarHalf,180,2*FSupplier::StarHalf,Here?Owns:Can?(Over||Asked?Gold:Brand):Key);
                        Line(Here?FString(TEXT("Gold star")):Asked?FString::Printf(TEXT("Pay $%d?"),Book.Price()):FString(TEXT("Give a star")),
                            CX+FSupplier::BuyX,Y-11,20,Here?Brand:Can?(Over||Asked?Ink:White):Soft,true);
                    }
                    if(!Shop.Note.IsEmpty())
                        Snug(Shop.Note,CX-515,CY+150,18,1030,Shop.Note.StartsWith(TEXT("Paid"))||Shop.StarAsked!=INDEX_NONE?Brand:Warn);
                    Line(FString::Printf(TEXT("Each star costs $%d more than the last, whichever room it is for. It stays through any new kit or suite."),FGoldStars::PriceStep),CX-515,CY+182,17,Soft);
                    Line("It adds nothing to the rate. Guests in the room forgive a call nobody answered.",CX-515,CY+204,17,Soft);
                    Line("All six are on the road to five stars. Tab shows the rest.",CX-515,CY+226,17,Soft);
                }
                else for(int32 I=0;I<FReception::FirstRooms;++I)
                {
                    const float Y=CY+FSupplier::RoomTop+I*FSupplier::RoomStep;
                    const bool Done=Desk.IsRefurbished(I);
                    const bool Afford=FReception::RefurbPrice<=Cash;
                    const bool Over=Hot==FSupplier::FirstRoom+I;
                    Panel(CX-520,Y-36,1040,72,RowTint);
                    Panel(CX-520,Y-36,8,72,FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("3A2E5C"))));
                    Line(FString::Printf(TEXT("Room %d   /   %s"),101+I,I<2?TEXT("near the office"):TEXT("quiet end")),CX-495,Y-30,21,Ink);
                    Line(FString::Printf(TEXT("$%d a night  ->  $%d%s"),FMath::Max(Desk.Prices[I],Desk.Floor()),FMath::Max(Desk.Prices[I],Desk.Floor())+FReception::RefurbBonus,
                        I<2?TEXT("   /   Blackout curtains keep out the office noise"):TEXT("   /   New headboard, curtains and plaque")),CX-495,Y+2,17,Brand);
                    Line(FString::Printf(TEXT("$%d"),FReception::RefurbPrice),CX+250,Y-13,23,Done?Soft:Ink,true);
                    Panel(CX+FSupplier::BuyX-90,Y-26,180,52,Done?Owns:Afford?(Over?Gold:Brand):Key);
                    Line(Done?TEXT("Deluxe"):TEXT("Refurbish"),CX+FSupplier::BuyX,Y-12,22,Done?Brand:FPagePaint::ButtonText(Afford,Over),true);
                }
                if(!Stars && !Shop.Note.IsEmpty())
                    Snug(Shop.Note,CX-515,CY+150,18,1030,Shop.Note.StartsWith(TEXT("Paid"))?Brand:Warn);
                else if(!Stars && !Kept.IsEmpty()) Snug(Kept,CX-515,CY+150,17,1030,Soft);
                if(!Stars) Line("Guests already staying keep the rate they checked in at.",CX-515,CY+190,17,Soft);
                // Said only once the wing is open, when the owner might look for its rooms here.
                if(!Stars && Desk.Wing) Line("Rooms 105 and 106 can't be refurbished yet. They can take a theme.",CX-515,CY+213,17,Soft);
                Line("Right mouse   /   Leave computer",CX,CY+258,17,Soft,true);
                const FVector2D Point=Centre+Job.Cursor;
                Ring(Job.Cursor,8,Ink);
                Ring(Job.Cursor,6,White);
                Panel(Point.X-2,Point.Y-2,4,4,Ink);
                return;
            }
            if(Shop.MachinesPage)
            {
                const FVending& V=Site.Machines();
                Line("Machines in the drinks corner past Room 104   /   Guests use them overnight",CX-515,CY-218,18,Soft);
                for(int32 I=0;I<FVending::Count;++I)
                {
                    const float Y=CY+FSupplier::UpgradeTop+I*FSupplier::UpgradeStep;
                    const bool Owned=V.Has(I);
                    // Once owned, the drinks machine's button orders a case of cans and snacks for it.
                    const bool Order=Owned && I==Machine::Vending;
                    const bool Afford=(Order?FVending::CasePrice:FVending::Price(I))<=Cash;
                    const bool Over=Hot==FSupplier::FirstMachine+I;
                    Panel(CX-520,Y-44,1040,88,RowTint);
                    Panel(CX-520,Y-44,8,88,FLinearColor::FromSRGBColor(FColor::FromHex(FVending::Accent(I))));
                    Line(FVending::Title(I),CX-495,Y-37,22,Ink);
                    Line(FVending::Pitch(I),CX-495,Y-7,17,Soft);
                    Line(FVending::Effect(I),CX-495,Y+16,17,Brand);
                    if(Order)
                    {
                        Line(FString::Printf(TEXT("%d of %d inside"),V.Stock,FVending::Capacity),CX+250,Y-21,20,V.Stock?Ink:Warn,true);
                        const int32 Coming=Site.BoxesOf(FVending::BoxItem);
                        Line(Coming?FString::Printf(TEXT("%d %s ordered"),Coming,Coming==1?TEXT("case"):TEXT("cases")):
                            FString::Printf(TEXT("Case of %d for $%d"),FVending::CaseUnits,FVending::CasePrice),CX+250,Y+8,14,Soft,true);
                    }
                    else Line(FString::Printf(TEXT("$%d"),FVending::Price(I)),CX+250,Y-13,23,Owned?Soft:Ink,true);
                    Panel(CX+FSupplier::BuyX-90,Y-28,180,56,Owned&&!Order?Owns:Afford?(Over?Gold:Brand):Key);
                    Line(Order?TEXT("Order a case"):Owned?TEXT("Owned"):TEXT("Buy"),CX+FSupplier::BuyX,Y-13,Order?20:23,
                        Owned&&!Order?Brand:FPagePaint::ButtonText(Afford,Over),true);
                }
                // The price row: what each item costs guests, and what that price would sell tonight.
                const float Y=CY+FSupplier::UpgradeTop+2*FSupplier::UpgradeStep;
                const bool On=V.Has(Machine::Vending);
                Panel(CX-520,Y-44,1040,88,RowTint);
                Panel(CX-520,Y-44,8,88,Gold);
                Line("Vending price",CX-495,Y-37,22,Ink);
                Line("Each guest has a most they will pay. Above it they buy nothing.",CX-495,Y-7,17,Soft);
                const int32 Want=FVending::Demand(Site.Desk(),V.ItemPrice);
                // With the neon lit, say whether tonight's drivers are in that count or priced out.
                const bool Passing=FVending::Drivers(Site.Desk())>0, Stopping=Passing && V.ItemPrice<=FSiteWorks::DriverMost;
                Line(Site.Desk().Staying()?FString::Printf(TEXT("At $%d the guests in now%s would buy %d %s. %s"),
                        V.ItemPrice,Stopping?TEXT(" and tonight's drivers"):TEXT(""),Want,Want==1?TEXT("item"):TEXT("items"),
                        Passing && !Stopping?TEXT("Drivers pay up to $3."):TEXT("Each costs you $1.")):
                    FString::Printf(TEXT("Guests buy at $%d an item. Each costs you $1."),V.ItemPrice),CX-495,Y+16,17,Brand);
                for(int32 Side=0;Side<2;++Side)
                {
                    const float BX=CX+FSupplier::BuyX+(Side?1:-1)*FSupplier::PriceStep;
                    const bool Over=Hot==(Side?FSupplier::PriceUp:FSupplier::PriceDown);
                    Panel(BX-22,Y-22,44,44,On&&Over?Brand:Key);
                    Line(Side?TEXT("+"):TEXT("-"),BX,Y-17,26,On&&Over?White:On?Ink:Soft,true);
                }
                Line(FString::Printf(TEXT("$%d"),V.ItemPrice),CX+FSupplier::BuyX,Y-16,26,On?Ink:Soft,true);
                if(!Shop.Note.IsEmpty())
                    Snug(Shop.Note,CX-515,CY+150,18,1030,Shop.Note.StartsWith(TEXT("Paid"))||Shop.Note.StartsWith(TEXT("Price set"))?Brand:Warn);
                else if(!Kept.IsEmpty()) Snug(Kept,CX-515,CY+150,17,1030,Soft);
                // What happened at the machines last night, with the reason behind any lost sale.
                const FNightSales& L=V.Last;
                FString Night=TEXT("Takings go in the till overnight and show on the day summary.");
                if(L.Night)
                {
                    Night=FString::Printf(TEXT("Night %d: %d sold and %d %s of ice, $%d in all."),L.Night,L.Items,L.IceBags,
                        L.IceBags==1?TEXT("bag"):TEXT("bags"),L.Takings);
                    // The neon sign's night drivers get their own sentence, and it comes first.
                    if(L.DroveOn) Night+=FString::Printf(TEXT(" Drivers drove on: over $%d."),FSiteWorks::DriverMost);
                    else if(L.Drivers) Night+=FString::Printf(TEXT(" Drivers bought %d of the cans."),L.DriverItems);
                    if(L.Passed && L.PassedGuest>=0)
                        Night+=FString::Printf(TEXT(" %s%s found the price too high."),FReception::Profile(L.PassedGuest).Name,
                            L.Passed>1?*FString::Printf(TEXT(" and %d more"),L.Passed-1):TEXT(""));
                    else if(L.Missed)
                        Night+=FString::Printf(TEXT(" %d more wanted after it ran out."),L.Missed);
                }
                Line(Night,CX-515,CY+190,17,Soft);
                Line("Right mouse   /   Leave computer",CX,CY+258,17,Soft,true);
                const FVector2D Point=Centre+Job.Cursor;
                Ring(Job.Cursor,8,Ink);
                Ring(Job.Cursor,6,White);
                Panel(Point.X-2,Point.Y-2,4,4,Ink);
                return;
            }
            // The button between the Staff page's three sheets, drawn before any of them.
            if(Shop.StaffPage)
            {
                const float BX=CX+FSupplier::RunnerTabX, BY=CY+FSupplier::RunnerTabY;
                const bool Over=Hot==FSupplier::RunnerTab;
                Panel(BX-FSupplier::RunnerTabHalfWidth,BY-FSupplier::RunnerTabHalfHeight,2*FSupplier::RunnerTabHalfWidth,
                    2*FSupplier::RunnerTabHalfHeight,Over?Gold:Key);
                Line(Shop.AuditorPage?TEXT("<   Rest of the crew"):Shop.RunnerPage?TEXT("Night auditor   >"):TEXT("Stock runner   >"),BX,BY-9,17,Ink,true);
            }
            if(Shop.StaffPage && Shop.AuditorPage)
            {
                const FNightDesk& Log=Site.NightLog();
                const FReception& Desk=Site.Desk();
                Line("Hire help   /   Wages are paid when you end each night",CX-515,CY-218,18,Soft);
                const FLinearColor Coat=FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("3D4A66")));
                const bool Hired=Desk.Employs(Crew::Auditor), Offered=Site.CanHireAuditor();
                const int32 Wage=FNightDesk::Wage, Back=Hired?0:Desk.AuditorBackPay;
                const bool Afford=Hired || (Offered && Back+(((Desk.Worked>>Crew::Auditor)&1)?0:Wage)<=Cash);
                {
                    const float Y=CY+FSupplier::UpgradeTop;
                    const bool Over=Hot==FSupplier::AuditorButton;
                    Panel(CX-520,Y-44,1040,88,RowTint);
                    Panel(CX-520,Y-44,8,88,Coat);
                    Line("Night auditor",CX-495,Y-37,22,Ink);
                    Snug(FString::Printf(TEXT("Lets a 3 AM guest into a clean spare room for $%d, and writes them in the log."),FNightDesk::NightRate),CX-495,Y-7,17,600,Soft);
                    Snug(TEXT("Has a feeling the morning before. Now and then takes half for a good story."),CX-495,Y+16,17,600,Brand);
                    Line(FString::Printf(TEXT("$%d a night"),Wage),CX+215,Y-21,23,Ink,true);
                    Line(Back?*FString::Printf(TEXT("Plus $%d back pay to return"),Back):TEXT("Paid for any day you hire, even late"),CX+215,Y+10,14,Back?Warn:Soft,true);
                    Panel(CX+FSupplier::BuyX-90,Y-28,180,56,Hired?(Over?Gold:Owns):Afford?(Over?Gold:Brand):Key);
                    Line(Hired?TEXT("Let go"):TEXT("Hire"),CX+FSupplier::BuyX,Y-13,23,Hired&&!Over?Brand:FPagePaint::ButtonText(Afford,Over),true);
                }
                {
                    // Whether the clerk keeps the last clean room back, and what that costs.
                    const float Y=CY+FSupplier::UpgradeTop+FSupplier::UpgradeStep;
                    const bool Over=Hot==FSupplier::AuditorHold;
                    Panel(CX-520,Y-44,1040,88,RowTint);
                    Panel(CX-520,Y-44,8,88,Log.Hold?Coat:Key);
                    Line(FString::Printf(TEXT("Keep a room for 3 AM   /   %s"),Log.Hold?TEXT("On"):TEXT("Off")),CX-495,Y-37,22,Ink);
                    Snug(TEXT("On a night with a feeling, your clerk won't give a walk-in the last clean room."),CX-495,Y-7,17,800,Soft);
                    Snug(TEXT("It can mean one evening guest fewer. It stops once the log is full, and you can still sell the room."),CX-495,Y+16,17,800,Brand);
                    Panel(CX+FSupplier::BuyX-90,Y-28,180,56,Over?Gold:Log.Hold?Owns:Brand);
                    Line(Log.Hold?TEXT("Switch off"):TEXT("Switch on"),CX+FSupplier::BuyX,Y-13,23,Log.Hold&&!Over?Brand:FPagePaint::ButtonText(true,Over),true);
                }
                const float StatusY=CY+FSupplier::UpgradeTop+FSupplier::UpgradeStep+56;
                Panel(CX-520,StatusY,1040,122,RowTint);
                Line("AUDITOR",CX-495,StatusY+10,14,Soft);
                Line(Site.AuditorStatus(),CX-360,StatusY+7,19,Ink);
                if(Hired) Line("Comes in once you've gone to bed. Goes home if the till can't pay them at night.",CX-360,StatusY+31,16,Soft);
                Line("LOG",CX-495,StatusY+68,14,Soft);
                Line(Log.Tally(),CX-360,StatusY+65,19,Ink);
                Line("Read it on the front desk, on your side.",CX-360,StatusY+89,16,Soft);
                if(!Shop.Note.IsEmpty())
                    Snug(Shop.Note,CX-515,CY+150,18,1030,Shop.Note.StartsWith(TEXT("Not enough"))?Warn:Brand);
                Line("A room someone has booked, or a regular or VIP is due to need, is never given away.",CX-515,CY+190,17,Soft);
                Line("Right mouse   /   Leave computer",CX,CY+258,17,Soft,true);
                const FVector2D Point=Centre+Job.Cursor;
                Ring(Job.Cursor,8,Ink);
                Ring(Job.Cursor,6,White);
                Panel(Point.X-2,Point.Y-2,4,4,Ink);
                return;
            }
            if(Shop.StaffPage && Shop.RunnerPage)
            {
                const FStockRunner& Runner=Site.StockRunner();
                const FReception& Desk=Site.Desk();
                Line("Hire help   /   Wages are paid when you end each night",CX-515,CY-218,18,Soft);
                const FLinearColor Vest=FLinearColor::FromSRGBColor(FColor::FromHex(TEXT("E3C52B")));
                const bool Hired=Runner.Hired(), Offered=Site.CanHireRunner();
                const int32 Wage=FStockRunner::Wage, Back=Hired?0:Desk.RunnerBackPay;
                const bool Afford=Hired || (Offered && Back+(((Desk.Worked>>Crew::Runner)&1)?0:Wage)<=Cash);
                {
                    const float Y=CY+FSupplier::UpgradeTop;
                    const bool Over=Hot==FSupplier::RunnerButton;
                    Panel(CX-520,Y-44,1040,88,RowTint);
                    Panel(CX-520,Y-44,8,88,Vest);
                    Line("Stock runner",CX-495,Y-37,22,Ink);
                    Line("Brings boxes in, fills the supply shelf and loads the drinks machine.",CX-495,Y-7,17,Soft);
                    Line("Jogs everywhere. Prone to the odd victory lap.",CX-495,Y+16,17,Brand);
                    Line(FString::Printf(TEXT("$%d a night"),Wage),CX+215,Y-21,23,Ink,true);
                    Line(Back?*FString::Printf(TEXT("Plus $%d back pay to return"),Back):TEXT("Paid for any day you hire, even late"),CX+215,Y+10,14,Back?Warn:Soft,true);
                    Panel(CX+FSupplier::BuyX-90,Y-28,180,56,Hired?(Over?Gold:Owns):Afford?(Over?Gold:Brand):Key);
                    Line(Hired?TEXT("Let go"):TEXT("Hire"),CX+FSupplier::BuyX,Y-13,23,Hired&&!Over?Brand:FPagePaint::ButtonText(Afford,Over),true);
                }
                {
                    // The rule the runner orders by, and its switch.
                    const float Y=CY+FSupplier::UpgradeTop+FSupplier::UpgradeStep;
                    const bool Over=Hot==FSupplier::RunnerOrders;
                    Panel(CX-520,Y-44,1040,88,RowTint);
                    Panel(CX-520,Y-44,8,88,Runner.Orders?Vest:Key);
                    Line(FString::Printf(TEXT("Automatic orders   /   %s"),Runner.Orders?TEXT("On"):TEXT("Off")),CX-495,Y-37,22,Ink);
                    Line(FString::Printf(TEXT("One case when a supply is down to %d units, counting the shelf, carton and every box."),FStockRunner::OrderAt),CX-495,Y-7,17,Soft);
                    Line(FString::Printf(TEXT("Cans when a case fits and $%d is left over. Never uses money kept for the night."),
                        FStockRunner::KeptForSupplies),CX-495,Y+16,17,Brand);
                    Panel(CX+FSupplier::BuyX-90,Y-28,180,56,Over?Gold:Runner.Orders?Owns:Brand);
                    Line(Runner.Orders?TEXT("Switch off"):TEXT("Switch on"),CX+FSupplier::BuyX,Y-13,23,Runner.Orders&&!Over?Brand:FPagePaint::ButtonText(true,Over),true);
                }
                const float StatusY=CY+FSupplier::UpgradeTop+FSupplier::UpgradeStep+56;
                Panel(CX-520,StatusY,1040,122,RowTint);
                Line("RUNNER",CX-495,StatusY+10,14,Soft);
                Line(Site.RunnerStatus(),CX-360,StatusY+7,19,Runner.NeedsOwner()?Warn:Ink);
                if(Hired)
                    Line(FString::Printf(TEXT("Boxes put away since first hired   %d.   Goes home if the till can't pay them at night."),Runner.Moved),CX-360,StatusY+31,16,Soft);
                else if(!Offered)
                    Line(FString::Printf(TEXT("Opens once a %s is on staff."),FStockRunner::AfterText()),CX-360,StatusY+31,16,Soft);
                // What the rule is looking at right now.
                Line("IN STOCK",CX-495,StatusY+68,14,Soft);
                FString Have;
                for(int32 I=0;I<FSupplier::Products;++I)
                    Have+=FString::Printf(TEXT("%s %d      "),FStockRunner::Short(I),Stock.Rack[I]+Stock.Cases[I]+Site.BoxesOf(I)*FSupplyStock::Limit);
                if(Site.Machines().Has(Machine::Vending))
                    Have+=FString::Printf(TEXT("Cans %d of %d"),Site.Machines().Stock,FVending::Capacity);
                Line(Have,CX-360,StatusY+65,19,Ink);
                Line("Supplies count the shelf, the carton and four for every box waiting or on the way.",CX-360,StatusY+89,16,Soft);
                if(!Shop.Note.IsEmpty())
                    Line(Shop.Note,CX-515,CY+150,18,Shop.Note.StartsWith(TEXT("Not enough"))?Warn:Brand);
                Line("The runner never takes a box you're carrying and never touches your bag.",CX-515,CY+190,17,Soft);
                Line("Right mouse   /   Leave computer",CX,CY+258,17,Soft,true);
                const FVector2D Point=Centre+Job.Cursor;
                Ring(Job.Cursor,8,Ink);
                Ring(Job.Cursor,6,White);
                Panel(Point.X-2,Point.Y-2,4,4,Ink);
                return;
            }
            if(Shop.StaffPage)
            {
                const FHousekeeper& K=Site.Keeper();
                const FReception& Desk=Site.Desk();
                Line("Hire help   /   Wages are paid when you end each night",CX-515,CY-218,18,Soft);
                // One row per job on the staff ladder up to the handyman, in the order they open up (the stock runner has
                // their own sheet): what they do, what they cost
                // and, on the last line, what they are doing now or what opens the job.
                struct FStaffRow
                {
                    const TCHAR* Title;
                    const TCHAR* Accent;
                    FString Does;
                    FString Detail;
                    FString Now;
                    bool Hired;
                    bool Open;
                    bool Alert;
                };
                const int32 Seconds=FMath::Max(1,FMath::RoundToInt(Site.StaffChoreSeconds));
                const bool Empty=K.State==EStaffState::Blocked;
                const FStaffRow Rows[]={
                    {TEXT("Housekeeper"),TEXT("1F6E73"),TEXT("Turns over dirty rooms one at a time with stock from the lobby shelf."),
                        FString::Printf(TEXT("About %d %s a chore, then inspects and marks the room ready."),Seconds,Seconds==1?TEXT("second"):TEXT("seconds")),
                        Empty?Site.StaffStatus()+TEXT("  /  Order more, then stock the box on the lobby shelf"):
                            K.Hired()?FString::Printf(TEXT("%s  /  %d %s ready so far"),*Site.StaffStatus(),K.Turned,K.Turned==1?TEXT("room"):TEXT("rooms")):
                            Site.CanHire()?Site.StaffStatus():FString(TEXT("Turn over one room yourself first, so you know the job you're handing over.")),
                        K.Hired(),Site.CanHire(),Empty},
                    {TEXT("Front desk clerk"),TEXT("8E2F3A"),TEXT("Collects bills, checks guests in at what they hope to pay and books wake-up calls."),
                        FString::Printf(TEXT("Never costs you a star. Their guests don't mind paying $%d over. Naps on the odd slow day."),FDeskClerk::Charm),
                        Site.CanHireClerk()?Site.ClerkStatus():FString(TEXT("Opens once a housekeeper is on staff.")),
                        Site.DeskClerk().Hired(),Site.CanHireClerk(),Site.DeskClerk().NeedsDecision()},
                    {TEXT("Handyman"),TEXT("D9772B"),TEXT("Walks to anything that breaks and mends it: taps, machines and the sign."),
                        FString::Printf(TEXT("Buys parts ($%d to $%d) from your spare cash. Now and then leaves a thing \"improved\"."),
                            FRepairs::Parts(Fault::Tap),FRepairs::Parts(Fault::IceMachine)),
                        Site.Fixer().Hired()?FString::Printf(TEXT("%s  /  %d mended so far"),*Site.HandymanStatus(),Site.Fixer().Mends):
                            Site.CanHireHandyman()?Site.HandymanStatus():FString(TEXT("Opens once a front desk clerk is on staff.")),
                        Site.Fixer().Hired(),Site.CanHireHandyman(),Site.Fixer().NeedsOwner()},
                };
                static_assert(UE_ARRAY_COUNT(Rows)==Crew::Handyman+1,"Give every job up to the handyman a row");
                for(int32 Rung=0;Rung<=Crew::Handyman;++Rung)
                {
                    const FStaffRow& Who=Rows[Rung];
                    const int32 Wage=FReception::WageOf(Rung);
                    // Hiring is possible when today's wage fits in what can be spent, or their day is already
                    // paid for. Someone who went home short is owed their back pay first.
                    const int32 Back=Desk.BackPayOf(Rung);
                    const bool Afford=Who.Hired || (Who.Open && Back+(((Desk.Worked>>Rung)&1)?0:Wage)<=Cash);
                    const bool Over=Hot==FSupplier::StaffButtonOf(Rung);
                    const float Y=CY+FSupplier::StaffRowY(Rung);
                    Panel(CX-520,Y-40,1040,80,RowTint);
                    Panel(CX-520,Y-40,8,80,FLinearColor::FromSRGBColor(FColor::FromHex(Who.Accent)));
                    Line(Who.Title,CX-495,Y-37,20,Ink);
                    Line(Who.Does,CX-495,Y-15,15,Soft);
                    Line(Who.Detail,CX-495,Y+2,15,Brand);
                    Line(Who.Now,CX-495,Y+20,16,Who.Alert?Warn:Ink);
                    Line(FString::Printf(TEXT("$%d a night"),Wage),CX+215,Y-21,22,Ink,true);
                    Line(Back?FString::Printf(TEXT("Plus $%d back pay to return"),Back):FString(TEXT("Paid for any day you hire, even late")),CX+215,Y+8,14,Back?Warn:Soft,true);
                    Panel(CX+FSupplier::BuyX-90,Y-26,180,52,Who.Hired?(Over?Gold:Owns):Afford?(Over?Gold:Brand):Key);
                    Line(Who.Hired?TEXT("Let go"):TEXT("Hire"),CX+FSupplier::BuyX,Y-12,22,Who.Hired&&!Over?Brand:FPagePaint::ButtonText(Afford,Over),true);
                }
                if(!Shop.Note.IsEmpty())
                    Line(Shop.Note,CX-515,CY+150,18,Shop.Note.StartsWith(TEXT("Not enough"))?Warn:Brand);
                Line("The housekeeper uses the shelf and its carton. Your own bag is never touched.",CX-515,CY+180,16,Soft);
                Line("Anyone but the housekeeper goes home if the till can't pay them at night, and is owed the rest.",CX-515,CY+203,16,Soft);
                Line("Right mouse   /   Leave computer",CX,CY+258,17,Soft,true);
                const FVector2D Point=Centre+Job.Cursor;
                Ring(Job.Cursor,8,Ink);
                Ring(Job.Cursor,6,White);
                Panel(Point.X-2,Point.Y-2,4,4,Ink);
                return;
            }
            if(Shop.UpgradesPage)
            {
                Line("Tools and services   /   Bought once, they work right away",CX-515,CY-218,18,Soft);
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
                    Panel(CX+FSupplier::BuyX-90,Y-28,180,56,Owned?Owns:Afford?(Over?Gold:Brand):Key);
                    Line(Owned?TEXT("Owned"):TEXT("Buy"),CX+FSupplier::BuyX,Y-13,23,Owned?Brand:FPagePaint::ButtonText(Afford,Over),true);
                }
                if(!Shop.Note.IsEmpty())
                    Snug(Shop.Note,CX-515,CY+150,18,1030,Shop.Note.StartsWith(TEXT("Paid"))?Brand:Warn);
                else if(!Kept.IsEmpty()) Snug(Kept,CX-515,CY+150,17,1030,Soft);
                Line("Your tools stay with the motel and are kept in your save.",CX-515,CY+190,17,Soft);
                Line("Right mouse   /   Leave computer",CX,CY+258,17,Soft,true);
                const FVector2D Point=Centre+Job.Cursor;
                Ring(Job.Cursor,8,Ink);
                Ring(Job.Cursor,6,White);
                Panel(Point.X-2,Point.Y-2,4,4,Ink);
                return;
            }
            const bool Express=Tools.Has(Upgrade::Express);
            Line(Express?TEXT("Wholesale supplies   /   Free express delivery in about 20 seconds"):
                TEXT("Wholesale supplies   /   Free delivery in about a minute"),CX-515,CY-218,18,Soft);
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
                CX+FSupplier::OrderX,CY+FSupplier::OrderY-14,23,FPagePaint::ButtonText(CanBuy,Hot==6),true);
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
        const bool Cooking=Job.Task==Chore::Breakfast;
        Line(Supplies || Cooking?Job.Title:FString::Printf(TEXT("%d   /   %s"),Job.Room+101,*Job.Title),45,32,20,Cream);
        Line(Job.Meter,45,58,18,Mint);
        Panel(45,84,241,5,FLinearColor(.12f,.23f,.23f,1.f));
        Panel(45,84,241*Job.Fraction,5,Mint);
        Panel(W-221,23,195,42,Navy);
        Line("Right mouse   Back",W-123,33,19,White,true);
        Panel(W*.5f-387,H-71,774,48,Navy);
        Line(Job.Hint,W*.5f,H-59,22,White,true);
        if(const FBreakfastWork& Pan=Site.BreakfastWork(); Cooking && Pan.Batter && !Pan.Out)
        {
            // How done the waffle is: pale, golden, burnt, and a mark that runs along them.
            const float BarL=W*.5f-160, BarY=H-101, Scale=320/FBreakfastWork::Coal();
            const float Gold0=FBreakfastWork::Golden()*Scale, Burnt0=FBreakfastWork::Burnt()*Scale;
            Panel(BarL-14,BarY-31,348,53,Navy);
            Line(Pan.Look(),W*.5f,BarY-26,18,Pan.Kind()==Fed::Golden?Gold:Cream,true);
            Panel(BarL,BarY,Gold0,10,FLinearColor(.74f,.62f,.36f,1.f));
            Panel(BarL+Gold0,BarY,Burnt0-Gold0,10,Gold);
            Panel(BarL+Burnt0,BarY,320-Burnt0,10,FLinearColor(.06f,.03f,.02f,1.f));
            Panel(BarL+Pan.Cook*Scale-2,BarY-4,4,18,White);
        }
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
    // A blown lamp bulb adds a row to the room's checklist (Bulbs.h).
    const bool DarkLamp=Working && Site.LampBulbs().Dark(Inside);
    const float Extra=DarkLamp?27.f:0.f;
    const float Height=Working?235.f+Extra:139.f;
    Panel(Left,27,408,Height,Navy);
    Panel(Left,27,5,Height,Site.Done()?Mint:Gold);
    FString Title=FString::Printf(TEXT("MOTEL    /    DAY %02d    /    CASH $%d"),Site.Desk().Day,Site.Desk().Books.Cash);
    if(Working) Title=FString::Printf(TEXT("ROOM %d    /    HOUSEKEEPING"),101+Inside);
    Line(Title,Left+21,39,18,Site.Done()?Mint:Gold);
    // A long to-do line takes two rows, so it is never squeezed small or run off the screen.
    const FString ToDo=Site.Objective(Inside);
    FString ToDoTop, ToDoRest;
    if(Fit(ToDo,FObjectiveLine::Size,FObjectiveLine::Room)>=FObjectiveLine::Smallest || !FObjectiveLine::Split(ToDo,ToDoTop,ToDoRest))
        Snug(ToDo,Left+21,64,FObjectiveLine::Size,FObjectiveLine::Room,White);
    else
    {
        Snug(ToDoTop,Left+21,58,17,FObjectiveLine::Room,White);
        Snug(ToDoRest,Left+21,75,16,FObjectiveLine::Room,Cream);
    }
    if(Working)
    {
        const auto& R=Site.Status(Inside);
        auto Row=[&](float Top, bool Pending, const TCHAR* Job, const TCHAR* Where)
        {
            Panel(Left+23,Top+6,10,10,Pending?Gold:Mint);
            if(Pending) Panel(Left+25,Top+8,6,6,Navy);
            Line(Job,Left+43,Top,19,Pending?White:Mint);
            Line(Pending?Where:TEXT("Done"),Left+241,Top,18,Pending?Muted:Mint);
        };
        Row(99,R.Needs(Chore::Trash),TEXT("Clear trash"),TEXT("Bin by TV"));
        Row(126,R.Needs(Chore::Bed),TEXT("Change linens"),TEXT("Bed"));
        Row(153,R.Needs(Chore::Sink),TEXT("Scrub vanity"),TEXT("Sink + mirror"));
        Row(180,R.Needs(Chore::Towels),TEXT("Towels + soap"),TEXT("Wall shelf"));
        if(DarkLamp) Row(207,true,TEXT("New lamp bulb"),TEXT("Nightstand"));
    }
    else
    {
        // Four rooms across, or six closer together once the wing is open.
        const int32 Shown=Site.Desk().Rooms();
        const bool Six=Shown>FReception::FirstRooms;
        for(int i=0;i<Shown;++i)
        {
            const auto& R=Site.Status(i);
            const float X0=Six?Left+40+i*63:Left+62+i*94;
            Line(FString::FromInt(101+i),X0,96,19,Cream,true);
            Line(Site.StatusText(i),X0,120,Six?14:18,R.Available()?Mint:R.State()==ERoomState::Occupied?Muted:Gold,true);
        }
    }
    if(Working)
    {
        Panel(Left+22,211+Extra,365,1,Muted);
        Line(Site.Status(Inside).CanInspect()?"Final inspection due":"Inspection pending",Left+22,222+Extra,19,Gold);
        Line("By the exit",Left+241,222+Extra,18,Muted);
    }
    // The road to five stars, under the day's panel while Tab is open: two lines about the rating (Fame.h), then
    // everything else a famous motel has, each with a tick or the one thing it needs (RoadToFive.h). A room that needs
    // cleaning has its own checklist above, so there the road only says how far it has got.
    const FRoadToFive Ahead=Site.RoadAhead();
    const int32 RoadRows=Working || Site.Famed().Famous()?0:RoadStep::Count;
    const float RoadTall=FRoadLayout::Tall(RoadRows);
    if(P->InventoryOpen)
    {
        const float RoadTop=FRoadLayout::Top+Height+FRoadLayout::Gap;
        Panel(Left,RoadTop,FRoadLayout::Wide,RoadTall,Navy);
        Panel(Left,RoadTop,5,RoadTall,Gold);
        Line(Site.Famed().Famous()?FString::Printf(TEXT("FAMOUS SINCE DAY %d"),Site.Famed().Day):
            FString::Printf(TEXT("ROAD TO FIVE STARS    /    %d OF %d DONE"),Ahead.Done(),RoadStep::Count),Left+21,RoadTop+10,17,Gold);
        Line(FFame::RoadLine(Site.Desk()),Left+21,RoadTop+34,16,Cream);
        Line(FFame::HoldLine(Site.Desk()),Left+21,RoadTop+57,16,Muted);
        for(int32 I=0;I<RoadRows;++I)
        {
            const bool Did=Ahead.Met(I);
            const float RowTop=RoadTop+FRoadLayout::RowY(I);
            Panel(Left+21,RowTop+4,FRoadLayout::Square,FRoadLayout::Square,Did?Mint:Gold);
            if(!Did) Panel(Left+23,RowTop+6,FRoadLayout::Square-4,FRoadLayout::Square-4,Navy);
            Snug(Ahead.Line(I),Left+FRoadLayout::TextX,RowTop,FRoadLayout::Text,FRoadLayout::Room,Did?Mint:White);
        }
    }
    // A weekend event's checklist (Events.h): under the road to five stars while Tab is open, and under the find's
    // card while the owner looks at the events board.
    const FMotelEvents& Party=Site.EventBook();
    const FName Aimed=P->Focus();
    const bool AtBoard=Aimed==FName(TEXT("EventBoard")) || Aimed==FName(TEXT("EventYes")) || Aimed==FName(TEXT("EventNo"));
    if((Party.Offered() || Party.Booked()) && (P->InventoryOpen || AtBoard))
    {
        const FMotelEventPlan& Plan=FMotelEvents::Plan(Party.Which);
        const FMotelEventView View=Site.EventView();
        const float EX=P->InventoryOpen?Left:W/2-204, EY=P->InventoryOpen?FRoadLayout::Top+Height+2*FRoadLayout::Gap+RoadTall:176;
        const float Tall=62.f+Plan.Needs*18+(Party.Offered()?18:0);
        Panel(EX,EY,408,Tall,Navy);
        Panel(EX,EY,5,Tall,Gold);
        Line(FString::Printf(TEXT("%s    /    DAY %d"),*FString(Party.Name()).ToUpper(),Party.Date),EX+21,EY+9,15,Gold);
        float RowY=EY+30;
        if(Party.Offered())
        {
            Line(Plan.Pitch,EX+21,RowY,15,Cream);
            RowY+=18;
        }
        Line(Party.Offered()?Party.Terms(Site.Desk()):FString(TEXT("Judged when you close that night")),EX+21,RowY,15,Party.Offered()?Mint:Cream);
        RowY+=22;
        for(int32 I=0;I<Plan.Needs;++I,RowY+=18)
        {
            const bool Did=Party.Met(I,View);
            Panel(EX+21,RowY+4,9,9,Did?Mint:Gold);
            if(!Did) Panel(EX+23,RowY+6,5,5,Navy);
            Line(Party.Line(I,View),EX+39,RowY,15,Did?Mint:White);
        }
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
    const float BesideDebug=float(FDebugMenu::Left+FDebugMenu::Wide)+12;
    if(P->NoticeEnd>GetWorld()->GetTimeSeconds())
    {
        // A long notice widens its panel to the right, clear of the status rows on the left.
        // While the debug menu is open it starts beside that.
        const float From=P->Debug.Open?FMath::Max(X-222,BesideDebug):X-222;
        const float Most=W-28-From, Size=Fit(P->Notice,22,Most-40), Across=FMath::Max(444.f,Wide(P->Notice,Size)+40);
        Panel(From,H-131,Across,45,Navy);
        Line(P->Notice,From+Across/2,H-120,Size,Cream,true);
    }
    // Something a guest left behind just turned up: a card at the top, coloured by how rare it is.
    if(P->RevealEnd>GetWorld()->GetTimeSeconds() && Lost.Finds.IsValidIndex(P->RevealFind))
    {
        const FFind& F=Lost.Finds[P->RevealFind];
        const FFindItem& What=FLostAndFound::Item(F.Item);
        const FLinearColor Tier=TierTint(What.Tier);
        // Beside the debug menu there is only room for it under the room list.
        const float CardX=P->Debug.Open?FMath::Max(W/2-196,BesideDebug):W/2-196, CardY=P->Debug.Open?FRoadLayout::Top+Height+FRoadLayout::Gap:24;
        Panel(CardX,CardY,392,146,Navy);
        Panel(CardX,CardY,392,6,Tier);
        Line(FString::Printf(TEXT("FOUND %s   /   ROOM %d"),*FString(FLostAndFound::SpotName(F.Spot)).ToUpper(),101+F.Room),CardX+18,CardY+16,15,Tier);
        Line(What.Name,CardX+18,CardY+38,24,White);
        Line(FString::Printf(TEXT("%s   /   worth about $%d"),FLostAndFound::TierName(What.Tier),What.Value),CardX+18,CardY+72,17,Tier);
        Line(What.Note,CardX+18,CardY+96,15,Cream);
        Line("Waiting in the lost and found case in the lobby",CardX+18,CardY+120,14,Muted);
    }
    // The debug menu covers the rest, down the left side, and has its own line about the keys.
    if(P->Debug.Open) return;
    // One slim line each, stacked up from the desk: deliveries, the staff, then a carried box. A line that needs the
    // owner turns gold with a bar beside it. The Tab panel covers all but the desk's, so the rest wait until it closes.
    int32 StatusRow=0;
    auto Status=[&](const TCHAR* Who,const FString& Doing,bool Alert=false)
    {
        const float Top=FStatusLayout::RowTop(H,StatusRow++);
        Panel(FStatusLayout::Left,Top,FStatusLayout::Wide,FStatusLayout::Step,Navy);
        if(Alert) Panel(FStatusLayout::Left,Top,5,FStatusLayout::Step,Gold);
        Line(Who,FStatusLayout::LabelX,Top+3,FStatusLayout::LabelText,Gold);
        Snug(Doing,FStatusLayout::TextX,Top+2,FStatusLayout::Text,FStatusLayout::TextRoom,Alert?Gold:Cream);
        return Top;
    };
    Panel(FStatusLayout::Left,H-FStatusLayout::Foot-FStatusLayout::Pad,FStatusLayout::Wide,FStatusLayout::Pad,Navy);
    Status(TEXT("DESK"),Site.DeskStatus());
    if(!P->InventoryOpen)
    {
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
            Status(TEXT("SUPPLY"),State);
        }
        // The housekeeper is out of something.
        if(Site.Keeper().Hired()) Status(TEXT("STAFF"),Site.StaffStatus(),Site.Keeper().State==EStaffState::Blocked);
        // The clerk needs the owner to decide something for a waiting guest.
        if(Site.DeskClerk().Hired()) Status(TEXT("CLERK"),Site.ClerkStatus(),Site.DeskClerk().NeedsDecision());
        // The till can't spare the parts for something broken.
        if(Site.Fixer().Hired()) Status(TEXT("HANDYMAN"),Site.HandymanStatus(),Site.Fixer().NeedsOwner());
        // A supply is low and only the owner can get it ordered.
        if(Site.StockRunner().Hired()) Status(TEXT("RUNNER"),Site.RunnerStatus(),Site.StockRunner().NeedsOwner());
        // Here on the left, so the carried box in the lower centre stays visible.
        const int32 Carried=Site.Carrying();
        if(Carried!=INDEX_NONE)
        {
            const float Top=Status(TEXT("CARRY"),FString::Printf(TEXT("%s  /  Right mouse puts it down"),FSupplyStock::Name(Carried)));
            Panel(FStatusLayout::Left,Top,5,FStatusLayout::Step,FLinearColor::FromSRGBColor(FColor::FromHex(FSupplier::Accent(Carried))));
        }
    }
    Panel(FStatusLayout::Left,FStatusLayout::RowTop(H,StatusRow-1)-FStatusLayout::Pad,FStatusLayout::Wide,FStatusLayout::Pad,Navy);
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
        const int32 Listed=D.Rooms();
        // Six rows fit the same panel once the wing is open, a little smaller.
        const bool Dense=Listed>FReception::FirstRooms;
        Line(FString::Printf(TEXT("%d of %d occupied"),D.Staying(),Listed),331,282,18,Muted,true);
        for(int I=0;I<Listed;++I)
        {
            const auto& Room=Site.Status(I);
            const auto& Stay=D.Stays[I];
            const float RowY=Dense?316+I*31:320+I*47;
            Panel(49,RowY-6,365,1,FLinearColor(.075f,.13f,.14f));
            Line(FString::FromInt(101+I),49,RowY+(Dense?1:3),Dense?18:21,Cream);
            FString Info;
            FLinearColor Tint=Mint;
            if(Stay.Visitor>=0)
            {
                const bool Due=Stay.Night<D.Day;
                Info=FString::Printf(TEXT("%s   /   $%d %s"),FReception::Profile(Stay.Visitor).Name,
                    Stay.Rate,Due?TEXT("due"):TEXT("tonight"));
                Tint=Due?Gold:White;
                if(!Due && Stay.AskState==EAskState::Waiting && Stay.Night==D.Day)
                {
                    Info=FString::Printf(TEXT("%s   /   wants %s"),FReception::Profile(Stay.Visitor).Name,FReception::AskText(Stay.Ask));
                    Tint=Gold;
                }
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
            // The bulb is the owner's to fit, whoever cleans the room.
            if(Stay.Visitor<0 && Site.LampBulbs().Dark(I)) Info+=TEXT("  /  Lamp bulb");
            Snug(Info,109,RowY+(Dense?2:4),Dense?16:19,303,Tint);
        }
        Panel(49,504,365,1,Muted);
        if(D.Receipts.IsEmpty()) Line("No payments collected yet.",49,523,18,Muted);
        else
        {
            const auto& Last=D.Receipts.Last();
            const FString All=FReception::Reasons(Last);
            // As many reasons as can be read in the panel, then how many more there are.
            FString Why=All, Kept=All;
            int32 Cut=0, Comma=0;
            while(Wide(Why,13)>365 && Kept.FindLastChar(TEXT(','),Comma))
            {
                Kept=Kept.Left(Comma);
                Why=Kept+FString::Printf(TEXT("  + %d more"),++Cut);
            }
            // What they said about breakfast, where there is room for it beside the reasons.
            const FString Ate=FBreakfast::Praise(Last);
            const bool Pleased=Why.IsEmpty();
            if(Pleased) Why=Ate;
            else if(!Ate.IsEmpty() && Wide(Why+TEXT("  /  ")+Ate,13)<=365) Why+=TEXT("  /  ")+Ate;
            Snug(FString::Printf(TEXT("Last checkout    /    %d    /    $%d%s    /    %d of 5 stars"),
                101+Last.Room,Last.Amount,Last.Tip?TEXT(" with tip"):TEXT(""),Last.Stars),49,512,18,365,Cream);
            if(!Why.IsEmpty()) Snug(Why,49,531,16,365,Pleased?Mint:Gold);
            // With nothing to complain about, a guest who swam has something nice to say.
            else if(Last.Swam) Snug(FSwimPool::Praise(Last),49,531,16,365,Mint);
        }
        const int32 Rated=D.Rating();
        Snug(FString::Printf(TEXT("Motel rating %d.%d    /    up to %d guests today"),Rated/10,Rated%10,D.Arrivals()),49,549,16,365,Muted);
        // The motel's level and how far the next one is, just under the room list.
        Panel(28,574,386,33,Navy);
        Panel(28,574,5,33,Gold);
        Snug(Site.LevelStatus(),49,583,15,351,Cream);
        // The last undercover critic's visit, beside the supply count and below where a find's card shows.
        const int32 Visit=FCritics::LastVisit(D);
        float Under=178;
        if(Visit!=INDEX_NONE)
        {
            const FReceipt& Critique=D.Receipts[Visit];
            const TArray<FString> Marked=FCritics::Complaints(Critique);
            const int32 Rows=FMath::Min(Marked.Num(),3)+(D.Buzz()?1:0);
            const float Tall=62.f+Rows*18;
            Under+=Tall+8;
            Panel(446,178,390,Tall,Navy);
            Panel(446,178,5,Tall,Gold);
            Line(FString::Printf(TEXT("LAST CRITIC    /    CHECKED OUT DAY %02d"),Critique.Night+1),465,188,15,Gold);
            Line(FString::Printf(TEXT("%s, Room %d    /    %d of 5 stars"),FReception::Profile(Critique.Visitor).Name,101+Critique.Room,Critique.Stars),465,209,16,Cream);
            for(int32 I=0;I<Marked.Num() && I<3;++I) Line(Marked[I],465,232+I*18,15,Muted);
            if(D.Buzz()) Line(FString::Printf(TEXT("Guests hope to pay $%d more through day %d"),FReception::ColumnPay,FReception::ColumnUntil(Critique.Night)),
                465,232+(Rows-1)*18,15,Mint);
        }
        // Word of a great weekend event, for as long as guests bring it up.
        const FString Glow=Site.EventBook().GlowLine(D);
        if(!Glow.IsEmpty())
        {
            Panel(446,Under,390,54,Navy);
            Panel(446,Under,5,54,Mint);
            Line("A GREAT EVENT  /  WORD IS OUT",465,Under+9,15,Mint);
            Snug(Glow,465,Under+29,15,360,Cream);
        }
    }
}



