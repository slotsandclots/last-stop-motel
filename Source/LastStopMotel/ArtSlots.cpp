#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "MotelPoses.h"
#include "MotelSound.h"

// Production art for the placeholder scenery. Tools/ImportArt.py imports ArtSource/Phase0 into
// /Game/Art/Phase0; each mesh is modelled around the pivot of the placeholder it replaces.
namespace
{
    UStaticMesh* ArtMesh(const TCHAR* Slot)
    {
        // The outdoor set (Tools/ImportExterior.py) has slots named Site_*.
        const TCHAR* Set=FCString::Strncmp(Slot,TEXT("Site_"),5)==0?TEXT("Phase3"):TEXT("Phase0");
        const FString Path=FString::Printf(TEXT("/Game/Art/%s/Meshes/SM_%s.SM_%s"),Set,Slot,Slot);
        if(UStaticMesh* Loaded=FindObject<UStaticMesh>(nullptr,*Path)) return Loaded;
        return LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
    }

    // Characters. Tools/ImportPhase2.py imports ArtSource/Phase2: the hand-made cast into /Game/Art/Phase2/<Look>
    // and guests from the generator into /Game/Art/Phase2/Generated/<Look>, each with its own skeleton and clips.
    // The older set from Tools/ImportCharacters.py (/Game/Art/Phase1) shares one skeleton and one set of clips.
    template<class T> T* ArtAsset(const FString& Path)
    {
        if(T* Loaded=FindObject<T>(nullptr,*Path)) return Loaded;
        return LoadObject<T>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
    }

    // Small height differences, so the cast doesn't read as one body in seven outfits.
    float Height(const TCHAR* Name)
    {
        static const TMap<FString,float> Heights={{TEXT("June"),.98f},{TEXT("Ben"),1.02f},{TEXT("Maya"),.97f},
            {TEXT("Ria"),.96f},{TEXT("Cal"),1.f},{TEXT("Sam"),1.03f},{TEXT("Dot"),.95f}};
        const float* H=Heights.Find(Name);
        return H?*H:1.f;
    }

    // Speed in cm/s that the Phase 2 walks were animated for, measured on the clips (GAITS.md beside each
    // character). One loop covers this times the clip's length, so everyone keeps their own stride. The game
    // moves guests at 175 arriving and 230 leaving, and the housekeeper at 210.
    constexpr float GuestWalkSpeed=230.f;
    constexpr float HousekeeperWalkSpeed=210.f;

    void Hide(UPrimitiveComponent* Part)
    {
        // Hidden in game and in the editor viewport, but still traced and still solid. ShowGroup() only
        // changes visibility, so it never brings a hidden placeholder back.
        Part->SetHiddenInGame(true);
        Part->SetRenderInMainPass(false);
        Part->SetRenderInDepthPass(false);
        Part->SetCastShadow(false);
    }
}

UStaticMeshComponent* AMotelSite::Dress(const TCHAR* Slot, FVector Pivot, int32 From, USceneComponent* Group)
{
    UStaticMesh* Mesh=bShowPlaceholders?nullptr:ArtMesh(Slot);
    if(!Mesh) return nullptr;
    auto* Art=NewObject<UStaticMeshComponent>(this);
    Art->SetStaticMesh(Mesh);
    // ShowGroup() switches collision back on for a group's children, so the art also ignores every
    // channel: it never blocks the player or the interaction trace, which still hits the placeholder.
    Art->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Art->SetCollisionResponseToAllChannels(ECR_Ignore);
    Art->SetCanEverAffectNavigation(false);
    // Inside a moving group the art rides along with it, including the bed covers' pull animation.
    const FVector Local=Group?Group->GetRelativeTransform().InverseTransformPosition(Pivot):Pivot;
    Part(Art,Local,Group);
    for(int32 I=From;I<BuiltParts.Num();++I)
        if(UPrimitiveComponent* Placeholder=BuiltParts[I]) Hide(Placeholder);
    return Art;
}

void AMotelSite::Retire(UPrimitiveComponent* Placeholder)
{
    if(Placeholder) Hide(Placeholder);
}

UStaticMeshComponent* AMotelSite::PlaceArt(const TCHAR* Slot, FVector Pivot, int32 From, FVector Scale, double Yaw,
    UMaterialInterface* Skin)
{
    UStaticMeshComponent* Art=Dress(Slot,Pivot,From);
    if(!Art) return nullptr;
    Art->SetRelativeScale3D(Scale);
    Art->SetRelativeRotation(FRotator(0,Yaw,0));
    if(Skin) Art->SetMaterial(0,Skin);
    return Art;
}

UMaterialInterface* AMotelSite::Surface(const TCHAR* Name, const FString& Hex)
{
    if(bShowPlaceholders) return nullptr;
    const FString Swatch=FString::Printf(TEXT("%s %s"),Name,*Hex);
    if(auto* Found=Swatches.Find(Swatch)) return *Found;
    auto* Base=ArtAsset<UMaterialInterface>(FString::Printf(TEXT("/Game/Art/Phase3/Materials/MI_%s.MI_%s"),Name,Name));
    if(!Base) return nullptr;
    auto* MID=UMaterialInstanceDynamic::Create(Base,this);
    MID->SetVectorParameterValue(TEXT("Tint"),Hex==TEXT("Door")?DoorPaint:FLinearColor::FromSRGBColor(FColor::FromHex(Hex)));
    Swatches.Add(Swatch,MID);
    return MID;
}

void AMotelSite::SkinScenery()
{
    // The colours of the ground, walls, roof and trim, and what each is made of. The pattern follows the world,
    // so only parts that never move are given one: those fixed to the site itself, and the repaved lot.
    static const TMap<FString,const TCHAR*> Made={
        {TEXT("525660"),TEXT("asphalt")},{TEXT("474852"),TEXT("asphalt")},{TEXT("3A3D45"),TEXT("asphalt")},
        {TEXT("C39869"),TEXT("sand")},{TEXT("B39674"),TEXT("sand")},{TEXT("C2A37E"),TEXT("sand")},
        {TEXT("CAB9A5"),TEXT("concrete")},{TEXT("E8C28F"),TEXT("gravel")},
        {TEXT("CD7342"),TEXT("stucco")},{TEXT("F0CF9C"),TEXT("stucco")},{TEXT("F6DBB3"),TEXT("stucco")},
        {TEXT("EBBB8B"),TEXT("stucco")},{TEXT("E6B680"),TEXT("stucco")},
        {TEXT("925941"),TEXT("planks")},{TEXT("FFF0D0"),TEXT("siding")},{TEXT("1D5557"),TEXT("metal")},
        {TEXT("E1B67E"),TEXT("paint")},{TEXT("224C50"),TEXT("paint")},{TEXT("794434"),TEXT("paint")},
        {TEXT("A83829"),TEXT("paint")},{TEXT("FFEECE"),TEXT("paint")},{TEXT("ECE3CA"),TEXT("paint")},
        {TEXT("F7C064"),TEXT("paint")},{TEXT("254859"),TEXT("glass")},
        {TEXT("7A4A3A"),TEXT("tile")},{TEXT("9B654A"),TEXT("carpet")},{TEXT("358182"),TEXT("carpet")},
        {TEXT("266369"),TEXT("carpet")}};
    TMap<const UMaterialInterface*,UMaterialInterface*> Skins;
    TSet<const UMaterialInterface*> Everywhere;
    for(const auto& Pair:Made)
        if(Swatches.Contains(Pair.Key))
            if(UMaterialInterface* Skin=Surface(Pair.Value,Pair.Key))
            {
                const UMaterialInterface* Plain=Swatches.FindRef(Pair.Key);
                Skins.Add(Plain,Skin);
                if(Pair.Key==TEXT("3A3D45")) Everywhere.Add(Plain);
            }
    if(Skins.IsEmpty()) return;
    for(UPrimitiveComponent* Built:BuiltParts)
    {
        auto* Piece=Cast<UStaticMeshComponent>(Built);
        if(!Piece || Piece->bHiddenInGame) continue;
        const UMaterialInterface* Flat=Piece->GetMaterial(0);
        if(Piece->GetAttachParent()!=GetRootComponent() && !Everywhere.Contains(Flat)) continue;
        if(UMaterialInterface** Skin=Skins.Find(Flat)) Piece->SetMaterial(0,*Skin);
    }
}

void AMotelSite::RoadFence()
{
    FrontBays.Reset();
    const double North=MotelPlan::NorthEnd-MotelPlan::FirstRooms*MotelPlan::RoomPitch;
    // From the south fence to the drive, and from the drive to the north fence. The opening is the opening cinematic's too.
    const FVector2D Runs[]={{-1130,-150},{620,2090+North}};
    for(const FVector2D& Run:Runs)
    {
        const double Length=Run.Y-Run.X;
        const int32 Bays=FMath::RoundToInt32(Length/235);
        const FVector Fit(Length/(Bays*235.),1,1);
        // Each bay is a post with the boards after it. The last one is turned to end on the far post.
        for(int32 I=0;I<=Bays;++I)
        {
            const bool Last=I==Bays;
            if(auto* Bay=PlaceArt(TEXT("Site_FenceBay"),{-1755,Last?Run.Y:Run.X+Length*I/Bays,0},BuiltParts.Num(),Fit,Last?-90:90))
                FrontBays.Add(Bay);
        }
    }
}

// Low scrub and stones on the open desert beside the road and behind the motel. Nothing here is solid, and
// nothing stands on the lot, on the road, or in the gap by the drive.
void AMotelSite::ScatterScrub()
{
    static const TCHAR* const Kinds[]={TEXT("Site_Scrub_A"),TEXT("Site_Scrub_B"),TEXT("Site_Scrub_C")};
    const double North=MotelPlan::NorthEnd-MotelPlan::FirstRooms*MotelPlan::RoomPitch;
    FRandomStream R(66);
    for(int32 I=0;I<150;++I)
    {
        const int32 Strip=I%3;
        const double Y=R.FRandRange(-5200,6800+North);
        const double X=Strip==0?R.FRandRange(-3900,-2960):Strip==1?R.FRandRange(-1870,-1790):R.FRandRange(700,2600);
        const double Size=Strip==1?R.FRandRange(.5,.8):R.FRandRange(.7,1.7), Yaw=R.FRandRange(0,360);
        if(Strip==1 && FMath::Abs(Y-740)<1100) continue;
        if(auto* Art=PlaceArt(I%5==0?TEXT("Site_Stones"):Kinds[I%7%3],{X,Y,-14},BuiltParts.Num(),FVector(Size),Yaw))
            Art->SetCastShadow(Strip!=0);
    }
}

void AMotelSite::SetShade(FRoomFixtures& Room, const FString& Hex)
{
    Room.Shade->SetMaterial(0,Color(Hex));
    if(!Room.ShadeArt) return;
    const int32 Slot=Room.ShadeArt->GetMaterialIndex(TEXT("lampshade_fabric"));
    if(Slot==INDEX_NONE) return;
    if(auto* MID=Room.ShadeArt->CreateDynamicMaterialInstance(Slot))
    {
        // Lit glows, off is plain fabric, and a blown bulb leaves the shade scorched.
        MID->SetScalarParameterValue(TEXT("Glow"),Hex==TEXT("FFDC81")?1.f:0.f);
        MID->SetVectorParameterValue(TEXT("Tint"),Hex==TEXT("77705F")?FLinearColor(.38f,.35f,.3f):FLinearColor::White);
    }
}

void AMotelSite::SetBoard(FRoomFixtures& Room, const FString& Hex)
{
    Room.Board->SetMaterial(0,Color(Hex));
    if(!Room.BoardArt) return;
    const int32 Slot=Room.BoardArt->GetMaterialIndex(TEXT("plastic_beige"));
    if(Slot==INDEX_NONE) return;
    if(auto* MID=Room.BoardArt->CreateDynamicMaterialInstance(Slot))
        MID->SetVectorParameterValue(TEXT("Tint"),FLinearColor::FromSRGBColor(FColor::FromHex(Hex)));
}

FString AMotelSite::GuestLook(int32 Guest)
{
    const FString Name=FReception::Profile(Guest).Name;
    // The regular shares a first name with the housekeeper's art.
    if(Name==TEXT("Dot Kowalski")) return TEXT("DotK");
    // A trio, whose first word names nothing.
    if(Name==TEXT("The Gravel Saints")) return TEXT("Saint");
    FString First,Last;
    return Name.Split(TEXT(" "),&First,&Last)?First:Name;
}

void AMotelSite::DressFigure(FTravelerRig& Rig, const FString& Look, int32 From, bool bStaff)
{
    Rig.Idle=bStaff?FName(TEXT("A_IdleStaff")):FName(TEXT("A_Idle"));
    Rig.Gait=bStaff?FName(TEXT("A_Walk")):FName(TEXT("A_Hurry"));
    if(bShowPlaceholders) return;
    USkeletalMesh* Mesh=nullptr;
    for(const TCHAR* Root:{TEXT("/Game/Art/Phase2/"),TEXT("/Game/Art/Phase2/Generated/")})
    {
        const FString Folder=FString(Root)+Look;
        Mesh=ArtAsset<USkeletalMesh>(FString::Printf(TEXT("%s/SK_%s.SK_%s"),*Folder,*Look,*Look));
        if(!Mesh) continue;
        // Modelled at the person's real height, so these need no extra scale.
        Rig.AnimRoot=Folder+TEXT("/Anims");
        if(!bStaff) Rig.Gait=TEXT("A_Brisk");
        Rig.Cycle=0.f;
        Rig.GaitSpeed=bStaff?HousekeeperWalkSpeed:GuestWalkSpeed;
        break;
    }
    float Scale=1.f;
    if(!Mesh)
    {
        Mesh=ArtAsset<USkeletalMesh>(FString::Printf(TEXT("/Game/Art/Phase1/Characters/SK_%s.SK_%s"),*Look,*Look));
        if(!Mesh) return;
        Scale=Height(*Look);
        Rig.AnimRoot=TEXT("/Game/Art/Phase1/Anims");
        // A taller figure takes longer strides: scale the loop's ground distance with the mesh, or the feet slide.
        Rig.Cycle=(bStaff?192.f:280.f)*Scale;
    }
    auto* Art=NewObject<USkeletalMeshComponent>(this);
    Art->SetSkeletalMeshAsset(Mesh);
    Art->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Art->SetCollisionResponseToAllChannels(ECR_Ignore);
    Art->SetCanEverAffectNavigation(false);
    Art->SetGenerateOverlapEvents(false);
    Art->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Part(Art,FVector::ZeroVector,Rig.Body);
    Art->SetRelativeRotation(FRotator(0,CharacterYaw,0));
    Art->SetRelativeScale3D(FVector(Scale));
    Art->SetVisibility(Rig.Body->IsVisible());
    Rig.Mesh=Art;
    Rig.Playing=NAME_None;
    Rig.Missing=NAME_None;
    // A guest's hit proxy stays traceable: it is hidden already, and Hide() leaves collision alone.
    for(int32 I=From;I<BuiltParts.Num();++I)
        if(UPrimitiveComponent* Placeholder=BuiltParts[I]) Hide(Placeholder);
    Animate(Rig,Rig.Idle);
}

void AMotelSite::Animate(FTravelerRig& Rig, FName Anim, float Rate)
{
    if(!Rig.Mesh) return;
    if(Anim==Rig.Missing)
    {
        if(Anim==Rig.Idle) return;
        Anim=Rig.Idle;
        Rate=1.f;
    }
    if(Rig.Playing!=Anim)
    {
        const FString Name=Anim.ToString();
        const FString Path=FString::Printf(TEXT("%s/%s.%s"),*Rig.AnimRoot,*Name,*Name);
        // Kept, so a clip isn't dropped from memory and loaded again between two lines.
        TObjectPtr<UAnimSequence>& Clip=Clips.FindOrAdd(Path);
        if(!Clip) Clip=ArtAsset<UAnimSequence>(Path);
        if(!Clip)
        {
            // Remembered, so a clip that was never imported isn't looked up again every frame.
            Rig.Missing=Anim;
            return;
        }
        // In the editor a plain looping clip is enough. In play, each clip melts into the next,
        // unless nobody was watching: someone who walked off and comes back starts in the new pose.
        const UWorld* World=GetWorld();
        if(World && World->IsGameWorld() && !Cast<UMotelPoses>(Rig.Mesh->GetAnimInstance()))
            Rig.Mesh->SetAnimInstanceClass(UMotelPoses::StaticClass());
        if(auto* Poses=Cast<UMotelPoses>(Rig.Mesh->GetAnimInstance())) Poses->Play(Clip,Rig.Mesh->WasRecentlyRendered(.2f)?.28f:0.f);
        else Rig.Mesh->PlayAnimation(Clip,true);
        Rig.Playing=Anim;
        Rig.Length=Clip->GetPlayLength();
    }
    if(auto* Poses=Cast<UMotelPoses>(Rig.Mesh->GetAnimInstance())) Poses->Rate=Rate;
    else Rig.Mesh->SetPlayRate(Rate);
}

void AMotelSite::Stride(FTravelerRig& Rig, float Distance)
{
    if(!Rig.Mesh) return;
    Animate(Rig,Rig.Gait,0.f);
    if(Rig.Playing!=Rig.Gait) return;
    const float Cycle=Rig.Cycle>0.f?Rig.Cycle:Rig.GaitSpeed*Rig.Length;
    if(Cycle<=0.f) return;
    const float At=FMath::Frac(Distance/Cycle)*Rig.Length;
    if(auto* Poses=Cast<UMotelPoses>(Rig.Mesh->GetAnimInstance())) Poses->SetAt(At);
    else Rig.Mesh->SetPosition(At,false);
}

void AMotelSite::TickFace(FTravelerRig& Rig, float Dt, bool bTalking, float Mood, const FMouthShape& Mouth)
{
    const USkeletalMesh* Asset=Rig.Mesh->GetSkeletalMeshAsset();
    static const FName Blink(TEXT("Blink"));
    // The older characters have no moving face.
    if(!Asset || !Asset->FindMorphTarget(Blink)) return;
    bool Sees=false;
    float Side=0.f,Up=0.f;
    static const FName Head(TEXT("head"));
    const APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if(PC && PC->PlayerCameraManager && Rig.Mesh->GetBoneIndex(Head)!=INDEX_NONE)
    {
        // Which way the head points now: how far it has turned from the pose it was modelled in, where it faced ahead.
        const FTransform Now=Rig.Mesh->GetSocketTransform(Head,RTS_Component);
        const FQuat Turned=Now.GetRotation()*Asset->GetComposedRefPoseMatrix(Head).GetMatrixWithoutScale().ToQuat().Inverse();
        const FTransform Space=Rig.Mesh->GetComponentTransform();
        const FQuat Facing=Space.GetRotation()*Turned*FRotator(0,-CharacterYaw,0).Quaternion();
        // The eyes sit about 8 cm above and 9 cm in front of the head's joint.
        const FVector Eyes=Space.TransformPosition(Now.GetLocation())+Facing.RotateVector(FVector(9,0,8));
        const FVector To=Facing.UnrotateVector(PC->PlayerCameraManager->GetCameraLocation()-Eyes);
        Sees=To.X>0 && To.SizeSquared()<FMath::Square(900.);
        Side=-FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X));
        Up=FMath::RadiansToDegrees(FMath::Atan2(To.Z,To.Size2D()));
    }
    if(!Rig.bFaceSeeded)
    {
        // Here and not when the figure is built, because figures are saved with the map and faces aren't.
        Rig.Face=FFace(GetTypeHash(Rig.Mesh->GetName()));
        Rig.bFaceSeeded=true;
    }
    FFace& F=Rig.Face;
    F.Step(Dt,Sees,Side,Up,bTalking,Mood,Mouth);
    auto Set=[&Rig](const TCHAR* Name,float Value) { Rig.Mesh->SetMorphTarget(FName(Name),FMath::Clamp(Value,0.f,1.f)); };
    // Lids follow the eyes down.
    Set(TEXT("Blink"),FMath::Max(F.Blink,-F.LookUp*.02f));
    Set(TEXT("Smile"),F.Smile);
    Set(TEXT("BrowUp"),F.BrowUp);
    Set(TEXT("Jaw"),F.Mouth.Jaw*.85f);
    Set(TEXT("Wide"),F.Mouth.Wide*.7f);
    Set(TEXT("Round"),F.Mouth.Round*.8f);
    // One unit is less than the furthest the eyes turn, so these go a little past 1.
    auto Look=[&Rig](const TCHAR* Name,float Value) { Rig.Mesh->SetMorphTarget(FName(Name),FMath::Max(Value,0.f)); };
    Look(TEXT("LookL"),F.LookSide/FFace::SideUnit);
    Look(TEXT("LookR"),-F.LookSide/FFace::SideUnit);
    Look(TEXT("LookU"),F.LookUp/FFace::UpUnit);
    Look(TEXT("LookD"),-F.LookUp/FFace::DownUnit);
}

bool AMotelSite::TickFaces(float Dt)
{
    bool Any=false;
    if(VisibleGuest!=INDEX_NONE && Figures[VisibleGuest].Mesh)
    {
        FTravelerRig& Rig=Figures[VisibleGuest];
        FMouthShape Mouth;
        const bool Talking=AMotelSound::Speaking(this,Mouth);
        GuestQuiet=Talking?0.f:GuestQuiet+Dt;
        // On the way out the legs have the body, and only the face still speaks.
        if(!Walking()) Animate(Rig,GuestQuiet<.35f?FName(TEXT("A_Talk")):Rig.Idle);
        TickFace(Rig,Dt,Talking,VisibleGuest==Register.Vip?.75f:.5f,Mouth);
        Any=true;
    }
    for(FTravelerRig* Rig:{&KeeperRig,&ClerkRig,&HandyRig,&RunnerRig,&Couple[0],&Couple[1]})
    {
        if(!Rig->Mesh || !Rig->Body || !Rig->Body->IsVisible()) continue;
        // Asleep on the job: eyes shut.
        if(Rig->Playing==FName(TEXT("A_Nap"))) Rig->Mesh->SetMorphTarget(TEXT("Blink"),1.f);
        else TickFace(*Rig,Dt,false,.4f,FMouthShape{});
        Any=true;
    }
    return Any;
}
