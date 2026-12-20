#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"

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
