#pragma once
#include "CoreMinimal.h"

// Where the crowded parts of the screen go, and the desk computer's colours, kept apart from ShiftHUD.cpp so the
// cloud checks can add them up. Everything is in the 1280 x 720 reference view, which the HUD scales to the
// window: 1920 x 1080 is the same layout, one and a half times the size.

// The day summary's tile on the desk screen, from the desk's middle line. Between the line under the title and the
// button that starts the day there is room for up to nine money rows, the day's result and four notes.
struct FSummaryLayout
{
    static constexpr double Top = -183, Bottom = 123, Pad = 7;
    // The line above the tile ends here, and the button below it starts here (FReception::AcceptY less half its height).
    static constexpr double Above = -188;
    static constexpr double Below = 134;
    // Opening cash, rooms, vending, supplies, upgrades, wages and power are always there. Donut souvenirs and a
    // weekend event each add one.
    static constexpr int32 AlwaysRows = 7, MostRows = 9;
    static constexpr double MoneyTop = Top + Pad, MoneyTall = 154;
    static constexpr double Step(int32 Rows) { return MoneyTall / Rows; }
    static constexpr double Size(int32 Rows) { return Step(Rows) - 2 < 19 ? Step(Rows) - 2 : 19; }
    static constexpr double MoneyY(int32 Row, int32 Rows) { return MoneyTop + Row * Step(Rows); }
    static constexpr double RuleY = -19, ResultY = -14, ResultSize = 21, ClosingY = 10, ClosingSize = 18, NoteRuleY = 32;
    // Rooms occupied, bills to collect, the rating, and lost and found.
    static constexpr int32 Notes = 4;
    static constexpr double NoteTop = 38, NoteStep = 19, NoteSize = 15;
    static constexpr double NoteY(int32 Row) { return NoteTop + Row * NoteStep; }
    // A row's label starts here and its figure is centred here, from the tile's left edge. The label shrinks
    // rather than run into the figure.
    static constexpr double LabelX = 15, FigureX = 452, Gap = 12;
    static constexpr double LabelRoom(double FigureWide) { return FigureX - FigureWide / 2 - Gap - LabelX; }
};

// The lines at the bottom left: the desk, deliveries, one for each of the staff and a carried box. They stack up
// from just above the row of keys.
struct FStatusLayout
{
    static constexpr double Left = 28, Wide = 360, Step = 20, Text = 15, LabelText = 13, Pad = 4;
    static constexpr double LabelX = Left + 10, TextX = Left + 82, TextRoom = Left + Wide - 8 - TextX;
    // Desk, supply, housekeeper, clerk, handyman, runner and a carried box.
    static constexpr int32 Most = 7;
    // From the bottom of the screen: where the stack ends, and where the row of keys begins.
    static constexpr double Foot = 66, Keys = 58;
    static constexpr double RowTop(double ScreenTall, int32 Row) { return ScreenTall - Foot - Pad - (Row + 1) * Step; }
    static constexpr double Tall(int32 Rows) { return Rows * Step + 2 * Pad; }
    // The lowest point of the Tab panels on the left. Only the desk's line shows under them.
    static constexpr double TabPanels = 607;
};

// The road to five stars at the top right, under the day's panel while Tab is open (RoadToFive.h). Under its two
// lines about the rating it has one row for each thing a famous motel has, or none in a room that needs cleaning,
// where the room's own checklist takes the space, and once the motel is famous.
struct FRoadLayout
{
    static constexpr double Top = 27, Gap = 10, Wide = 408, Head = 84, Row = 17, Text = 14, Square = 9;
    static constexpr double TextX = 39, Room = Wide - TextX - 13;
    // Letters are about half as wide as they are tall. A longer line shrinks rather than run off the panel.
    static constexpr int32 MostLetters = 52;
    static constexpr double Tall(int32 Rows) { return Head + (Rows ? Rows * Row + 6 : 0); }
    static constexpr double RowY(int32 Index) { return Head - 3 + Index * Row; }
    // The panels above and below it at their tallest: the day's, a dirty room's checklist with a dark lamp, and a
    // weekend event's offer with the gap above it. The supply counts start Bag above the bottom of the screen.
    static constexpr double DayPanel = 139, RoomPanel = 262, EventPanel = 10 + 62 + 5 * 18 + 18, Bag = 68;
};

// The to-do line at the top right. One that would have to shrink a lot is shown as two.
struct FObjectiveLine
{
    static constexpr double Room = 366, Size = 22, Smallest = 18;
    // Splits at the last "  /  ". False when there is none.
    static bool Split(const FString& Text, FString& First, FString& Second)
    {
        int32 At = INDEX_NONE;
        for (int32 I = 0; I + 5 <= Text.Len(); ++I)
            if (Text[I] == TEXT('/') && I >= 2 && Text[I - 1] == TEXT(' ') && Text[I - 2] == TEXT(' ') && Text[I + 1] == TEXT(' ') && Text[I + 2] == TEXT(' ')) At = I;
        if (At == INDEX_NONE) return false;
        First = FString();
        Second = FString();
        for (int32 I = 0; I < At - 2; ++I) First.AppendChar(Text[I]);
        for (int32 I = At + 3; I < Text.Len(); ++I) Second.AppendChar(Text[I]);
        return !First.IsEmpty() && !Second.IsEmpty();
    }
};

// The desk computer's colours. The HUD takes linear light, so a middling number here looks pale on the screen:
// every text colour must keep Contrast() at Least or more against everything it is written on.
struct FPagePaint
{
    static constexpr double Least = 4.5;
    static FLinearColor Page() { return FLinearColor(.95f, .96f, .95f, .99f); }
    static FLinearColor Row() { return FLinearColor(.87f, .91f, .9f); }
    static FLinearColor Key() { return FLinearColor(.78f, .84f, .83f); }
    // The button of something already owned, hired or built.
    static FLinearColor Owned() { return FLinearColor(.75f, .92f, .84f); }
    static FLinearColor Ink() { return FLinearColor(.04f, .08f, .09f); }
    static FLinearColor Soft() { return FLinearColor(.11f, .14f, .15f); }
    // The store's teal: its header and live buttons, with white on them, and the lines that say what a thing does.
    static FLinearColor Brand() { return FLinearColor(.014f, .156f, .171f); }
    static FLinearColor Warn() { return FLinearColor(.42f, .07f, .02f); }
    // A page tab that isn't open, and the same under the cursor.
    static FLinearColor Tab() { return FLinearColor(.008f, .09f, .1f); }
    static FLinearColor TabOver() { return FLinearColor(.03f, .2f, .215f); }
    // What a button turns under the cursor. White can't be read on it, so its text goes dark.
    static FLinearColor Hover() { return FLinearColor(1.f, .52f, .105f); }
    static FLinearColor White() { return FLinearColor(1.f, 1.f, .94f); }
    static FLinearColor ButtonText(bool Live, bool Over) { return !Live ? Soft() : Over ? Ink() : White(); }

    // The contrast ratio of the web accessibility rules, from 1 to 21.
    static double Light(const FLinearColor& C) { return .2126 * C.R + .7152 * C.G + .0722 * C.B; }
    static double Contrast(const FLinearColor& A, const FLinearColor& B)
    {
        const double X = Light(A) + .05, Y = Light(B) + .05;
        return X > Y ? X / Y : Y / X;
    }
};
