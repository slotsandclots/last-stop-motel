#include "Pool.h"
#include "MotelSite.h"
#include "MotelPlayer.h"
#include "MotelSound.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

// The swimming pool (Pool.h): its board out on the empty end of the lot, the builders' mess, and the pool itself.
// The lot is one flat slab, so nothing is really dug: the hole is a boarded box with a dark floor behind heaps of
// dirt, and the finished water lies in a deck two steps up from the lot. All of it is built once and hidden until it is
// needed. What can be seen is never solid; unseen blocks are, laid out by FPoolPlace, which the cloud checks walk over.

namespace
{
    constexpr double PoolConfirmSeconds=8;
    constexpr double PoolConfirmPause=.75;
    // From the ground to the middle of the owner, and a little air.
    constexpr double OwnerRise=92;
    // A swimmer's feet, so the water comes up to the chest.
    constexpr double SwimmerSunk=FPoolPlace::WaterTop-122;

    // Shows or hides a group. Only its tagged parts are solid, and only while it shows.
    void SwapPoolGroup(USceneComponent* Group,bool Shown)
    {
        if(!Group) return;
        Group->SetVisibility(Shown,true);
        for(USceneComponent* C:Group->GetAttachChildren())
            if(auto* Mesh=Cast<UStaticMeshComponent>(C))
                if(Mesh->ComponentTags.Num()) Mesh->SetCollisionEnabled(Shown?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    }

    // Turns a part so its height runs from A to B, with its width kept level along X.
    FRotator PoolLean(const FVector& A,const FVector& B)
    {
        return FRotationMatrix::MakeFromZX(B-A,FVector(1,0,0)).Rotator();
    }
}

void AMotelSite::BuildPool()
{
    using P=FPoolPlace;
    PoolRoot=Part(NewObject<USceneComponent>(this),{P::CentreX,P::CentreY,P::Ground});
    // The board, a sandwich board like the building works'. It always stands.
    const FName Tag(TEXT("PoolBoard"));
    USceneComponent* Board=Part(NewObject<USceneComponent>(this),{P::BoardX,P::BoardY,0},PoolRoot);
    Box({0,0,76},{6,74,84},TEXT("F2EBD8"),Tag,Board);
    Box({0,0,121},{8,78,6},TEXT("1D8283"),Tag,Board);
    for(double Side:{-1.,1.}) Box({0,Side*30,17},{6,6,34},TEXT("1D8283"),Tag,Board);
    const double Heights[]={110,98,83,67,56};
    const float Sizes[]={5.f,7.f,11.f,3.8f,3.8f};
    const TCHAR* Inks[]={TEXT("1D5557"),TEXT("B23A26"),TEXT("2A1E12"),TEXT("2A1E12"),TEXT("2A1E12")};
    for(int32 Face=0;Face<2;++Face)
        for(int32 L=0;L<FSwimPool::BoardLines;++L)
            PoolBoardText[Face*FSwimPool::BoardLines+L]=Label(TEXT(""),{Face?-3.4:3.4,0,Heights[L]},Sizes[L],Inks[L],Face?180.f:0.f,Board);
    // What is solid: moved and sized by ShowPool, never seen, and no part of a group that shows.
    for(auto& Block:PoolBlocks)
    {
        Block=Box(FVector::ZeroVector,FVector(10),TEXT("CAB9A5"),FName(TEXT("Prop")),PoolRoot);
        Block->SetCastShadow(false);
        Retire(Block);
        Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    BuildPoolWorks();
    BuildPoolWater();
    BuildPoolLounge();
    BuildPoolSlide();
    ShowPool();
}

// The builders' fence, the digger, the hole, and what the later stages have lying about while they are built.
void AMotelSite::BuildPoolWorks()
{
    using P=FPoolPlace;
    USceneComponent* Group=nullptr;
    auto Start=[this,&Group](FVector At=FVector::ZeroVector) { return Group=Part(NewObject<USceneComponent>(this),At,PoolRoot); };
    auto Piece=[this,&Group](FVector At,FVector D,const TCHAR* Hex,UStaticMesh* Shape=nullptr) { return Box(At,D,Hex,NAME_None,Group,Shape,false); };
    auto Rod=[&Piece](FVector A,FVector B,double Wide,double Thick,const TCHAR* Hex,UStaticMesh* Shape=nullptr)
    {
        UStaticMeshComponent* C=Piece((A+B)/2,{Wide,Thick,FVector::Dist(A,B)},Hex,Shape);
        C->SetRelativeRotation(PoolLean(A,B));
        return C;
    };
    const double MidX=(P::West+P::East)/2, Long=P::East-P::West;

    // Orange tape fence on wooden posts, open enough to look through, and a sign on both long sides.
    PoolFence=Start();
    for(int32 K=0;K<=8;++K) for(double X:{P::West,P::East}) Piece({X,-P::HalfY+K*P::HalfY/4,57},{8,8,114},TEXT("8A5634"));
    for(int32 K=1;K<5;++K) for(double Side:{-1.,1.}) Piece({P::West+K*Long/5,Side*P::HalfY,57},{8,8,114},TEXT("8A5634"));
    for(double Z:{32.,64.,96.})
    {
        for(double X:{P::West,P::East}) Piece({X,0,Z},{3,P::HalfY*2,11},TEXT("E8702A"))->SetCastShadow(false);
        for(double Side:{-1.,1.}) Piece({MidX,Side*P::HalfY,Z},{Long,3,11},TEXT("E8702A"))->SetCastShadow(false);
    }
    for(int32 Face=0;Face<2;++Face)
    {
        const double X=Face?P::West-6:P::East+6, Front=Face?-2.4:2.4, Y=-187.5;
        const float Yaw=Face?180.f:0.f;
        Piece({X,Y,78},{4,132,58},TEXT("F7C064"));
        Piece({X,Y,78},{3,138,64},TEXT("2A1E12"));
        Label(TEXT("DANGER: HOLE"),{X+Front,Y,88},17,TEXT("2A1E12"),Yaw,Group);
        Label(TEXT("It is a very good hole"),{X+Front,Y,65},8.5f,TEXT("8A2B1E"),Yaw,Group);
    }

    // A small yellow digger at the far end, reaching for the hole.
    PoolDigger=Start({70,424,0});
    for(double Side:{-1.,1.})
    {
        Piece({Side*42,0,17},{26,92,34},TEXT("2B2B2E"));
        for(double End:{-1.,1.}) Piece({Side*42,End*46,17},{34,34,26},TEXT("2B2B2E"),Tube)->SetRelativeRotation(FRotator(90,0,0));
        for(int32 K=0;K<3;++K) Piece({Side*56,-32+K*32.,17},{18,18,3},TEXT("8D9294"),Tube)->SetRelativeRotation(FRotator(90,0,0));
    }
    Piece({0,0,38},{54,54,10},TEXT("3A3F45"),Tube);
    Piece({0,8,54},{104,92,24},TEXT("F7B451"));
    Piece({0,38,78},{100,34,26},TEXT("F7B451"));
    for(int32 K=0;K<4;++K) Piece({0,55.5,70+K*7.},{70,2,3},TEXT("2B2B2E"));
    Piece({-22,-10,90},{52,58,50},TEXT("F7B451"));
    Piece({-22,-10,122},{48,54,36},TEXT("254859"));
    for(double X:{-46.,2.}) for(double Y:{-37.,17.}) Piece({X,Y,120},{5,5,44},TEXT("F7B451"));
    Piece({-22,-10,143},{60,66,6},TEXT("F2EBD8"));
    // Boom, arm and bucket, with a round joint where they meet.
    Rod({28,-30,62},{28,-84,146},14,16,TEXT("F7B451"));
    Rod({28,-84,146},{28,-150,86},12,13,TEXT("F7B451"));
    for(FVector At:{FVector(28,-30,62),FVector(28,-84,146),FVector(28,-150,86)}) Piece(At,{20,20,20},TEXT("2B2B2E"),Ball);
    Piece({28,-156,64},{42,34,30},TEXT("5B5F63"));
    for(int32 K=0;K<3;++K) Rod({14+K*14.,-166,52},{14+K*14.,-160,40},5,5,TEXT("8D9294"));

    // The first day: the shape of the pool in stakes and string, and the first of the dirt.
    PoolStakes=Start();
    for(double X:{-1.,1.}) for(double Y:{-1.,1.}) Piece({X*P::WaterX,Y*P::WaterY,18},{4,4,36},TEXT("FFF8EC"));
    for(double Side:{-1.,1.})
    {
        Piece({Side*P::WaterX,0,26},{1.5,P::WaterY*2,1.5},TEXT("E8702A"))->SetCastShadow(false);
        Piece({0,Side*P::WaterY,26},{P::WaterX*2,1.5,1.5},TEXT("E8702A"))->SetCastShadow(false);
    }
    Piece({90,252,1},{120,130,2},TEXT("4F3424"),Tube);
    Piece({90,246,2},{84,92,2},TEXT("2B1B12"),Tube);
    Piece({-40,250,12},{120,110,70},TEXT("A7815A"),Ball);
    Piece({-96,220,6},{80,80,44},TEXT("C39869"),Ball);

    // The hole. The boards stand a little above the lot and the floor gets darker toward the middle, so from
    // anywhere the owner can stand it looks deep.
    PoolPit=Start();
    // Rough earth, because plain paint shines in the low sun and a shining floor looks shallow.
    auto Earth=[this](UStaticMeshComponent* C,const TCHAR* Hex) { if(UMaterialInterface* Rough=Surface(TEXT("sand"),Hex)) C->SetMaterial(0,Rough); return C; };
    const TCHAR* Depths[]={TEXT("5C3F2B"),TEXT("402A1C"),TEXT("291A11"),TEXT("170E09")};
    for(int32 K=0;K<4;++K) Earth(Piece({0,0,.8+K*.5},{P::WaterX*2-K*52,P::WaterY*2-K*70,1.6},Depths[K]),Depths[K])->SetCastShadow(false);
    for(double Side:{-1.,1.})
    {
        // Two courses of boards, darker below, with posts driven in along them.
        Piece({Side*(P::WaterX+3),0,13},{6,P::WaterY*2+12,26},TEXT("4A3020"));
        Piece({Side*(P::WaterX+3),0,37},{7,P::WaterY*2+14,20},TEXT("8A5634"));
        Piece({0,Side*(P::WaterY+3),13},{P::WaterX*2,6,26},TEXT("4A3020"));
        Piece({0,Side*(P::WaterY+3),37},{P::WaterX*2,7,20},TEXT("8A5634"));
        for(int32 K=0;K<6;++K) Piece({Side*(P::WaterX-3),-P::WaterY+44+K*114.4,28},{8,10,56},TEXT("6B4630"));
        for(int32 K=0;K<3;++K) Piece({-100+K*100.,Side*(P::WaterY-3),28},{10,8,56},TEXT("6B4630"));
    }
    // Heaps of dirt, banked up behind the boards.
    FRandomStream Dice(1962);
    for(int32 K=0;K<9;++K)
    {
        const double Size=Dice.FRandRange(96,150);
        const TCHAR* Dirt=K%2?TEXT("A7815A"):TEXT("C39869");
        Earth(Piece({-222+Dice.FRandRange(-10,10),-410+K*102.,4},{Size*.8,Size,Dice.FRandRange(70,120)},Dirt,Ball),Dirt);
    }
    for(int32 K=0;K<4;++K)
    {
        const double Size=Dice.FRandRange(90,120);
        const TCHAR* Dirt=K%2?TEXT("C39869"):TEXT("A7815A");
        Earth(Piece({-120+K*100.,-414,3},{Size,Size*.85,Dice.FRandRange(56,86)},Dirt,Ball),Dirt);
    }
    // A shovel in the last heap, a ladder out, and a puddle somebody already moved into.
    Rod({184,-400,20},{196,-392,132},4,4,TEXT("8A5634"),Tube);
    Piece({197,-391.5,134},{20,5,5},TEXT("8A5634"));
    for(double Side:{-1.,1.}) Rod({100,Side*17-120,2},{186,Side*17-120,104},5,5,TEXT("D9A13B"));
    for(int32 K=0;K<4;++K) Piece({117+K*20.,-120,22+K*23.7},{4,34,4},TEXT("D9A13B"));
    Piece({-20,60,3.2},{120,150,1.2},TEXT("29484E"),Tube)->SetCastShadow(false);
    Piece({-26,70,9},{17,13,12},TEXT("FFC93C"),Ball);
    Piece({-19,70,17},{9,9,9},TEXT("FFC93C"),Ball);
    Piece({-13.5,70,16},{5,5,2.5},TEXT("E8702A"),Ball);

    // Tiling: a cement mixer, sacks, and pallets of tiles.
    PoolMixer=Start({40,424,0});
    for(double Side:{-1.,1.})
    {
        Rod({Side*34,-22,0},{Side*24,4,62},6,6,TEXT("1D8283"));
        Rod({Side*34,30,0},{Side*24,4,62},6,6,TEXT("1D8283"));
        Piece({Side*40,30,15},{30,30,8},TEXT("2B2B2E"),Tube)->SetRelativeRotation(FRotator(90,0,0));
    }
    Piece({0,4,78},{74,74,74},TEXT("E8702A"),Ball);
    Rod({0,-4,84},{0,-44,122},56,56,TEXT("E8702A"),Tube);
    Rod({0,-43,121},{0,-46,124},46,46,TEXT("2B2B2E"),Tube);
    for(int32 K=0;K<3;++K) Piece({96+K%2*8.,10,12+K*17.},{66,44,18},K%2?TEXT("E9DCC3"):TEXT("D8C79A"),Ball);
    for(double X:{-88.,-160.})
    {
        Piece({X,6,5},{66,66,10},TEXT("8A5634"));
        for(int32 K=0;K<4;++K) Piece({X,6,16+K*13.},{56,56,12},K%2?TEXT("FFF0D0"):TEXT("1D8283"));
    }

    // Loungers still in their boxes. Solid, because the deck is open by now, and clear of where a wet owner lands.
    PoolCrates=Start({0,0,P::Deck});
    for(double Side:{-1.,1.})
    {
        Box({285,Side*400,34},{62,110,68},TEXT("B98A54"),FName(TEXT("Prop")),Group);
        Piece({285,Side*400,34},{64,12,70},TEXT("E3C48F"));
        for(int32 Face=0;Face<2;++Face)
            Label(Side<0?TEXT("LOUNGERS"):TEXT("SOME ASSEMBLY"),{285+(Face?-32.6:32.6),Side*400,Side<0?48.:46.},Side<0?14.f:10.f,TEXT("2A1E12"),Face?180.f:0.f,Group);
    }

    // The slide in nine parts, and one left over.
    PoolSlideParts=Start({0,0,P::Deck});
    Box({0,455,16},{150,62,32},TEXT("B98A54"),FName(TEXT("Prop")),Group);
    for(int32 K=0;K<3;++K) Piece({-44+K*44.,455,50},{38,38,40},K%2?TEXT("FF6FB0"):TEXT("FF4FA3"),Tube);
    for(int32 K=0;K<2;++K) Piece({-22+K*44.,455,86},{38,38,32},K%2?TEXT("FF4FA3"):TEXT("FF6FB0"),Tube);
    Label(TEXT("PART 7 OF 9"),{75.6,455,16},8,TEXT("2A1E12"),0,Group);
}

// The deck, the water, what floats in it, and the slime when nobody skims.
void AMotelSite::BuildPoolWater()
{
    using P=FPoolPlace;
    USceneComponent* Group=PoolWater=Part(NewObject<USceneComponent>(this),FVector::ZeroVector,PoolRoot);
    auto Piece=[this,&Group](FVector At,FVector D,const TCHAR* Hex,UStaticMesh* Shape=nullptr) { return Box(At,D,Hex,NAME_None,Group,Shape,false); };
    UMaterialInterface* Paving=Surface(TEXT("concrete"),TEXT("CAB9A5"));
    auto Slab=[&Piece,Paving](FVector At,FVector D)
    {
        UStaticMeshComponent* C=Piece(At,D,TEXT("CAB9A5"));
        if(Paving) C->SetMaterial(0,Paving);
    };
    // The same four strips as FPoolPlace::Blocks: the motel's orange below, paving on top.
    const double Lip=6;
    for(double Side:{-1.,1.})
    {
        const double Edge=Side<0?P::West:P::East, Inner=Side*P::WaterX, Wide=FMath::Abs(Edge-Inner), Mid=(Edge+Inner)/2;
        Piece({Mid-Side*2,0,(P::Deck-Lip)/2},{Wide-4,P::HalfY*2-8,P::Deck-Lip},TEXT("CD7342"));
        Slab({Mid,0,P::Deck-Lip/2},{Wide,P::HalfY*2,Lip});
        const double MidY=Side*(P::HalfY+P::WaterY)/2;
        Piece({0,MidY-Side*2,(P::Deck-Lip)/2},{P::WaterX*2,P::HalfY-P::WaterY-4,P::Deck-Lip},TEXT("CD7342"));
        Slab({0,MidY,P::Deck-Lip/2},{P::WaterX*2,P::HalfY-P::WaterY,Lip});
    }
    Slab({(P::East+P::StepsTo)/2,0,P::Step/2},{P::StepsTo-P::East,P::StepsHalf*2,P::Step});
    // A rounded white edge, with a band of teal and cream tiles under it.
    for(double Side:{-1.,1.})
    {
        Piece({Side*P::WaterX,0,P::Deck-1},{14,14,P::WaterY*2},TEXT("FFF8EC"),Tube)->SetRelativeRotation(FRotator(0,0,90));
        Piece({0,Side*P::WaterY,P::Deck-1},{14,14,P::WaterX*2},TEXT("FFF8EC"),Tube)->SetRelativeRotation(FRotator(90,0,0));
        for(double End:{-1.,1.}) Piece({Side*P::WaterX,End*P::WaterY,P::Deck-1},{14,14,14},TEXT("FFF8EC"),Ball);
        Piece({Side*(P::WaterX-2),0,31},{4,P::WaterY*2,12},TEXT("1D8283"))->SetCastShadow(false);
        Piece({0,Side*(P::WaterY-2),31},{P::WaterX*2,4,12},TEXT("1D8283"))->SetCastShadow(false);
        for(int32 K=0;K<11;++K) Piece({Side*(P::WaterX-3),-300+K*60.,33},{4,28,5},TEXT("FFF0D0"))->SetCastShadow(false);
        for(int32 K=0;K<5;++K) Piece({-120+K*60.,Side*(P::WaterY-3),33},{28,4,5},TEXT("FFF0D0"))->SetCastShadow(false);
    }
    // The water gets deeper blue toward the slide's end.
    const TCHAR* Blues[]={TEXT("5FCBCF"),TEXT("57C4CB"),TEXT("4FBDC7"),TEXT("47B6C3")};
    for(int32 K=0;K<4;++K) Piece({0,-P::WaterY*.75+K*P::WaterY*.5,P::WaterTop/2},{P::WaterX*2,P::WaterY*.5,P::WaterTop},Blues[K])->SetCastShadow(false);
    FRandomStream Dice(77);
    for(int32 K=0;K<16;++K)
    {
        UStaticMeshComponent* Glint=Piece({Dice.FRandRange(-118,118),-300+K*39.,P::WaterTop+.5},{Dice.FRandRange(26,58),4,.6},TEXT("A9E6E4"),Tube);
        Glint->SetRelativeRotation(FRotator(0,Dice.FRandRange(-24,24),0));
        Glint->SetCastShadow(false);
    }
    // The way out, at the shallow end, and the net on its hooks.
    for(double Side:{-1.,1.})
    {
        Piece({Side*22,-P::WaterY-16,62},{5,5,48},TEXT("C9D1CF"),Tube);
        Piece({Side*22,-P::WaterY+10,58},{5,5,56},TEXT("C9D1CF"),Tube);
        Piece({Side*22,-P::WaterY-3,86},{5,5,26},TEXT("C9D1CF"),Tube)->SetRelativeRotation(FRotator(0,0,90));
        for(double Y:{-16.,10.}) Piece({Side*22,-P::WaterY+Y,86},{5,5,5},TEXT("C9D1CF"),Ball);
    }
    Piece({-262,-40,P::Deck+3},{4,4,300},TEXT("C9D1CF"),Tube)->SetRelativeRotation(FRotator(0,0,90));
    Piece({-262,126,P::Deck+3},{46,46,3},TEXT("1D8283"),Tube);
    Piece({-262,126,P::Deck+4},{36,36,3},TEXT("FFF8EC"),Tube);

    PoolMurk=Group=Part(NewObject<USceneComponent>(this),FVector::ZeroVector,PoolRoot);
    Piece({0,0,P::WaterTop+.8},{P::WaterX*2-8,P::WaterY*2-8,.8},TEXT("6E8F3A"))->SetCastShadow(false);
    for(int32 K=0;K<18;++K)
    {
        const double Size=Dice.FRandRange(30,84);
        Piece({Dice.FRandRange(-96,96),-280+K*32.,P::WaterTop+1.2},{Size,Size*.7,1.6},K%2?TEXT("55702E"):TEXT("89A648"),Ball)->SetCastShadow(false);
    }

    // Six clumps of leaves, each with a larger unseen patch to aim at.
    const TCHAR* Leaves[]={TEXT("B97C3A"),TEXT("8A5634"),TEXT("C9A03A"),TEXT("6B7A3A")};
    for(int32 I=0;I<P::Spots;++I)
    {
        PoolLeaves[I]=Group=Part(NewObject<USceneComponent>(this),{P::LeafX(I),P::LeafY(I),P::WaterTop},PoolRoot);
        for(int32 K=0;K<9;++K)
        {
            const double Turn=K*2.4, Out=5+K*2.3;
            UStaticMeshComponent* Leaf=Piece({Out*FMath::Cos(Turn),Out*FMath::Sin(Turn),2+K%3*.8},{15,8,1.8},Leaves[(K+I)%4],Ball);
            Leaf->SetRelativeRotation(FRotator(Dice.FRandRange(-10,10),K*77.,0));
            Leaf->SetCastShadow(false);
        }
        UStaticMeshComponent* Aim=Box({0,0,6},{58,58,12},TEXT("B97C3A"),FName(*FString::Printf(TEXT("PoolSkim%d"),I)),Group);
        Aim->SetCollisionResponseToAllChannels(ECR_Ignore);
        Aim->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Retire(Aim);
    }

    // What turns up among them, floating in the last place.
    auto Odd=[this,&Group](int32 I)
    {
        PoolOddities[I]=Group=Part(NewObject<USceneComponent>(this),{P::LeafX(FSwimPool::OddSpot),P::LeafY(FSwimPool::OddSpot),P::WaterTop},PoolRoot);
    };
    Odd(0);
    Piece({0,0,8},{30,22,20},TEXT("FFC93C"),Ball);
    Piece({-13,0,14},{14,14,9},TEXT("FFC93C"),Ball);
    Piece({10,0,22},{16,16,16},TEXT("FFC93C"),Ball);
    Piece({19,0,21},{8,9,4},TEXT("E8702A"),Ball);
    for(double Side:{-1.,1.}) Piece({16,Side*5,25},{2.6,2.6,2.6},TEXT("1E1A18"),Ball);
    Odd(1);
    Piece({0,0,4},{30,12,10},TEXT("6B4630"),Ball);
    Piece({-8,0,14},{14,13,26},TEXT("6B4630"),Tube);
    Piece({-8,0,26},{16,15,3},TEXT("8A5634"),Tube);
    Piece({0,0,-.5},{32,13,3},TEXT("2B2B2E"));
    Odd(2);
    Piece({0,0,8},{20,20,20},TEXT("1D8283"),Ball);
    Piece({3,0,21},{14,14,14},TEXT("E3A27E"),Ball);
    Piece({8,0,15},{10,13,15},TEXT("F2EBD8"),Ball);
    Piece({1,0,28},{16,16,5},TEXT("B93F29"),Tube);
    Piece({1,0,33},{11,11,7},TEXT("B93F29"),Tube);
    Piece({1,0,39},{6,6,7},TEXT("B93F29"),Tube);
    Piece({10.6,0,21},{4,4,4},TEXT("E3A27E"),Ball);
    Odd(3);
    Piece({0,0,10},{30,20,20},TEXT("C9D1CF"));
    for(double Side:{-1.,1.}) Piece({0,Side*4,21},{22,3,3},TEXT("2B2B2E"));
    Piece({0,-4,24},{16,2.4,12},TEXT("D9A13B"));
    Piece({16,0,13},{3,8,3},TEXT("2B2B2E"));
    Odd(4);
    Piece({0,0,14},{16,16,36},TEXT("506E52"),Tube);
    Piece({0,0,32},{16,16,16},TEXT("506E52"),Ball);
    for(double Side:{-1.,1.})
    {
        Piece({0,Side*12,18},{8,16,8},TEXT("506E52"),Ball);
        Piece({0,Side*18,26},{8,8,20},TEXT("506E52"),Ball);
        Piece({0,Side*18,24},{17,17,8},TEXT("E8702A"),Tube);
    }
    Piece({0,0,39},{9,9,6},TEXT("FF6FB0"),Ball);
}

// Four loungers, two umbrellas, and lights strung from the corners.
void AMotelSite::BuildPoolLounge()
{
    using P=FPoolPlace;
    USceneComponent* Group=PoolLounge=Part(NewObject<USceneComponent>(this),{0,0,P::Deck},PoolRoot);
    auto Piece=[this,&Group](FVector At,FVector D,const TCHAR* Hex,UStaticMesh* Shape=nullptr) { return Box(At,D,Hex,NAME_None,Group,Shape,false); };
    auto Rod=[&Piece](FVector A,FVector B,double Wide,double Thick,const TCHAR* Hex,UStaticMesh* Shape=nullptr)
    {
        UStaticMeshComponent* C=Piece((A+B)/2,{Wide,Thick,FVector::Dist(A,B)},Hex,Shape);
        C->SetRelativeRotation(PoolLean(A,B));
        return C;
    };
    for(int32 I=0;I<P::Loungers;++I)
    {
        // Heads toward the umbrella each pair shares.
        const double X=P::LoungerX, Y=P::LoungerY(I), Head=FMath::Abs(Y)>P::UmbrellaY?(Y<0?1.:-1.):(Y<0?-1.:1.);
        for(double Side:{-1.,1.})
        {
            Piece({X+Side*27,Y,25},{5,178,5},TEXT("FFF8EC"));
            for(double End:{-74.,66.}) Piece({X+Side*27,Y+End,12},{4.5,4.5,24},TEXT("FFF8EC"),Tube);
        }
        Piece({X,Y-Head*30,30},{52,118,7},TEXT("1D8283"));
        for(int32 K=0;K<3;++K) Piece({X,Y-Head*(72-K*40.),30.4},{52.6,9,7},TEXT("FFF0D0"));
        Rod({X,Y+Head*28,31},{X,Y+Head*84,62},52,7,TEXT("1D8283"));
        Rod({X,Y+Head*64,56},{X,Y+Head*82,66},40,8,TEXT("FFF0D0"));
    }
    // One was taken before breakfast. Nobody has seen by whom.
    Piece({P::LoungerX,P::LoungerY(2)-34,34.4},{44,92,1.6},TEXT("FF6FB0"));
    for(double Y:{-70.,2.}) Piece({P::LoungerX,P::LoungerY(2)+Y,34.8},{44.4,6,1.6},TEXT("FFF8EC"));
    for(double Side:{-1.,1.})
    {
        const FVector At(P::LoungerX,Side*P::UmbrellaY,0);
        Piece(At+FVector(0,0,3),{44,44,6},TEXT("8D9294"),Tube);
        Piece(At+FVector(0,0,112),{6,6,218},TEXT("FFF8EC"),Tube);
        for(int32 K=0;K<6;++K) Piece(At+FVector(0,0,194+K*7.),{176-K*28.,176-K*28.,8},K%2?TEXT("FFF0D0"):TEXT("B93F29"),Tube);
        Piece(At+FVector(0,0,238),{11,11,11},TEXT("F7C064"),Ball);
    }
    // Lights from post to post, sagging a little in the middle.
    const double Far=P::HalfY-8, Left=P::West+8, Right=P::East-8, Top=P::PostTall-6;
    const FVector Corners[]={{Left,-Far,Top},{Right,-Far,Top},{Right,Far,Top},{Left,Far,Top}};
    for(int32 C=0;C<4;++C)
    {
        const FVector A=Corners[C], B=Corners[(C+1)%4];
        Piece({A.X,A.Y,P::PostTall/2},{8,8,P::PostTall},TEXT("1D8283"),Tube);
        Piece({A.X,A.Y,P::PostTall+3},{13,13,13},TEXT("F7C064"),Ball);
        const int32 Bits=FMath::RoundToInt32(FVector::Dist(A,B)/100);
        auto On=[&](double T) { return FMath::Lerp(A,B,T)-FVector(0,0,30*4*T*(1-T)); };
        for(int32 K=0;K<Bits;++K)
        {
            Rod(On(double(K)/Bits),On(double(K+1)/Bits),1.6,1.6,TEXT("2B2B2E"))->SetCastShadow(false);
            Piece(On((K+.5)/Bits)-FVector(0,0,6),{9,9,11},TEXT("FFDC82"),Ball)->SetCastShadow(false);
        }
    }
    UPointLightComponent* Lamp=NewObject<UPointLightComponent>(this);
    Lamp->SetCastShadows(false);
    Lamp->SetLightColor(FColor(255,214,150));
    Lamp->SetIntensity(2600);
    Lamp->SetAttenuationRadius(850);
    Part(Lamp,{20,0,190},Group);
}

// A pink slide off a tower at the deep end, with a duck on top.
void AMotelSite::BuildPoolSlide()
{
    using P=FPoolPlace;
    USceneComponent* Group=PoolSlide=Part(NewObject<USceneComponent>(this),FVector::ZeroVector,PoolRoot);
    auto Piece=[this,&Group](FVector At,FVector D,const TCHAR* Hex,UStaticMesh* Shape=nullptr) { return Box(At,D,Hex,NAME_None,Group,Shape,false); };
    auto Rod=[&Piece](FVector A,FVector B,double Wide,double Thick,const TCHAR* Hex,UStaticMesh* Shape=nullptr)
    {
        UStaticMeshComponent* C=Piece((A+B)/2,{Wide,Thick,FVector::Dist(A,B)},Hex,Shape);
        C->SetRelativeRotation(PoolLean(A,B));
        return C;
    };
    constexpr double Roof=318, Post=45;
    for(double X:{-Post,Post}) for(double Y:{-Post,Post})
        Piece({X,P::TowerY+Y,(P::Deck+Roof)/2},{8,8,Roof-P::Deck},TEXT("1D8283"),Tube);
    Piece({0,P::TowerY,P::TowerTop-3},{102,102,6},TEXT("8A5634"));
    for(double Z:{36.,62.})
    {
        for(double Side:{-1.,1.}) Piece({Side*Post,P::TowerY,P::TowerTop+Z},{4,Post*2,4},TEXT("FFF0D0"));
    }
    // The ladder up the back.
    for(double Side:{-1.,1.}) Piece({Side*19,P::TowerY+Post+3,(P::Deck+P::TowerTop+50)/2},{5,5,P::TowerTop+50-P::Deck},TEXT("C9D1CF"),Tube);
    for(int32 K=0;K<6;++K) Piece({0,P::TowerY+Post+3,P::Deck+22+K*27.},{38,4,4},TEXT("C9D1CF"),Tube)->SetRelativeRotation(FRotator(90,0,0));
    // The chute, steep and then flat, ending a little above the water.
    const FVector Run[]={{0,398,P::TowerTop+1},{0,340,182},{0,276,128},{0,214,80},{0,168,57},{0,130,50}};
    for(int32 K=0;K+1<int32(UE_ARRAY_COUNT(Run));++K)
    {
        Rod(Run[K],Run[K+1],62,5,TEXT("FF6FB0"));
        for(double Side:{-1.,1.}) Rod(Run[K]+FVector(Side*31,0,8),Run[K+1]+FVector(Side*31,0,8),12,12,TEXT("FF4FA3"),Tube);
    }
    for(const FVector& At:Run) for(double Side:{-1.,1.}) Piece(At+FVector(Side*31,0,8),{12,12,12},TEXT("FF4FA3"),Ball);
    for(double Side:{-1.,1.}) Piece({Side*24,262,(P::WaterTop+114)/2},{7,7,114-P::WaterTop},TEXT("1D8283"),Tube);
    // A striped roof, and the duck.
    for(int32 K=0;K<3;++K) Piece({0,P::TowerY,Roof+4+K*8.},{140-K*36.,140-K*36.,9},K%2?TEXT("B93F29"):TEXT("FFF0D0"),Tube);
    const double Nest=Roof+24;
    Piece({0,P::TowerY,Nest+27},{96,70,62},TEXT("FFC93C"),Ball);
    Piece({-42,P::TowerY,Nest+42},{42,40,26},TEXT("FFC93C"),Ball);
    for(double Side:{-1.,1.}) Piece({-6,P::TowerY+Side*32,Nest+30},{54,14,34},TEXT("F2B62E"),Ball);
    Piece({30,P::TowerY,Nest+70},{50,50,50},TEXT("FFC93C"),Ball);
    Piece({58,P::TowerY,Nest+66},{26,28,10},TEXT("E8702A"),Ball);
    for(double Side:{-1.,1.}) Piece({49,P::TowerY+Side*13,Nest+79},{9,9,9},TEXT("1E1A18"),Ball);
}

// Everything follows from the rules' own state, so it can be called after any change.
void AMotelSite::ShowPool()
{
    using P=FPoolPlace;
    if(!PoolRoot) return;
    const FSwimPool& S=SwimPool;
    const bool Digging=!S.Built && S.Working(), Tiling=S.Built==PoolStage::Water && S.Working();
    SwapPoolGroup(PoolFence,S.Fenced());
    SwapPoolGroup(PoolStakes,Digging);
    SwapPoolGroup(PoolPit,S.Built==PoolStage::Water);
    SwapPoolGroup(PoolDigger,S.Fenced() && !Tiling);
    SwapPoolGroup(PoolMixer,Tiling);
    SwapPoolGroup(PoolWater,S.HasWater());
    SwapPoolGroup(PoolMurk,S.Closed());
    SwapPoolGroup(PoolCrates,S.Built==PoolStage::Loungers && S.Working());
    SwapPoolGroup(PoolLounge,S.Built>PoolStage::Loungers);
    SwapPoolGroup(PoolSlideParts,S.Built==PoolStage::Slide && S.Working());
    SwapPoolGroup(PoolSlide,S.Built>PoolStage::Slide);
    for(int32 I=0;I<P::Spots;++I) SwapPoolGroup(PoolLeaves[I],S.FloatsAt(I));
    for(int32 I=0;I<FSwimPool::Odds;++I) SwapPoolGroup(PoolOddities[I],S.IsOdd(FSwimPool::OddSpot) && S.Odd()==I);
    for(int32 I=0;I<FSwimPool::BoardLines*2;++I)
        if(PoolBoardText[I]) PoolBoardText[I]->SetText(FText::FromString(S.BoardLine(I%FSwimPool::BoardLines)));

    P::FBlock Solid[P::MostBlocks];
    const int32 Solids=P::Blocks(S.Built,S.Fenced(),Solid);
    for(int32 I=0;I<P::MostBlocks;++I)
    {
        UStaticMeshComponent* Block=PoolBlocks[I];
        if(!Block) continue;
        if(I<Solids)
        {
            const P::FBlock& B=Solid[I];
            Block->SetRelativeLocation({B.X,B.Y,(B.Bottom+B.Top)/2});
            Block->SetRelativeScale3D(FVector(B.WideX,B.WideY,B.Top-B.Bottom)/100);
        }
        Block->SetCollisionEnabled(I<Solids?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    }
    ShowSwimmers();

    if(!HasActorBegunPlay()) return;
    // Nobody and nothing is left standing in what just went up.
    const int32 Shape=S.Built*2+int32(S.Working());
    if(Shape!=PoolShape)
    {
        PoolShape=Shape;
        const FVector Middle(P::CentreX,P::CentreY,P::Ground);
        const APlayerController* PC=GetWorld()->GetFirstPlayerController();
        if(APawn* Walker=PC?PC->GetPawn():nullptr)
        {
            const FVector At=GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())-Middle;
            if(P::InPlot(At.X,At.Y,P::Body+4))
                Walker->SetActorLocation(GetActorTransform().TransformPosition(Middle+P::Aside()+FVector(0,0,OwnerRise)),false,nullptr,ETeleportType::TeleportPhysics);
        }
        int32 Moved=0;
        for(int32 I=0;I<MaxParcels;++I)
        {
            FParcel& Carton=Parcels[I];
            if(Carton.Item==INDEX_NONE || I==HeldParcel || I==Runner.Carry || !P::InPlot(Carton.Spot.X-P::CentreX,Carton.Spot.Y-P::CentreY,P::Body)) continue;
            Carton.Spot=Middle+P::Aside(++Moved);
        }
        if(Moved) ShowParcels();
    }
    // Only a pool with water in it needs watching.
    FTimerManager& Timers=GetWorldTimerManager();
    if(!S.HasWater()) Timers.ClearTimer(PoolTimer);
    else if(!Timers.IsTimerActive(PoolTimer)) Timers.SetTimer(PoolTimer,this,&AMotelSite::WatchPool,.1f,true);
}

void AMotelSite::ShowSwimmers(int32 Extras)
{
    using P=FPoolPlace;
    for(int32 I=0;I<GuestFigures;++I)
        if(((PoolFigures>>I)&1) && I!=VisibleGuest && Figures[I].Body) Figures[I].Body->SetVisibility(false,true);
    PoolFigures=0;
    if(!SwimPool.Open()) return;
    int32 InWater=0;
    auto Dip=[&](int32 Guest)
    {
        if(Guest<0 || Guest>=GuestFigures || Guest==VisibleGuest || InWater>=FReception::MaxRooms || ((PoolFigures>>Guest)&1) || !Figures[Guest].Body) return;
        FTravelerRig& Rig=Figures[Guest];
        // Two rows facing each other, standing on the bottom.
        Rig.Body->SetRelativeLocationAndRotation({P::CentreX+P::SwimmerX(InWater),P::CentreY+P::SwimmerY(InWater),P::Ground+SwimmerSunk},
            FRotator(0,InWater%2?150.+InWater*9:20.+InWater*9,0));
        for(int32 Side=0;Side<2;++Side)
        {
            Rig.Arms[Side]->SetRelativeRotation(FRotator::ZeroRotator);
            Rig.Legs[Side]->SetRelativeRotation(FRotator::ZeroRotator);
        }
        Rig.Body->SetVisibility(true,true);
        Animate(Rig,Rig.Idle);
        PoolFigures|=1<<Guest;
        ++InWater;
    };
    // They swim the day they arrive, once they have found their room.
    for(int32 I=0;I<Register.Rooms();++I)
        if(SwimPool.Swimmer(I) && Register.Stays[I].Visitor!=INDEX_NONE && Register.Stays[I].Night==Register.Day) Dip(Register.Stays[I].Visitor);
    for(int32 Guest=0;Guest<Extras;++Guest) Dip(Guest);
}

// An owner who walks off the edge gets wet and is put back on the deck.
void AMotelSite::WatchPool()
{
    using P=FPoolPlace;
    if(!SwimPool.HasWater() || InOpening()) return;
    const APlayerController* PC=GetWorld()->GetFirstPlayerController();
    auto* Walker=PC?Cast<ACaretaker>(PC->GetPawn()):nullptr;
    if(!Walker) return;
    const FVector Middle(P::CentreX,P::CentreY,P::Ground);
    const FVector At=GetActorTransform().InverseTransformPosition(Walker->GetActorLocation())-Middle;
    if(!P::Wet(At.X,At.Y) || At.Z>P::Deck+200) return;
    Walker->SetActorLocation(GetActorTransform().TransformPosition(Middle+P::Dry(SwimPool.Built,At.X,At.Y)+FVector(0,0,OwnerRise)),false,nullptr,ETeleportType::TeleportPhysics);
    Walker->GetCharacterMovement()->StopMovementImmediately();
    AMotelSound::Play(this,EMotelSound::Wipe);
    AMotelSound::Play(this,EMotelSound::Pat,.1f);
    const TCHAR* Lines[]={TEXT("Splash  /  The master key floats, it turns out"),TEXT("Splash  /  Both shoes are full"),TEXT("Splash  /  Seven out of ten")};
    Walker->Announce(Lines[Splashes++%int32(UE_ARRAY_COUNT(Lines))],1.95f,false);
}

FString AMotelSite::PoolPrompt(const FString& Tag) const
{
    if(Tag==TEXT("PoolBoard"))
    {
        const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
        if(Now<PoolConfirmUntil && SwimPool.Check(Register)==EPoolSale::Done)
            return FString::Printf(TEXT("Press again to pay $%d"),FSwimPool::Plan(SwimPool.Built).Price);
        return SwimPool.Prompt(Register);
    }
    if(!Tag.StartsWith(TEXT("PoolSkim"))) return {};
    const int32 Spot=FCString::Atoi(*Tag.RightChop(8));
    if(!SwimPool.FloatsAt(Spot)) return {};
    return SwimPool.IsOdd(Spot)?TEXT("Net out whatever that is"):TEXT("Net the leaves");
}

FString AMotelSite::PoolUse(const FString& Tag)
{
    if(Tag.StartsWith(TEXT("PoolSkim")))
    {
        const int32 Spot=FCString::Atoi(*Tag.RightChop(8));
        const bool Oddity=SwimPool.IsOdd(Spot);
        const FString Said=SwimPool.Skim(Spot);
        if(Said.IsEmpty()) return {};
        AMotelSound::Play(this,!SwimPool.Dirty()?EMotelSound::ChoreDone:Oddity?EMotelSound::Can:EMotelSound::Wipe);
        ShowPool();
        return Said;
    }
    if(Tag!=TEXT("PoolBoard")) return {};
    const EPoolSale Can=SwimPool.Check(Register);
    if(Can!=EPoolSale::Done)
    {
        if(Can==EPoolSale::Short) AMotelSound::Play(this,EMotelSound::Refused);
        return SwimPool.Prompt(Register);
    }
    const FPoolPlan& Next=FSwimPool::Plan(SwimPool.Built);
    // As at the other boards: the first press names the price, and a second one a moment later pays.
    const double Now=GetWorld()?GetWorld()->GetTimeSeconds():0.;
    if(Now>=PoolConfirmUntil || Now<PoolConfirmFrom)
    {
        if(Now>=PoolConfirmUntil) PoolConfirmFrom=Now+PoolConfirmPause;
        PoolConfirmUntil=Now+PoolConfirmSeconds;
        return FString::Printf(TEXT("%s for $%d?  /  Press again to pay"),Next.Verb,Next.Price);
    }
    PoolConfirmUntil=0;
    if(SwimPool.Buy(Register)!=EPoolSale::Done) return SwimPool.Prompt(Register);
    AMotelSound::Play(this,EMotelSound::Purchase);
    ShowPool();
    return Next.Paid;
}

FString AMotelSite::PoolLine() const
{
    // A handyman gets to it before it closes, so then it is only a job for an owner who likes it.
    if(!SwimPool.Dirty() || (Handyman.Hired() && !SwimPool.Closed())) return {};
    return SwimPool.Closed()?TEXT("Skim the green pool to open it again"):TEXT("Skim the leaves off the pool");
}

bool AMotelSite::PoolPutAway() const
{
    return PoolRoot && PoolRoot->bHiddenInGame;
}

// For the scripted playtest's pictures: the pool at any stage, for nothing. Does nothing in the real game.
bool AMotelSite::StagePool(int32 Built,int32 Left,bool Leafy,int32 Swimmers)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("MotelCheck"))) return false;
    SwimPool=FSwimPool{};
    SwimPool.Built=FMath::Clamp(Built,0,PoolStage::Count);
    SwimPool.Left=Left;
    if(Leafy && SwimPool.HasWater())
    {
        SwimPool.Floating=FSwimPool::AllSpots;
        SwimPool.Nights=FSwimPool::ClearNights;
    }
    ShowPool();
    if(Swimmers) ShowSwimmers(Swimmers);
    return true;
}
