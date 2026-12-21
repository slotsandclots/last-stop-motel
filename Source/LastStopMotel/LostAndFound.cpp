#include "MotelSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

// The lost and found case in the lobby, against Room 101's wall on the guest side of the desk. Its two
// shelves are the display case: one spot for each item in Finds.h, lower shelf first, so the gaps show.
namespace
{
    constexpr double CaseX = 120, CaseY = -35;
    FVector CaseSpot(int32 Item, double Height)
    {
        const double Shelf = Item < 6 ? 52. : 81.;
        return {CaseX - 47.5 + (Item % 6) * 19., CaseY - 3., Shelf + Height / 2};
    }
}

void AMotelSite::BuildFindCase()
{
    const FName Tag(TEXT("Finds"));
    const FString Wood = TEXT("6B4130"), Shelf = TEXT("C99A62");
    Box({CaseX, CaseY, 25}, {120, 40, 50}, Wood, Tag);
    Box({CaseX, CaseY + 19, 81}, {120, 3, 60}, TEXT("2F3E44"), Tag);
    for (double Side : {-58.5, 58.5}) Box({CaseX + Side, CaseY, 81}, {3, 40, 60}, Wood, Tag);
    Box({CaseX, CaseY, 112}, {124, 44, 3}, Wood, Tag);
    Box({CaseX, CaseY, 51}, {116, 38, 2}, Shelf, Tag);
    Box({CaseX, CaseY, 80}, {114, 38, 2}, Shelf, Tag);
    Box({CaseX, CaseY - 20.5, 34}, {92, 1, 18}, TEXT("1D5557"), Tag);
    Label(TEXT("LOST + FOUND"), {CaseX, CaseY - 21.5, 34}, 8.5f, TEXT("FFF0C5"), -90);
    Glow({CaseX, CaseY - 8, 106}, 70, 130, FColor(255, 236, 200));
    for (int32 I = 0; I < FLostAndFound::Items; ++I)
    {
        const FFindItem& What = FLostAndFound::Item(I);
        const FVector Size = What.Shape == 0 ? FVector(12, 8, 8) : What.Shape == 1 ? FVector(8, 8, 11) : FVector(9, 9, 9);
        CaseItems[I] = Part(NewObject<USceneComponent>(this), CaseSpot(I, Size.Z));
        Box({0, 0, 0}, Size, What.Color, Tag, CaseItems[I], What.Shape == 1 ? Tube.Get() : What.Shape == 2 ? Ball.Get() : nullptr);
        // A thin tier-coloured tag in front of each item.
        Box({0, -6, -Size.Z / 2 + .6}, {8, 2, 1}, FLostAndFound::TierColor(What.Tier), Tag, CaseItems[I]);
    }
    ShowFindCase();
}

void AMotelSite::ShowFindCase()
{
    for (int32 I = 0; I < FLostAndFound::Items; ++I)
        if (CaseItems[I]) ShowGroup(CaseItems[I], Finds.InCase(I) != INDEX_NONE);
}

void AMotelSite::OpenFinds()
{
    Hands = FHandWork{};
    Hands.Room = 0;
    Hands.Task = Chore::Finds;
    FindsNote.Empty();
    Hands.Frame({CaseX, CaseY - 175, 150}, {CaseX, CaseY, 82}, 700);
}

FString AMotelSite::FindsClick(int32 Button)
{
    const FString Note = Finds.Click(Button, Register);
    if (!Note.IsEmpty()) FindsNote = Note;
    ShowFindCase();
    return {};
}

void AMotelSite::RevealFind(int32 Room, uint8 Task)
{
    Finds.Discover(Room, Task);
}

void AMotelSite::FindsNight()
{
    int32 KeptBefore = 0;
    for (const FFind& F : Finds.Finds) KeptBefore += F.State == EFindState::Unclaimed;
    const TArray<FLostAndFound::FCall> Night = Finds.Night(Register, Register.Report);
    int32 KeptAfter = 0, Newest = INDEX_NONE;
    for (int32 I = 0; I < Finds.Finds.Num(); ++I)
        if (Finds.Finds[I].State == EFindState::Unclaimed) { ++KeptAfter; Newest = I; }
    if (Night.Num() == 1)
    {
        const FFind& F = Finds.Finds[Night[0].Find];
        const FString Who = F.Guest == INDEX_NONE ? FString(TEXT("A past guest")) : FString(FReception::Profile(F.Guest).Name);
        FindNews = FString::Printf(TEXT("%s called about the %s  /  Sent back: +$%d tip and a star"),
            *Who, FLostAndFound::Item(F.Item).Name, Night[0].Tip);
    }
    else if (Night.Num() > 1)
    {
        int32 Tips = 0;
        for (const auto& Call : Night) Tips += Call.Tip;
        FindNews = FString::Printf(TEXT("%d guests called for their things  /  Sent back: +$%d in tips"), Night.Num(), Tips);
    }
    else if (KeptAfter > KeptBefore && Newest != INDEX_NONE)
        FindNews = FString::Printf(TEXT("Nobody called for the %s  /  Display it or sell it at the lost and found"),
            FLostAndFound::Item(Finds.Finds[Newest].Item).Name);
}

FString AMotelSite::TakeFindNews()
{
    FString News = FindNews;
    FindNews.Empty();
    return News;
}
