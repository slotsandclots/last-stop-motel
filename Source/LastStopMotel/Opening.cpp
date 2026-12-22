#include "MotelSite.h"
#include "OpeningPlan.h"
#include "OpeningSound.h"
#include "MotelSound.h"
#include "VoiceBook.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Animation/AnimSequence.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundWaveProcedural.h"

// The opening cinematic: the new owner's pickup pulls in at dawn, they look over the wreck they bought,
// and a time-lapse fixes it up into the motel the player starts with. OpeningPlan.h says where everything
// is at each second. The set is built when the cinematic starts and taken away when it ends, so the
// game itself carries none of it, apart from the pickup until the player looks away. Nothing on the set has collision.

namespace
{
    // The colours of the set. Named, so they stay out of the other files Unreal compiles together with this one.
    namespace OpeningPaint
    {
        const TCHAR* Rust=TEXT("8E4B32");
        const TCHAR* Cream=TEXT("EFE3C6");
        const TCHAR* Teal=TEXT("3E8E8C");
        const TCHAR* Chrome=TEXT("C9D1CF");
        const TCHAR* Dark=TEXT("23262B");
        const TCHAR* Wood=TEXT("8A5634");
        const TCHAR* OldWood=TEXT("7B6A58");
    }
    // Where the sign's O hangs from while it is loose, and how far below that its middle is.
    const FVector LetterHook(-291,-512,326);
    constexpr double LetterDrop=43;
    // Where the O belongs, from that hook.
    const FVector LetterHome(5,-6,11);
    // How far through its repair the O is home, and the finished word takes over from it.
    constexpr double LetterLands=.6;
    // How a run-down piece goes: pulled off and dropped, shrunk away, lifted off, put back straight, or tossed aside.
    namespace OpeningWay { enum EWay : uint8 { Drop, Shrink, Lift, Straighten, Toss }; }
    // How long each repair takes to happen. It has to be over before the next one starts.
    constexpr double RepairSeconds=.33;
    double Repaired(int32 Item, double T) { return FOpeningPlan::Clamp01((T-FOpeningPlan::FixedAt(Item))/RepairSeconds); }

    // The modelled pickup and owner. Tools/ImportOpening.py imports ArtSource/Opening into /Game/Art/Opening.
    template<class T> T* OpeningAsset(const TCHAR* Folder, const TCHAR* Name)
    {
        const FString Path=FString::Printf(TEXT("/Game/Art/Opening/%s%s.%s"),Folder,Name,Name);
        if(T* Loaded=FindObject<T>(nullptr,*Path)) return Loaded;
        return LoadObject<T>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
}

USceneComponent* AMotelSite::SetPiece(FVector P, USceneComponent* Parent)
{
    return Part(NewObject<USceneComponent>(this),P,Parent?Parent:OpeningSet.Root.Get());
}

void AMotelSite::PlayOpening()
{
    if(InOpening() || Working() || FameCardUp()) return;
    DropParkedTruck();
    OpeningSet.Root=Part(NewObject<USceneComponent>(this),FVector::ZeroVector);
    // Put away what the game shows on its first morning, and remember exactly what was put away.
    auto Hide=[this](USceneComponent* C,bool bLabel=false)
    {
        if(!C) return;
        TArray<USceneComponent*> Parts;
        C->GetChildrenComponents(true,Parts);
        Parts.Add(C);
        for(USceneComponent* Each:Parts)
            if(!Each->bHiddenInGame)
            {
                Each->SetHiddenInGame(true);
                (bLabel?OpeningSet.HiddenLabels:OpeningSet.Hidden).Add(Each);
            }
    };
    for(auto& Rig:Figures) Hide(Rig.Body);
    Hide(KeeperRig.Body);
    Hide(ClerkRig.Body);
    Hide(RunnerRig.Body);
    Hide(HandyRig.Body);
    for(auto& Rig:ParcelRigs) Hide(Rig.Root);
    for(int32 I=0;I<SiteWork::Count;++I) { Hide(WorkBoards[I],true); Hide(WorkDone[I],true); }
    for(auto& Card:MachineCards) Hide(Card,true);
    for(auto& Fixture:Fixtures) Hide(Fixture.Sign,true);
    for(auto& Rail:FrontFence) Hide(Rail);
    for(auto& Bay:FrontBays) Hide(Bay);
    // Watched again later: what the owner has added since, and an event in the lot, where the pickup drives in.
    for(auto& Rig:SuiteRigs) Hide(Rig,true);
    for(auto& Rig:GoldRigs) Hide(Rig,true);
    Hide(FameBanner,true);
    if(EventPlaques) Hide(EventPlaques->GetAttachParent(),true);
    for(auto& Rig:EventCrates) Hide(Rig,true);
    for(auto& Rig:EventHeaps) Hide(Rig,true);
    for(auto& Rig:EventSets) Hide(Rig,true);
    for(auto& Rig:EventDays) Hide(Rig,true);
    Hide(EventBunting,true);
    // Fireworks still in the air wait, and a blinking roadside sign isn't caught in a dark moment.
    for(auto& Spark:FameSparks) Hide(Spark,true);
    for(auto& Bit:FameConfetti) Hide(Bit,true);
    SignLetters->SetVisibility(true);
    // Nobody is staying: the station wagon outside Room 104 goes. Its parts hang straight off the motel and nothing
    // else stands in that stall, so where a part is says whether it belongs to the car.
    TArray<UStaticMeshComponent*> Shapes;
    GetComponents(Shapes);
    for(UStaticMeshComponent* C:Shapes)
    {
        if(C->GetAttachParent()!=GetRootComponent()) continue;
        const FVector P=C->GetRelativeLocation();
        if(P.X>-815 && P.X<-335 && P.Y>1390 && P.Y<1595 && P.Z>-1 && P.Z<170) Hide(C);
    }
    // The power is off until the last repair.
    TArray<UPointLightComponent*> Lamps;
    GetComponents(Lamps);
    for(UPointLightComponent* Lamp:Lamps) Hide(Lamp);
    // Something big close to the camera would hide the motel behind it a frame too long.
    if(IConsoleVariable* Culling=IConsoleManager::Get().FindConsoleVariable(TEXT("r.AllowOcclusionQueries")))
    {
        OldCulling=Culling->GetInt();
        Culling->Set(0,ECVF_SetByCode);
    }
    BuildOpeningTruck();
    BuildOpeningOwner();
    BuildOpeningWreck();
    LightSignBulbs(false);
    // Whoever was talking stops, and the owner may say their lines again.
    AMotelSound::ForgetLine(this,true);
    OpeningTime=0;
    ApplySpeed();
    MoveOpening();
    SetActorTickEnabled(true);
}

void AMotelSite::BuildOpeningTruck()
{
    using namespace OpeningPaint;
    auto& Set=OpeningSet;
    Set.Truck=SetPiece(FVector::ZeroVector);
    USceneComponent* Body=Set.TruckBody=SetPiece({0,0,48},Set.Truck);
    if(!DressOpeningTruck())
    {
        auto Slab=[&](FVector P,FVector D,const TCHAR* Hex,FRotator R=FRotator::ZeroRotator,USceneComponent* Parent=nullptr)
        {
            // Heights are from the ground, so the body's own lift comes off.
            auto* C=Box(Parent?P:P-FVector(0,0,48),D,Hex,NAME_None,Parent?Parent:Body,nullptr,false);
            C->SetRelativeRotation(R);
            return C;
        };
        auto Round=[&](FVector P,FVector D,const TCHAR* Hex,UStaticMesh* Shape,FRotator R=FRotator::ZeroRotator)
        {
            auto* C=Box(P-FVector(0,0,48),D,Hex,NAME_None,Body,Shape,false);
            C->SetRelativeRotation(R);
            return C;
        };
        // An old two-tone pickup: teal over cream, with one replacement fender in primer and rusty sills.
        Slab({0,0,46},{488,150,16},Dark);
        Slab({172,0,82},{150,176,46},Teal);
        Slab({168,0,107},{146,160,8},Teal);
        Slab({172,0,112},{120,60,4},Teal);
        Slab({172,0,66},{152,180,16},Cream);
        // The cab is open behind the driver's door, down to a dark floor.
        Slab({26,38,72},{146,104,46},Teal);
        Slab({26,39,62},{148,106,14},Cream);
        Slab({26,-50,53},{146,76,8},TEXT("2B2523"));
        for(double X:{93.,-42.}) Slab({X,-87,78},{X>0?12.:10.,8,50},Teal);
        Slab({26,0,51},{146,182,6},Rust);
        Slab({12,38,98},{116,96,10},Teal);
        // Cab: roof, pillars and glass. The windscreen is left open so the driver can be seen.
        Slab({6,0,194},{128,168,9},Cream);
        Slab({4,0,200},{104,146,6},Cream);
        for(double Side:{-1.,1.})
        {
            Slab({82,Side*80,147},{9,8,100},Teal,FRotator(18,0,0));
            Slab({-53,Side*80,146},{10,9,96},Teal);
            Slab({98,Side*98,118},{8,16,12},Chrome);
            // Fenders over the wheels, bed walls and the chrome strip along the side.
            Slab({168,Side*89,88},{112,8,20},Side>0?TEXT("8D8A84"):Teal);
            Slab({-150,Side*88,86},{198,8,46},Teal);
            Slab({-150,Side*88,66},{198,10,12},Cream);
            Slab({-150,Side*88,111},{200,12,5},Chrome);
            Slab({-88,Side*91,60},{48,6,9},Rust);
            Round({250,Side*62,86},{8,26,26},TEXT("FFF2C4"),Ball);
            Round({246,Side*62,86},{31,31,7},Chrome,Tube,FRotator(90,0,0));
            Slab({-251,Side*76,80},{5,15,20},TEXT("B3261E"));
        }
        Slab({-57,0,122},{8,164,48},Teal);
        Slab({-55,0,166},{3,150,44},TEXT("35505C"));
        Slab({-20,0,76},{52,160,14},TEXT("6B4130"));
        Slab({-46,0,112},{12,160,52},TEXT("6B4130"));
        Slab({78,0,116},{22,164,24},TEXT("3A2C26"));
        Round({58,-42,128},{38,38,4},Dark,Tube,FRotator(-62,0,0));
        // Grille, bumpers and plates.
        Slab({248,0,86},{5,92,26},Dark);
        for(int32 I=0;I<4;++I) Slab({251,0,77.+I*6},{4,90,2.4},Chrome);
        Slab({256,0,58},{12,184,14},Chrome);
        Slab({-256,0,56},{11,180,12},Chrome);
        Slab({-263,0,72},{2,32,15},TEXT("F7C064"));
        Slab({-250,0,86},{6,170,44},Teal);
        Slab({-150,0,64},{196,168,6},TEXT("5B5F62"));
        // The driver's door is its own piece, hinged at the front.
        Set.Door=SetPiece({86,-90,0},Body);
        Slab({-62,0,34},{122,8,46},Teal,FRotator::ZeroRotator,Set.Door);
        Slab({-62,-1,16},{122,9,14},Cream,FRotator::ZeroRotator,Set.Door);
        Slab({-62,0,56},{122,6,4},Chrome,FRotator::ZeroRotator,Set.Door);
        Slab({-104,-6,42},{16,4,4},Chrome,FRotator::ZeroRotator,Set.Door);
        Slab({-122,0,96},{5,6,80},Teal,FRotator::ZeroRotator,Set.Door);
        // Everything they own, in the back: ladder, mattress, paint, a rolled rug and a cactus in a pot.
        // The cactus ends up by the reception door.
        Slab({-150,46,118},{188,20,96},TEXT("D9CDB4"),FRotator(0,0,12));
        for(int32 I=0;I<4;++I) Slab({-218.+I*46,38,120},{5,22,97},TEXT("B9A98A"),FRotator(0,0,12));
        for(double Side:{-13.,13.}) Slab({-120,-58+Side,132},{290,5,8},TEXT("F3AD3A"),FRotator(9,0,0));
        for(int32 I=0;I<8;++I) Slab({-242.+I*35,-58,112.5+I*5.6},{5,26,4},TEXT("F3AD3A"),FRotator(9,0,0));
        Round({-226,-12,80},{26,26,30},Cream,Tube);
        Round({-226,-12,96},{27,27,3},TEXT("1D8283"),Tube);
        Round({-196,-20,80},{26,26,30},Cream,Tube);
        Round({-196,-20,96},{27,27,3},TEXT("CD7342"),Tube);
        Round({-140,-4,80},{24,24,150},TEXT("B93F29"),Tube,FRotator(86,0,0));
        Round({-90,-22,84},{34,34,36},TEXT("B5603C"),Tube);
        Round({-90,-22,124},{17,17,62},TEXT("5E8C5A"),Tube);
        Round({-90,-22,155},{17,17,14},TEXT("6E9C66"),Ball);
        Round({-90,-4,128},{9,9,26},TEXT("5E8C5A"),Tube);
        Round({-90,-10,118},{9,9,14},TEXT("5E8C5A"),Tube,FRotator(0,0,90));
        // Wheels: 0 and 1 at the front turn with the steering.
        for(int32 I=0;I<4;++I)
        {
            const double Side=I%2?1.:-1.;
            USceneComponent* Hub=SetPiece({I<2?166.:-152.,Side*76,37},Set.Truck);
            Set.Wheels[I]=Hub;
            USceneComponent* Spin=SetPiece(FVector::ZeroVector,Hub);
            Set.Spins[I]=Spin;
            Box({0,0,0},{74,74,24},TEXT("1E1F22"),NAME_None,Spin,Tube,false)->SetRelativeRotation(FRotator(0,0,90));
            Box({0,Side*3,0},{44,44,22},Chrome,NAME_None,Spin,Tube,false)->SetRelativeRotation(FRotator(0,0,90));
            for(int32 K=0;K<3;++K)
                Box({0,Side*14,0},{40,2,6},TEXT("8D8A84"),NAME_None,Spin,nullptr,false)->SetRelativeRotation(FRotator(K*60,0,0));
        }
    }
    for(int32 I=0;I<2;++I)
    {
        auto* Beam=Glow({330,I?62.:-62.,70},2400,420,FColor(255,226,160));
        Beam->AttachToComponent(Set.Truck,FAttachmentTransformRules::KeepRelativeTransform);
        Set.Beams[I]=Beam;
    }
    // The dark patch where each tyre meets the ground, or it seems to hover in the low sun.
    for(int32 I=0;I<4;++I)
        for(int32 K=0;K<2;++K)
            Box({I<2?166.:-152.,I%2?76.:-76.,1.3+K*.3},{K?58.:92.,K?26.:40.,1.6},K?TEXT("121419"):TEXT("24272E"),NAME_None,Set.Truck,Ball,false)->SetCastShadow(false);
    for(auto& Puff:Set.Dust) Puff=MakeDust(TEXT("D2B48C"));
}

// One soft puff: a card with the see-through dust material Tools/ImportOpening.py makes. Without that material there
// is no dust at all, because a solid puff looks like a stone.
UStaticMeshComponent* AMotelSite::MakeDust(const TCHAR* Hex)
{
    auto& Set=OpeningSet;
    if(!Set.DustPaint) Set.DustPaint=OpeningAsset<UMaterialInterface>(TEXT("Materials/"),TEXT("M_Opening_Dust"));
    if(!Set.DustCard) Set.DustCard=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Set.DustPaint || !Set.DustCard) return nullptr;
    auto* C=NewObject<UStaticMeshComponent>(this);
    C->SetStaticMesh(Set.DustCard);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCastShadow(false);
    auto* Skin=UMaterialInstanceDynamic::Create(Set.DustPaint,this);
    Skin->SetVectorParameterValue(TEXT("Tint"),FLinearColor::FromSRGBColor(FColor::FromHex(Hex)));
    Skin->SetScalarParameterValue(TEXT("Alpha"),0.f);
    C->SetMaterial(0,Skin);
    Part(C,FVector::ZeroVector,Set.Root);
    C->SetVisibility(false);
    return C;
}

// Turns a puff to the camera, Wide centimetres across and as see-through as Alpha says.
void AMotelSite::MoveDust(UStaticMeshComponent* Puff,FVector At,double Wide,double Alpha,double Spin)
{
    if(!Puff) return;
    Puff->SetVisibility(Alpha>.01);
    if(Alpha<=.01) return;
    const FVector To=(OpeningEye-At).GetSafeNormal();
    const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)), Up=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(To.Z,-1.,1.)));
    Puff->SetRelativeLocationAndRotation(At,FRotator(Up-90.,Yaw,0));
    Puff->SetRelativeScale3D({Wide*.8/100.,Wide/100.,1.});
    auto* Skin=Cast<UMaterialInstanceDynamic>(Puff->GetMaterial(0));
    Skin->SetScalarParameterValue(TEXT("Alpha"),float(Alpha));
    Skin->SetScalarParameterValue(TEXT("Spin"),float(Spin));
}

// The modelled pickup, on the same moving parts as the plain one. False when it was never imported.
bool AMotelSite::DressOpeningTruck()
{
    auto& Set=OpeningSet;
    UStaticMesh* Meshes[5];
    const TCHAR* Names[5]={TEXT("SM_PickupBody"),TEXT("SM_PickupDoor"),TEXT("SM_PickupWheel"),TEXT("SM_PickupCargo"),TEXT("SM_Cactus")};
    if(bShowPlaceholders) return false;
    for(int32 I=0;I<5;++I)
        if(!(Meshes[I]=OpeningAsset<UStaticMesh>(TEXT(""),Names[I]))) return false;
    auto Add=[this](UStaticMesh* Mesh,FVector P,USceneComponent* On,double Yaw=0)
    {
        auto* C=NewObject<UStaticMeshComponent>(this);
        C->SetStaticMesh(Mesh);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part(C,P,On);
        C->SetRelativeRotation(FRotator(0,Yaw,0));
    };
    // The models stand on the ground, so the body's own lift comes off.
    Add(Meshes[0],{0,0,-48},Set.TruckBody);
    Add(Meshes[3],{0,0,-48},Set.TruckBody);
    Add(Meshes[4],{-96,-45,20},Set.TruckBody,35);
    Set.Door=SetPiece({86,-90,0},Set.TruckBody);
    Add(Meshes[1],{0,0,-48},Set.Door);
    for(int32 I=0;I<4;++I)
    {
        const bool Right=I%2==1;
        Set.Wheels[I]=SetPiece({I<2?166.:-152.,Right?76.:-76.,37},Set.Truck);
        Set.Spins[I]=SetPiece(FVector::ZeroVector,Set.Wheels[I]);
        Add(Meshes[2],FVector::ZeroVector,Set.Spins[I],Right?0:180);
    }
    return true;
}

// The modelled owner, who plays clips made for this scene. False when they were never imported.
bool AMotelSite::DressOpeningOwner()
{
    auto& Set=OpeningSet;
    if(bShowPlaceholders) return false;
    USkeletalMesh* Mesh=OpeningAsset<USkeletalMesh>(TEXT(""),TEXT("SK_Owner"));
    if(!Mesh) return false;
    for(const TCHAR* Name:{TEXT("A_Drive"),TEXT("A_Arrive"),TEXT("A_Hammer"),TEXT("A_Ladder"),TEXT("A_Pull"),TEXT("A_Pry"),TEXT("A_Cheer")})
    {
        UAnimSequence* Clip=OpeningAsset<UAnimSequence>(TEXT("Anims/"),Name);
        if(!Clip)
        {
            Set.Clips.Empty();
            return false;
        }
        Set.Clips.Add(FName(Name),Clip);
    }
    auto* Art=NewObject<USkeletalMeshComponent>(this);
    Art->SetSkeletalMeshAsset(Mesh);
    Art->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Art->SetGenerateOverlapEvents(false);
    Art->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    // A_Arrive walks up to ten metres from its origin, so the owner must not be culled by where they started.
    Art->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Art->SetBoundsScale(14.f);
    Set.Owner=SetPiece(FVector::ZeroVector);
    Part(Art,FVector::ZeroVector,Set.Owner);
    Set.Actor=Art;
    return true;
}

void AMotelSite::MoveOpeningActor(const FOpeningTruck& Car)
{
    auto& Set=OpeningSet;
    const FOpeningAct Act=FOpeningPlan::Act(OpeningTime);
    if(Act.Riding) Set.Owner->SetRelativeLocationAndRotation(Car.Spot,FRotator(-Car.Dip,Car.Yaw,0));
    else Set.Owner->SetRelativeLocationAndRotation(Act.Mark,FRotator(0,Act.Yaw,0));
    const FName Clip(Act.Clip);
    if(Set.Playing!=Clip)
    {
        Set.Actor->PlayAnimation(*Set.Clips.Find(Clip),false);
        Set.Actor->SetPlayRate(0.f);
        Set.Playing=Clip;
    }
    Set.Actor->SetPosition(float(Act.Time),false);
    // Whatever isn't in their hand is folded away with its bone.
    auto Hold=[&](const TCHAR* Bone,bool bShow)
    {
        if(bShow) Set.Actor->UnHideBoneByName(Bone); else Set.Actor->HideBoneByName(Bone,PBO_None);
    };
    Hold(TEXT("toolbox"),FOpeningPlan::Toolbox(OpeningTime));
    Hold(TEXT("hammer"),Act.Hammer);
}

void AMotelSite::BuildOpeningOwner()
{
    using namespace OpeningPaint;
    OpeningSet.Fill=Glow({FOpeningPlan::StandX+210,FOpeningPlan::StandY-40,172},0,520,FColor(255,214,170));
    OpeningSet.Fill->AttachToComponent(OpeningSet.Root,FAttachmentTransformRules::KeepRelativeTransform);
    if(DressOpeningOwner()) return;
    auto& Set=OpeningSet;
    // Work clothes and a cap pulled low: this is the player, so the face stays in the shade of the brim.
    const TCHAR* Skin=TEXT("B9805A");
    const TCHAR* Jacket=TEXT("3F6280");
    const TCHAR* Seam=TEXT("33506A");
    const TCHAR* Jeans=TEXT("39424F");
    const TCHAR* Boot=TEXT("7A4A2C");
    const TCHAR* Cap=TEXT("B93F29");
    const TCHAR* Hair=TEXT("3A2620");
    Set.Owner=SetPiece(FVector::ZeroVector);
    auto Round=[&](USceneComponent* On,FVector P,FVector D,const TCHAR* Hex,FRotator R=FRotator::ZeroRotator)
    {
        Box(P,D,Hex,NAME_None,On,Ball,false)->SetRelativeRotation(R);
    };
    auto Trim=[&](USceneComponent* On,FVector P,FVector D,const TCHAR* Hex,FRotator R=FRotator::ZeroRotator)
    {
        Box(P,D,Hex,NAME_None,On,nullptr,false)->SetRelativeRotation(R);
    };
    auto Limb=[&](USceneComponent* On,FVector P,double Thick,double Long,const TCHAR* Hex)
    {
        Box(P,{Thick,Thick,Long},Hex,NAME_None,On,Tube,false);
    };
    // Hips stay with the legs; the torso bends at the waist.
    Round(Set.Owner,{0,0,90},{29,38,30},Jeans);
    Box({0,0,98},{28,36,6},TEXT("5A3A26"),NAME_None,Set.Owner,Tube,false);
    Trim(Set.Owner,{14,0,98},{2,6,5},TEXT("E6B04C"));
    USceneComponent* Torso=Set.Torso=SetPiece({0,0,98},Set.Owner);
    Round(Torso,{0,0,14},{30,40,40},Jacket);
    Round(Torso,{0,0,30},{32,47,42},Jacket);
    Trim(Torso,{15.4,0,20},{2,2.4,40},TEXT("EADFC8"));
    Trim(Torso,{0,0,-1},{29,37,5},Seam);
    for(double Side:{-1.,1.})
    {
        Trim(Torso,{14.6,Side*10,32},{3,10,9},Seam);
        Trim(Torso,{9,Side*7,48},{12,9,5},Seam,FRotator(0,0,Side*28));
    }
    // A small pack on the back.
    Trim(Torso,{-20,0,24},{15,30,38},TEXT("A98046"));
    Trim(Torso,{-28,0,18},{4,22,18},TEXT("8C6737"));
    Round(Torso,{-20,0,44},{15,30,10},TEXT("8C6737"));
    USceneComponent* Head=Set.Head=SetPiece({1,0,48},Torso);
    Limb(Head,{0,0,3},13,14,Skin);
    Round(Head,{1,0,20},{27,26,33},Skin);
    Round(Head,{-5,0,20},{25,29,30},Hair);
    Round(Head,{0,0,29},{31,30,22},Cap);
    Trim(Head,{0,0,27},{29,28.4,4},TEXT("9E3423"));
    Round(Head,{17,0,26.5},{25,25,4},TEXT("9E3423"),FRotator(-9,0,0));
    Trim(Head,{14.8,0,33},{2,11,7},Cream,FRotator(12,0,0));
    Round(Head,{14.6,0,18},{5,4.4,6},Skin);
    for(double Side:{-1.,1.})
    {
        Round(Head,{13.2,Side*5.4,20.5},{2.4,3,3.8},TEXT("25202A"));
        Round(Head,{1,Side*13.4,19},{6,3.6,8},Skin);
        // Half a smile, more on one side.
        Round(Head,{12.5,Side*2.3,Side>0?10.9:10.3},{3,5.4,1.7},TEXT("7E4636"),FRotator(0,0,-Side*(Side>0?20.:7.)));
        Round(Head,{12.6,Side*5.6,24},{2.6,6.4,1.6},Hair);
    }
    for(int32 J=0;J<2;++J)
    {
        const double Side=J?1.:-1.;
        USceneComponent* Arm=Set.Arms[J]=SetPiece({0,Side*22,41},Torso);
        Round(Arm,{0,0,-1},{19,17,19},Jacket);
        Limb(Arm,{0,0,-14},13,28,Jacket);
        USceneComponent* Fore=Set.Fores[J]=SetPiece({0,0,-29},Arm);
        Round(Fore,{0,0,0},{14,14,14},Jacket);
        Limb(Fore,{0,0,-10},12,20,Jacket);
        Box({0,0,-20},{13,13,4},Seam,NAME_None,Fore,Tube,false);
        Round(Fore,{1,0,-27},{10,8,14},Skin);
        USceneComponent* Leg=Set.Legs[J]=SetPiece({0,Side*9.5,86},Set.Owner);
        Limb(Leg,{0,0,-19},17,40,Jeans);
        USceneComponent* Shin=Set.Shins[J]=SetPiece({0,0,-40},Leg);
        Round(Shin,{0,0,0},{17,17,17},Jeans);
        Limb(Shin,{0,0,-16},15,32,Jeans);
        Box({0,0,-31},{17,17,5},TEXT("66758A"),NAME_None,Shin,Tube,false);
        Limb(Shin,{0,0,-36},12.5,10,Boot);
        Round(Shin,{5,0,-41},{29,13,13},Boot);
        Trim(Shin,{4.5,0,-45},{27,11.5,3},TEXT("D9C39A"));
    }
    // The toolbox hangs from the right hand.
    USceneComponent* Kit=Set.Toolbox=SetPiece({2,0,-32},Set.Fores[1]);
    Trim(Kit,{0,0,-3},{22,3,3},Dark);
    for(double X:{-10.,10.}) Trim(Kit,{X,0,-8},{3,3,10},Dark);
    Trim(Kit,{0,0,-23},{46,19,22},TEXT("C4402F"));
    Trim(Kit,{0,0,-15},{47,20,2},TEXT("8E2A1E"));
    for(double X:{-13.,13.}) Trim(Kit,{X,-10,-15},{5,2,6},Chrome);
}

void AMotelSite::BuildOpeningWreck()
{
    using namespace OpeningPaint;
    auto& Set=OpeningSet;
    // Each repair is one group, so the time-lapse can take it away in one go.
    const FVector At[OpeningWreck::Count]={{-620,-585,0},{-40,-380,110},{-30,230,120},{-30,690,120},{-30,1230,140},
        {-700,300,0},{-250,900,0},{-235,330,250},{-300,-493,330},{0,0,0}};
    for(int32 I=0;I<OpeningWreck::Count;++I) Set.Wreck[I]=SetPiece(At[I]);
    // How the pieces that follow go when they are put right.
    uint8 Way=OpeningWay::Lift;
    // Whether it moves with the owner's hands before it goes.
    bool bHeld=false;
    auto Keep=[&](int32 Item,USceneComponent* C)
    {
        FOpeningBit Bit;
        Bit.Part=C;
        Bit.Spot=C->GetRelativeLocation();
        Bit.Turn=C->GetRelativeRotation();
        Bit.Size=C->GetRelativeScale3D();
        Bit.Item=Item;
        Bit.Way=Way;
        Bit.bHeld=bHeld;
        Set.Bits.Add(Bit);
        return C;
    };
    // Long thin boards across the doors and windows get the modelled plank and its own wood, stretched to their size.
    UStaticMesh* const Planks[2]={OpeningAsset<UStaticMesh>(TEXT(""),TEXT("SM_PlankA")),OpeningAsset<UStaticMesh>(TEXT(""),TEXT("SM_PlankB"))};
    auto Plank=[&](const FVector& D,const TCHAR* Hex) -> UStaticMesh*
    {
        if(D.X>6 || D.Y<100 || D.Z<15 || D.Z>24) return nullptr;
        return Hex==OldWood?Planks[0]:Hex==Wood?Planks[1]:nullptr;
    };
    auto On=[&](int32 Item,FVector P,FVector D,const TCHAR* Hex,FRotator R=FRotator::ZeroRotator,UStaticMesh* Shape=nullptr)
    {
        auto* C=Box(P-At[Item],D,Hex,NAME_None,Set.Wreck[Item],Shape?Shape:Plank(D,Hex),false);
        if(!Shape && Plank(D,Hex)) C->SetMaterial(0,nullptr);
        C->SetRelativeRotation(R);
        Keep(Item,C);
        return C;
    };
    // A holder for pieces that go together. What is on it can still swing by itself.
    auto Group=[&](int32 Item,FVector P) { return Keep(Item,SetPiece(P-At[Item],Set.Wreck[Item])); };
    using namespace OpeningWreck;
    // The for-sale board swings on two chains from its post, with a sold sticker under the words.
    Way=OpeningWay::Toss;
    bHeld=true;
    USceneComponent* Post=Group(SaleBoard,{-620,-585,0});
    Set.Board=SetPiece({-9,-4,168},Post);
    bHeld=false;
    auto Hang=[&](USceneComponent* From,FVector P,FVector D,const TCHAR* Hex,FRotator R=FRotator::ZeroRotator,UStaticMesh* Shape=nullptr)
    {
        auto* C=Box(P,D,Hex,NAME_None,From,Shape?Shape:Plank(D,Hex),false);
        if(!Shape && Plank(D,Hex)) C->SetMaterial(0,nullptr);
        C->SetRelativeRotation(R);
    };
    Hang(Post,{0,0,87},{9,9,180},OldWood,FRotator(0,0,3));
    Hang(Post,{-5,-4,172},{8,136,9},OldWood,FRotator(0,0,3));
    for(double Y:{-46.,46.}) Hang(Set.Board,{0,Y,-6},{2,2,14},Chrome);
    Hang(Set.Board,{0,0,-47},{3,124,76},TEXT("5E3828"));
    Hang(Set.Board,{-1,0,-47},{3,117,69},TEXT("F4EDDB"));
    Label(TEXT("FOR SALE"),{-3.2,0,-27},20,TEXT("B23A26"),180,Set.Board);
    Label(TEXT("AS IS. VERY AS IS."),{-3.2,0,-44},8,TEXT("2A1E12"),180,Set.Board);
    Hang(Set.Board,{-3,0,-64},{1.5,66,22},TEXT("B93F29"),FRotator(0,0,-5));
    Label(TEXT("SOLD"),{-4.4,0,-64},18,TEXT("FFF5C8"),180,Set.Board)->SetRelativeRotation(FRotator(0,180,5));
    // Reception: planks across the doorway.
    Way=OpeningWay::Drop;
    // The top one has a single nail left, at its right end.
    Set.Planks[0]=SetPiece(FVector::ZeroVector,Group(Entrance,{-18,-266,192}));
    Hang(Set.Planks[0],{0,-114,0},{5,250,22},OldWood);
    On(Entrance,{-24,-380,52},{5,250,22},OldWood,FRotator(0,0,4));
    // The owner pulls this one off, with the notice on it.
    bHeld=true;
    Way=OpeningWay::Toss;
    USceneComponent* Across=Group(Entrance,{-24,-380,146});
    bHeld=false;
    Way=OpeningWay::Drop;
    Hang(Across,FVector::ZeroVector,{5,246,22},Wood,FRotator(0,0,-8));
    USceneComponent* Sorry=SetPiece({-5,8,-6},Across);
    Sorry->SetRelativeRotation(FRotator(0,0,-4));
    Hang(Sorry,FVector::ZeroVector,{2,84,40},TEXT("EFE8D6"));
    Label(TEXT("SORRY"),{-2,0,8},15,TEXT("B23A26"),180,Sorry);
    Label(TEXT("WE'RE CLOSED"),{-2,0,-8},8.5f,TEXT("2A1E12"),180,Sorry);
    // Cardboard over the OPEN sign in the office window.
    On(Entrance,{-10,-183,172},{4,78,40},TEXT("B08A5E"),FRotator(0,0,3));
    // Boarded windows, broken blinds and dust streaks down each front.
    const int32 Fronts[3]={Room101,Room102,Room103};
    for(int32 K=0;K<3;++K)
    {
        const int32 Item=Fronts[K];
        const double Y=MotelPlan::RoomY(K), Flip=K%2?-1.:1.;
        if(K) On(Item,{-31,Y+310,184},{4,230,20},K==1?Wood:OldWood,FRotator(0,0,Flip*5));
        else
        {
            // This one is about to slip. It turns on the nail nearer its right end.
            Set.Planks[1]=SetPiece(FVector::ZeroVector,Group(Item,{-36,Y+378,187}));
            Hang(Set.Planks[1],{0,-62,0},{4,230,20},Wood);
            Hang(Set.Planks[1],{-2.6,0,0},{2,4,4},Chrome,FRotator::ZeroRotator,Ball);
        }
        // The boards at 101 and 103 come off in the owner's hands and are thrown aside.
        bHeld=K!=1;
        if(bHeld) Way=OpeningWay::Toss;
        On(Item,{-31,Y+310,148},{4,226,20},K==2?Wood:OldWood,FRotator(0,0,Flip*-7));
        bHeld=false;
        Way=OpeningWay::Drop;
        if(K!=2) On(Item,{-31,Y+310,112},{4,232,20},Wood,FRotator(0,0,Flip*3));
        Way=OpeningWay::Shrink;
        for(int32 S=0;S<6;++S)
        {
            const double Long=30+((S*37+K*23)%44);
            On(Item,{-10.6,Y+198+S*47,284-Long/2},{1.2,7.+(S*5+K*3)%11,Long},TEXT("A98A63"))->SetCastShadow(false);
        }
        // Drifted sand along the walkway.
        On(Item,{-34,Y+232+K*30,0},{70,210,22},TEXT("C39869"),FRotator::ZeroRotator,Ball);
        On(Item,{-150,Y+90,0},{90,150,12},TEXT("BE9263"),FRotator::ZeroRotator,Ball);
        Way=OpeningWay::Drop;
        On(Item,{-14,Y+310,47},{34,119,8},TEXT("8E4B32"));
    }
    // Room 101's door is boarded, 102's has slipped its rail, and 103 lost its number plate.
    On(Room101,{-26,100,150},{5,158,20},Wood,FRotator(0,0,-13));
    On(Room101,{-26,100,84},{5,156,20},OldWood,FRotator(0,0,9));
    // The slipped door falls away from the owner in one piece.
    Way=OpeningWay::Toss;
    USceneComponent* Slipped=Group(Room102,{-24,564,112});
    Way=OpeningWay::Drop;
    Hang(Slipped,FVector::ZeroVector,{6,112,206},TEXT("4E7F7C"),FRotator(0,0,7));
    Hang(Slipped,{-4,0,38},{3,78,74},TEXT("3D6A68"),FRotator(0,0,7));
    Hang(Slipped,{-4,6,-38},{3,78,46},TEXT("3D6A68"),FRotator(0,0,7));
    On(Room103,{-28,1022,60},{4,60,34},TEXT("224C50"),FRotator(0,0,28));
    // Weeds through the asphalt: tufts of thin blades, some green, most long dead.
    Way=OpeningWay::Shrink;
    FRandomStream R(77);
    for(int32 I=0;I<34;++I)
    {
        const double X=I<9?-160.-R.FRandRange(0.,40.):R.FRandRange(-1500.,-380.);
        const double Y=I<9?-60.+I*160:R.FRandRange(-760.,1500.);
        // Keep the pickup's way in and the owner's walk clear.
        if(I>=9 && FMath::Abs(Y+60)<330 && X>-1350) continue;
        const TCHAR* Hex=I%3?TEXT("A58B4F"):TEXT("6F7F4A");
        for(int32 B=0;B<6;++B)
        {
            const double Tall=R.FRandRange(16.,44.);
            On(Weeds,{X+R.FRandRange(-11.,11.),Y+R.FRandRange(-11.,11.),Tall*.42},{1.8,3.4,Tall},Hex,
                FRotator(R.FRandRange(-26.,26.),R.FRandRange(0.,180.),R.FRandRange(-26.,26.)));
        }
    }
    // The big dry clump the owner pulls up by the roots.
    bHeld=true;
    Way=OpeningWay::Toss;
    USceneComponent* Clump=Group(Weeds,{-560,250,0});
    bHeld=false;
    for(int32 I=0;I<18;++I)
    {
        const double Tall=R.FRandRange(34.,72.), Turn=I*137.5;
        Hang(Clump,FRotator(0,Turn,0).RotateVector({R.FRandRange(2.,12.),0,Tall*.46}),{1.8,3.6,Tall},I%4?TEXT("A58B4F"):TEXT("6F7F4A"),FRotator(-R.FRandRange(4.,24.),Turn,0));
    }
    Hang(Clump,{0,0,2},{34,34,14},TEXT("7A5B3C"),FRotator::ZeroRotator,Ball);
    Way=OpeningWay::Shrink;
    for(int32 I=0;I<15;++I)
    {
        // Cracks: broken dark lines wandering over the lot.
        const double X=-420.-I*66, Y=-520.+FMath::Fmod(I*347.,1500.);
        On(Weeds,{X,Y,-1.4},{3,96,1.2},TEXT("33363D"),FRotator(0,35.+(I%4)*31.,0))->SetCastShadow(false);
        On(Weeds,{X+38,Y+58,-1.4},{2.4,72,1.2},TEXT("33363D"),FRotator(0,(I%5)*24.-20.,0))->SetCastShadow(false);
    }
    Way=OpeningWay::Lift;
    // Junk by the walkway: tires, a mattress against the post, bottles, papers and a dead armchair.
    for(int32 I=0;I<3;++I)
    {
        On(Junk,{-262.+I*5,925.-I*4,12.+I*22},{72,72,22},TEXT("26272B"),FRotator::ZeroRotator,Tube);
        On(Junk,{-262.+I*5,925.-I*4,12.4+I*22},{38,38,22.6},TEXT("151619"),FRotator::ZeroRotator,Tube);
    }
    On(Junk,{-222,1080,62},{20,96,132},TEXT("C8BA9B"),FRotator(-17,0,4));
    On(Junk,{-233,1068,70},{3,40,30},TEXT("9C8762"),FRotator(-17,0,4));
    On(Junk,{-300,60,24},{70,72,30},TEXT("7A5A3E"),FRotator(0,28,0));
    On(Junk,{-272,75,58},{18,72,62},TEXT("7A5A3E"),FRotator(-9,28,0));
    for(double Side:{-34.,34.}) On(Junk,{-300-Side*.47,60+Side*.88,42},{68,14,16},TEXT("6B4C33"),FRotator(0,28,0));
    for(int32 I=0;I<16;++I)
    {
        const double X=-330.-R.FRandRange(0.,620.), Y=R.FRandRange(330.,1400.);
        if(I%4==0) On(Junk,{X,Y,3},{8,8,22},TEXT("4F7A4C"),FRotator(90,I*40.,0),Tube);
        else On(Junk,{X,Y,-.4},{20,27,1},I%2?TEXT("E4DAC2"):TEXT("CDBE9F"),FRotator(3,I*53.,2));
    }
    // A length of roof trim hanging off the canopy, a dangling gutter and a tarp over a hole in the roof.
    Way=OpeningWay::Straighten;
    On(Gutter,{-238,372,214},{9,330,40},TEXT("1D5557"),FRotator(0,0,20));
    On(Gutter,{-244,372,204},{5,330,7},TEXT("C08B3E"),FRotator(0,0,20));
    Way=OpeningWay::Shrink;
    On(Gutter,{-224,372,279},{26,300,40},TEXT("5A4636"));
    Way=OpeningWay::Drop;
    On(Gutter,{-232,1000,196},{10,10,168},TEXT("8D8A84"),FRotator(0,0,-14));
    // Out of sight behind the edge of the roof, so it goes without flying up into the picture.
    Way=OpeningWay::Shrink;
    On(Gutter,{180,640,310},{330,300,5},TEXT("3C6C9A"),FRotator(2,8,3));
    for(double X:{60.,300.}) On(Gutter,{X,640,318},{20,42,16},TEXT("A85B3E"),FRotator(0,20,0));
    // The sign: the O hangs by a wire, half the bulbs are dead, and a board covers VACANCY.
    Way=OpeningWay::Shrink;
    Set.Letter=SetPiece(LetterHook-At[Letters],Set.Wreck[Letters]);
    Hang(Set.Letter,FVector::ZeroVector,{4,6,6},TEXT("2B2430"),FRotator::ZeroRotator,Ball);
    Set.LetterWire=SetPiece(FVector::ZeroVector,Set.Letter);
    Hang(Set.LetterWire,{0,0,-9},{1.6,1.6,18},TEXT("2B2430"));
    Set.LetterFace=SetPiece({0,0,-LetterDrop},Set.Letter);
    Label(TEXT("O"),FVector::ZeroVector,72,TEXT("E8D9A8"),180,Set.LetterFace);
    for(auto& Spark:Set.Sparks)
    {
        Spark=Box({0,0,-200},{3,3,3},TEXT("FFB347"),NAME_None,Set.Root,nullptr,false);
        Spark->SetCastShadow(false);
        Spark->SetVisibility(false);
    }
    Set.SparkGlow=Glow(LetterHook+FVector(-45,0,0),0,420,FColor(255,196,120));
    Set.SparkGlow->AttachToComponent(Set.Root,FAttachmentTransformRules::KeepRelativeTransform);
    for(double Y:{-627.,-359.})
        for(int32 I=0;I<7;++I)
            if((I*3+(Y<-500?1:0))%4) On(Letters,{-289,Y,296.+I*26},{12,12,12},TEXT("4C4336"),FRotator::ZeroRotator,Ball);
    Way=OpeningWay::Drop;
    USceneComponent* Closed=SetPiece(FVector::ZeroVector,Group(Letters,{-291,-493,226}));
    Closed->SetRelativeRotation(FRotator(0,0,-5));
    Hang(Closed,FVector::ZeroVector,{5,206,44},OldWood);
    Label(TEXT("CLOSED"),{-3.5,0,0},30,TEXT("3B2E22"),180,Closed);
    Way=OpeningWay::Shrink;
    for(int32 I=0;I<5;++I)
        On(Letters,{-285.6,-610.+I*58,452.-14*(I%3)},{1,7.+I%3*4,40.+(I%3)*26},TEXT("8E3A26"))->SetCastShadow(false);
    Way=OpeningWay::Lift;
    // Lanterns to work by at night: one on the lot, one on the walkway and one by the ladders.
    const FVector Stands[UE_ARRAY_COUNT(Set.Lanterns)]={{-430,470,0},{-150,1010,0},{-420,-250,0}};
    for(int32 I=0;I<UE_ARRAY_COUNT(Set.Lanterns);++I)
    {
        USceneComponent* Rig=Set.LanternRigs[I]=SetPiece(Stands[I]);
        Hang(Rig,{0,0,4},{22,22,8},TEXT("B93F29"),FRotator::ZeroRotator,Tube);
        Hang(Rig,{0,0,19},{15,15,22},TEXT("FFF3CF"),FRotator::ZeroRotator,Tube);
        Hang(Rig,{0,0,32},{20,20,5},TEXT("B93F29"),FRotator::ZeroRotator,Tube);
        Set.Lanterns[I]=Glow(Stands[I]+FVector(-14,0,74),0,760,FColor(255,190,110));
        Set.Lanterns[I]->AttachToComponent(Set.Root,FAttachmentTransformRules::KeepRelativeTransform);
        Rig->SetVisibility(false,true);
    }
    // The sign's bulbs coming on one after another when the power is back.
    UMaterialInterface* Bright=OpeningAsset<UMaterialInterface>(TEXT("Materials/"),TEXT("M_Opening_Bulb"));
    for(int32 I=0;I<UE_ARRAY_COUNT(Set.Bulbs);++I)
    {
        Set.Bulbs[I]=Box({-293,I<7?-627.:-359.,I<7?296.+I*26:296.+(13-I)*26},{16,16,16},TEXT("FFD27A"),NAME_None,Set.Root,Ball,false);
        if(Bright) Set.Bulbs[I]->SetMaterial(0,Bright);
        Set.Bulbs[I]->SetCastShadow(false);
        Set.Bulbs[I]->SetVisibility(false);
    }
    // The front fence with the gap the pickup turns through. The rail either side has come down.
    const double End=2090+MotelPlan::NorthEnd-MotelPlan::FirstRooms*MotelPlan::RoomPitch;
    auto Rail=[&](double From,double To)
    {
        On(SaleBoard,{-1755,(From+To)/2,40},{18,To-From,88},TEXT("7F5540"));
        On(SaleBoard,{-1755,(From+To)/2,88},{25,To-From,10},TEXT("B89B72"));
    };
    Rail(-1138,-150);
    Rail(620,End-10);
    On(SaleBoard,{-1748,-90,24},{16,150,20},TEXT("7F5540"),FRotator(0,6,-14));
    On(SaleBoard,{-1772,560,12},{18,150,20},TEXT("7F5540"),FRotator(0,-17,4));
    for(auto& Puff:Set.Puffs) Puff=MakeDust(TEXT("B3A48E"));
    // The way in to the game: a warm lamp on the sign when the power comes back.
    Set.SignGlow=Glow({-420,-493,360},0,620,FColor(255,214,130));
    Set.SignGlow->AttachToComponent(Set.Root,FAttachmentTransformRules::KeepRelativeTransform);
    // The tumbleweed is a ball of bent twigs.
    Set.Weed=SetPiece({0,0,-300});
    for(int32 I=0;I<26;++I)
    {
        const FRotator Turn(R.FRandRange(-90.,90.),R.FRandRange(0.,360.),R.FRandRange(0.,180.));
        Box(Turn.RotateVector({0,0,R.FRandRange(8.,25.)}),{2.2,R.FRandRange(34.,56.),2.2},I%2?TEXT("9A7B4A"):TEXT("B4935C"),
            NAME_None,Set.Weed,nullptr,false)->SetRelativeRotation(Turn);
    }
    // Two ladders' worth of work for the time-lapse.
    Set.Ladder=SetPiece({0,0,0});
    for(double Side:{-19.,19.}) Box({0,Side,150},{5,5,310},TEXT("F3AD3A"),NAME_None,Set.Ladder,nullptr,false);
    for(int32 I=0;I<9;++I) Box({0,0,24.+I*32},{4,38,4},TEXT("F3AD3A"),NAME_None,Set.Ladder,nullptr,false);
}

// Never quite 0, because the engine may stop a silent sound for good.
float AMotelSite::OpeningLoudness() const { return FMath::Clamp(1.33f*AMotelSound::Loudness(this)*float(1.-.45*FOpeningPlan::Hush(OpeningTime)),.0008f,1.f); }

void AMotelSite::TickOpening(float Dt)
{
    // The sound starts with the first drawn frame, and a slow first frame never skips the story ahead.
    if(OpeningTime<=0)
    {
        auto* Wave=NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(FOpeningSound::Rate);
        Wave->NumChannels=1;
        Wave->Duration=INDEFINITELY_LOOPING_DURATION;
        Wave->bLooping=false;
        const TArray<int16> Track=FOpeningSound::Make();
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Track.GetData()),Track.Num()*int32(sizeof(int16)));
        // A paused game holds the track too, so it never runs ahead of the picture.
        OpeningSet.Sound=UGameplayStatics::CreateSound2D(this,Wave,OpeningLoudness(),1.f,0.f,nullptr,false,true);
        if(OpeningSet.Sound)
        {
            OpeningSet.Sound->SetUISound(false);
            OpeningSet.Sound->Play();
        }
    }
    // The pause screen's volume key works on the cinematic too.
    else if(OpeningSet.Sound) OpeningSet.Sound->SetVolumeMultiplier(OpeningLoudness());
    const double Was=OpeningTime;
    OpeningTime+=FMath::Clamp(Dt,.001f,.1f);
    // The owner's two lines, said where the camera is so they are heard straight on.
    auto Reached=[&](double At) { return Was<At && OpeningTime>=At; };
    if(Reached(FOpeningPlan::SighsAt)) AMotelSound::Say(this,FVoiceBook::Owner,FVoiceBook::OwnerSighs(),OpeningEye);
    if(Reached(FOpeningPlan::BeginsAt())) AMotelSound::Say(this,FVoiceBook::Owner,FVoiceBook::OwnerBegins(),OpeningEye);
    // The game's own first morning is back in place on the cut to the finished motel, and its boards and prices
    // while the cap has the screen dark, so nothing pops up in view.
    if(OpeningTime>=FOpeningPlan::JobStart(OpeningWreck::Power)) ShowGameAgain(OpeningTime<FOpeningPlan::EyesAt);
    // An event has the lot: the pickup is gone by the time the cap comes off the screen.
    const bool bLotTaken=Events.Booked();
    if(OpeningTime>=FOpeningPlan::EyesAt && bLotTaken && OpeningSet.Truck) OpeningSet.Truck->SetHiddenInGame(true,true);
    if(OpeningTime>=FOpeningPlan::Length) EndOpening(!bLotTaken); else MoveOpening();
}

void AMotelSite::MoveOpening()
{
    auto& Set=OpeningSet;
    const double T=OpeningTime;
    // Sun and sky.
    const FOpeningPlan::FSun Sun=FOpeningPlan::Sun(T,SunStrength,SkyStrength);
    SunLight->SetRelativeRotation(FRotator(Sun.Pitch,Sun.Yaw,0));
    SunLight->SetIntensity(float(Sun.Strength));
    SunLight->SetLightColor(Sun.Tint);
    SkyFill->SetIntensity(float(Sun.Sky));
    SkyFill->SetLightColor(Sun.SkyTint);
    if(SkyDome) SkyDome->SetSkyLuminanceFactor(Sun.Dome);
    // Pickup.
    const FOpeningTruck Car=FOpeningPlan::Truck(T);
    Set.Truck->SetVisibility(FOpeningPlan::TruckHere(T),true);
    Set.Truck->SetRelativeLocationAndRotation(Car.Spot,FRotator(0,Car.Yaw,0));
    const double Rattle=Car.Rolled<0?.7*FMath::Sin(Car.Rolled*.07):0.;
    Set.TruckBody->SetRelativeLocationAndRotation({0,0,48+Rattle},FRotator(-Car.Dip,0,Rattle*.35+Car.Rock));
    Set.Door->SetRelativeRotation(FRotator(0,Car.Door,0));
    for(int32 I=0;I<4;++I)
    {
        Set.Wheels[I]->SetRelativeRotation(FRotator(0,I<2?Car.Steer:0.,0));
        // Rolling forward tips the top of the wheel toward the nose.
        Set.Spins[I]->SetRelativeRotation(FRotator(-FMath::Fmod(Car.Rolled/37.*180./UE_PI,360.),0,0));
    }
    for(auto& Beam:Set.Beams) Beam->SetVisibility(Car.Lights);
    // Dust from the back wheels: each puff is left where it was made, swells, rises, drifts off and thins away.
    // Where the camera is, in the motel's own space. The last shot has no dust, so the game's own eyes needn't be exact.
    OpeningEye=FOpeningPlan::Camera(T,{FOpeningPlan::HomeX,FOpeningPlan::HomeY,FOpeningPlan::HomeZ},{FOpeningPlan::HomeX+97.,FOpeningPlan::HomeY+24.,FOpeningPlan::HomeZ},90).Eye;
    for(int32 I=0;I<DustPuffs;++I)
    {
        const double Life=1.9, Age=FMath::Fmod(T+I*Life/DustPuffs,Life), Born=T-Age, Old=Age/Life;
        const FOpeningTruck Then=FOpeningPlan::Truck(Born);
        const double Speed=(FOpeningPlan::ToGo(Born)-FOpeningPlan::ToGo(Born+.05))/.05;
        // Only a little off the tarmac, more from the verge on, and none once it has stopped.
        const double Thick=Born>0?FMath::Clamp(Speed/420.,0.,1.)*(Then.Spot.X<-1950?.4:1.):0.;
        const double Odd=FMath::Frac(I*.61803), Even=FMath::Frac(I*.75488);
        const double Alpha=.34*Thick*FOpeningPlan::Ease(0,.14,Old)*FMath::Square(1.-Old), Wide=55.+(150.+90.*Odd)*FMath::Sqrt(Old);
        const FVector Behind=FRotator(0,Then.Yaw,0).RotateVector({-190.-40.*Odd,(I%2?74.:-74.)+40.*(Even-.5),0});
        MoveDust(Set.Dust[I],Then.Spot+Behind+FVector(14.*Age,52.*Age,Wide*.3+26.*Even*Age),Wide,Alpha,Even+Age*.05);
    }
    // A soft warm light on faces and jobs that would be lost in the shade, as if off the motel's front.
    FVector Lamp=FVector::ZeroVector;
    double Bright=0;
    const bool bLamp=FOpeningPlan::Fill(T,Lamp,Bright);
    if(bLamp) Set.Fill->SetRelativeLocation(Lamp);
    Set.Fill->SetIntensity(bLamp?float(Bright):0.f);
    // Lanterns along the front come up as the light goes, so the work carries on through the night.
    for(int32 I=0;I<UE_ARRAY_COUNT(Set.Lanterns);++I)
        Set.Lanterns[I]->SetIntensity(T>=FOpeningPlan::JobStart(OpeningWreck::Room102) && T<FOpeningPlan::JobStart(OpeningWreck::Power)?float(3400.*Sun.Dim):0.f);
    for(auto& Lantern:Set.LanternRigs) Lantern->SetVisibility(T>=FOpeningPlan::JobStart(OpeningWreck::Room102) && T<FOpeningPlan::JobStart(OpeningWreck::Power),true);
    // Owner.
    const FOpeningPose Who=FOpeningPlan::Owner(T);
    Set.Owner->SetVisibility(FOpeningPlan::OwnerHere(T),true);
    if(Set.Actor) MoveOpeningActor(Car);
    else
    {
        Set.Owner->SetRelativeLocationAndRotation({Who.X,Who.Y,Who.Z},FRotator(0,Who.Yaw,0));
        Set.Torso->SetRelativeRotation(FRotator(-Who.Lean,0,0));
        Set.Head->SetRelativeRotation(FRotator(-Who.HeadDown,Who.HeadTurn,0));
        for(int32 J=0;J<2;++J)
        {
            const double Side=J?1.:-1.;
            Set.Arms[J]->SetRelativeRotation(FRotator(Who.Arm[J],0,-Side*Who.Out[J]));
            Set.Fores[J]->SetRelativeRotation(FRotator(Who.Elbow[J],0,Side*Who.In[J]));
            Set.Legs[J]->SetRelativeRotation(FRotator(Who.Leg[J],0,0));
            Set.Shins[J]->SetRelativeRotation(FRotator(Who.Knee[J],0,0));
        }
        Set.Toolbox->SetVisibility(FOpeningPlan::Toolbox(T),true);
        Set.Toolbox->SetRelativeRotation(FRotator(-Who.Arm[1]-Who.Elbow[1]+Who.Lean,0,0));
    }
    Set.Ladder->SetVisibility(FOpeningPlan::Ladder(T),true);
    Set.Ladder->SetRelativeLocationAndRotation({Who.X+(Who.Z>0?30.:0.),Who.Y,0},FRotator(-7,0,0));
    MoveOpeningLoose();
    MoveOpeningRepairs();
    MoveOpeningBulbs();
    // The mended O takes its place among the letters the moment it is home, and its hook goes with it.
    const bool Whole=Repaired(OpeningWreck::Letters,T)>=LetterLands;
    if(Whole) Set.Letter->SetVisibility(false,true);
    if(Whole!=Set.SignWhole)
    {
        Set.SignWhole=Whole;
        SignLetters->SetText(FText::FromString(Whole?TEXT("MOTEL"):TEXT("M   TEL")));
    }
    const bool Lit=FOpeningPlan::SignLit(T);
    Set.SignGlow->SetIntensity(Lit?(Whole?float((2600+2600*FMath::Exp(-FMath::Max(0.,T-FOpeningPlan::FixedAt(OpeningWreck::Power))*1.6))*(T<FOpeningPlan::EyesAt?1.:0.)):900.f):0.f);
    double Roll=0;
    const FVector Weed=FOpeningPlan::Tumbleweed(T,Roll);
    Set.Weed->SetVisibility(FOpeningPlan::ShotAt(T)==OpeningShot::Look,true);
    Set.Weed->SetRelativeLocationAndRotation(Weed,FRotator(0,0,Roll));
}

// The wind, and what gives way while the owner looks round.
void AMotelSite::MoveOpeningLoose()
{
    auto& Set=OpeningSet;
    const double T=OpeningTime;
    // The for-sale board creaks on its chains, mostly pushed toward the road.
    Set.Board->SetRelativeRotation(FRotator(-5.-4.5*FMath::Sin(T*1.9)-2.*FMath::Sin(T*3.1+.6),2.*FMath::Sin(T*1.3),1.8*FMath::Sin(T*1.5+1.)));
    // Reception's top plank drops at one end as the owner finishes looking, and knocks twice on the step.
    const double Drop=T-FOpeningPlan::Start(OpeningShot::Look+1)+1.4, Fall=.42;
    double Lean=6;
    if(Drop>=Fall) Lean=-44.+8.*FMath::Abs(FMath::Sin((Drop-Fall)*9.))*FMath::Exp(-(Drop-Fall)*4.);
    else if(Drop>0) Lean=6.-50.*FMath::Square(Drop/Fall);
    Set.Planks[0]->SetRelativeRotation(FRotator(0,0,Lean));
    // Room 101's top plank slips a little, holds, then swings down to hang from its last nail.
    const double Slip=T-FOpeningPlan::Start(OpeningShot::Boards)-.15, Swing=Slip-.35;
    Lean=5.-10.*FOpeningPlan::Ease(0,.12,Slip);
    if(Swing>0) Lean=-90.+85.*FMath::Exp(-Swing*1.2)*FMath::Cos(Swing*4.6);
    Set.Planks[1]->SetRelativeRotation(FRotator(0,0,Lean));
    // The sign spits sparks where the O came off, and the O jumps with each one.
    const double Since=T-FOpeningPlan::Start(OpeningShot::Sign);
    double Flash=0, Kick=0;
    int32 I=0;
    for(double At:{.45,.62,1.2})
    {
        const double Age=Since-At, Life=.6;
        const bool bOn=Age>=0 && Age<Life;
        // One short pulse for each burst: a real strobe would be hard on some eyes.
        if(bOn) Flash=FMath::Max(Flash,FMath::Square(1.-Age/Life));
        if(Age>0) Kick+=7.*FMath::Exp(-Age*1.8)*FMath::Sin(Age*6.);
        for(int32 K=0;K<4;++K,++I)
        {
            const double Odd=FMath::Frac(I*.61803), Even=FMath::Frac(I*.75488);
            Set.Sparks[I]->SetVisibility(bOn);
            if(!bOn) continue;
            const double Across=(Odd-.5)*170., Rise=20.+70.*Even, Left=1.-Age/Life;
            // A thin streak along the way it is flying.
            Set.Sparks[I]->SetRelativeLocationAndRotation(LetterHook+FVector(-6.-70.*Even*Age,Across*Age,Rise*Age-440.*Age*Age),
                FRotator(0,0,FMath::RadiansToDegrees(FMath::Atan2(Across,Rise-880.*Age))));
            Set.Sparks[I]->SetRelativeScale3D({.011,.011,.07*Left+.01});
        }
    }
    Set.SparkGlow->SetIntensity(float(600.*Flash));
    // Its repair pulls it up to its place, where it rocks straight.
    const double Home=Repaired(OpeningWreck::Letters,T), Pull=FOpeningPlan::Ease(0,LetterLands,Home);
    const double Wind=-8.+5.*FMath::Sin(T*2.1)+2.5*FMath::Sin(T*3.4+1.)+Kick;
    Set.Letter->SetRelativeRotation(FRotator(0,0,Wind*(1.-Pull)));
    Set.LetterFace->SetRelativeLocationAndRotation(FOpeningPlan::Mix({0,0,-LetterDrop},LetterHome,Pull),
        FRotator(0,0,28.*FMath::Sin(Home*UE_PI*2.5)*(1.-Home)));
    Set.LetterWire->SetRelativeScale3D({1,1,FMath::Max(1.-Pull,.01)});
}

// The time-lapse: each repair is a quick bit of work, with dust where it lands.
void AMotelSite::MoveOpeningRepairs()
{
    auto& Set=OpeningSet;
    const double T=OpeningTime;
    bool bMoving[OpeningWreck::Count];
    for(int32 I=0;I<OpeningWreck::Count;++I)
    {
        const double Along=Repaired(I,T);
        Set.Wreck[I]->SetVisibility(Along<1,true);
        // Pieces are only touched while their own job is on.
        bMoving[I]=Along!=Set.Fixed[I] || (Along<1 && T>=FOpeningPlan::JobStart(I));
        Set.Fixed[I]=Along;
    }
    for(int32 I=0;I<Set.Bits.Num();++I)
    {
        const FOpeningBit& Bit=Set.Bits[I];
        if(!bMoving[Bit.Item]) continue;
        // They don't all go at once.
        const double Odd=FMath::Frac(I*.61803), Go=FOpeningPlan::Clamp01(Set.Fixed[Bit.Item]*1.35-(Bit.bHeld?0.:.35*Odd));
        const double Ground=4.-Set.Wreck[Bit.Item]->GetRelativeLocation().Z, Small=1.-FOpeningPlan::Ease(.72,1.,Go);
        FVector Spot=Bit.Spot, Size=Bit.Size*FMath::Max(Small,.01);
        FRotator Turn=Bit.Turn;
        if(Bit.bHeld)
        {
            // In their hands first. The boards at the doors tip as one end comes away.
            const FVector By=FOpeningPlan::Pulled(Bit.Item,T);
            Spot=Spot+By;
            if(Bit.Item!=OpeningWreck::SaleBoard && Bit.Item!=OpeningWreck::Weeds) Turn.Roll+=.12*By.X;
            else Turn.Pitch-=.25*By.Z;
        }
        switch(Bit.Way)
        {
        case OpeningWay::Drop:
            Spot.X-=80.*Go;
            Spot.Y+=70.*(Odd-.5)*Go;
            Spot.Z=FMath::Lerp(Spot.Z,FMath::Min(Ground,Spot.Z),Go*Go);
            Turn.Pitch-=55.*Go;
            Turn.Roll+=110.*(Odd-.5)*Go;
            break;
        case OpeningWay::Shrink:
            Size=Bit.Size*FMath::Max(1.-FOpeningPlan::Ease(0,1,Go),.01);
            // Down into the ground, or up into whatever it hangs from.
            if(Spot.Z-Ground<60) Spot.Z=FMath::Lerp(Spot.Z,FMath::Min(Ground-6.,Spot.Z),Go);
            else Spot.Z+=50.*Bit.Size.Z*Go;
            break;
        case OpeningWay::Lift:
            Spot.Z+=210.*Go*Go;
            Spot.X-=40.*Go;
            Turn.Yaw+=120.*(Odd-.5)*Go;
            Turn.Roll+=50.*(Odd-.5)*Go;
            break;
        case OpeningWay::Toss:
            // Over to one side and down.
            Spot.Y-=250.*Go;
            Spot.Z+=(70.-190.*Go)*Go;
            Turn.Roll-=80.*Go;
            break;
        default:
        {
            // Swung back up against the edge of the roof, a touch too far, then home.
            const double Up=FOpeningPlan::Ease(0,.7,Go);
            Spot=Spot+FVector(8,0,65)*Up;
            Turn.Roll=Turn.Roll*(1.-Up)-5.*FMath::Sin(Go*UE_PI)*Up;
            Size=Bit.Size;
            break;
        }
        }
        Bit.Part->SetRelativeLocationAndRotation(Spot,Turn);
        Bit.Part->SetRelativeScale3D(Size);
    }
    // Dust round the place it happened.
    static const double Land[OpeningWreck::Power][4]=
    {
        // X, Y, how far it spreads, and from what height
        {-640,-600,50,20}, {-90,-380,100,20}, {-95,270,90,20}, {-90,700,120,20}, {-90,1190,100,20},
        {-560,235,36,14}, {-300,66,60,16}, {-250,372,100,220}, {-300,-493,90,230}
    };
    constexpr int32 Each=UE_ARRAY_COUNT(Set.Puffs)/2;
    for(auto& Puff:Set.Puffs) if(Puff) Puff->SetVisibility(false);
    for(int32 Item=0;Item<OpeningWreck::Power;++Item)
    {
        const double Life=.8, Age=T-FOpeningPlan::FixedAt(Item)-.05;
        if(Age<0 || Age>=Life) continue;
        const double Old=Age/Life;
        for(int32 K=0;K<Each;++K)
        {
            const double Odd=FMath::Frac(K*.61803+Item*.37), Angle=(K+Odd*.6)/Each*UE_PI*2.;
            const double Far=Land[Item][2]*(.3+.5*Odd+.5*FMath::Sqrt(Old)), Wide=40.+(70.+50.*Odd)*FMath::Sqrt(Old);
            MoveDust(Set.Puffs[Item%2*Each+K],{Land[Item][0]+.35*Far*FMath::Cos(Angle),Land[Item][1]+Far*FMath::Sin(Angle),
                Land[Item][3]+Wide*.15+18.*Old},Wide,.3*FOpeningPlan::Ease(0,.15,Old)*FMath::Square(1.-Old),Odd+Old*.05);
        }
    }
}

// The bulbs run round the sign once as the power comes on, then ripple until the owner's eyes open.
void AMotelSite::MoveOpeningBulbs()
{
    auto& Set=OpeningSet;
    // The cinematic's bulbs go as the picture moves into the owner's eyes, so the game's own take over there.
    if(OpeningTime>=FOpeningPlan::EyesAt) LightSignBulbs(true);
    const double On=OpeningTime-FOpeningPlan::JobStart(OpeningWreck::Power)-.12;
    for(int32 I=0;I<UE_ARRAY_COUNT(Set.Bulbs);++I)
    {
        const double Lit=On-I*.045;
        const bool bShow=Lit>=0 && OpeningTime<FOpeningPlan::EyesAt;
        Set.Bulbs[I]->SetVisibility(bShow);
        if(!bShow) continue;
        // A gentle wave, slow enough to be easy on the eyes.
        const double Size=.16*(FOpeningPlan::Ease(0,.08,Lit)+.5*FMath::Exp(-Lit*9.)+.14*FMath::Sin(On*5.-I*.9));
        Set.Bulbs[I]->SetRelativeScale3D({Size,Size,Size});
    }
}

// The game's own bulbs down the sides of the sign: glowing while the motel is open for business, dull while the
// cinematic has the power off.
void AMotelSite::LightSignBulbs(bool bOn)
{
    UMaterialInterface* Bright=bOn?OpeningAsset<UMaterialInterface>(TEXT("Materials/"),TEXT("M_Opening_Bulb")):nullptr;
    for(UStaticMeshComponent* C:SignBulbs) if(C) C->SetMaterial(0,Bright?Bright:Color(TEXT("FFDC82")));
}

void AMotelSite::ShowGameAgain(bool bKeepLabels)
{
    for(auto& C:OpeningSet.Hidden) if(C) C->SetHiddenInGame(false);
    OpeningSet.Hidden.Reset();
    if(bKeepLabels) return;
    for(auto& C:OpeningSet.HiddenLabels) if(C) C->SetHiddenInGame(false);
    OpeningSet.HiddenLabels.Reset();
}

// For the scripted playtest: how much of what a grown motel adds is out of sight.
int32 AMotelSite::SceneryPutAway() const
{
    int32 Count=0;
    for(const USceneComponent* C:{FameBanner.Get(),EventBunting.Get(),EventCrates[0].Get(),EventHeaps[0].Get(),GoldRigs[0].Get(),SuiteRigs[0].Get()})
        Count+=C && C->bHiddenInGame;
    return Count;
}

// For the scripted playtest: skip to the cinematic's last second and let it end by itself.
bool AMotelSite::StageOpeningEnd()
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck")) || !InOpening()) return false;
    OpeningTime=FOpeningPlan::Length-1.;
    return true;
}

void AMotelSite::RestoreCulling()
{
    if(IConsoleVariable* Culling=IConsoleManager::Get().FindConsoleVariable(TEXT("r.AllowOcclusionQueries"))) Culling->Set(OldCulling,ECVF_SetByCode);
}

// Ends the cinematic, whether it ran its course or was skipped, and leaves the motel as the game had it.
void AMotelSite::EndOpening(bool bLeaveTruck)
{
    DropParkedTruck();
    if(!InOpening()) return;
    if(bLeaveTruck && OpeningSet.Truck)
    {
        ParkedTruck=OpeningSet.Truck;
        ParkedTruck->AttachToComponent(GetRootComponent(),FAttachmentTransformRules::KeepRelativeTransform);
        // Something to bump into while it stands there.
        Box({0,0,80},{400,170,160},TEXT("2A8F86"),NAME_None,ParkedTruck)->SetHiddenInGame(true);
    }
    AMotelSound::ForgetLine(this,true);
    OpeningTime=-1;
    LightSignBulbs(true);
    ShowGameAgain();
    SunLight->SetRelativeRotation(FRotator(FOpeningPlan::DayPitch,FOpeningPlan::DayYaw,0));
    SunLight->SetIntensity(SunStrength);
    SunLight->SetLightColor(FColor(255,222,176));
    SkyFill->SetIntensity(SkyStrength);
    SkyFill->SetLightColor(FLinearColor::White);
    if(SkyDome) SkyDome->SetSkyLuminanceFactor(FLinearColor::White);
    // The debug menu may have other ideas about the light.
    ApplyLook();
    ApplySpeed();
    RestoreCulling();
    SignLetters->SetText(FText::FromString(TEXT("MOTEL")));
    if(OpeningSet.Sound) OpeningSet.Sound->FadeOut(.6f,0.f);
    if(USceneComponent* Root=OpeningSet.Root)
    {
        TArray<USceneComponent*> Parts;
        Root->GetChildrenComponents(true,Parts);
        for(USceneComponent* C:Parts) C->DestroyComponent();
        Root->DestroyComponent();
    }
    OpeningSet=FOpeningSet{};
    SetActorTickEnabled(true);
}

// The owner's pickup is still in view when the player takes over. It drives round the back once nobody is looking.
// True while it is still there to watch.
bool AMotelSite::TickParkedTruck()
{
    if(!ParkedTruck) return false;
    const APlayerCameraManager* Eyes=UGameplayStatics::GetPlayerCameraManager(this,0);
    if(!Eyes) return true;
    const FVector To=(ParkedTruck->GetComponentLocation()-Eyes->GetCameraLocation()).GetSafeNormal2D();
    if(FVector::DotProduct(To,Eyes->GetCameraRotation().Vector().GetSafeNormal2D())<-.2) DropParkedTruck();
    return ParkedTruck!=nullptr;
}

void AMotelSite::DropParkedTruck()
{
    if(!ParkedTruck) return;
    TArray<USceneComponent*> Parts;
    ParkedTruck->GetChildrenComponents(true,Parts);
    for(USceneComponent* C:Parts) C->DestroyComponent();
    ParkedTruck->DestroyComponent();
    ParkedTruck=nullptr;
}
