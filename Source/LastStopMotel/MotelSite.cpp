#include "MotelSite.h"
#include "MotelSound.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AMotelSite::AMotelSite()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Foundation")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> C(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> S(TEXT("/Engine/BasicShapes/Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> T(TEXT("/Engine/BasicShapes/Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> M(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
    Cube = C.Object; Tube = T.Object; Ball = S.Object; Paint = M.Object;
}

UMaterialInstanceDynamic* AMotelSite::Color(const FString& Hex)
{
    if (auto* Found = Swatches.Find(Hex)) return *Found;
    auto* MID = UMaterialInstanceDynamic::Create(Paint, this);
    MID->SetVectorParameterValue(TEXT("Color"), Hex == "Door" ? DoorPaint :
        FLinearColor::FromSRGBColor(FColor::FromHex(Hex)));
    Swatches.Add(Hex, MID);
    return MID;
}

USceneComponent* AMotelSite::Part(USceneComponent* C, FVector P, USceneComponent* Parent)
{
    C->CreationMethod = EComponentCreationMethod::UserConstructionScript;
    C->SetMobility(EComponentMobility::Movable);
    C->SetupAttachment(Parent ? Parent : GetRootComponent());
    C->SetRelativeLocation(P);
    // Saved with the map: a packaged game loads these parts instead of building them again.
    BlueprintCreatedComponents.Add(C);
    C->RegisterComponent();
    return C;
}

UStaticMeshComponent* AMotelSite::Box(FVector P, FVector D, FString Hex, FName Tag,
    USceneComponent* Parent, UStaticMesh* Shape, bool Solid)
{
    auto* C = NewObject<UStaticMeshComponent>(this);
    C->SetStaticMesh(Shape ? Shape : Cube.Get());
    C->SetRelativeScale3D(D / 100.0);
    C->SetMaterial(0,Color(Hex));
    C->SetCollisionEnabled(Solid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
    C->SetCollisionResponseToAllChannels(ECR_Block);
    if (!Tag.IsNone()) C->ComponentTags.Add(Tag);
    Part(C,P,Parent);
    BuiltParts.Add(C);
    return C;
}

UTextRenderComponent* AMotelSite::Label(FString Text, FVector P, float H, FString Hex, float Yaw, USceneComponent* Parent)
{
    auto* C = NewObject<UTextRenderComponent>(this);
    C->SetText(FText::FromString(Text));
    C->SetWorldSize(H);
    // Text takes its colour as plain numbers, not sRGB: undecoded, dark ink came out as pale tan on the boards.
    C->SetTextRenderColor(FLinearColor::FromSRGBColor(FColor::FromHex(Hex)).ToFColor(false));
    C->SetHorizontalAlignment(EHTA_Center);
    C->SetVerticalAlignment(EVRTA_TextCenter);
    C->SetRelativeRotation(FRotator(0,Yaw,0));
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part(C,P,Parent);
    BuiltParts.Add(C);
    return C;
}

UPointLightComponent* AMotelSite::Glow(FVector P, float Strength, float Radius, FColor Tint)
{
    auto* L = NewObject<UPointLightComponent>(this);
    L->SetCastShadows(false);
    L->SetLightColor(Tint);
    L->SetIntensity(Strength);
    L->SetAttenuationRadius(Radius);
    Part(L,P);
    return L;
}

void AMotelSite::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Swatches.Empty();
    BuiltParts.Empty();
    auto* Sun = NewObject<UDirectionalLightComponent>(this);
    Sun->SetAtmosphereSunLight(true);
    SunLight=Sun;
    Sun->SetIntensity(SunStrength);
    Sun->SetLightColor(FColor(255,222,176));
    Sun->SetRelativeRotation(FRotator(-29,37,0));
    Sun->SetDynamicShadowDistanceMovableLight(8000);
    Part(Sun,{0,0,900});
    SkyDome=NewObject<USkyAtmosphereComponent>(this);
    Part(SkyDome,{0,0,0});
    auto* Sky = NewObject<USkyLightComponent>(this);
    SkyFill=Sky;
    Sky->SetIntensity(SkyStrength);
    Sky->SetLowerHemisphereColor(FLinearColor(0.13f,0.1f,0.08f));
    Part(Sky,{0,0,800});
    auto* Fog = NewObject<UExponentialHeightFogComponent>(this);
    Fog->SetFogDensity(0.016f);
    Fog->SetStartDistance(2600.f);
    Part(Fog,{0,0,0});
    Grounds();
    Office();
    BuildParcels();
    BuildGuests();
    BuildKeeper();
    BuildClerk();
    BuildHandyman();
    BuildRunner();
    for(int32 i=0;i<MotelPlan::MaxRooms;++i)
    {
        Room(i);
        BuildRefurb(i);
        BuildThemes(i);
        if(i>=MotelPlan::FirstRooms) BuildBoards(i);
    }
    BuildSuites();
    Dressing();
    BuildMachines();
    BuildRepairs();
    BuildWorks();
    BuildFame();
    BuildGoldStars();
    BuildEvents();
    BuildPool();
    BuildHandyExtras();
    BuildBreakfast();
    BuildNightDesk();
    ScatterScrub();
    // Last, once every box is built.
    SkinScenery();
}

// The front of the motel faces -X. Dimensions are in centimetres.
void AMotelSite::Grounds()
{
    Box({0,0,-54},{90000,90000,80},"C39869");
    // The lot, its fences and the building reach North past the wing: 1240 cm further than Room 104's end.
    const double North=MotelPlan::NorthEnd-MotelPlan::FirstRooms*MotelPlan::RoomPitch;
    Box({-880,472.5+North/2,-14},{2000,3345+North,24},"525660");
    Box({-2200,0,-12},{630,50000,12},"474852");
    for (int i=-20;i<=20;++i)
        Box({-2200,i*480.,-5},{9,225,1},"F7C064",NAME_None,nullptr,nullptr,false);
    // Wheel stops, stall markings and a low fence keep the demo within the property.
    for (int i=0;i<12;i++)
    {
        double Y=-60+i*282;
        Box({-550,Y,-1},{512,8,1},"ECE3CA",NAME_None,nullptr,nullptr,false);
        if(i==11) continue;
        const int32 Stop=BuiltParts.Num();
        Box({-331,Y+141,6},{23,166,16},"ECA143");
        PlaceArt(TEXT("Site_WheelStop"),{-331,Y+141,6},Stop);
    }
    // The south fence sits beyond the widened office.
    for (double Y : {-1130.,2090.+North})
    {
        const int32 Fence=BuiltParts.Num();
        Box({-583,Y,47},{2370,18,100},"91543F");
        Box({-583,Y,104},{2370,24,14},"F1C989");
        for(int i=0;i<=10;i++) Box({-1755+i*235.,Y,55},{27,27,120},"704335");
        // Ten bays, each a post with the boards that follow it, and a last one turned to end on the far post.
        for(int i=0;i<10;i++) PlaceArt(TEXT("Site_FenceBay"),{-1755+i*235.,Y,0},i?BuiltParts.Num():Fence);
        PlaceArt(TEXT("Site_FenceBay"),{595,Y,0},BuiltParts.Num(),FVector::OneVector,180);
    }
    // The front fence keeps the player on the lot. The art opens at the drive, where the fence stays solid but unseen.
    const int32 Front=BuiltParts.Num();
    FrontFence[0]=Box({-1755,471+North/2,40},{18,3218+North,88},"925941");
    FrontFence[1]=Box({-1755,471+North/2,88},{25,3218+North,10},"E1B67E");
    RoadFence();
    if(FrontBays.Num()) for(int32 I=Front;I<Front+2;++I) Retire(BuiltParts[I]);
    // A strip of sand between that fence and the road.
    Box({-1822,471+North/2,-1.8},{104,3218+North,.4},"B39674",NAME_None,nullptr,nullptr,false);
    Box({590,472.5+North/2,49},{20,3265+North,110},"925941");
    // Layered desert ridgelines.
    FRandomStream R(1728);
    for(int i=0;i<72;++i)
    {
        float A = i * 2.39996f;
        double D = R.FRandRange(6800,17400);
        double H = R.FRandRange(1200,2450);
        const TCHAR* Shade=D>10500?TEXT("967F81"):(i%2?TEXT("BC7351"):TEXT("B97254"));
        const int32 Mark=BuiltParts.Num();
        const double Long=R.FRandRange(3800,8400), Wide=R.FRandRange(3200,5400);
        auto* Rock = Box({D*FMath::Cos(A),D*FMath::Sin(A),-H*.19},{Long,Wide,H*1.95},Shade,NAME_None,nullptr,Ball,false);
        // None on the road: it runs clear to the horizon both ways.
        if(FMath::Abs(D*FMath::Cos(A)+2200)<FMath::Max(Long,Wide)/2+500)
        {
            Retire(Rock);
            continue;
        }
        Rock->SetRelativeRotation(FRotator(0,A*57,0));
        static const TCHAR* const Hills[]={TEXT("Site_Ridge_A"),TEXT("Site_Ridge_B"),TEXT("Site_Ridge_C")};
        PlaceArt(Hills[i%3],Rock->GetRelativeLocation(),Mark,Rock->GetRelativeScale3D(),A*57,Surface(TEXT("rock"),Shade));
    }
    for(int i=0;i<16;i++)
    {
        double Y=-17500.+i*2400;
        double X=R.FRandRange(9000,15400);
        double H=R.FRandRange(1200,2150);
        double Width=R.FRandRange(900,3900);
        const int32 Mark=BuiltParts.Num();
        for(int j=0;j<4;j++)
        {
            double D=Width*(1.-.08*j);
            Box({X,Y,H*(.2+j*.23)},{D,D,H*.42}, j==3?"B96849":"A65840",NAME_None,nullptr,Tube,false);
        }
        // Wider than the drums: the art's skirt of fallen rock reaches out past its cliffs.
        PlaceArt(i%2?TEXT("Site_Mesa_B"):TEXT("Site_Mesa_A"),{X,Y,0},Mark,FVector(Width*1.45,Width*1.45,H*1.1)/100,i*77,
            Surface(TEXT("rock"),TEXT("A65840")));
    }
    for(int i=-4;i<=4;i++)
    {
        const int32 Mark=BuiltParts.Num();
        Box({-2870,i*1500.,390},{27,27,815},"593D38");
        Box({-2870,i*1500.,712},{216,19,17},"593D38");
        PlaceArt(TEXT("Site_PowerPole"),{-2870,i*1500.,0},Mark);
        for(double X:{-2950.,-2790.})
            Box({X,i*1500.+750,727},{3,1502,3},"312D32",NAME_None,nullptr,nullptr,false);
    }
    for(int i=0;i<26;i++)
    {
        double X=R.FRandRange(-1660,500), Y=i%2?-1071.:2028.+North;
        double H=R.FRandRange(54,220);
        const int32 Mark=BuiltParts.Num();
        if(i%3==0)
        {
            for(double Side:{-1.,1.})
            {
                Box({X+Side*21,Y,H*.39},{55,23,23},"506E52");
                Box({X+Side*43,Y,H*.51},{23,23,H*.31},"506E52",NAME_None,nullptr,Tube);
                Box({X+Side*43,Y,H*.665},{23,23,23},"658455",NAME_None,nullptr,Ball);
            }
        }
        Box({X,Y,H*.38},{42,48,H},"506E52",NAME_None,nullptr,Tube);
        Box({X,Y,H*.88},{42,48,44},"658455",NAME_None,nullptr,Ball);
        // The short ones are barrel cacti; the rest are saguaros, a third of them with arms.
        const double Tall=H*1.02/100;
        if(H<95) PlaceArt(TEXT("Site_Cactus_Barrel"),{X,Y,0},Mark,{.8,.8,Tall*1.5},i*47);
        else if(i%3==0) PlaceArt(TEXT("Site_Cactus_Arms"),{X,Y,0},Mark,{FMath::Max(Tall,1.2),FMath::Max(Tall,1.2),Tall},(i*11)%30);
        else PlaceArt(TEXT("Site_Cactus_Tall"),{X,Y,0},Mark,{FMath::Max(Tall,1.25),FMath::Max(Tall,1.25),Tall},i*47);
    }
    // Pylon by the drive and broad striped canopy.
    const int32 Pylon=BuiltParts.Num();
    for(double Y:{-572.,-414.}) Box({-264,Y,202},{17,17,420},"235259");
    Box({-264,-493,374},{38,310,208},"FBE2B1");
    Box({-264,-493,374},{41,298,194},"B93F29");
    Box({-264,-493,227},{33,226,56},"164850");
    Dress(TEXT("Site_Pylon"),{-264,-493,202},Pylon);
    Label("LAST STOP",{-286,-493,411},47,"FFF5C8");
    SignLetters=Label("MOTEL",{-286,-493,337},72,"FFEEB3");
    SignBulbs.Reset();
    for(double Y:{-627.,-359.})
        for(int i=0;i<7;i++)
            SignBulbs.Add(Box({-288,Y,296.+i*26},{10,10,10},"FFDC82",NAME_None,nullptr,Ball));
    Label("VACANCY",{-282,-493,227},33,"FFDF84");
    // Building slab, back wall, roof and canopy run from the office end wall, over the drinks corner,
    // to the far end of the wing.
    Box({160,500+North/2,-8},{774,2700+North,16},"CAB9A5");
    Box({522,500+North/2,146},{18,2690+North,292},"F0CF9C");
    Box({248,500+North/2,294},{572,2730+North,24},"E8C28F");
    // Plaster under the roof slab, so rooms don't show the roof's gravel overhead.
    // Its colour is left out of SkinScenery() so it stays smooth.
    Box({261,500+North/2,281},{504,2676+North,1.6},"F4DDB8",NAME_None,nullptr,nullptr,false);
    Box({-124,500+North/2,269},{208,2730+North,14},"FFF0D0");
    Box({-222,500+North/2,280},{20,2730+North,45},"1D5557");
    Box({-234,500+North/2,268},{6,2730+North,8},"F7B451");
    // A post and a cross wall at each room's edge; the wing's three stand past the drinks corner.
    for(double Y : {-827.,0.,460.,920.,1380.,1840.,MotelPlan::RoomY(4),MotelPlan::RoomY(5),MotelPlan::NorthEnd})
    {
        const int32 Mark=BuiltParts.Num();
        Box({-190,Y,130},{14,14,265},"20565C");
        Box({-190,Y,26},{31,31,52},"DD9B63");
        Dress(TEXT("Site_CanopyPost"),{-190,Y,130},Mark);
        Box({257,Y,145},{531,14,290},"F6DBB3");
    }
    for(int i=-1;i<15;i++)
        Box({-114,-440+i*238.,0.3},{220,1.4,0.5},"847D76",NAME_None,nullptr,nullptr,false);
}

void AMotelSite::Office()
{
    // Lobby: 8 m wide, from the end wall (Y -820) to Room 101 (Y 0). The entrance faces the
    // counter, which leaves a walkway at each end so the owner can step behind it.
    const double D=FReception::DeskShift;
    const FString Plaster=TEXT("CD7342");
    auto Wall=[&](double From,double To,double Bottom=0,double Top=286)
    {
        Box({0,(From+To)/2,(Bottom+Top)/2},{16,To-From,Top-Bottom},Plaster);
    };
    auto Window=[&](double From,double To)
    {
        const double Mid=(From+To)/2, Width=To-From;
        Wall(From,To,0,92);
        Wall(From,To,218,286);
        Box({0,Mid,155},{6,Width,126},"254859");
        for(double Side:{-10.,10.})
        {
            Box({Side,Mid,92},{4,Width,6},"FFEECE");
            Box({Side,Mid,218},{4,Width,6},"FFEECE");
            for(double Edge:{From+3,Mid,To-3}) Box({Side,Edge,155},{4,6,126},"FFEECE");
        }
        for(int j=0;j<8;j++)
            Box({12,Mid,112.+j*13.},{2,Width-12,4},"79A3A8",NAME_None,nullptr,nullptr,false);
    };
    Wall(-820,-760);
    Window(-760,-540);
    Wall(-540,-490);
    Wall(-490,-270,230,286);
    Wall(-270,-230);
    Window(-230,-50);
    Wall(-50,-6);
    Box({-26,-380,237},{20,346,52},"A83829");
    Label("RECEPTION",{-37,-380,236},36,"FFF0C5");
    for(double Z:{212.,262.}) Box({-38,-380,Z},{4,346,4},"FFD598");
    Box({-45,-380,1},{89,181,2},"266369");
    Box({250,-470,1},{480,560,1},"7A4A3A",NAME_None,nullptr,nullptr,false);
    // Front desk: the guest stands on the -X side and the owner works from the +X side.
    int32 Mark=BuiltParts.Num();
    Box({240,-217+D,50},{77,316,100},"955436","Desk");
    for(int i=0;i<19;++i) Box({199,-366+i*16.5+D,51},{5,8,94},"D0854A","Desk");
    Box({240,-217+D,103},{93,332,9},"472F28","Desk");
    Box({194,-217+D,63},{5,148,45},"165959","Desk");
    Label("FRONT DESK",{190,-217+D,63},19,"FFEAC3");
    Dress(TEXT("Lobby_Desk_Counter"),{240,-217+D,50},Mark);
    // Front desk computer. The lit screen faces the staff side; the keyboard and mouse sit in front of it.
    const double PcY=-137+D;
    Mark=BuiltParts.Num();
    Box({231,PcY,139},{10,77,49},"233739","Computer");
    Box({235,PcY,112},{17,18,10},"233739","Computer");
    Box({237,PcY,104},{26,30,3},"233739","Computer");
    // The website panels below stay: they sit just in front of the art's screen.
    Dress(TEXT("Lobby_Desk_Computer"),{231,PcY,139},Mark);
    Box({236.6,PcY,140},{1.2,70,42},"E9F3F1","Computer");
    Box({236.9,PcY,156},{1,70,9},"1F6E73","Computer");
    Label("ROADSIDE SUPPLY",{237.6,PcY,156},4.2f,"FFFFFF",0);
    for(int j=0;j<3;j++)
    {
        Box({236.9,PcY-24,145.-j*9},{1,12,6},j==0?"C26C3B":j==1?"278C9A":"52826C","Computer");
        Box({236.9,PcY+2,145.-j*9},{1,34,2},"9AA7A6","Computer");
    }
    Box({236.9,PcY+26,128},{1,16,6},"F7B451","Computer");
    Glow({252,PcY,140},90,90,FColor(190,235,245));
    Mark=BuiltParts.Num();
    Box({263,PcY,108.5},{17,46,2},"2A2D31","Computer");
    for(int j=0;j<4;j++) Box({257.+j*4,PcY,109.7},{2.4,42,.5},"5B6168","Computer");
    Dress(TEXT("Lobby_Desk_Keyboard"),{263,PcY,108.5},Mark);
    Mark=BuiltParts.Num();
    Box({264,PcY+36,109},{10,6,3.5},"2A2D31","Computer",nullptr,Ball);
    Box({264,PcY+36,108},{18,22,.6},"1F6E73","Computer");
    Dress(TEXT("Lobby_Desk_Mouse"),{264,PcY+36,109},Mark);
    Mark=BuiltParts.Num();
    Box({216,-230+D,109},{32,56,3},"FCEBC9","Desk");
    for(int j=0;j<5;j++)
        Box({206.+j*4.,-230+D,110.6},{.6,42,.15},"B7B2A4","Desk");
    Dress(TEXT("Lobby_Desk_Register"),{216,-230+D,109},Mark);
    Key = Part(NewObject<USceneComponent>(this),{215,-224+D,112});
    Mark=BuiltParts.Num();
    Box({0,0,0},{15,8,3},"EF643B","Desk",Key,Ball);
    Box({0,-8,0},{3,13,2},"F3AD3A","Desk",Key);
    Dress(TEXT("Lobby_Desk_Key"),{215,-224+D,112},Mark,Key);
    Mark=BuiltParts.Num();
    Box({212,-310+D,110},{19,19,4},"273F40","Desk",nullptr,Tube);
    Box({212,-310+D,113},{16,16,12},"FAB64F","Desk",nullptr,Ball);
    Dress(TEXT("Lobby_Desk_Bell"),{212,-310+D,110},Mark);
    // Staff side: a stool and a key board on the back wall.
    Mark=BuiltParts.Num();
    Box({450,-110+D,32},{36,36,64},"3B3A3D",NAME_None,nullptr,Tube);
    Box({450,-110+D,66},{44,44,7},"B93F29",NAME_None,nullptr,Tube);
    Dress(TEXT("Lobby_Stool"),{450,-110+D,32},Mark);
    Box({507,-160+D,160},{8,90,70},"6B4130");
    for(int j=0;j<4;j++) Box({502,-190.+j*20+D,165},{3,5,14},"F3AD3A");
    Box({504,-232+D,153},{14,227,121},"245D5F");
    Label("LAST STOP",{495,-232+D,175},33,"FFF2CB");
    Label("M O T E L",{495,-232+D,132},26,"F7AA5B");
    // Waiting corner in the back of the lobby.
    Mark=BuiltParts.Num();
    Box({470,-660,22},{70,200,44},"2F6E73");
    Box({497,-660,62},{18,200,50},"2F6E73");
    for(double Y:{-710.,-610.}) Box({460,Y,48},{56,92,10},"3F8A8F");
    for(double Y:{-770.,-550.}) Box({470,Y,40},{70,18,52},"245457");
    PlaceArt(TEXT("Site_Sofa"),{470,-660,0},Mark);
    Mark=BuiltParts.Num();
    Box({370,-660,38},{56,90,4},"8A5634");
    for(double X:{350.,390.}) for(double Y:{-695.,-625.})
        Box({X,Y,18},{4,4,36},"5E3828");
    PlaceArt(TEXT("Site_CoffeeTable"),{370,-660,0},Mark);
    Mark=BuiltParts.Num();
    Box({400,-790,24},{36,36,48},"B5603C",NAME_None,nullptr,Tube);
    Box({400,-790,82},{58,58,70},"4F7A4C",NAME_None,nullptr,Ball);
    Box({400,-790,122},{40,40,44},"658455",NAME_None,nullptr,Ball);
    PlaceArt(TEXT("Site_LobbyPlant"),{400,-790,0},Mark);
    BuildShelves();
    BuildCart();
    BuildFindCase();
    BuildHall();
    Glow({119,-347+FSupplyStock::ShelfShift,171},360,228,FColor(255,239,214));
    Glow({159,-240+D,214},2200,500,FColor(255,228,183));
    Glow({330,-640,240},1500,480,FColor(255,228,190));
}


void AMotelSite::Room(int32 Index)
{
    const double Y=MotelPlan::RoomY(Index);
    FRoomFixtures& Parts=Fixtures[Index];
    FName DoorId(*FString::Printf(TEXT("Door%d"),Index));
    FString Number=FString::FromInt(101+Index);
    Box({0,Y+20,143},{20,38,286},"EBBB8B");
    Box({0,Y+308,143},{20,294,286},"EBBB8B");
    Box({0,Y+100,256},{20,124,60},"E6B680");
    Box({-13,Y+100,237},{6,130,34},"224C50",DoorId);
    Label(Number,{-17,Y+100,237},28,"FFF3DE");
    for(double Edge : {35.,165.}) Box({-9,Y+Edge,110},{11,11,220},"794434");
    Box({-56,Y+100,1.4},{76,117,2},"8B5B41");
    for(double X:{-14.,14.}) {
        Box({X,Y+182,127},{9,28,49},"215055",DoorId);
        Box({X*1.45,Y+182,127},{5,19,32},"F5BD59",DoorId);
    }
    auto* Pivot = Part(NewObject<USceneComponent>(this),{-2,Y+100,0});
    Pivots[Index]=Pivot;
    // Keep the player outside when a guest briefly opens their own door.
    Parts.Privacy=Box({0,Y+100,110},{8,122,220},"Door",DoorId,nullptr,nullptr,false);
    Parts.Privacy->SetVisibility(false);
    Parts.Privacy->SetCastShadow(false);
    int32 Mark=BuiltParts.Num();
    Box({0,0,110},{8,122,220},"Door",DoorId,Pivot);
    for(double X:{-5.,5.})
    {
        Box({X,0,143},{3,86,103},"236668",DoorId,Pivot);
        Box({X,0,48},{3,86,57},"236668",DoorId,Pivot);
        Box({X,-45,105},{4,11,26},"F3B456",DoorId,Pivot);
        Box({X*2,-42,106},{8,19,5},"FFDB90",DoorId,Pivot);
    }
    if(auto* Leaf=Dress(TEXT("Site_RoomDoor"),{-2,Y+100,110},Mark,Pivot))
    {
        // The owner's own door colour.
        const int32 Slot=Leaf->GetMaterialIndex(TEXT("paint__Door"));
        if(UMaterialInterface* Coat=Slot==INDEX_NONE?nullptr:Surface(TEXT("paint"),TEXT("Door"))) Leaf->SetMaterial(Slot,Coat);
        // The grain rides with the door as it slides, instead of staying where it is in the world.
        for(int32 I=0;I<Leaf->GetNumMaterials();++I)
            if(auto* Skin=Leaf->CreateDynamicMaterialInstance(I)) Skin->SetScalarParameterValue(TEXT("Local"),1);
    }
    Label(Number,{-7,0,151},27,"FFE8BA",180,Pivot);
    Mark=BuiltParts.Num();
    Box({-13,Y+310,152},{9,208,134},"FFEECE");
    Box({-19,Y+310,152},{5,190,118},"254859");
    for(int j=0;j<12;j++)
        Box({-23,Y+310,99.+j*9.6},{5,190,4},"79A3A8");
    Box({-26,Y+310,152},{5,7,122},"FFEECE");
    Dress(TEXT("Site_RoomWindow"),{-13,Y+310,152},Mark);
    Mark=BuiltParts.Num();
    Box({-19,Y+310,47},{26,113,58},"D3D1BE");
    for(int j=0;j<7;j++) Box({-33,Y+310,31.+j*5},{2,93,3},"38484A");
    Dress(TEXT("Site_AirCon"),{-19,Y+310,47},Mark);
    Mark=BuiltParts.Num();
    Box({-18,Y+184,178},{13,15,33},"FFF0BB");
    Box({-18,Y+184,196},{18,19,7},"583D36");
    Dress(TEXT("Site_Lantern"),{-18,Y+184,178},Mark);
    Box({249,Y+230,0.6},{486,444,1},"9B654A");
    Box({253,Y+275,1.6},{283,314,1.2},"358182");
    for(double X:{124.,137.,373.,386.})
        Box({X,Y+275,2.4},{5,308,0.5},"EBC795",NAME_None,nullptr,nullptr,false);
    Box({504,Y+230,142},{16,444,282},"366466");
    Mark=BuiltParts.Num();
    Box({493,Y+317,75},{10,208,148},"7C4431");
    Dress(TEXT("Room_Bed_Headboard"),{493,Y+317,75},Mark);
    FName BedId(*FString::Printf(TEXT("Bed%d"),Index));
    Mark=BuiltParts.Num();
    Box({368,Y+317,22},{228,178,40},"583930",BedId);
    Box({368,Y+317,55},{225,180,31},"CEC3AC",BedId);
    Dress(TEXT("Room_Bed_Frame"),{368,Y+317,22},Mark);
    auto* Covers=Part(NewObject<USceneComponent>(this),{367,Y+317,72});
    Mark=BuiltParts.Num();
    Box({-19,0,0},{195,187,13},"FFF3D9",BedId,Covers);
    Box({-19,0,-11},{195,187,18},"F2E2C6",BedId,Covers);
    for(double X:{-83.,-78.,-50.,-45.})
        Box({X,0,10},{2,189,1},"F8D391",BedId,Covers);
    Box({-64,0,1},{50,189,17},"D9743D",BedId,Covers);
    for(double Offset : {-44.,44.})
        Box({80,Offset,10},{52,82,22},"FFF3E2",BedId,Covers,Ball);
    Dress(TEXT("Room_Bed_CleanCovers"),{367,Y+317,72},Mark,Covers);
    Parts.CleanBed=Covers;
    Parts.Laundry=Part(NewObject<USceneComponent>(this),{349,Y+317,74});
    Mark=BuiltParts.Num();
    Box({84,15,9},{62,90,24},"E3D6BC",BedId,Parts.Laundry,Ball)->SetRelativeRotation(FRotator(6,-19,3));
    for(int i=0;i<6;i++)
    {
        auto* Fold=Box({i*21.-65.,i%2?8.:-8.,3.},{48,144,13.+i*2},
            i<2?"C9683B":"D2B399",BedId,Parts.Laundry,Ball);
        Fold->SetRelativeRotation(FRotator(2,12-i*5,5));
    }
    Dress(TEXT("Room_Bed_Laundry"),{349,Y+317,74},Mark,Parts.Laundry);
    ShowGroup(Parts.Laundry,false);
    FName LightId(*FString::Printf(TEXT("Lamp%d"),Index));
    Mark=BuiltParts.Num();
    Box({457,Y+173,36},{69,79,69},"B87547",LightId);
    Box({457,Y+173,73},{77,85,6},"603829",LightId);
    for(double Z:{22.,53.})
    {
        Box({421,Y+173,Z},{3,72,27},"975431",LightId);
        Box({418,Y+173,Z},{6,22,4},"E6AC61",LightId);
    }
    Dress(TEXT("Room_Nightstand"),{457,Y+173,36},Mark);
    Mark=BuiltParts.Num();
    Box({457,Y+173,79},{30,30,6},"DEA751",LightId,nullptr,Tube);
    Box({457,Y+173,103},{7,7,46},"A66C2C",LightId,nullptr,Tube);
    Dress(TEXT("Room_Lamp_Base"),{457,Y+173,79},Mark);
    Mark=BuiltParts.Num();
    Parts.Shade=Box({457,Y+173,131},{42,42,34},"BBBBA4",LightId,nullptr,Tube);
    Parts.ShadeArt=Dress(TEXT("Room_Lamp_Shade"),{457,Y+173,131},Mark);
    Parts.Lamp=Glow({425,Y+173,140},1000,290,FColor(255,183,85));
    Parts.Lamp->SetVisibility(false);
    Parts.Bulb=Box({440,Y+145,81.5},{8,8,11},"FFF6D8",NAME_None,nullptr,Ball,false);
    Parts.Bulb->SetVisibility(false);
    CleaningStations(Index);
    // A framed desert print above the headboard and a wall-mounted TV.
    Mark=BuiltParts.Num();
    Box({491,Y+317,209},{7,136,87},"603733");
    Box({486,Y+317,209},{4,126,78},"F0AE6A");
    Box({483,Y+332,217},{3,38,38},"FFE49B",NAME_None,nullptr,Ball);
    Box({481,Y+317,189},{4,126,36},"BF613E");
    Box({478,Y+292,183},{4,74,24},"874535");
    Dress(TEXT("Room_WallPrint"),{491,Y+317,209},Mark);
    Mark=BuiltParts.Num();
    Box({24,Y+320,152},{10,152,90},"302F32");
    Box({30,Y+320,152},{3,145,83},"1B2930");
    Dress(TEXT("Room_TV"),{24,Y+320,152},Mark);
    Glow({225,Y+236,240},1150,495,FColor(255,225,201));
}

void AMotelSite::Tick(float Dt)
{
    Super::Tick(Dt);
    // The motel stands still while the opening cinematic plays.
    if(InOpening()) { TickOpening(Dt); return; }
    bool Moving=TickTrash(Dt);
    Moving|=TickParkedTruck();
    Moving|=WalkGuest(Dt);
    Moving|=FacePlayer(Dt);
    Moving|=TickStaff(Dt);
    Moving|=TickClerk(Dt);
    Moving|=TickHandyman(Dt);
    Moving|=TickRunner(Dt);
    Moving|=TickSign(Dt);
    Moving|=TickBreakfast(Dt);
    Moving|=TickFame(Dt);
    for(int32 i=0;i<MotelPlan::MaxRooms;i++)
    {
        auto& D=Doors[i];
        float Goal=D.Open?1.f:0.f;
        const float Was=D.Time;
        D.Time=FMath::FInterpConstantTo(D.Time,Goal,Dt,1.f/FMath::Max(.1f,DoorSeconds));
        // Whoever moves it, a door slides as it sets off from one end and bumps when it comes home.
        const FVector DoorSpot(-2,MotelPlan::DoorY(i),110);
        if(Was!=Goal && (Was==0.f || Was==1.f)) AMotelSound::PlayAt(this,EMotelSound::DoorSlide,DoorSpot);
        if(Was>0.f && D.Time==0.f) AMotelSound::PlayAt(this,EMotelSound::DoorShut,DoorSpot);
        float Alpha=FMath::SmoothStep(0.f,1.f,D.Time);
        Pivots[i]->SetRelativeLocation({-2,MotelPlan::DoorY(i)+125*Alpha,0});
        Moving |= D.Time!=Goal;
    }
    SetActorTickEnabled(Moving);
}






