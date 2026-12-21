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

    // Characters: Tools/ImportCharacters.py imports ArtSource/Phase1 into /Game/Art/Phase1, where all seven
    // share one skeleton and one set of animations. Tools/ImportPhase2.py adds per-character replacements.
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
    for(int32 I=From;I<Built.Num();++I)
        if(UPrimitiveComponent* Placeholder=Built[I]) Hide(Placeholder);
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

void AMotelSite::DressFigure(FTravelerRig& Rig, const TCHAR* Name, int32 From, bool bStaff)
{
    if(bShowPlaceholders) return;
    // A Phase 2 character (Tools/ImportPhase2.py: MPFB body, own skeleton and clips) wins over its Phase 1
    // version. It is modelled at its real height, so it needs no extra scale.
    const FString Phase2=FString::Printf(TEXT("/Game/Art/Phase2/%s"),Name);
    USkeletalMesh* Mesh=ArtAsset<USkeletalMesh>(FString::Printf(TEXT("%s/SK_%s.SK_%s"),*Phase2,Name,Name));
    const bool bPhase2=Mesh!=nullptr;
    if(!Mesh)
        Mesh=ArtAsset<USkeletalMesh>(FString::Printf(TEXT("/Game/Art/Phase1/Characters/SK_%s.SK_%s"),Name,Name));
    if(!Mesh) return;
    const float Scale=bPhase2?1.f:Height(Name);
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
    // BuildFigure() has already hidden the figure until it is needed; the art follows suit.
    Art->SetVisibility(Rig.Body->IsVisible());
    Rig.Mesh=Art;
    Rig.Playing=NAME_None;
    Rig.AnimRoot=bPhase2?Phase2+TEXT("/Anims"):FString(TEXT("/Game/Art/Phase1/Anims"));
    // Guests hurry with their bags; Dot keeps to a brisk walk. Each loop covers two full strides.
    Rig.Gait=bStaff?FName(TEXT("A_Walk")):FName(TEXT("A_Hurry"));
    // Ground covered by one loop of the gait, measured on the clips (ArtSource/Phase2/<Name>/GAITS.md for
    // Phase 2). A taller figure takes longer strides: scale it with the mesh, or the feet slide.
    Rig.Cycle=(bPhase2?(bStaff?133.5f:294.9f):(bStaff?192.f:280.f))*Scale;
    // The hit proxy stays traceable: it is hidden already, and Hide() leaves collision alone.
    for(int32 I=From;I<Built.Num();++I)
        if(UPrimitiveComponent* Placeholder=Built[I]) Hide(Placeholder);
    Animate(Rig,bStaff?FName(TEXT("A_IdleStaff")):FName(TEXT("A_Idle")));
}

void AMotelSite::Animate(FTravelerRig& Rig, FName Anim, float Rate)
{
    if(!Rig.Mesh) return;
    if(Rig.Playing!=Anim)
    {
        const FString Name=Anim.ToString();
        UAnimSequence* Clip=ArtAsset<UAnimSequence>(FString::Printf(TEXT("%s/%s.%s"),*Rig.AnimRoot,*Name,*Name));
        if(!Clip) return;
        Rig.Mesh->PlayAnimation(Clip,true);
        Rig.Playing=Anim;
        Rig.Length=Clip->GetPlayLength();
    }
    Rig.Mesh->SetPlayRate(Rate);
}
