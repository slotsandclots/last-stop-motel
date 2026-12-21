#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Housekeeping.h"
#include "HandWork.h"
#include "Reception.h"
#include "Supplier.h"
#include "Staff.h"
#include "MotelSite.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UTextRenderComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class USkeletalMeshComponent;

USTRUCT()
struct FTravelerRig
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<USceneComponent> Body;
    UPROPERTY() TObjectPtr<USceneComponent> Arms[2];
    UPROPERTY() TObjectPtr<USceneComponent> Legs[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hit;
    // Production character (ArtSlots.cpp): a skinned mesh riding on Body, with the placeholder parts hidden.
    // Walking poses come from Gait, scrubbed by distance: one loop of it covers Cycle cm of ground.
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Mesh;
    FName Playing;
    FName Gait;
    float Cycle=192.f;
    float Length=0.f;
    // Folder the clips come from: Phase 1 characters share /Game/Art/Phase1/Anims; a Phase 2 character has its
    // own skeleton and clips under /Game/Art/Phase2/<Name>/Anims.
    FString AnimRoot;
};

USTRUCT()
struct FSupplyDisplay
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<USceneComponent> Units[4];
    UPROPERTY() TObjectPtr<USceneComponent> Box;
    UPROPERTY() TObjectPtr<USceneComponent> InHand;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Label;
};

USTRUCT()
struct FRoomFixtures
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<USceneComponent> CleanBed;
    UPROPERTY() TObjectPtr<USceneComponent> Laundry;
    UPROPERTY() TObjectPtr<USceneComponent> Trash;
    UPROPERTY() TObjectPtr<USceneComponent> Grime;
    UPROPERTY() TObjectPtr<USceneComponent> Can;
    UPROPERTY() TObjectPtr<USceneComponent> Carton;
    UPROPERTY() TObjectPtr<USceneComponent> Stack;
    UPROPERTY() TObjectPtr<USceneComponent> Soap;
    UPROPERTY() TObjectPtr<USceneComponent> Tray;
    UPROPERTY() TObjectPtr<UPointLightComponent> Lamp;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shade;
    // The spare bulb on the nightstand, shown only while replacing a blown one.
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Bulb;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Sign;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Board;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Privacy;
    // Heavy curtains, door seals and a QUIET ROOM plate, shown once the room is soundproofed.
    UPROPERTY() TObjectPtr<USceneComponent> Soundproofing;
    // Production art for the lamp shade and the inspection board, when imported. Their colour and glow
    // follow the placeholder through SetShade() and SetBoard().
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ShadeArt;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BoardArt;
};

USTRUCT()
struct FParcelRig
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<USceneComponent> Root;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Stripes[2];
    UPROPERTY() TObjectPtr<UTextRenderComponent> Labels[4];
};

UCLASS()
class AMotelSite : public AActor
{
    GENERATED_BODY()
public:
    AMotelSite();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel")
    FLinearColor DoorPaint = FLinearColor::FromSRGBColor(FColor(29,130,131));
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel", meta=(ClampMin="0.1"))
    float DoorSeconds = 0.46f;
    // Show the placeholder shapes instead of the imported art, to check collision and close-up framing.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel|Art")
    bool bShowPlaceholders = false;
    // Turns the imported characters about their feet, in case an import faces them the wrong way.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel|Art")
    float CharacterYaw = 0.f;
    FString Objective(int32 Inside) const;
    FString Prompt(FName Target) const;
    FString Use(FName Target, FVector Visitor);
    const FHandWork& Work() const { return Hands; }
    bool Working() const { return Hands.Task!=0; }
    void PutAway();
    FString Grip(bool Pressed);
    void CancelGrip();
    FString MoveTool(FVector2D Delta);
    int32 InsideRoom(FVector Visitor) const;
    const FRoomTurnover& Status(int32 Index) const { return Rooms[Index]; }
    const FSupplyBag& Supplies() const { return Bag; }
    const FSupplyStock& Stock() const { return Store; }
    // Seconds between paying for an order and the boxes appearing at the lobby entrance.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel", meta=(ClampMin="0.5"))
    float DeliverySeconds = 60.f;
    const FSupplier& Shop() const { return Supplier; }
    const FParcel& Parcel(int32 Index) const { return Parcels[Index]; }
    // Boxes of one product waiting outside or being carried, plus those on the way when Shipped is set.
    int32 BoxesOf(int32 Item, bool Shipped=true) const;
    int32 Carrying() const { return HeldParcel==INDEX_NONE?INDEX_NONE:Parcels[HeldParcel].Item; }
    int32 PendingBoxes() const;
    int32 WaitingBoxes() const;
    float NextDelivery() const;
    int32 Deliveries() const { return Delivered; }
    int32 LastDeliverySize() const { return LastDelivery; }
    FString DropParcel(const AActor* Who, FRotator Facing);
    bool Started() const { return HasKey; }
    bool Done() const;
    const FReception& Desk() const { return Register; }
    bool Walking() const { return Route.Num()>0; }
    FString DeskStatus() const;
    // The review the guest at the counter would give this room, in words for the desk screen.
    FString Forecast(int32 Room) const;
    // The progression goal shown on screen: what to save for, why, and how close the cash is.
    FString Goal(FString& Detail,float& Fraction) const;
    bool ShowsSoundproofing(int32 Room) const;
    bool ShowsCart() const;
    bool LampLit(int32 Room) const;
    // The housekeeper, once hired from the help-wanted board in the lobby.
    const FHousekeeper& Housekeeper() const { return Staff; }
    FString StaffStatus() const;
    FVector StaffPosition() const;
    // What the roadside pylon says: vacancy and the average review.
    FString SignText() const;
    // Automated check only: stands in for a third day of takings so the cart can be bought and seen.
    void GrantTestCash(int32 Amount) { Register.Books.Record(Register.Day,ELedger::RoomPayment,Amount); }
    // Automated check only: set one product's shelf stock, and turn a ready room straight into a dirty one.
    void SetTestStock(int32 Item,int32 Rack,int32 Cases) { Store.Rack[Item]=Rack; Store.Cases[Item]=Cases; DisplayStock(); }
    bool MessTestRoom(int32 Room,uint8 Tasks) { const bool Done=Rooms[Room].Occupy() && Rooms[Room].Checkout(Tasks); Refresh(Room); return Done; }
    // Nothing of this product left anywhere: bag, shelf, carton, boxes outside or on the way.
    bool OutOf(int32 Item) const;
    // The cart holds only one case of each product the motel is completely out of, so the
    // supplier will ship it on account even without the cash.
    bool EmergencyOrder() const;
    // Seconds until the walking guest arrives, for the desk screen.
    float WalkSecondsLeft() const;
    FString StatusText(int32 Index) const;
    virtual void BeginPlay() override;
    bool IsOpen(int32 Room) const { return Doors[Room].Open; }

private:
    struct FDoor
    {

        float Time = 0;
        bool Open = false;
    };
    FDoor Doors[4];
    UPROPERTY() TObjectPtr<USceneComponent> Pivots[4];
    bool HasKey = false;
    FReception Register;
    UPROPERTY() FTravelerRig Figures[6];
    UPROPERTY() FTravelerRig StaffRig;
    static constexpr int32 StaffLook=6;
    FHousekeeper Staff;
    UPROPERTY() TObjectPtr<UTextRenderComponent> HireCard;
    void BuildFigure(FTravelerRig& Rig,int32 Look,FString Coat,FString Hair,FString Skin);
    bool StepFigure(FTravelerRig& Rig,TArray<FVector>& Path,float& Stride,float Speed,float Dt);
    void BuildStaff();
    FString ToggleHire();
    bool TickStaff(float Dt);
    void StaffPickJob();
    void StaffFinishJob();
    void StaffWalk(bool ToRoom);
    void StaffTurnBack();
    bool PlayerWorkingIn(int32 Room,bool Presence=false) const;
    FVector OwnerSpot() const;
    void StaffShut(int32 Room);
    void TryStaffShut();
    int32 VisibleGuest=INDEX_NONE;
    int32 Destination=INDEX_NONE;
    TArray<FVector> Route;
    float Pace=0;
    void BuildGuests();
    void ShowCustomer();
    void SendGuest(int32 Room);
    bool WalkGuest(float Dt);
    void OpenReception();
    FString DeskClick(int32 Button);
    FRoomTurnover Rooms[4];
    FSupplyBag Bag;
    FHandWork Hands;
    FWorkProgress Partial[4];
    UPROPERTY() TObjectPtr<USceneComponent> Cloth;
    void BeginWork(int32 Index, uint8 Task);
    void UpdateTools(int32 Index);
    void UpdateGuide();
    void Toss(int32 Item);
    bool TickTrash(float DeltaSeconds);
    void Wipe(FVector2D From,FVector2D To);
    FString FinishWork();
    UPROPERTY() FRoomFixtures Fixtures[4];
    void Refresh(int32 Index);
    void CleaningStations(int32 Index);
    static void ShowGroup(USceneComponent* Group, bool Visible);
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Tube;
    UPROPERTY() TObjectPtr<UStaticMesh> Ball;
    UPROPERTY() TObjectPtr<UMaterialInterface> Paint;
    UPROPERTY() TMap<FString,TObjectPtr<UMaterialInstanceDynamic>> Swatches;
    FSupplyStock Store;
    UPROPERTY() FSupplyDisplay Bins[3];
    void BuildShelves();
    void DisplayStock();
    void OpenStock();
    void StockGrip(bool Pressed);
    void StockGuide();
    FSupplier Supplier;
    TArray<FShipment> Shipments;
    static constexpr int32 MaxParcels=FSupplier::MaxBoxes;
    FParcel Parcels[MaxParcels];
    UPROPERTY() FParcelRig ParcelRigs[MaxParcels];
    int32 HeldParcel=INDEX_NONE;
    int32 Delivered=0;
    int32 LastDelivery=0;
    FTimerHandle DeliveryTimer;
    void BuildParcels();
    void ShowParcels();
    void OpenComputer();
    FString ShopClick(int32 Button);
    FString BuyUpgrade();
    FString BuyCart();
    UPROPERTY() TObjectPtr<USceneComponent> CartProp;
    void BuildCart();
    UPROPERTY() TObjectPtr<USceneComponent> CartLoad[3];
    void RefreshCart();
    UPROPERTY() TObjectPtr<UTextRenderComponent> Vacancy;
    UPROPERTY() TObjectPtr<UTextRenderComponent> RatingSign;
    void UpdateSign();
    void ShowUpgrades();
    void ScheduleDelivery();
    void Deliver();
    FString PickUp(int32 Index);
    FString ShelveParcel();
    UPROPERTY() TObjectPtr<USceneComponent> Key;
    UMaterialInstanceDynamic* Color(const FString& Hex);
    // Production art (ArtSlots.cpp). Every Box() and Label() is recorded in Built; Dress() hangs the
    // imported mesh for a slot on the actor or a moving group and hides the placeholder parts built
    // since From. Hidden parts keep their tags and collision, so gameplay is unchanged. A slot with no
    // imported mesh keeps its placeholder.
    UPROPERTY(Transient) TArray<TObjectPtr<UPrimitiveComponent>> Built;
    UStaticMeshComponent* Dress(const TCHAR* Slot, FVector Pivot, int32 From, USceneComponent* Group=nullptr);
    void SetShade(FRoomFixtures& Room, const FString& Hex);
    void SetBoard(FRoomFixtures& Room, const FString& Hex);
    void DressFigure(FTravelerRig& Rig, const TCHAR* Name, int32 From, bool bStaff);
    void Animate(FTravelerRig& Rig, FName Anim, float Rate=1.f);
    USceneComponent* Part(USceneComponent* Component, FVector Pos, USceneComponent* Parent = nullptr);
    UStaticMeshComponent* Box(FVector Pos, FVector Dimensions, FString Hex, FName Tag=NAME_None,
        USceneComponent* Parent=nullptr, UStaticMesh* Shape=nullptr, bool Solid=true);
    UTextRenderComponent* Label(FString Text, FVector Pos, float Height, FString Hex, float Yaw=180, USceneComponent* Parent=nullptr);
    UPointLightComponent* Glow(FVector Pos, float Strength, float Radius, FColor Tint);
    void Office();
    void Room(int32 Index);
    void Grounds();
};



