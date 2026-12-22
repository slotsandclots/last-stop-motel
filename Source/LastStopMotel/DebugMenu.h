#pragma once
#include "CoreMinimal.h"
#include "Tuning.h"

// The debug menu's own state (F8): the page that is open, the row picked, where the pointer is and what is held down.
// It has nothing to do with the engine, so the cloud checks can use it. DebugMenu.cpp draws it and passes on the
// keys and the mouse. Every measure is in the HUD's 1280 x 720 reference.
struct FDebugMenu
{
    enum class EHit : uint8 { Nothing, Tab, Row, Less, More, Usual, UsualPage };
    struct FHit
    {
        EHit Kind = EHit::Nothing;
        // The page for a tab, otherwise the row on this page.
        int32 Index = INDEX_NONE;
    };

    static constexpr double Left = 20, Top = 20, Wide = 480, High = 668;
    static constexpr int32 TabsAcross = 5;
    static constexpr double TabTop = Top + 40, TabWide = 92, TabHigh = 25;
    static constexpr double RowTop = Top + 100, RowHigh = 24;
    static constexpr int32 RowsShown = 20;
    static constexpr double LessX = Left + 276, MoreX = Left + 392, ButtonWide = 24, UsualX = Left + 422, UsualWide = 50;
    static constexpr double FootTop = RowTop + RowsShown * RowHigh + 8;
    // Holding a button repeats after a moment, and in bigger strides once it has gone on a while.
    static constexpr float HoldFirst = .35f, HoldNext = .06f;
    static constexpr int32 HoldLong = 20, LongStride = 5;

    bool Open = false;
    EDebugPage Page = EDebugPage::Shortcuts;
    int32 Row = 0;
    // The first row on screen, for a page longer than the panel.
    int32 First = 0;
    FVector2D Cursor{Left + 180, RowTop + 12};
    // What the last thing done had to say.
    FString Note;
    // The number being held up or down, and since when.
    int32 HoldKnob = INDEX_NONE;
    int32 HoldWay = 0;
    float HoldWait = 0;
    int32 HoldTimes = 0;

    // The rows on this page, as places in FTuning::Knobs.
    TArray<int32> Rows() const
    {
        TArray<int32> Out;
        const FTuning& T = FTuning::Get();
        for (int32 I = 0; I < T.Knobs.Num(); ++I) if (T.Knobs[I].Page == Page) Out.Add(I);
        return Out;
    }
    int32 Picked() const
    {
        const TArray<int32> All = Rows();
        return All.IsValidIndex(Row) ? All[Row] : INDEX_NONE;
    }
    static double RowY(int32 Shown) { return RowTop + Shown * RowHigh; }
    static double TabX(int32 I) { return Left + 10 + (I % TabsAcross) * TabWide; }
    static double TabY(int32 I) { return TabTop + (I / TabsAcross) * TabHigh; }

    FHit At(FVector2D P) const
    {
        for (int32 I = 0; I < int32(EDebugPage::Count); ++I)
            if (P.X >= TabX(I) && P.X < TabX(I) + TabWide && P.Y >= TabY(I) && P.Y < TabY(I) + TabHigh) return {EHit::Tab, I};
        if (P.X < Left || P.X >= Left + Wide) return {};
        if (P.Y >= FootTop && P.Y < FootTop + RowHigh && P.X >= Left + Wide - 170 && Page != EDebugPage::Shortcuts) return {EHit::UsualPage, INDEX_NONE};
        const int32 Shown = int32(FMath::FloorToInt((P.Y - RowTop) / RowHigh));
        const TArray<int32> All = Rows();
        const int32 Which = First + Shown;
        if (Shown < 0 || Shown >= RowsShown || !All.IsValidIndex(Which)) return {};
        const FKnob& K = FTuning::Get().Knobs[All[Which]];
        if (K.IsNumber())
        {
            if (P.X >= LessX && P.X < LessX + ButtonWide) return {EHit::Less, Which};
            if (P.X >= MoreX && P.X < MoreX + ButtonWide) return {EHit::More, Which};
            if (P.X >= UsualX && P.X < UsualX + UsualWide && K.Moved()) return {EHit::Usual, Which};
        }
        return {EHit::Row, Which};
    }

    void Move(FVector2D By)
    {
        Cursor.X = FMath::Clamp(Cursor.X + By.X, Left, Left + Wide - 1);
        Cursor.Y = FMath::Clamp(Cursor.Y + By.Y, Top, Top + High - 1);
    }
    void Show(EDebugPage Which)
    {
        Page = Which;
        Row = First = 0;
        Note.Empty();
        LetGo();
    }
    void Turn(int32 By)
    {
        const int32 Pages = int32(EDebugPage::Count);
        Show(EDebugPage((int32(Page) + By % Pages + Pages) % Pages));
    }
    void Pick(int32 To)
    {
        const int32 Last = Rows().Num() - 1;
        Row = FMath::Clamp(To, 0, FMath::Max(0, Last));
        if (Row < First) First = Row;
        if (Row >= First + RowsShown) First = Row - RowsShown + 1;
        LetGo();
    }
    void Scroll(int32 By) { First = FMath::Clamp(First + By, 0, FMath::Max(0, Rows().Num() - RowsShown)); }

    // Starts moving the picked row's number and keeps on until LetGo. Returns whether it changed at once.
    bool Hold(int32 Way)
    {
        HoldKnob = Picked();
        HoldWay = Way;
        HoldWait = HoldFirst;
        HoldTimes = 0;
        return FTuning::Get().Nudge(HoldKnob, Way);
    }
    void LetGo() { HoldKnob = INDEX_NONE; }
    // Returns whether a held number moved.
    bool Tick(float Seconds)
    {
        if (!Open || HoldKnob == INDEX_NONE) return false;
        HoldWait -= FMath::Min(Seconds, .1f);
        bool Any = false;
        while (HoldWait <= 0)
        {
            HoldWait += HoldNext;
            Any |= FTuning::Get().Nudge(HoldKnob, HoldWay * (++HoldTimes > HoldLong ? LongStride : 1));
        }
        return Any;
    }
};
