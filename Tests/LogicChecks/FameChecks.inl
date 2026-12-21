// Cloud logic checks for the guest hall of fame (Source/LastStopMotel/HallOfFame.h). Included by
// LogicChecks.cpp after VipChecks.inl, whose FMotel it uses. A failure's line number is a line of this file.

static void FameChecks()
{
    using namespace VipSim;
    using H = FHallOfFame;
    Section("Guest hall of fame");
    {
        FMotel M;
        H Hall;
        const int32 Hopes = M.Desk.WillPay(0);
        bool Up = Hall.Photos() == 0 && Hall.Summary().Contains("Grant a VIP's wish");
        for (int32 I = 0; I < H::Count; ++I)
        {
            Up &= !Hall.Hung(I) && Hall.Hang(I, 10 + I, M.Desk) && Hall.Hung(I) && Hall.Signed[I] == 10 + I && !Hall.Hang(I, 90, M.Desk) && Hall.Signed[I] == 10 + I;
            Up &= M.Desk.Photos == I + 1 && M.Desk.WillPay(0) == Hopes + (I + 1) * FReception::PhotoBudget;
        }
        CHECK(Up && Hall.Photos() == H::Count && Hall.Summary().Contains("The wall is full!  /  Every guest hopes to pay $7 more"),
            "Each VIP hangs one photo, keeps its first date, and every guest hopes to pay $1 more for it");
        CHECK(!Hall.Hang(INDEX_NONE, 5, M.Desk) && !Hall.Hang(H::Count, 5, M.Desk) && !Hall.Hung(INDEX_NONE) && M.Desk.Photos == H::Count, "Only VIPs have a place on the wall");
        bool Fits = true;
        for (int32 I = 0; I < H::Count; ++I)
            Fits &= FString(H::SignOff(I)).Len() > 0 && FString(H::SignOff(I)).Len() <= 60 && H::News(I).Len() <= 82 && H::Missing(I).Len() <= 75 &&
                !H::Missing(I).Contains(V::Name(I));
        CHECK(Fits, "Sign-off lines, notices and empty frames fit, and an empty frame doesn't say who is missing");
    }
    {
        // A happy checkout hands the desk the VIP to hang; an unhappy one or an ordinary guest doesn't.
        FMotel M;
        auto Checkout = [&](int32 Who, int32 Room)
        {
            M.Bring(Who);
            if (!M.CheckIn(Room) || !M.Night() || !M.Desk.Collect(Room, M.Rooms[Room])) return -99;
            const int32 Happy = M.Vips.Remember(M.Desk, M.Book.News);
            CleanAndInspect(M.Rooms[Room]);
            return Happy;
        };
        H Hall;
        const int32 First = Checkout(Lorenzo, 3);
        const int32 Day = M.Desk.Day;
        const bool Hung = Hall.Hang(First, Day, M.Desk);
        const int32 Second = Checkout(Ghost, 0);
        const bool Refused = !Hall.Hang(Second, M.Desk.Day, M.Desk);
        CHECK(First == Lorenzo && Hung && Second == INDEX_NONE && Refused && Hall.Photos() == 1, "A VIP with their wish granted leaves a photo, and one without leaves none");

        FMotelSnapshot S = M.Snapshot(), Loaded, Old, Bad;
        S.Hall = Hall;
        const FString Text = S.Write();
        const bool Read = Loaded.Read(Text);
        CHECK(Read && Loaded.Hall.Signed[Lorenzo] == Day && Loaded.Hall.Photos() == 1 && Loaded.Desk.Photos == 1 && Loaded.Desk.WillPay(0) == M.Desk.WillPay(0) && Loaded.Write() == Text,
            "A save keeps the photos, their dates and what they are worth");
        const FSaveText Whole = FSaveText::Parse(Text);
        FSaveText Before, NoVips;
        for (int32 I = 0; I < Whole.Keys.Num(); ++I)
        {
            if (Whole.Keys[I].StartsWith("fame.")) continue;
            Before.Set(Whole.Keys[I], Whole.Values[I]);
            if (!Whole.Keys[I].StartsWith("vip.")) NoVips.Set(Whole.Keys[I], Whole.Values[I]);
        }
        const bool Given = Old.Read(Before.ToText()) && Old.Hall.Signed[Lorenzo] == Day && Old.Hall.Photos() == 1;
        CHECK(Given && Old.Read(NoVips.ToText()) && Old.Hall.Photos() == 0 && Old.Desk.Photos == 0, "A save from before the wall hangs the photos already earned, and one from before VIPs has none");
        FSaveText Wrong = Whole;
        Wrong.Set("fame.0.day", 5);
        Wrong.Set("fame.6.day", 99999);
        CHECK(Bad.Read(Wrong.ToText()) && !Bad.Hall.Hung(Rusty) && Bad.Hall.Signed[Lorenzo] == Bad.Desk.Day && Bad.Desk.Photos == 1, "A damaged save can't hang a photo nobody signed or date one in the future");
    }
}
