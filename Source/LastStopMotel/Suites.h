#pragma once
#include "CoreMinimal.h"

// Themed suites: three grand room makeovers, the step up from the decor kits in Themes.h. They are sold on
// the Suites sheet of the desk computer's Themes page, and all their numbers and lines are here.
//
// How a suite relates to everything else:
//   - The motel has at most one of each. A room holds one suite, or one kit, or neither.
//   - Building one takes down the room's kit for good, with no refund. A refurbishment stays and still counts.
//   - A suite can't be sold, but it can be moved to another empty room for MoveFee. The room it leaves is plain.
//   - Every guest hopes to pay Extra more for that room, and its top rate rises by the same. Its lowest rate
//     doesn't change, so a suite can always be sold to anyone, and a wish for a cheap room can still be met.
//   - Prices and gates are paced so each is a few days' saving after the last (Tests/LogicChecks/PacingChecks.inl).
//   - Its fans add a tip and forgive a star the way a kit's do (FRoomThemes::Loves).
//   - Every StaysPerQuirk stays its centrepiece plays up. Until the owner sets it right with one press of E
//     its fans keep their tip and their patience to themselves. Nothing else changes.
// The desk's side of the money is in Reception.h, buying and fans in Themes.h, the scenery in Suites.cpp.
namespace Suite
{
    constexpr int32 None = INDEX_NONE, Cowboy = 0, Haunted = 1, Ufo = 2, Count = 3;
}

struct FSuitePlan
{
    const TCHAR* Name;
    // One word for tight spots: the room picker, the door plaque and desk notes.
    const TCHAR* Short;
    const TCHAR* Pitch;
    const TCHAR* Fans;
    const TCHAR* Accent;
    int32 Price;
    // The motel level and rating (in tenths of a star) it needs.
    int32 Level;
    int32 Rating;
    // Dollars every guest adds to what they hope to pay for the room, and the owner to its top rate.
    int32 Extra;
    // What a guest who loves it adds to their bill.
    int32 Tip;
    // The centrepiece playing up: the notice, a few words for lists, the prompt, and the line once it is right.
    const TCHAR* Quirk;
    const TCHAR* Trouble;
    const TCHAR* Verb;
    const TCHAR* Fixed;
};

struct FSuites
{
    // Taking a suite down and putting it up again in another room.
    static constexpr int32 MoveFee = 150;
    static constexpr int32 StaysPerQuirk = 5;
    // The biggest tip on any plan, so a save knows how big a receipt's tip can be.
    static constexpr int32 BestTip = 25;
    // The same for the biggest Extra, and the top rate it allows.
    static constexpr int32 BestExtra = 60;
    // Each suite's scenery comes in three groups: always there, only while its centrepiece behaves, and only
    // while it plays up (MotelSuites::EPieceMood).
    static constexpr int32 Moods = 3, Groups = Suite::Count * Moods;

    static const FSuitePlan& Plan(int32 S) { return Live(S); }
    // The plan itself, for the debug menu to change.
    static FSuitePlan& Live(int32 S)
    {
        static FSuitePlan Plans[Suite::Count] = {
            {TEXT("Cowboy suite"), TEXT("Cowboy"), TEXT("Barn walls, a wagon wheel, a cowhide rug and Sheriff Prickles, a cactus with a hat."),
                TEXT("Road trippers, antique pickers, truckers love it"), TEXT("B23A26"), 1800, 3, 43, 30, 15,
                TEXT("the Sheriff has lost his hat again. It is on the chair."), TEXT("the Sheriff has lost his hat"),
                TEXT("Give the Sheriff his hat"), TEXT("Hat on  /  Law and order is restored")},
            {TEXT("Haunted suite"), TEXT("Haunted"), TEXT("Purple walls, a full moon, a family portrait and Gerald, who is a bedsheet."),
                TEXT("Weekend travelers and ghost enthusiasts love it"), TEXT("8163B5"), 3200, 4, 44, 40, 20,
                TEXT("Gerald is facing the wall. Nobody has said anything to him."), TEXT("Gerald is facing the wall"),
                TEXT("Turn Gerald round"), TEXT("Gerald feels better  /  He just needed a minute")},
            {TEXT("UFO suite"), TEXT("UFO"), TEXT("A bridge with a view of Earth, a landing pad and a saucer that mostly stays put."),
                TEXT("Engineers, photographers and birdwatchers love it"), TEXT("2FA36B"), 4800, 4, 47, 60, 25,
                TEXT("the model saucer has taken off. It is not plugged in."), TEXT("the saucer has taken off"),
                TEXT("Ask the saucer to land"), TEXT("It lands  /  It was never plugged in")},
        };
        return Plans[S < 0 ? 0 : S >= Suite::Count ? Suite::Count - 1 : S];
    }
    // What stays true of every suite, shown on the Suites sheet before anyone pays.
    static FString Terms() { return FString::Printf(TEXT("One of each. No refunds, but a suite can move to another empty room for $%d."), MoveFee); }
    static const TCHAR* MoreTerms() { return TEXT("It takes the place of the room's kit, for good. A refurbished room keeps its extras."); }

    // Whether the centrepiece plays up after a suite's Nth stay. Once in every StaysPerQuirk, never the first
    // stay of a run or the last, so it never happens twice running and never straight after the suite opens.
    static constexpr bool PlaysUp(int32 S, int32 Stays)
    {
        return Stays > 0 && (Stays - 1) % StaysPerQuirk == 1 + ((Stays - 1) / StaysPerQuirk * 2 + S) % (StaysPerQuirk - 2);
    }
};
