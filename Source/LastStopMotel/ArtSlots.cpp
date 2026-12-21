#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"

// Production art for the placeholder scenery. Tools/ImportArt.py imports ArtSource/Phase0 into
// /Game/Art/Phase0; each mesh is modelled around the pivot of the placeholder it replaces.
namespace
{
    UStaticMesh* ArtMesh(const TCHAR* Slot)
    {
        const FString Path=FString::Printf(TEXT("/Game/Art/Phase0/Meshes/SM_%s.SM_%s"),Slot,Slot);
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
    // moves guests at 204 arriving and 265 leaving, and the housekeeper at 210.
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
        UAnimSequence* Clip=ArtAsset<UAnimSequence>(FString::Printf(TEXT("%s/%s.%s"),*Rig.AnimRoot,*Name,*Name));
        if(!Clip)
        {
            // Remembered, so a clip that was never imported isn't looked up again every frame.
            Rig.Missing=Anim;
            return;
        }
        Rig.Mesh->PlayAnimation(Clip,true);
        Rig.Playing=Anim;
        Rig.Length=Clip->GetPlayLength();
    }
    Rig.Mesh->SetPlayRate(Rate);
}

void AMotelSite::Stride(FTravelerRig& Rig, float Distance)
{
    if(!Rig.Mesh) return;
    Animate(Rig,Rig.Gait,0.f);
    if(Rig.Playing!=Rig.Gait) return;
    const float Cycle=Rig.Cycle>0.f?Rig.Cycle:Rig.GaitSpeed*Rig.Length;
    if(Cycle>0.f) Rig.Mesh->SetPosition(FMath::Frac(Distance/Cycle)*Rig.Length,false);
}
