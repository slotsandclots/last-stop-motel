#pragma once
#include "CoreMinimal.h"
#include "Housekeeping.h"
#include "Reception.h"

// Regulars: three guests who keep coming back, each with one wish that is their running joke.
//   Dale Pruitt, long-haul trucker, always wants Room 104, where he can see his truck from the bed.
//   Vern Whitlow is sure the motel is haunted and wants a room he hasn't investigated yet.
//   Dot Kowalski writes every price in her little book and expects to pay no more than last time.
// A regular takes the place of the day's first walk-in. Each remembers how the last stay went:
// a missed wish costs one star and they say so; a good stay makes them fonder, so they hope to pay a
// little more and come back sooner. A wish can always be granted (clean the room, or keep the rate),
// and a regular never stops coming, so a bad visit is a joke and a lost star, never a dead end.
// This header holds only the rules and the lines; the desk (Reception.cpp) and the HUD show them.
enum class EWish : uint8 { FavoriteRoom, NewRoom, SamePrice };

struct FRegularMemory
{
    // Stays finished, and how many of them granted the wish.
    int32 Visits = 0;
    int32 Kept = 0;
    // How they feel about the motel, from MinFond to MaxFond. Each point is $3 on what they hope to pay.
    int32 Fond = 0;
    // The day they next turn up.
    int32 Due = 0;
    // Dot's book: what she paid last time. 0 until her first stay.
    int32 LastRate = 0;
    // Vern's notes: one bit for each room he has investigated since his last verdict.
    uint8 Rooms = 0;
    // The stay in progress: 0 not staying, 1 the wish was granted at check-in, 2 it was missed.
    uint8 Seated = 0;
    // Whether the last finished stay missed the wish, which changes how they say hello.
    bool Snubbed = false;
};

struct FRegulars
{
    static constexpr int32 Count = FReception::Regulars;
    static constexpr int32 Dale = 0, Vern = 1, Dot = 2;
    static constexpr int32 MinFond = -2, MaxFond = 3;
    static constexpr int32 FondDollars = 3;
    // The first regular turns up once the owner has run the motel for a few days.
    static constexpr int32 FirstDay(int32 R) { return 6 + 2 * R; }
    static constexpr EWish Wish(int32 R) { return R == Dale ? EWish::FavoriteRoom : R == Vern ? EWish::NewRoom : EWish::SamePrice; }
    static constexpr int32 FavoriteRoom = 3;
    // Wishes granted before a regular's running joke pays off with a one-time notice.
    static constexpr int32 PayoffVisits = 3;
    // Days from one check-in to the next: fond regulars come back sooner, sore ones take longer.
    // With three regulars that is one at the desk on about half the days.
    static constexpr int32 Gap(int32 Fond) { return Fond >= 2 ? 5 : Fond >= 0 ? 6 : 8; }
    // Seconds a regular's notice stays on screen.
    static constexpr float NewsSeconds = 6.f;

    FRegularMemory Memory[Count];
    // Times Vern has investigated every open room and given his verdict.
    int32 Verdicts = 0;
    // Lines for the HUD, oldest first: who is in the lot this morning and what a regular said on leaving.
    // Not saved. Showing is the line on screen now and Until the time it will have had its full turn.
    TArray<FString> News;
    FString Showing;
    double Until = 0;

    FRegulars()
    {
        for (int32 R = 0; R < Count; ++R) Memory[R].Due = FirstDay(R);
    }

    // Which regular a guest is, or INDEX_NONE for an ordinary walk-in.
    static constexpr int32 Of(int32 Visitor) { return Visitor >= FReception::Count && Visitor < FReception::FirstVip ? Visitor - FReception::Count : INDEX_NONE; }
    static constexpr int32 Visitor(int32 R) { return FReception::Count + R; }
    static const TCHAR* FirstName(int32 R) { return R == Dale ? TEXT("Dale") : R == Vern ? TEXT("Vern") : TEXT("Dot"); }
    int32 Goodwill(int32 R) const { return R < 0 || R >= Count ? 0 : Memory[R].Fond * FondDollars; }
    static bool InHouse(const FReception& Desk, int32 R)
    {
        for (const FStay& S : Desk.Stays)
            if (S.Visitor == Visitor(R)) return true;
        return false;
    }
    // The regular waiting at the counter for a room, or INDEX_NONE.
    static int32 Waiting(const FReception& Desk)
    {
        return Desk.Due() == INDEX_NONE && Desk.Caller != INDEX_NONE && Desk.Customer() == Desk.Caller ? Of(Desk.Caller) : INDEX_NONE;
    }

    // Whether this room at this nightly rate gives the regular their wish.
    bool Grants(const FReception& Desk, int32 R, int32 Room, int32 Rate) const
    {
        // Rooms 105 and 106 count like any other once the wing is open: new ground for Vern, not Dale's room.
        if (R < 0 || R >= Count || !Desk.IsOpen(Room)) return true;
        const FRegularMemory& M = Memory[R];
        switch (Wish(R))
        {
        case EWish::FavoriteRoom: return Room == FavoriteRoom;
        case EWish::NewRoom: return !((M.Rooms >> Room) & 1);
        // The desk can't go under a room's lowest rate, so Dot never holds that against the owner.
        default: return !M.LastRate || Rate <= FMath::Max(M.LastRate, Desk.Lowest(Room));
        }
    }

    // Runs when a night closes, once the new day has begun. A regular who is due and not staying joins the
    // front of today's walk-ins. One regular a day; anyone else who is due waits for tomorrow.
    void Morning(FReception& Desk)
    {
        if (Desk.Caller != INDEX_NONE) return;
        for (int32 R = 0; R < Count; ++R)
        {
            if (Memory[R].Due > Desk.Day || InHouse(Desk, R)) continue;
            Desk.Caller = Visitor(R);
            Desk.Goodwill = Goodwill(R);
            News.Add(Arrival(R, Desk));
            return;
        }
    }

    // Checks the waiting guest in. For a regular, notes whether the room and rate gave them their wish.
    // At is a rate for this stay only (Offer.h), or 0 for the room's own.
    bool CheckIn(FReception& Desk, int32 Room, FRoomTurnover& Door, int32 At = 0)
    {
        const int32 R = Waiting(Desk);
        const bool Granted = R == INDEX_NONE || Grants(Desk, R, Room, At ? At : Desk.Price(Room));
        if (!Desk.CheckIn(Room, Door, At)) return false;
        if (R != INDEX_NONE) Memory[R].Seated = uint8(Granted ? 1 : 2);
        return true;
    }

    // Collects a bill. A regular's review loses a star for a missed wish, and they remember the stay.
    bool Collect(FReception& Desk, int32 Room, FRoomTurnover& Door)
    {
        if (!Desk.Collect(Room, Door)) return false;
        Remember(Desk);
        return true;
    }
    // The second half of Collect, for a desk that collects the bill another way (room themes do): call it
    // once, right after the bill is collected. It works on the newest receipt and does nothing for a walk-in.
    void Remember(FReception& Desk)
    {
        if (Desk.Receipts.IsEmpty()) return;
        FReceipt& Bill = Desk.Receipts.Last();
        const int32 R = Of(Bill.Visitor);
        if (R == INDEX_NONE || !Memory[R].Seated) return;
        FRegularMemory& M = Memory[R];
        const bool Missed = M.Seated == 2;
        if (Missed)
        {
            Bill.Stars = FMath::Max(1, Bill.Stars - 1);
            Bill.Snubbed = true;
        }
        ++M.Visits;
        M.Kept += !Missed;
        M.Snubbed = Missed;
        M.Seated = 0;
        // Only the wish changes how they feel for the worse, so the owner always knows why. A five-star
        // stay with the wish granted makes them fonder; anything in between leaves things as they are.
        if (Missed) M.Fond = FMath::Max(MinFond, M.Fond - 1);
        else if (Bill.Stars == 5) M.Fond = FMath::Min(MaxFond, M.Fond + 1);
        M.Due = Bill.Night + Gap(M.Fond);
        bool Payoff = !Missed && M.Kept == PayoffVisits;
        if (Wish(R) == EWish::SamePrice) M.LastRate = Bill.Amount - Bill.Tip;
        if (Wish(R) == EWish::NewRoom)
        {
            M.Rooms |= uint8(1 << Bill.Room);
            // His joke pays off every time he has been through every open room, then he starts again.
            Payoff = (M.Rooms & AllRooms(Desk)) == AllRooms(Desk);
            if (Payoff)
            {
                M.Rooms = 0;
                ++Verdicts;
            }
        }
        News.Add(FString::Printf(TEXT("%s: \"%s\""), FReception::Profile(Bill.Visitor).Name, Parting(R, Missed, M.Visits)));
        if (Payoff) News.Add(PayoffLine(R));
    }

    // Called every frame by the HUD. Returns a line to put on screen now, or an empty string. OnScreen is the
    // notice showing and NoticeEnd when it ends; CanShow is false during a close-up, when notices are hidden.
    // A line waits for the notice on screen to finish, and one that was cut short goes back to the front of
    // the list, so a joke is never lost to a delivery notice or to starting a chore.
    FString NextNews(const FString& OnScreen, double Now, double NoticeEnd, bool CanShow)
    {
        if (!Showing.IsEmpty())
        {
            if (Now < Until && (OnScreen != Showing || NoticeEnd <= Now)) News.Insert(Showing, 0);
            else if (Now < Until) return {};
            Showing.Empty();
        }
        if (!CanShow || NoticeEnd > Now || News.IsEmpty()) return {};
        Showing = News[0];
        News.RemoveAt(0);
        // A little short of the full time, so a notice that ran its course is not shown twice.
        Until = Now + NewsSeconds - .5;
        return Showing;
    }

    // A word for how a regular feels about the motel, for the guest card. Empty when they have no view yet.
    const TCHAR* Mood(int32 R) const
    {
        const int32 Fond = R < 0 || R >= Count ? 0 : Memory[R].Fond;
        return Fond >= MaxFond ? TEXT(", OLD FRIEND") : Fond > 0 ? TEXT(", FOND") : Fond < 0 ? TEXT(", A BIT SORE") : TEXT("");
    }

    // What the regular at the counter says. Short enough for the guest card at the desk.
    FString Greeting(int32 R) const
    {
        if (R < 0 || R >= Count) return {};
        const FRegularMemory& M = Memory[R];
        // First visit, second visit, then two lines that take turns.
        const int32 Tier = M.Visits < 2 ? M.Visits : 2 + M.Visits % 2;
        if (R == Dale)
        {
            if (M.Snubbed) return TEXT("Couldn't see my truck last time. 104?");
            return Tier == 0 ? TEXT("104, please. I can see my truck from there.")
                : Tier == 1 ? TEXT("104 again. The truck sleeps better.")
                : Tier == 2 ? TEXT("The usual. 104. The truck insists.") : TEXT("104. The truck has been asking about it.");
        }
        if (R == Vern)
        {
            if (M.Snubbed) return TEXT("I'd already done that last room. A new one?");
            return Tier == 0 ? TEXT("This place is haunted. Any room will do.")
                : Tier == 1 ? TEXT("A room I haven't investigated, please.")
                : Tier == 2 ? TEXT("A fresh room. The ghosts know my face.") : TEXT("One I haven't done. I brought spare batteries.");
        }
        if (!M.LastRate) return TEXT("One night, dear. I'll note the price.");
        if (M.Snubbed) return FString::Printf(TEXT("The price went up. I wrote it in red: $%d."), M.LastRate);
        return Tier == 1 ? FString::Printf(TEXT("My book says $%d last time. Same again?"), M.LastRate)
            : Tier == 2 ? FString::Printf(TEXT("The book says $%d. The book is never wrong."), M.LastRate)
            : FString::Printf(TEXT("Still $%d in the book? I checked twice."), M.LastRate);
    }

    // What a regular says at the counter on the morning they check out, before the bill.
    const TCHAR* Checkout(int32 R) const
    {
        if (R < 0 || R >= Count) return TEXT("");
        const bool Missed = Memory[R].Seated == 2;
        if (R == Dale) return Missed ? TEXT("Morning. I missed my truck. Bill, please.") : TEXT("Morning. The truck and I slept fine.");
        if (R == Vern) return Missed ? TEXT("Nothing to report. Just the bill, please.") : TEXT("I have findings. Bill first, then findings.");
        return Missed ? TEXT("Morning, dear. The book has a red page now.") : TEXT("Good morning, dear. The book is ready.");
    }

    // One bit for each open room: what Vern's notes look like when he has been through them all.
    static uint8 AllRooms(const FReception& Desk) { return uint8((1 << Desk.Rooms()) - 1); }
    // The open rooms Vern has yet to investigate, as "103, 104".
    FString RoomsLeft(const FReception& Desk) const
    {
        FString List;
        for (int32 I = 0; I < Desk.Rooms(); ++I)
        {
            if ((Memory[Vern].Rooms >> I) & 1) continue;
            if (!List.IsEmpty()) List += TEXT(", ");
            List += FString::Printf(TEXT("%d"), 101 + I);
        }
        return List;
    }

    // One sentence on how a room sits with the waiting regular's wish, whatever state the room is in.
    FString WishLine(const FReception& Desk, int32 R, int32 Room) const
    {
        const FRegularMemory& M = Memory[R];
        const int32 Rate = Desk.Price(Room);
        if (!Grants(Desk, R, Room, Rate))
            return R == Dale ? FString(TEXT("Dale wants Room 104, not this one.")) : R == Vern ? FString(TEXT("Vern has already investigated this room."))
                : FString::Printf(TEXT("More than the $%d in Dot's book."), M.LastRate);
        if (R == Dale) return TEXT("Room 104: Dale's room. He'll be delighted.");
        if (R == Vern) return TEXT("Vern hasn't investigated this room yet. Perfect.");
        if (!M.LastRate) return TEXT("Dot will write this price in her book, and expect it next time.");
        // Over the book, but the desk can't go lower, so she lets it pass and writes the new price down.
        if (Rate > M.LastRate) return TEXT("The lowest this room can go. Dot won't hold it against you.");
        return FString::Printf(TEXT("No more than the $%d in Dot's book. She'll be pleased."), M.LastRate);
    }

    // What the desk says about offering this room to the regular at the counter. Empty when the waiting
    // guest is not a regular or won't take the room, so the desk's usual advice stands.
    FString Advice(const FReception& Desk, int32 Room) const
    {
        const int32 R = Waiting(Desk);
        if (R == INDEX_NONE || !Desk.IsOpen(Room) || Desk.TooDear(Room)) return {};
        const int32 Over = FMath::Max(0, Desk.Price(Room) - Desk.WillPayIn(Desk.Caller, Room));
        const bool Loud = FReception::Profile(Desk.Caller).Quiet && Desk.Noisy(Room);
        const bool Granted = Grants(Desk, R, Room, Desk.Price(Room));
        const int32 Stars = FMath::Min(4, int32(!Granted) + FReception::PriceStars(Over) + int32(Loud));
        if (!Stars) return WishLine(Desk, R, Room);
        FString Text = !Granted ? WishLine(Desk, R, Room) : FString::Printf(TEXT("Just what %s wants."), FirstName(R));
        if (Over > 0) Text += FString::Printf(TEXT(" $%d over."), Over);
        if (Loud) Text += TEXT(" It hears the office.");
        return Text + FString::Printf(TEXT(" Expect to lose %d %s."), Stars, Stars == 1 ? TEXT("star") : TEXT("stars"));
    }

    // The desk's line about a room: the regular's wish when one is waiting, otherwise the usual advice.
    FString DeskAdvice(const FReception& Desk, int32 Room) const
    {
        const FString Wish = Advice(Desk, Room);
        return Wish.IsEmpty() ? Desk.Advice(Room) : Wish;
    }
    // The desk's line for a room that still needs cleaning. With a regular waiting it also says whether
    // this is a room worth cleaning for them.
    FString DirtyAdvice(const FReception& Desk, int32 Room) const
    {
        const int32 R = Waiting(Desk);
        if (R == INDEX_NONE || !Desk.IsOpen(Room)) return TEXT("Finish cleaning and inspect this room first.");
        return FString(TEXT("Clean this room first. ")) + WishLine(Desk, R, Room);
    }
    // With a regular due at the desk today and no ready room that grants their wish, the first room still to
    // be cleaned that would. The housekeeper starts that room next, even while checkouts are still being
    // collected, so a regular doesn't hold up the counter for long. INDEX_NONE when no regular is due or a
    // ready room already does.
    int32 RoomToReady(const FReception& Desk, const FRoomTurnover* Rooms) const
    {
        const int32 R = Of(Desk.Caller);
        if (R == INDEX_NONE || InHouse(Desk, R)) return INDEX_NONE;
        int32 Dirty = INDEX_NONE;
        for (int32 I = 0; I < Desk.Rooms(); ++I)
        {
            if (!Grants(Desk, R, I, Desk.Price(I))) continue;
            if (Rooms[I].Available()) return INDEX_NONE;
            if (Dirty == INDEX_NONE && Rooms[I].State() == ERoomState::Dirty) Dirty = I;
        }
        return Dirty;
    }

    // The morning notice when a regular is back. It says what they want.
    FString Arrival(int32 R, const FReception& Desk) const
    {
        if (R == Dale) return TEXT("A truck is idling in the lot. Dale Pruitt is back and wants Room 104.");
        if (R == Dot) return Memory[Dot].LastRate ? FString::Printf(TEXT("Dot Kowalski is at the door, price book open at $%d."), Memory[Dot].LastRate)
            : FString(TEXT("Dot Kowalski is at the door with a little price book."));
        return Memory[Vern].Rooms ? FString::Printf(TEXT("Vern is back with his flashlight. Still to investigate: %s."), *RoomsLeft(Desk))
            : FString(TEXT("Vern Whitlow is outside with a flashlight, in daylight. Any room will do."));
    }
    // What a regular says on the way out. Happy lines take turns from visit to visit.
    static const TCHAR* Parting(int32 R, bool Missed, int32 Visits)
    {
        const int32 Turn = FMath::Max(0, Visits - 1) % 4;
        if (R == Dale)
        {
            if (Missed) return TEXT("Couldn't see my truck from there. I worried. It worried.");
            return Turn == 0 ? TEXT("Slept like a log. So did the truck.")
                : Turn == 1 ? TEXT("Best view on the highway: one truck, slightly dusty.")
                : Turn == 2 ? TEXT("I waved goodnight to the truck. I think it noticed.")
                : TEXT("Same room, same truck, same parking spot. Perfect night.");
        }
        if (R == Vern)
        {
            if (Missed) return TEXT("Nothing. Not one groan. I'd already scared that room straight.");
            return Turn == 0 ? TEXT("A cold spot by the window. It was the window. Still counts.")
                : Turn == 1 ? TEXT("The TV turned itself on. I was sitting on the remote. Suspicious.")
                : Turn == 2 ? TEXT("I heard chains. Could be the plumbing. Could be chains.")
                : TEXT("Something whispered 'checkout is at eleven'. Chilling.");
        }
        if (Missed) return TEXT("That's more than the book said. The book and I will discuss it.");
        return Turn == 0 ? TEXT("It's in the book now, dear. The book never forgets.")
            : Turn == 1 ? TEXT("I've drawn a little star next to it in the book.")
            : Turn == 2 ? TEXT("The book is pleased. I'm pleased. Have a mint.")
            : TEXT("You're a treasure. The book says so, in ink.");
    }
    // The one-time notice when a regular's running joke pays off.
    FString PayoffLine(int32 R) const
    {
        if (R == Dale) return TEXT("Dale taped a card to 104's door: RESERVED FOR DALE. It is not legally binding.");
        if (R == Dot) return TEXT("Dot has told her whole bridge club about the motel. They keep books too.");
        return Verdicts <= 1 ? FString(TEXT("Vern has investigated every room. His verdict: MILDLY HAUNTED (FRIENDLY)."))
            : FString::Printf(TEXT("Vern has done every room again. Verdict number %d: STILL HAUNTED, STILL FRIENDLY."), Verdicts);
    }

    // Saving. TSave is FSaveText (SaveState.h); a template so this header doesn't need that one.
    template <typename TSave>
    void Write(TSave& S, const FReception& Desk) const
    {
        auto Key = [](int32 R, const TCHAR* Field) { return FString::Printf(TEXT("regular.%d.%s"), R, Field); };
        S.Set(TEXT("regular.caller"), Desk.Caller);
        S.Set(TEXT("regular.verdicts"), Verdicts);
        for (int32 R = 0; R < Count; ++R)
        {
            const FRegularMemory& M = Memory[R];
            S.Set(Key(R, TEXT("visits")), M.Visits);
            S.Set(Key(R, TEXT("kept")), M.Kept);
            S.Set(Key(R, TEXT("fond")), M.Fond);
            S.Set(Key(R, TEXT("due")), M.Due);
            S.Set(Key(R, TEXT("lastrate")), M.LastRate);
            S.Set(Key(R, TEXT("rooms")), M.Rooms);
            S.Set(Key(R, TEXT("seated")), M.Seated);
            S.Set(Key(R, TEXT("snubbed")), M.Snubbed);
        }
    }
    // Reads what was saved into this object and puts the waiting regular, if any, back at the desk. Desk
    // must already hold the loaded day and stays. A save from before regulars loads as a motel they have
    // not visited yet. Everything is checked, so a damaged save can't leave a regular in two places.
    template <typename TSave>
    void Read(const TSave& S, FReception& Desk)
    {
        auto Key = [](int32 R, const TCHAR* Field) { return FString::Printf(TEXT("regular.%d.%s"), R, Field); };
        constexpr int32 Big = 1000000;
        *this = FRegulars{};
        Verdicts = S.Get(TEXT("regular.verdicts"), 0, 0, Big);
        for (int32 R = 0; R < Count; ++R)
        {
            FRegularMemory& M = Memory[R];
            M.Visits = S.Get(Key(R, TEXT("visits")), 0, 0, Big);
            M.Kept = S.Get(Key(R, TEXT("kept")), 0, 0, M.Visits);
            M.Fond = S.Get(Key(R, TEXT("fond")), 0, MinFond, MaxFond);
            M.Due = S.Get(Key(R, TEXT("due")), FirstDay(R), 1, Big);
            M.LastRate = Wish(R) == EWish::SamePrice ? S.Get(Key(R, TEXT("lastrate")), 0, 0, Big) : 0;
            // Only open rooms are in his notes, and every room done is the moment the notes are wiped.
            M.Rooms = Wish(R) == EWish::NewRoom ? uint8(S.Get(Key(R, TEXT("rooms")), 0, 0, 255) & AllRooms(Desk)) : uint8(0);
            if (M.Rooms == AllRooms(Desk)) M.Rooms = 0;
            M.Snubbed = M.Visits > 0 && S.Get(Key(R, TEXT("snubbed")), 0, 0, 1) != 0;
            // Only a regular who is in a room has a stay in progress.
            M.Seated = InHouse(Desk, R) ? uint8(S.Get(Key(R, TEXT("seated")), 1, 1, 2)) : uint8(0);
        }
        const int32 Caller = S.Get(TEXT("regular.caller"), INDEX_NONE, INDEX_NONE, FReception::Everyone - 1);
        const int32 R = Of(Caller);
        Desk.Caller = INDEX_NONE;
        Desk.Goodwill = 0;
        if (R != INDEX_NONE && !InHouse(Desk, R))
        {
            Desk.Caller = Caller;
            Desk.Goodwill = Goodwill(R);
            // Say again who is waiting, since the morning's notice is not part of a save.
            News.Add(Arrival(R, Desk));
        }
    }
};
