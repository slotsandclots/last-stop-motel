#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"

void AMotelSite::CleaningStations(int32 Index)
{
    const double Y=MotelPlan::RoomY(Index);
    FRoomFixtures& Parts=Fixtures[Index];
    auto Id=[Index](const TCHAR* Name){ return FName(*FString::Printf(TEXT("%s%d"),Name,Index)); };
    const FName Bin=Id(TEXT("Trash")), Sink=Id(TEXT("Sink")), Shelf=Id(TEXT("Towels")), Inspect=Id(TEXT("Inspect"));

    // Housekeeping sign above the window, and a clipboard facing into the room.
    Box({-17,Y+310,237},{12,190,32},"173E43",Id(TEXT("Door")));
    Parts.Sign=Label("READY",{-24,Y+310,237},21,"8CDFB4");
    int32 Mark=BuiltParts.Num();
    Parts.Board=Box({19,Y+215,144},{9,48,68},"DA7E37",Inspect);
    Box({25,Y+215,142},{4,40,54},"FFF1CC",Inspect);
    Box({28,Y+215,170},{5,21,10},"455459",Inspect);
    Label("INSPECT",{28,Y+215,155},7.9f,"233739",0);
    for(int j=0;j<3;++j)
    {
        Box({28,Y+226,143.-j*9},{3,4,4},"2B8381",Inspect);
        Box({28,Y+211,143.-j*9},{3,19,1.8},"6C7061",Inspect);
    }
    Parts.BoardArt=Dress(TEXT("Room_Clipboard"),{19,Y+215,144},Mark);

    // Loose items are movable independently of the liner.
    Mark=BuiltParts.Num();
    Box({148,Y+412,27},{48,48,51},"32474C",Bin,nullptr,Tube);
    Box({148,Y+412,53},{51,51,6},"192E33",Bin,nullptr,Tube);
    Box({148,Y+412,56},{43,43,2},"111D20",Bin,nullptr,Tube);
    Box({148,Y+387,30},{27,3,16},"E7C597",Bin);
    Label("TRASH",{148,Y+385,30},6,"263C3D",-90);
    Dress(TEXT("Room_TrashBin"),{148,Y+412,27},Mark);
    Parts.Trash=Part(NewObject<USceneComponent>(this),{148,Y+412,0});
    auto* Pile=Parts.Trash.Get();
    Mark=BuiltParts.Num();
    Box({0,0,36},{41,41,46},"19262B",Bin,Pile,Tube);
    Box({0,0,57},{44,44,6},"425658",Bin,Pile,Tube);
    for(int j=0;j<8;++j)
        Box({(j%3)*12.-12,(j/3)*12.-12,59.+j%3*4},{18,16,18},j%2?"F0DAB2":"CBB696",Bin,Pile,Ball);
    Dress(TEXT("Room_TrashLiner"),{148,Y+412,0},Mark,Pile);
    Parts.Can=Part(NewObject<USceneComponent>(this),{198,Y+345,11});
    Mark=BuiltParts.Num();
    for(int k=-1;k<=1;++k)
        Box({k*13.,0,0},{16,16,k==0?28.:2.},k==0?"BC462C":"D7DAC6",Bin,Parts.Can,Tube)
            ->SetRelativeRotation(FRotator(90,0,0));
    Box({0,0,0},{16.4,16.4,11},"F9CE9A",Bin,Parts.Can,Tube)->SetRelativeRotation(FRotator(90,0,0));
    Dress(TEXT("Room_SodaCan"),{198,Y+345,11},Mark,Parts.Can);
    Parts.Carton=Part(NewObject<USceneComponent>(this),{97,Y+345,9});
    Mark=BuiltParts.Num();
    Box({0,0,0},{29,23,12},"F7E1C8",Bin,Parts.Carton);
    Box({0,0,6},{31,25,2},"F0B573",Bin,Parts.Carton);
    Box({0,0,7.3},{8,25,1},"C0512F",Bin,Parts.Carton);
    Dress(TEXT("Room_TakeoutCarton"),{97,Y+345,9},Mark,Parts.Carton);

    // Bathroom vanity on the back wall.
    Mark=BuiltParts.Num();
    Box({464,Y+68,45},{59,116,88},"95583B",Sink);
    for(double V:{41.,95.})
    {
        Box({433,Y+V,46},{5,51,75},"B97546",Sink);
        Box({428,Y+V,70},{7,12,4},"E2B57C",Sink);
    }
    Box({461,Y+68,91},{68,122,8},"F7E7C8",Sink);
    Box({492,Y+68,161},{6,121,132},"C18B57",Sink);
    const int32 Glass=BuiltParts.Num();
    Box({488,Y+68,164},{4,108,109},"87B6BA",Sink);
    Dress(TEXT("Room_Vanity_Mirror"),{488,Y+68,164},Glass);
    Box({485,Y+68,220},{8,94,6},"FFFAD2",Sink);
    Box({457,Y+68,96},{45,73,8},"FFF6DF",Sink,nullptr,Ball);
    Box({457,Y+68,100},{34,57,2},"AECDCA",Sink,nullptr,Ball);
    Box({457,Y+68,101},{7,7,1},"49545B",Sink,nullptr,Tube);
    Box({480,Y+68,106},{6,6,22},"D1DBD9",Sink,nullptr,Tube);
    Box({471,Y+68,117},{22,6,6},"D1DBD9",Sink);
    Box({462,Y+68,114},{6,6,7},"A6B7B8",Sink,nullptr,Tube);
    for(double V:{52.,84.}) Box({479,Y+V,101},{8,8,11},"ADB8B9",Sink,nullptr,Tube);
    Dress(TEXT("Room_Vanity"),{464,Y+68,45},Mark);
    Glow({408,Y+76,192},440,226,FColor(255,240,207));
    Parts.Grime=Part(NewObject<USceneComponent>(this),{0,Y,0});
    // Flat splashes sit on the counter and glass, with smaller droplets around each smear.
    FRandomStream Marks(715+Index);
    for(double V : {22.,111.})
    {
        for(int j=0;j<10;++j)
        {
            const double Size=j==0?15.:Marks.FRandRange(1,6);
            const double X=j==0?443.:Marks.FRandRange(433,465);
            Box({X,V+Marks.FRandRange(-6,6),95.15+j*.024},{Size*1.4,Size,.12},
                j%2?"89664B":"A27F63",Sink,Parts.Grime,Tube);
        }
    }
    for(double V : {36.,71.,97.})
    {
        const double Z=V<60?157.:(V<85?192.:141.);
        for(int j=0;j<25;++j)
        {
            const double Width=j<18?Marks.FRandRange(2,5):Marks.FRandRange(1,2);
            const double Along=(j%6-2.5)*4.0;
            const double Offset=j<18?4.*(j/6-1)+Along*.58:Marks.FRandRange(-15,15);
            const double Height=j<18?Along*.82+.012*Along*Along:Marks.FRandRange(-14,14);
            Box({485.88-j*.014,V+Offset,Z+Height},
                {j<18?8.:Width*1.4,Width,.06},j%3?"939783":"B6AD90",Sink,Parts.Grime,Tube,false)
                ->SetRelativeRotation(FRotator(90,0,-34));
        }
    }

    // The supplies are brought in on a tray for the close-up.
    Mark=BuiltParts.Num();
    Box({340,Y+11,136},{132,9,111},"1D5155",Shelf);
    for(double Z:{88.,147.,191.}) Box({340,Y+28,Z},{139,45,6},"C98954",Shelf);
    Box({340,Y+52,177},{133,5,26},"235357",Shelf);
    Label("TOWELS  +  SOAP",{340,Y+55,177},14,"FFE7B4",90);
    Dress(TEXT("Room_TowelShelf"),{340,Y+11,136},Mark);
    Parts.Tray=Part(NewObject<USceneComponent>(this),{340,Y+81,53});
    Mark=BuiltParts.Num();
    Box({0,0,0},{146,53,5},"224249",NAME_None,Parts.Tray,nullptr,false);
    for(double Edge:{-71.,71.})
        Box({Edge,0,6},{4,53,11},"2F666C",NAME_None,Parts.Tray,nullptr,false);
    Box({0,25,4},{146,3,8},"C38B52",NAME_None,Parts.Tray,nullptr,false);
    Dress(TEXT("Room_Tray"),{340,Y+81,53},Mark,Parts.Tray);
    Parts.Tray->SetVisibility(false,true);
    Parts.Stack=Part(NewObject<USceneComponent>(this),{310,Y+28,112});
    Parts.Soap=Part(NewObject<USceneComponent>(this),{372,Y+28,112});
    Mark=BuiltParts.Num();
    for(int j=0;j<3;++j)
    {
        Box({0,0,-13.+j*14},{57,39,13},j==1?"A1CFC1":"FFF1DA",Shelf,Parts.Stack);
        Box({-17,0,-13.+j*14},{3,39.5,13.3},"539993",Shelf,Parts.Stack);
    }
    Dress(TEXT("Room_TowelStack"),{310,Y+28,112},Mark,Parts.Stack);
    Mark=BuiltParts.Num();
    for(double X:{-11.,11.})
    {
        Box({X,0,-5},{16,16,31},X<0?"40AEA7":"F2AE59",Shelf,Parts.Soap,Tube);
        Box({X,0,14},{8,8,8},"F6E6CB",Shelf,Parts.Soap,Tube);
        Box({X,8,-6},{11,2,14},"FFF1D3",Shelf,Parts.Soap);
    }
    Dress(TEXT("Room_SoapPair"),{372,Y+28,112},Mark,Parts.Soap);
    if(Index==0)
    {
        // Folded terry cloth. The local X axis sits normal to the surface.
        Cloth=Part(NewObject<USceneComponent>(this),{0,0,0});
        Mark=BuiltParts.Num();
        for(int j=0;j<3;++j)
            Box({-j*.95,j*.65,0},{1.2,24.-j,20.},j==1?"19758A":"57C5C5",NAME_None,Cloth,nullptr,false);
        for(double Edge:{-7.,-5.,8.})
            Box({-2.6,1.,Edge},{.25,22.,.85},"FCE7AD",NAME_None,Cloth,nullptr,false);
        for(int j=0;j<16;++j)
            Box({-1.,j*1.45-10.,-10.5},{1,1.,2.+j%3*.65},"45AEAE",NAME_None,Cloth,nullptr,false);
        Dress(TEXT("Room_Cloth"),{0,0,0},Mark,Cloth);
        Cloth->SetVisibility(false,true);
    }
    ShowGroup(Parts.Trash,false);
    ShowGroup(Parts.Can,false);
    ShowGroup(Parts.Carton,false);
    ShowGroup(Parts.Grime,false);
}

