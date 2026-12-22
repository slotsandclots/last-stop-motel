#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Housekeeping.h"
#include "HandWork.h"
#include "Reception.h"
#include "Supplier.h"
#include "Upgrades.h"
#include "Staff.h"
#include "Clerk.h"
#include "Offer.h"
#include "Repairs.h"
#include "Critics.h"
#include "Bulbs.h"
#include "Handyman.h"
#include "SaveState.h"
#include "Machines.h"
#include "Finds.h"
#include "Regulars.h"
#include "Themes.h"
#include "Vip.h"
#include "HallOfFame.h"
#include "GoldStars.h"
#include "RoadToFive.h"
#include "Fame.h"
#include "StockRunner.h"
#include "Events.h"
#include "Pool.h"
#include "Breakfast.h"
#include "NightDesk.h"
#include "Tuning.h"
#include "MotelSite.generated.h"

class UAudioComponent;
class UDirectionalLightComponent;
class UPointLightComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UTextRenderComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class USkeletalMeshComponent;
class UAnimSequence;
struct FOpeningTruck;

USTRUCT()
struct FTravelerRig
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<USceneComponent> Body;
    UPROPERTY() TObjectPtr<USceneComponent> Arms[2];
    UPROPERTY() TObjectPtr<USceneComponent> Legs[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hit;
    // Production character (ArtSlots.cpp): a skinned mesh riding on Body, with the placeholder parts hidden.
    // Walking poses come from Gait, scrubbed by distance: one loop of it covers Cycle cm of ground, or, when
    // Cycle is 0, the clip's length in seconds times GaitSpeed.
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Mesh;
    // Not saved with the map, so the pose always starts afresh in game.
    FName Playing;
    UPROPERTY() FName Gait;
    UPROPERTY() float Cycle=192.f;
    UPROPERTY() float GaitSpeed=0.f;
    float Length=0.f;
    // What the character does when standing, also shown in place of a clip that was never imported (Missing).
    UPROPERTY() FName Idle;
    FName Missing;
    // Folder the clips come from. Phase 2 characters each have their own; Phase 1 characters share one.
    UPROPERTY() FString AnimRoot;
};

// Hex colours for a member of staff who walks the property (Staff.cpp). Everyone shares one figure.
struct FStaffLook
{
    const TCHAR* Skin;
    const TCHAR* Hair;
    const TCHAR* Top;
    const TCHAR* Trousers;
    const TCHAR* Apron;
    const TCHAR* Cap;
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
    // The spare bulb on the nightstand, shown only while the owner fits it (Bulbs.h).
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Bulb;
    UPROPERTY() TObjectPtr<UTextRenderComponent> Sign;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Board;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Privacy;
    // Curtains, headboard, sconces and the DELUXE plaque, shown once the room is refurbished.
    UPROPERTY() TObjectPtr<USceneComponent> Refurb;
    // Boards across the door and window of a wing room, shown until the wing is opened.
    UPROPERTY() TObjectPtr<USceneComponent> Boards;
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

// One run-down piece of the opening's set: how it goes when its repair comes, and how it stands until then.
USTRUCT()
struct FOpeningBit
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<USceneComponent> Part;
    FVector Spot=FVector::ZeroVector;
    FRotator Turn=FRotator::ZeroRotator;
    FVector Size=FVector::OneVector;
    int32 Item=0;
    // One of OpeningWay in Opening.cpp.
    uint8 Way=0;
    bool bHeld=false;
};

// The opening cinematic's set (Opening.cpp). Empty except while it plays.
USTRUCT()
struct FOpeningSet
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<USceneComponent> Root;
    UPROPERTY() TObjectPtr<USceneComponent> Truck;
    UPROPERTY() TObjectPtr<USceneComponent> TruckBody;
    UPROPERTY() TObjectPtr<USceneComponent> Door;
    UPROPERTY() TObjectPtr<USceneComponent> Wheels[4];
    UPROPERTY() TObjectPtr<USceneComponent> Spins[4];
    UPROPERTY() TObjectPtr<UPointLightComponent> Beams[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Dust[40];
    // The modelled owner and their clips. Without them the owner is built from plain shapes, as below.
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Actor;
    UPROPERTY() TMap<FName,TObjectPtr<UAnimSequence>> Clips;
    FName Playing;
    UPROPERTY() TObjectPtr<USceneComponent> Owner;
    UPROPERTY() TObjectPtr<USceneComponent> Torso;
    UPROPERTY() TObjectPtr<USceneComponent> Head;
    UPROPERTY() TObjectPtr<USceneComponent> Arms[2];
    UPROPERTY() TObjectPtr<USceneComponent> Fores[2];
    UPROPERTY() TObjectPtr<USceneComponent> Legs[2];
    UPROPERTY() TObjectPtr<USceneComponent> Shins[2];
    UPROPERTY() TObjectPtr<USceneComponent> Toolbox;
    UPROPERTY() TObjectPtr<USceneComponent> Ladder;
    UPROPERTY() TObjectPtr<USceneComponent> Weed;
    // One group for each repair the time-lapse makes, in OpeningWreck's order.
    UPROPERTY() TObjectPtr<USceneComponent> Wreck[10];
    UPROPERTY() TArray<FOpeningBit> Bits;
    // How far each repair was when its pieces were last moved, 0 to 1.
    double Fixed[10]={};
    // Dust where a repair lands. Two repairs' worth, because one is still settling when the next begins.
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Puffs[28];
    // What moves in the wind: the for-sale board on its chains, the sign's O on its wire, and the two planks that slip.
    UPROPERTY() TObjectPtr<USceneComponent> Board;
    UPROPERTY() TObjectPtr<USceneComponent> Letter;
    UPROPERTY() TObjectPtr<USceneComponent> LetterFace;
    UPROPERTY() TObjectPtr<USceneComponent> LetterWire;
    UPROPERTY() TObjectPtr<USceneComponent> Planks[2];
    // Sparks from the sign's bad wiring.
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Sparks[12];
    UPROPERTY() TObjectPtr<UPointLightComponent> SparkGlow;
    UPROPERTY() TObjectPtr<UPointLightComponent> SignGlow;
    UPROPERTY() TObjectPtr<UPointLightComponent> Fill;
    // What the owner works by at night, and the sign's bulbs coming back on.
    UPROPERTY() TObjectPtr<USceneComponent> LanternRigs[3];
    UPROPERTY() TObjectPtr<UPointLightComponent> Lanterns[3];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Bulbs[14];
    // Dust is a card with a see-through material that faces the camera. Null without the imported art.
    UPROPERTY() TObjectPtr<UMaterialInterface> DustPaint;
    UPROPERTY() TObjectPtr<UStaticMesh> DustCard;
    UPROPERTY() TObjectPtr<UAudioComponent> Sound;
    // What the game was showing before the cinematic put it away.
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Hidden;
    // Its boards, prices and notices, which stay away until the bars open.
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> HiddenLabels;
    bool SignWhole=true;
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
    const FToolkit& Toolkit() const { return Tools; }
    // The ice and vending machines in the drinks corner past Room 104.
    const FVending& Machines() const { return Vending; }
    // The decor theme each room wears, bought on the Themes page of the desk computer.
    const FRoomThemes& RoomThemes() const { return Themes; }
    // For the scripted playtest only: puts a suite, playing up, in the first room without a guest, for nothing.
    // Returns the room, or INDEX_NONE when every room has a guest or this isn't the playtest.
    int32 StageSuite(int32 S);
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
    FString StatusText(int32 Index) const;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsOpen(int32 Room) const { return Doors[Room].Open; }
    // Seconds the housekeeper spends on each chore. The final inspection takes a little under half that.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel", meta=(ClampMin="0.1"))
    float StaffChoreSeconds = 10.f;
    const FHousekeeper& Keeper() const { return Staff; }
    // Seconds after a guest reaches their room before they may call the desk with a request.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel", meta=(ClampMin="0.1"))
    float AskSeconds = 25.f;
    // Calls from rooms so far, and the latest one, so the HUD can announce each once.
    int32 CallCount() const { return Calls; }
    FString CallText() const;
    bool CanHire() const { return OwnerInspections>0; }
    // Saves to the one save slot, or loads it back. Each returns a short line for the player.
    FString SaveMotel();
    FString LoadMotel();
    // The day stored in the save slot, or 0 when there is no save.
    int32 SaveDay() const { return SavedDay; }
    void DeleteSave();
    // A line to show the player once after the game carried on from a save, then empty.
    FString TakeWelcome();
    // One line on what the housekeeper is doing, for the HUD and the Staff page.
    FString StaffStatus() const;
    // Where the housekeeper figure stands now, in the site's own space.
    FVector KeeperSpot() const;
    // The front desk clerk, the second hire on the Staff page.
    const FDeskClerk& DeskClerk() const { return Clerk; }
    // Seconds the clerk takes over each bill, check-in or wake-up call.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel", meta=(ClampMin="0.1"))
    float ClerkServeSeconds = 6.f;
    // The clerk opens once a housekeeper is on staff, the rung below on the staff ladder. A clerk let
    // go earlier today can always come back, since their day is already being paid for.
    bool CanHireClerk() const { return Staff.Hired() || Clerk.Hired() || ((Register.Worked>>Crew::Clerk)&1)!=0; }
    // One line on what the clerk is doing, for the HUD and the Staff page.
    FString ClerkStatus() const;
    // What the clerk just did at the desk, given once, then empty.
    FString TakeDeskNews();
    // Has the store send a free case of what an owner with no guest, no ready room and too little cash is missing
    // (Rescue.h). Returns the notice, or nothing when no help is needed. The playtest calls SendRescue itself.
    FString SendRescue();
    FString TakeStoreNews();
    // The handyman, the third hire on the Staff page (Handyman.h).
    const FHandyman& Fixer() const { return Handyman; }
    // Seconds the handyman takes over each of a repair's three goes with the toolbox.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel", meta=(ClampMin="0.1"))
    float HandymanStepSeconds = 8.f;
    // The handyman opens once a clerk is on staff, the rung below on the staff ladder. One let go earlier
    // today can always come back, since their day is already being paid for.
    bool CanHireHandyman() const { return Clerk.Hired() || Handyman.Hired() || ((Register.Worked>>Crew::Handyman)&1)!=0; }
    // One line on what the handyman is doing, for the HUD and the Staff page.
    FString HandymanStatus() const;
    // What the handyman just mended, given once, then empty.
    FString TakeHandymanNews();
    // The stock runner, hired on the Staff page's second sheet (StockRunner.h).
    const FStockRunner& StockRunner() const { return Runner; }
    // A runner let go earlier today can always come back, since their day is already being paid for.
    bool CanHireRunner() const { return FStockRunner::Offered(Register) || Runner.Hired() || ((Register.Worked>>Crew::Runner)&1)!=0; }
    // One line on what the runner is doing, for the HUD and the Staff page.
    FString RunnerStatus() const;
    // The night auditor, on the Staff page's third sheet, and the night log (NightDesk.h).
    const FNightDesk& NightLog() const { return LateDesk; }
    bool CanHireAuditor() const { return FNightDesk::Offered(Register) || Register.Employs(Crew::Auditor) || ((Register.Worked>>Crew::Auditor)&1)!=0; }
    FString AuditorStatus() const;
    // What the auditor expects of the coming night, for the page that closes the day. Empty without one or on a quiet night.
    FString NightEve() const;
    // Whether the clerk keeps a room back tonight.
    bool HoldsRoom() const;
    // The scripted playtest's pictures of the night desk. Does nothing in the real game.
    bool StageNight(bool Full);
    // Things around the motel that are broken and waiting to be mended (Repairs.h).
    const FRepairs& Faults() const { return Repairs; }
    // Lamps with a blown bulb (Bulbs.h), and whether a room's lamp is lit now.
    const FLampBulbs& LampBulbs() const { return Bulbs; }
    bool LampLit(int32 Room) const;
    // The scripted playtest's blown bulb in Room 101. Does nothing in the real game.
    bool StageBulb();
    // The undercover critic (Critics.h). Only the guest card's small tell and the reviews may show who it is.
    const FCritics& CriticBook() const { return Critics; }
    // What broke overnight, given once, then empty.
    FString TakeRepairNews();
    // Things guests left behind, the lost and found box and the display case.
    const FLostAndFound& LostFound() const { return Finds; }
    // The last line from the lost and found panel.
    const FString& FindsPanelNote() const { return FindsNote; }
    // News from the night's calls about left-behind things, given once, then empty.
    FString TakeFindNews();
    // Said once when the motel reaches a new level (Growth.h), then empty.
    FString TakeLevelNews();
    // One line on the motel's level and what the next one needs, for the Tab panel.
    FString LevelStatus() const;
    // The five-star ending (Fame.h, Fame.cpp): the day it happened, and the run's story for its card.
    const FFame& Famed() const { return Fame; }
    const FFameStory& FameTale() const { return FameStory; }
    bool FameCardUp() const;
    // Puts the card away once it has been up a moment. Returns a line for the owner, or nothing.
    FString CloseFameCard();
    // The scripted playtest's way to see the ending. Does nothing in the real game or a second time.
    bool StageFame();
    // Everything a famous motel has besides its rating, as it stands now (RoadToFive.h), and the rooms finished with
    // a gold star (GoldStars.h).
    FRoadToFive RoadAhead() const;
    const FGoldStars& GoldBook() const { return GoldRooms; }
    // The scripted playtest's picture of the road. Does nothing in the real game.
    bool StageRoad();
    // Regulars and what they remember of earlier stays.
    const FRegulars& Guestbook() const { return Regulars; }
    // VIP guests and how their stays went.
    const FVips& VipBook() const { return Vips; }
    // Signed photos of happy VIPs on the lobby wall.
    const FHallOfFame& FameWall() const { return Hall; }
    // Weekend events (Events.h): the offer or booking, and what its checklist looks at.
    const FMotelEvents& EventBook() const { return Events; }
    FMotelEventView EventView() const { return FMotelEventView{Register,Rooms,Vending,Repairs,Store}; }
    // The breakfast counter in the lobby (Breakfast.h), and what is on the go there.
    const FBreakfast& Breakfast() const { return Kitchen; }
    const FBreakfastWork& BreakfastWork() const { return Pan; }
    // The scripted playtest's breakfast counter and three guests to check out. Does nothing in the real game.
    bool StageBreakfast();
    // The scripted playtest's way to see an event's day. Does nothing in the real game.
    bool StageEvent(int32 Kind);
    // More scenes for the scripted playtest's pictures (Staging.cpp). They do nothing in the real game.
    bool StageRunner();
    bool StageCrew();
    bool StageSummary();
    bool StageDonut();
    // The swimming pool (Pool.h). The rest is for the scripted playtest: the pool at any stage, with leaves in it or
    // guests, how often the owner walked into it, and whether the opening has it out of sight.
    const FSwimPool& PoolBook() const { return SwimPool; }
    bool StagePool(int32 Built, int32 Left, bool Leafy, int32 Swimmers=0);
    int32 SplashCount() const { return Splashes; }
    bool PoolPutAway() const;
    // Where the stock runner figure stands now, in the site's own space.
    FVector RunnerSpot() const;
    // The next line about a regular (back in the lot, or what they said on leaving) when it is its turn
    // on screen, else empty. See FRegulars::NextNews.
    FString NextRegularNews(const FString& OnScreen, double Now, double NoticeEnd)
    {
        return Regulars.NextNews(OnScreen, Now, NoticeEnd, !Working() && !FameCardUp());
    }

    // The opening cinematic (Opening.cpp): plays before the first shift, and again from the pause screen.
    void PlayOpening();
    void EndOpening(bool bLeaveTruck=false);
    bool InOpening() const { return OpeningTime>=0; }
    // Seconds into the cinematic, or -1 when it isn't playing.
    double OpeningClock() const { return OpeningTime; }
    int32 SceneryPutAway() const;
    bool StageOpeningEnd();
    bool TruckParked() const { return ParkedTruck!=nullptr; }

    // The debug menu (DebugMenu.cpp). Retune brings the world in line after a number in Tuning.h changed, KeepTuning
    // writes the changed ones to disk, and DebugDo uses a shortcut and returns a line about it.
    void Retune();
    bool KeepTuning();
    FString DebugDo(EDebugDo What);
    // Whether a shortcut has ever been used on this motel.
    bool Debugged() const { return DebugUsed; }

private:
    void StartTuning();
    void ApplyLook();
    void ApplySpeed();
    bool MarkDebug();
    FString UndoDebug();
    FString SkipNight();
    void ShowOwned();
    // Going back takes a second press: real seconds from which it counts, and until when.
    double GoBackFrom=0;
    double GoBackUntil=0;
    // Kept in the save (SaveState.h).
    bool DebugUsed=false;
    bool DebugLevels=false;
    // Whether the menu's Look page has ever changed the light, and how bright each light indoors was built.
    bool bLookTouched=false;
    TMap<TWeakObjectPtr<UPointLightComponent>,float> BuiltGlow;
    double OpeningTime=-1;
    UPROPERTY() FOpeningSet OpeningSet;
    // The pickup, left standing after the cinematic until the player looks away.
    UPROPERTY() TObjectPtr<USceneComponent> ParkedTruck;
    bool TickParkedTruck();
    void DropParkedTruck();
    static constexpr int32 DustPuffs=40;
    USceneComponent* SetPiece(FVector Pos, USceneComponent* Parent=nullptr);
    void BuildOpeningTruck();
    bool DressOpeningTruck();
    bool DressOpeningOwner();
    void MoveOpeningActor(const FOpeningTruck& Car);
    void BuildOpeningOwner();
    void BuildOpeningWreck();
    float OpeningLoudness() const;
    void TickOpening(float DeltaSeconds);
    void RestoreCulling();
    void MoveOpening();
    void MoveOpeningLoose();
    void MoveOpeningRepairs();
    void MoveOpeningBulbs();
    void LightSignBulbs(bool bOn);
    UStaticMeshComponent* MakeDust(const TCHAR* Hex);
    void MoveDust(UStaticMeshComponent* Puff,FVector At,double Wide,double Alpha,double Spin);
    // Where this tick's camera is, for the dust to face.
    FVector OpeningEye=FVector::ZeroVector;
    void ShowGameAgain(bool bKeepLabels=false);
    // The game's daylight, which the cinematic moves and then puts back.
    static constexpr float SunStrength=6.f;
    static constexpr float SkyStrength=1.4f;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> SunLight;
    UPROPERTY() TObjectPtr<USkyLightComponent> SkyFill;
    UPROPERTY() TObjectPtr<USkyAtmosphereComponent> SkyDome;
    // Whether the game was skipping what it thinks is hidden, before the cinematic turned that off.
    int32 OldCulling=1;
    // The lot's front fence, which the pickup needs a gap in.
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FrontFence[2];
    struct FDoor
    {

        float Time = 0;
        bool Open = false;
    };
    FDoor Doors[MotelPlan::MaxRooms];
    UPROPERTY() TObjectPtr<USceneComponent> Pivots[MotelPlan::MaxRooms];
    bool HasKey = false;
    FReception Register;
    // One figure for each walk-in, regular and VIP.
    static constexpr int32 GuestFigures=FReception::Everyone;
    UPROPERTY() FTravelerRig Figures[GuestFigures];
    // The guest at the counter is part way through a turn toward the player.
    bool bGuestTurning=false;
    int32 VisibleGuest=INDEX_NONE;
    int32 Destination=INDEX_NONE;
    TArray<FVector> Route;
    float Pace=0;
    void BuildGuests();
    void ShowCustomer();
    void SendGuest(int32 Room);
    bool WalkGuest(float Dt);
    // Turns the guest at the counter toward the player. True while there is someone there to turn.
    bool FacePlayer(float Dt);
    void OpenReception();
    // The guest at the counter says what their card shows.
    void GuestSpeaks();
    FString DeskClick(int32 Button);
    // Collects the bill due from a room, or checks the waiting guest into one, with everything the world
    // shows for it. The owner's desk clicks and the clerk both come through here.
    FString CollectBill(int32 Room, bool ByClerk);
    // At is a rate for this stay only (Offer.h), or 0 for the room's own. The clerk sets their own.
    FString CheckInGuest(int32 Room, bool ByClerk, int32 At=0);
    FRoomTurnover Rooms[MotelPlan::MaxRooms];
    FSupplyBag Bag;
    FHandWork Hands;
    FWorkProgress Partial[MotelPlan::MaxRooms];
    UPROPERTY() TObjectPtr<USceneComponent> Cloth;
    void BeginWork(int32 Index, uint16 Task);
    void UpdateTools(int32 Index);
    void UpdateGuide();
    void Toss(int32 Item);
    bool TickTrash(float DeltaSeconds);
    void Wipe(FVector2D From,FVector2D To);
    FString FinishWork();
    UPROPERTY() FRoomFixtures Fixtures[MotelPlan::MaxRooms];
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
    static constexpr int32 MaxParcels=FSupplier::MaxBoxes+FVending::MaxBoxes;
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
    FToolkit Tools;
    // Housekeeping cart beside the supply shelf, shown once the cart upgrade is bought.
    UPROPERTY() TObjectPtr<USceneComponent> CartRig;
    void BuildCart();
    void BuyUpgrade(int32 Index);
    // Brings the world in line with the upgrades owned: bag size, cart and cloth.
    void ApplyTools();
    FVending Vending;
    // Shown on each machine until it is bought, then taken down.
    UPROPERTY() TObjectPtr<USceneComponent> MachineCards[FVending::Count];
    // Cans and snacks behind the vending machine's glass, one per item in stock.
    UPROPERTY() TObjectPtr<UStaticMeshComponent> VendingItems[FVending::Capacity];
    UPROPERTY() TObjectPtr<UTextRenderComponent> VendingPrice;
    void BuildMachines();
    // Brings the drinks corner in line with the machines owned, their stock and price.
    void ShowMachines();
    void MachineClick(int32 Index);
    void ChangePrice(int32 Step);
    FString MachinePrompt(int32 Index) const;
    FString UseMachine(int32 Index);
    FHousekeeper Staff;
    UPROPERTY() FTravelerRig KeeperRig;
    TArray<FVector> KeeperRoute;
    // The room the figure is heading for or standing in; INDEX_NONE is the lobby spot.
    int32 KeeperGoal=INDEX_NONE;
    // The room the housekeeper is walking out of, so its door can be shut behind them.
    int32 KeeperExit=INDEX_NONE;
    // Rooms the owner has inspected by hand. Hiring opens after the first.
    int32 OwnerInspections=0;
    int32 SavedDay=0;
    // World time at which each room's guest calls, or 0 when no call is coming.
    double AskAt[MotelPlan::MaxRooms]={};
    FTimerHandle AskTimer;
    int32 Calls=0;
    int32 LastCall=INDEX_NONE;
    void QueueAsk(int32 Room);
    void ScheduleAsks();
    void RaiseAsks();
    void ClearAsks();
    FMotelSnapshot Capture() const;
    void Apply(const FMotelSnapshot& Snapshot);
    void ReadSlot();
    void ContinueSaved();
    FString Welcome;
    float KeeperPace=0;
    // The figure and the walk shared by the staff who move about the property (Staff.cpp).
    void BuildStaffFigure(FTravelerRig& Rig, const FVector& Spot, const FStaffLook& Look);
    // Walks a figure one tick toward the first point of its path, and drops the point once it is there.
    // Returns where the figure now stands, on the ground.
    FVector WalkStaff(FTravelerRig& Rig, TArray<FVector>& Path, float& Steps, float DeltaSeconds);
    void BuildKeeper();
    FLostAndFound Finds;
    FRegulars Regulars;
    // VIP guests: who has stayed and when the next may come (Vip.h).
    FVips Vips;
    FHallOfFame Hall;
    // Each VIP's signed photo (HallOfFame.cpp), hidden while its frame is empty.
    UPROPERTY() TObjectPtr<USceneComponent> FamePhotos[FHallOfFame::Count];
    void BuildHall();
    void ShowFame();
    void OpenFame();
    FString FindsNote;
    FString FindNews;
    // The level the owner has been told about, and the news waiting to be shown when it rises.
    int32 KnownLevel=1;
    FString LevelNews;
    void NoteLevel();
    static constexpr int32 CaseSpots=FLostAndFound::Items;
    UPROPERTY() TObjectPtr<USceneComponent> CaseItems[CaseSpots];
    void BuildFindCase();
    void ShowFindCase();
    void OpenFinds();
    FString FindsClick(int32 Button);
    // A chore was finished in a room, or Task 0: the room passed inspection. Turns up anything hidden there.
    void RevealFind(int32 Room, uint8 Task);
    // Ages the lost and found box by the night that just closed and writes the news.
    void FindsNight();
    void ShowKeeper(bool Visible);
    FRepairs Repairs;
    FCritics Critics;
    // Blown lamp bulbs (Bulbs.cpp).
    FLampBulbs Bulbs;
    // Puts a room's lamp out if its bulb has blown.
    void ShowBulb(int32 Room);
    // A guest has just left the room: now and then one who stays up late has blown the bulb.
    void LateNight(int32 Room, int32 Visitor);
    FString FitBulb();
    // The line pointing at a dark lamp the owner can see to now, or nothing.
    FString BulbLine() const;
    // A puddle and a hanging drop at each room's vanity, shown while its tap drips.
    UPROPERTY() TObjectPtr<USceneComponent> DripRigs[MotelPlan::MaxRooms];
    // The big MOTEL letters on the roadside sign, which flicker while the sign is broken.
    UPROPERTY() TObjectPtr<UTextRenderComponent> SignLetters;
    // The hidden panel at the sign's service box that takes the aim while the sign is broken.
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SignPanel;
    // The line pointing at something broken that the owner can reach and afford now. Urgent means the
    // sign and the machines, which cost sales today; taps can wait until the rooms are done.
    FString MendLine(bool Urgent) const;
    float SignClock=0;
    FString RepairNews;
    void BuildRepairs();
    // Brings the world in line with what is broken: drips, the machines' cards and the sign.
    void ShowRepairs();
    bool TickSign(float DeltaSeconds);
    // One go with the toolbox at a broken thing. Returns the line to show the owner.
    FString Mend(int32 Thing);
    // Brings the world in line with a thing that was just mended, by the owner or the handyman.
    void ShowMended(int32 Thing);
    // After a night closes: now and then something new gives out.
    void RepairsNight();
    // The stock runner (StockRunner.cpp).
    FStockRunner Runner;
    UPROPERTY() FTravelerRig RunnerRig;
    // The box in the runner's arms, with its two coloured stripes.
    UPROPERTY() TObjectPtr<USceneComponent> RunnerBox;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RunnerStripes[2];
    TArray<FVector> RunnerRoute;
    // Where the figure is heading or standing: the goal, and the exact place it stood for when they set off.
    ERunnerGoal RunnerGoal=ERunnerGoal::Home;
    FVector RunnerAim=FVector::ZeroVector;
    float RunnerPace=0;
    FString RunnerNews;
    // Cases ordered and dollars spent since the owner was last told.
    int32 RunnerCases=0;
    int32 RunnerSpent=0;
    void BuildRunner();
    void ShowRunner(bool Visible);
    // Shows the carried box, in its product's colour, or empty hands.
    void ShowRunnerBox();
    FRunnerView RunnerView() const;
    FVector RunnerPlace() const;
    void RouteRunner();
    bool TickRunner(float DeltaSeconds);
    void RunnerClick(int32 Button);
    void SendRunnerHome();
    FString TakeRunnerNews();
    // The breakfast counter (Breakfast.cpp): the crate it comes in until it is bought, then the counter.
    FBreakfast Kitchen;
    FBreakfastWork Pan;
    // How far the things on the counter have moved, and the timers round them. None of it is saved.
    struct FBreakfastShow
    {
        // The lid from shut to open, the waffle's trip to its plate, seconds of steam, and seconds until the owner
        // steps back from a finished breakfast.
        float Lid=0;
        float Hop=0;
        float Clock=0;
        float Close=0;
        // The colours and the pattern showing now.
        int32 Crust=INDEX_NONE;
        int32 Pattern=INDEX_NONE;
        FString Lamp;
        bool Smoke=false;
        // How long the clerk has held the first bill today.
        int32 HeldDay=0;
        float Held=0;
        // Paying takes a second press: world time from which it counts and until when, for the counter and its sign.
        double AskFrom[2]={};
        double AskUntil[2]={};
    };
    FBreakfastShow BreakfastShow;
    FString BreakfastNews;
    static constexpr int32 BreakfastBits=10, BreakfastPuffCount=5;
    UPROPERTY() TObjectPtr<USceneComponent> BreakfastCover;
    UPROPERTY() TObjectPtr<USceneComponent> BreakfastRig;
    UPROPERTY() TObjectPtr<USceneComponent> BreakfastPot;
    UPROPERTY() TObjectPtr<USceneComponent> BreakfastJug;
    UPROPERTY() TObjectPtr<USceneComponent> BreakfastLid;
    UPROPERTY() TObjectPtr<USceneComponent> BreakfastWaffle;
    UPROPERTY() TObjectPtr<USceneComponent> BreakfastFruit[2];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BreakfastCoffee[3];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BreakfastFlat;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BreakfastLight;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BreakfastBumps[BreakfastBits];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BreakfastPuffs[BreakfastPuffCount];
    UPROPERTY() TObjectPtr<UTextRenderComponent> BreakfastCard[3];
    void BuildBreakfast();
    void ShowBreakfast();
    void MoveBreakfast();
    bool TickBreakfast(float DeltaSeconds);
    void ClearBreakfast();
    void OpenBreakfast();
    void GuideBreakfast();
    void GripBreakfast(bool Pressed);
    void StirBreakfast(FVector2D Previous);
    FString ServeBreakfast();
    FString BreakfastPrompt(bool ForSign) const;
    FString UseBreakfast(bool ForSign);
    bool ClerkWaits(float DeltaSeconds);
    FString BreakfastLine() const;
    FDeskClerk Clerk;
    UPROPERTY() FTravelerRig ClerkRig;
    // The clerk's head nods forward for a nap, under a small "z z z".
    UPROPERTY() TObjectPtr<USceneComponent> ClerkHead;
    UPROPERTY() TObjectPtr<UTextRenderComponent> ClerkSnore;
    float ClerkPace=0;
    int32 ClerkNaps=0;
    FString DeskNews;
    void BuildClerk();
    void ShowClerk(bool Visible);
    // The room the owner is standing in or in the doorway of, which the clerk never sells from under them.
    int32 OwnerDoorway() const;
    bool TickClerk(float DeltaSeconds);
    void ClerkClick();
    FHandyman Handyman;
    UPROPERTY() FTravelerRig HandyRig;
    TArray<FVector> HandyRoute;
    // The broken thing the figure is heading for or standing at; INDEX_NONE is its spot in the drinks corner.
    int32 HandyGoal=INDEX_NONE;
    // The room the handyman is walking out of, so its door can be shut behind them.
    int32 HandyExit=INDEX_NONE;
    float HandyPace=0;
    TArray<FString> HandyNews;
    // The comic extras the handyman leaves on things, one hidden group for each thing that can break.
    UPROPERTY() TObjectPtr<USceneComponent> HandyExtras[Fault::Count];
    void BuildHandyman();
    void BuildHandyExtras();
    void ShowHandyExtras();
    void ShowHandyman(bool Visible);
    bool TickHandyman(float DeltaSeconds);
    void HandymanClick();
    // Staff the till couldn't pay when the night closed leave the building.
    void SendHome(uint8 Jobs);
    void RouteKeeper(int32 Goal);
    bool TickStaff(float DeltaSeconds);
    void StaffClick();
    FRoomThemes Themes;
    // Each room's hidden decor for every theme: room * FRoomThemes::Count + theme.
    UPROPERTY() TObjectPtr<USceneComponent> ThemeRigs[FRoomThemes::Rigs];
    void BuildThemes(int32 Room);
    // Shows the decor of the theme each room wears and hides the rest.
    void ShowThemes();
    void ThemeClick(int32 Theme);
    // The themed suites (Suites.cpp): one hidden rig each, moved to whichever room has it, with a group in it
    // for each mood of its centrepiece (MotelSuites::EPieceMood) and a panel to aim at while that plays up.
    UPROPERTY() TObjectPtr<USceneComponent> SuiteRigs[Suite::Count];
    UPROPERTY() TObjectPtr<USceneComponent> SuiteGroups[FSuites::Groups];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SuitePanels[Suite::Count];
    void BuildSuites();
    void ShowSuites();
    void SuiteClick(int32 Button);
    FString SuitePrompt(int32 S) const;
    FString SettleSuite(int32 S,FVector Visitor);
    // The to-do line for a centrepiece that needs the owner, or nothing.
    FString SuiteLine() const;
    // World time before which a second click on a suite's button is too soon to pay.
    double SuiteAskFrom=0;
    // Gold star rooms (GoldStars.cpp): the star beside each finished room's door, and the sheet that sells them.
    FGoldStars GoldRooms;
    UPROPERTY() TObjectPtr<USceneComponent> GoldRigs[MotelPlan::MaxRooms];
    void BuildGoldStars();
    void ShowGoldStars();
    void StarClick(int32 Button);
    // World time before which a second click on a star's button is too soon to pay.
    double StarAskFrom=0;
    // The lines of the road to five stars that already had their tick, one bit each, so each is announced once.
    int32 KnownRoad=0;
    void BuildRefurb(int32 Room);
    // The five-star ending (Fame.cpp).
    static constexpr int32 FameShells=4, ShellSparks=16, ConfettiPieces=48;
    FFame Fame;
    FFameStory FameStory;
    // Seconds since the celebration began, seconds left once the card is closed, and seconds the card has been up.
    float FameClock=0;
    float FameLeft=0;
    float FameShown=0;
    bool FameCardDue=false;
    UPROPERTY() TObjectPtr<USceneComponent> FameBanner;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FameSparks;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FameConfetti;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> SignBulbs;
    UPROPERTY() TObjectPtr<UPointLightComponent> FameGlow[FameShells];
    void BuildFame();
    void EndFameShow();
    void StartFameShow();
    void NoteFame();
    bool TickFame(float DeltaSeconds);
    // Weekend events (Events.cpp): the board by the lobby, the crates to set up out in the lot, what stands there once
    // they are, what only the day itself brings, and the heaps of cans the convention leaves.
    FMotelEvents Events;
    UPROPERTY() TObjectPtr<USceneComponent> EventPlaques;
    // Three lines on each face of the board, and one on each face of a crate's card.
    UPROPERTY() TObjectPtr<UTextRenderComponent> EventBoardText[6];
    UPROPERTY() TObjectPtr<UTextRenderComponent> EventCrateText[FMotelEvents::Cards];
    UPROPERTY() TObjectPtr<USceneComponent> EventCrates[FMotelEvents::Spots];
    UPROPERTY() TObjectPtr<USceneComponent> EventHeaps[FMotelEvents::Spots];
    // Each kind's three set-ups: kind * Spots + spot.
    UPROPERTY() TObjectPtr<USceneComponent> EventSets[FMotelEvents::Sets];
    UPROPERTY() TObjectPtr<USceneComponent> EventDays[FMotelEvents::Count];
    // The bride and groom: 0 is the groom.
    UPROPERTY() FTravelerRig Couple[2];
    UPROPERTY() TObjectPtr<USceneComponent> EventBunting;
    void BuildEvents();
    void BuildEventBoard();
    void BuildEventSets();
    void BuildEventDays();
    // Brings the board and the lot in line with the event on offer, booked or on today.
    void ShowEvents();
    FString EventPrompt(const FString& Tag) const;
    FString EventUse(const FString& Tag);
    // As at the other boards, the first press asks and a second a moment later answers: 1 yes, 2 no.
    int32 EventAnswer=0;
    double EventConfirmUntil=0;
    double EventConfirmFrom=0;
    // The swimming pool (Pool.cpp): its board, what stands on its plot at each stage, what floats in the water, and
    // the unseen blocks that make all of it solid.
    FSwimPool SwimPool;
    UPROPERTY() TObjectPtr<USceneComponent> PoolRoot;
    UPROPERTY() TObjectPtr<USceneComponent> PoolFence;
    UPROPERTY() TObjectPtr<USceneComponent> PoolDigger;
    UPROPERTY() TObjectPtr<USceneComponent> PoolStakes;
    UPROPERTY() TObjectPtr<USceneComponent> PoolPit;
    UPROPERTY() TObjectPtr<USceneComponent> PoolMixer;
    UPROPERTY() TObjectPtr<USceneComponent> PoolWater;
    UPROPERTY() TObjectPtr<USceneComponent> PoolMurk;
    UPROPERTY() TObjectPtr<USceneComponent> PoolCrates;
    UPROPERTY() TObjectPtr<USceneComponent> PoolLounge;
    UPROPERTY() TObjectPtr<USceneComponent> PoolSlideParts;
    UPROPERTY() TObjectPtr<USceneComponent> PoolSlide;
    UPROPERTY() TObjectPtr<USceneComponent> PoolLeaves[FPoolPlace::Spots];
    UPROPERTY() TObjectPtr<USceneComponent> PoolOddities[FSwimPool::Odds];
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PoolBlocks[FPoolPlace::MostBlocks];
    // Five lines on each face of the board.
    UPROPERTY() TObjectPtr<UTextRenderComponent> PoolBoardText[FSwimPool::BoardLines*2];
    void BuildPool();
    void BuildPoolWorks();
    void BuildPoolWater();
    void BuildPoolLounge();
    void BuildPoolSlide();
    // Brings the plot, its board and its swimmers in line with the rules' state.
    void ShowPool();
    // Puts the guests who swim today in the water, and as many others when a picture needs them.
    void ShowSwimmers(int32 Extras=0);
    // What the plot looked like when it was last shown, so whoever stands in it is moved only when it changes.
    int32 PoolShape=INDEX_NONE;
    // Figures now in the water, one bit each, and how often the owner has walked in.
    int32 PoolFigures=0;
    int32 Splashes=0;
    double PoolConfirmUntil=0;
    double PoolConfirmFrom=0;
    FTimerHandle PoolTimer;
    void WatchPool();
    FString PoolPrompt(const FString& Tag) const;
    FString PoolUse(const FString& Tag);
    // The to-do line for leaves in the water, or nothing.
    FString PoolLine() const;
    // The night desk (NightDesk.cpp): the log, what the auditor leaves about, and the thermos for a full log.
    FNightDesk LateDesk;
    UPROPERTY() TObjectPtr<USceneComponent> NightBook;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> NightBookAim[2];
    UPROPERTY() TObjectPtr<USceneComponent> NightKit;
    UPROPERTY() TObjectPtr<UPointLightComponent> NightGlow;
    UPROPERTY() TObjectPtr<USceneComponent> NightThermos;
    void BuildNightDesk();
    void ShowNightDesk();
    void OpenNightLog();
    FString NightLogPrompt() const;
    void AuditorClick(int32 Button);
    // Whether somebody odd is due once today closes, and what happens when they are.
    bool OddNight() const;
    void SettleNight();
    // The closed wing, Rooms 105 and 106 (Wing.cpp). The boards come down when the owner opens it.
    void BuildBoards(int32 Room);
    void ShowWing();
    FString WingPrompt() const;
    FString WingClick();
    // World time until which a second press at a boarded door pays for the wing.
    double WingConfirmUntil=0;
    // World time before which a second press is too soon to count.
    double WingConfirmFrom=0;
    // Building works out on the property (Works.cpp): each one's sign board, and what shows once it is built.
    UPROPERTY() TObjectPtr<USceneComponent> WorkBoards[SiteWork::Count];
    UPROPERTY() TObjectPtr<USceneComponent> WorkDone[SiteWork::Count];
    UPROPERTY() TObjectPtr<UPointLightComponent> NeonGlow;
    void BuildWorks();
    void BuildDonut();
    void ShowWorks();
    FString WorkPrompt(int32 Work) const;
    FString WorkClick(int32 Work);
    double WorkConfirmUntil[SiteWork::Count]={};
    double WorkConfirmFrom[SiteWork::Count]={};
    void ShowRefurbs();
    void RefurbishClick(int32 Room);
    void ScheduleDelivery();
    void Deliver();
    FString PickUp(int32 Index);
    FString ShelveParcel();
    UPROPERTY() TObjectPtr<USceneComponent> Key;
    UMaterialInstanceDynamic* Color(const FString& Hex);
    // Production art (ArtSlots.cpp). Every Box() and Label() is recorded in BuiltParts; Dress() hangs the
    // imported mesh for a slot on the actor or a moving group and hides the placeholder parts built
    // since From. Hidden parts keep their tags and collision, so gameplay is unchanged. A slot with no
    // imported mesh keeps its placeholder.
    UPROPERTY(Transient) TArray<TObjectPtr<UPrimitiveComponent>> BuiltParts;
    UStaticMeshComponent* Dress(const TCHAR* Slot, FVector Pivot, int32 From, USceneComponent* Group=nullptr);
    // Outdoor art. PlaceArt() is Dress() with a turn, a scale and an optional tint for the first slot; Surface() is a
    // textured, world-aligned stand-in for a flat colour; SkinScenery() gives the plain boxes that stay one each.
    UStaticMeshComponent* PlaceArt(const TCHAR* Slot, FVector Pivot, int32 From, FVector Scale=FVector::OneVector,
        double Yaw=0, UMaterialInterface* Skin=nullptr);
    // Takes a placeholder out of sight and keeps it solid.
    static void Retire(UPrimitiveComponent* Placeholder);
    UMaterialInterface* Surface(const TCHAR* Name, const FString& Hex);
    void SkinScenery();
    void ScatterScrub();
    // The fence along the road, with its opening at the drive. FrontBays is empty when the art isn't imported.
    void RoadFence();
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> FrontBays;
    void SetShade(FRoomFixtures& Room, const FString& Hex);
    void SetBoard(FRoomFixtures& Room, const FString& Hex);
    // Characters. Look is the asset name: a guest's comes from GuestLook(), the staff are "Dot" and "Clerk".
    static FString GuestLook(int32 Guest);
    void DressFigure(FTravelerRig& Rig, const FString& Look, int32 From, bool bStaff);
    void Animate(FTravelerRig& Rig, FName Anim, float Rate=1.f);
    // Poses the walk for the ground covered so far, in cm, so the planted foot stays put.
    void Stride(FTravelerRig& Rig, float Distance);
    USceneComponent* Part(USceneComponent* Component, FVector Pos, USceneComponent* Parent = nullptr);
    UStaticMeshComponent* Box(FVector Pos, FVector Dimensions, FString Hex, FName Tag=NAME_None,
        USceneComponent* Parent=nullptr, UStaticMesh* Shape=nullptr, bool Solid=true);
    UTextRenderComponent* Label(FString Text, FVector Pos, float Height, FString Hex, float Yaw=180, USceneComponent* Parent=nullptr);
    UPointLightComponent* Glow(FVector Pos, float Strength, float Radius, FColor Tint);
    void Office();
    void Room(int32 Index);
    void Grounds();
    // Lived-in props from DressingData.h (written by Tools/Art/motel_dressing.py).
    void Dressing();
};



