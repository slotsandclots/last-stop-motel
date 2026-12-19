#include "MotelSite.h"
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
    return C;
}

UTextRenderComponent* AMotelSite::Label(FString Text, FVector P, float H, FString Hex, float Yaw, USceneComponent* Parent)
{
    auto* C = NewObject<UTextRenderComponent>(this);
    C->SetText(FText::FromString(Text));
    C->SetWorldSize(H);
    C->SetTextRenderColor(FColor::FromHex(Hex));
    C->SetHorizontalAlignment(EHTA_Center);
    C->SetVerticalAlignment(EVRTA_TextCenter);
    C->SetRelativeRotation(FRotator(0,Yaw,0));
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part(C,P,Parent);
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
    auto* Sun = NewObject<UDirectionalLightComponent>(this);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetIntensity(6.f);
    Sun->SetLightColor(FColor(255,222,176));
    Sun->SetRelativeRotation(FRotator(-29,37,0));
    Sun->SetDynamicShadowDistanceMovableLight(8000);
    Part(Sun,{0,0,900});
    Part(NewObject<USkyAtmosphereComponent>(this),{0,0,0});
    auto* Sky = NewObject<USkyLightComponent>(this);
    Sky->SetIntensity(1.4f);
    Sky->SetLowerHemisphereColor(FLinearColor(0.13f,0.1f,0.08f));
    Part(Sky,{0,0,800});
    auto* Fog = NewObject<UExponentialHeightFogComponent>(this);
    Fog->SetFogDensity(0.016f);
    Fog->SetStartDistance(2600.f);
    Part(Fog,{0,0,0});
    Grounds();
    Office();
    BuildGuests();
    for(int32 i=0;i<4;++i) Room(i);
}

// The front of the motel faces -X. Dimensions are in centimetres.
void AMotelSite::Grounds()
{
    Box({0,0,-54},{90000,90000,80},"C39869");
    Box({-880,620,-14},{2000,3050,24},"525660");
    Box({-2200,0,-12},{630,50000,12},"474852");
    for (int i=-20;i<=20;++i)
        Box({-2200,i*480.,-5},{9,225,1},"F7C064",NAME_None,nullptr,nullptr,false);
    // Wheel stops, stall markings and a low fence keep the demo within the property.
    for (int i=0;i<8;i++)
    {
        double Y=-60+i*282;
        Box({-550,Y,-1},{512,8,1},"ECE3CA",NAME_None,nullptr,nullptr,false);
        if(i<7) Box({-331,Y+141,6},{23,166,16},"ECA143");
    }
    for (double Y : {-832.,2090.})
    {
        Box({-583,Y,47},{2370,18,100},"91543F");
        Box({-583,Y,104},{2370,24,14},"F1C989");
        for(int i=0;i<=10;i++) Box({-1755+i*235.,Y,55},{27,27,120},"704335");
    }
    Box({-1755,620,40},{18,2920,88},"925941");
    Box({-1755,620,88},{25,2920,10},"E1B67E");
    Box({590,620,49},{20,2970,110},"925941");
    // Layered desert ridgelines.
    FRandomStream R(1728);
    for(int i=0;i<72;++i)
    {
        float A = i * 2.39996f;
        double D = R.FRandRange(6800,17400);
        double H = R.FRandRange(1200,2450);
        auto* Rock = Box({D*FMath::Cos(A),D*FMath::Sin(A),-H*.19},
            {R.FRandRange(3800,8400),R.FRandRange(3200,5400),H*1.95},
            D>10500?"967F81":(i%2?"BC7351":"B97254"),NAME_None,nullptr,Ball,false);
        Rock->SetRelativeRotation(FRotator(0,A*57,0));
    }
    for(int i=0;i<16;i++)
    {
        double Y=-17500.+i*2400;
        double X=R.FRandRange(9000,15400);
        double H=R.FRandRange(1200,2150);
        double Width=R.FRandRange(900,3900);
        for(int j=0;j<4;j++)
        {
            double D=Width*(1.-.08*j);
            Box({X,Y,H*(.2+j*.23)},{D,D,H*.42}, j==3?"B96849":"A65840",NAME_None,nullptr,Tube,false);
        }
    }
    for(int i=-4;i<=4;i++)
    {
        Box({-2870,i*1500.,390},{27,27,815},"593D38");
        Box({-2870,i*1500.,712},{216,19,17},"593D38");
        for(double X:{-2950.,-2790.})
            Box({X,i*1500.+750,727},{3,1502,3},"312D32",NAME_None,nullptr,nullptr,false);
    }
    for(int i=0;i<26;i++)
    {
        double X=R.FRandRange(-1660,500), Y=i%2?-773.:2028.;
        double H=R.FRandRange(54,220);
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
    }
    // Pylon by the drive and broad striped canopy.
    for(double Y:{-572.,-414.}) Box({-264,Y,202},{17,17,420},"235259");
    Box({-264,-493,374},{38,310,208},"FBE2B1");
    Box({-264,-493,374},{41,298,194},"B93F29");
    Label("LAST STOP",{-286,-493,411},47,"FFF5C8");
    Label("MOTEL",{-286,-493,337},72,"FFEEB3");
    Box({-264,-493,227},{33,226,56},"164850");
    for(double Y:{-627.,-359.})
        for(int i=0;i<7;i++)
            Box({-288,Y,296.+i*26},{10,10,10},"FFDC82",NAME_None,nullptr,Ball);
    Label("VACANCY",{-282,-493,227},33,"FFDF84");
    Box({160,665,-8},{774,2370,16},"CAB9A5");
    Box({522,665,146},{18,2360,292},"F0CF9C");
    Box({248,665,294},{572,2400,24},"E8C28F");
    Box({-124,665,269},{208,2400,14},"FFF0D0");
    Box({-222,665,280},{20,2400,45},"1D5557");
    Box({-234,665,268},{6,2400,8},"F7B451");
    for(double Y : {-497.,0.,460.,920.,1380.,1840.})
    {
        Box({-190,Y,130},{14,14,265},"20565C");
        Box({-190,Y,26},{31,31,52},"DD9B63");
        Box({257,Y,145},{531,14,290},"F6DBB3");
    }
    for(int i=0;i<10;i++)
        Box({-114,-440+i*238.,0.3},{220,1.4,0.5},"847D76",NAME_None,nullptr,nullptr,false);
}

void AMotelSite::Office()
{
    // Open-front office and linen nook.
    Box({0,-429,128},{16,127,256},"CD7342");
    Box({0,-60,128},{16,107,256},"CD7342");
    Box({-26,-252,237},{20,346,52},"A83829");
    Label("RECEPTION",{-37,-252,236},36,"FFF0C5");
    for(double Z:{212.,262.}) Box({-38,-252,Z},{4,346,4},"FFD598");
    Box({-45,-245,1},{89,181,2},"266369");
    Box({240,-217,50},{77,316,100},"955436","Desk");
    for(int i=0;i<19;++i) Box({199,-366+i*16.5,51},{5,8,94},"D0854A","Desk");
    Box({240,-217,103},{93,332,9},"472F28","Desk");
    Box({194,-217,63},{5,148,45},"165959","Desk");
    Label("FRONT DESK",{190,-217,63},19,"FFEAC3");
    Box({231,-137,139},{10,77,49},"233739","Desk");
    Box({235,-137,115},{17,18,16},"233739","Desk");
    Box({216,-230,109},{32,56,3},"FCEBC9","Desk");
    for(int j=0;j<5;j++)
        Box({206.+j*4.,-230,110.6},{.6,42,.15},"B7B2A4","Desk");
    Key = Part(NewObject<USceneComponent>(this),{215,-224,112});
    Box({0,0,0},{15,8,3},"EF643B","Desk",Key,Ball);
    Box({0,-8,0},{3,13,2},"F3AD3A","Desk",Key);
    Box({212,-310,110},{19,19,4},"273F40","Desk",nullptr,Tube);
    Box({212,-310,113},{16,16,12},"FAB64F","Desk",nullptr,Ball);
    Box({504,-232,153},{14,227,121},"245D5F");
    Label("LAST STOP",{495,-232,175},33,"FFF2CB");
    Label("M O T E L",{495,-232,132},26,"F7AA5B");
    BuildShelves();
    Glow({119,-347,171},360,228,FColor(255,239,214));
    Glow({159,-240,214},2200,500,FColor(255,228,183));
}


void AMotelSite::Room(int32 Index)
{
    const double Y=Index*460.;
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
    Box({0,0,110},{8,122,220},"Door",DoorId,Pivot);
    for(double X:{-5.,5.})
    {
        Box({X,0,143},{3,86,103},"236668",DoorId,Pivot);
        Box({X,0,48},{3,86,57},"236668",DoorId,Pivot);
        Box({X,-45,105},{4,11,26},"F3B456",DoorId,Pivot);
        Box({X*2,-42,106},{8,19,5},"FFDB90",DoorId,Pivot);
    }
    Label(Number,{-7,0,151},27,"FFE8BA",180,Pivot);
    Box({-13,Y+310,152},{9,208,134},"FFEECE");
    Box({-19,Y+310,152},{5,190,118},"254859");
    for(int j=0;j<12;j++)
        Box({-23,Y+310,99.+j*9.6},{5,190,4},"79A3A8");
    Box({-26,Y+310,152},{5,7,122},"FFEECE");
    Box({-19,Y+310,47},{26,113,58},"D3D1BE");
    for(int j=0;j<7;j++) Box({-33,Y+310,31.+j*5},{2,93,3},"38484A");
    Box({-18,Y+184,178},{13,15,33},"FFF0BB");
    Box({-18,Y+184,196},{18,19,7},"583D36");
    Box({249,Y+230,0.6},{486,444,1},"9B654A");
    Box({253,Y+275,1.6},{283,314,1.2},"358182");
    for(double X:{124.,137.,373.,386.})
        Box({X,Y+275,2.4},{5,308,0.5},"EBC795",NAME_None,nullptr,nullptr,false);
    Box({504,Y+230,142},{16,444,282},"366466");
    Box({493,Y+317,75},{10,208,148},"7C4431");
    FName BedId(*FString::Printf(TEXT("Bed%d"),Index));
    Box({368,Y+317,22},{228,178,40},"583930",BedId);
    Box({368,Y+317,55},{225,180,31},"CEC3AC",BedId);
    auto* Covers=Part(NewObject<USceneComponent>(this),{367,Y+317,72});
    Box({-19,0,0},{195,187,13},"FFF3D9",BedId,Covers);
    Box({-19,0,-11},{195,187,18},"F2E2C6",BedId,Covers);
    for(double X:{-83.,-78.,-50.,-45.})
        Box({X,0,10},{2,189,1},"F8D391",BedId,Covers);
    Box({-64,0,1},{50,189,17},"D9743D",BedId,Covers);
    for(double Offset : {-44.,44.})
        Box({80,Offset,10},{52,82,22},"FFF3E2",BedId,Covers,Ball);
    Parts.CleanBed=Covers;
    Parts.Laundry=Part(NewObject<USceneComponent>(this),{349,Y+317,74});
    Box({84,15,9},{62,90,24},"E3D6BC",BedId,Parts.Laundry,Ball)->SetRelativeRotation(FRotator(6,-19,3));
    for(int i=0;i<6;i++)
    {
        auto* Fold=Box({i*21.-65.,i%2?8.:-8.,3.},{48,144,13.+i*2},
            i<2?"C9683B":"D2B399",BedId,Parts.Laundry,Ball);
        Fold->SetRelativeRotation(FRotator(2,12-i*5,5));
    }
    ShowGroup(Parts.Laundry,false);
    FName LightId(*FString::Printf(TEXT("Lamp%d"),Index));
    Box({457,Y+173,36},{69,79,69},"B87547",LightId);
    Box({457,Y+173,73},{77,85,6},"603829",LightId);
    for(double Z:{22.,53.})
    {
        Box({421,Y+173,Z},{3,72,27},"975431",LightId);
        Box({418,Y+173,Z},{6,22,4},"E6AC61",LightId);
    }
    Box({457,Y+173,79},{30,30,6},"DEA751",LightId,nullptr,Tube);
    Box({457,Y+173,103},{7,7,46},"A66C2C",LightId,nullptr,Tube);
    Parts.Shade=Box({457,Y+173,131},{42,42,34},"BBBBA4",LightId,nullptr,Tube);
    Parts.Lamp=Glow({425,Y+173,140},1000,290,FColor(255,183,85));
    Parts.Lamp->SetVisibility(false);
    CleaningStations(Index);
    // A framed desert print above the headboard and a wall-mounted TV.
    Box({491,Y+317,209},{7,136,87},"603733");
    Box({486,Y+317,209},{4,126,78},"F0AE6A");
    Box({483,Y+332,217},{3,38,38},"FFE49B",NAME_None,nullptr,Ball);
    Box({481,Y+317,189},{4,126,36},"BF613E");
    Box({478,Y+292,183},{4,74,24},"874535");
    Box({24,Y+320,152},{10,152,90},"302F32");
    Box({30,Y+320,152},{3,145,83},"1B2930");
    Glow({225,Y+236,240},1150,495,FColor(255,225,201));
}

void AMotelSite::Tick(float Dt)
{
    Super::Tick(Dt);
    bool Moving=TickTrash(Dt);
    Moving|=WalkGuest(Dt);
    for(int32 i=0;i<4;i++)
    {
        auto& D=Doors[i];
        float Goal=D.Open?1.f:0.f;
        D.Time=FMath::FInterpConstantTo(D.Time,Goal,Dt,1.f/FMath::Max(.1f,DoorSeconds));
        float Alpha=FMath::SmoothStep(0.f,1.f,D.Time);
        Pivots[i]->SetRelativeLocation({-2,100.+460*i+125*Alpha,0});
        Moving |= D.Time!=Goal;
    }
    SetActorTickEnabled(Moving);
}






