#pragma once
#include "CoreMinimal.h"
#include "Reception.h"
#include "Regulars.h"
#include "SoundBook.h"
#include "Suites.h"
#include "Vip.h"

// Who says what out loud. A recording is found by who is speaking and the exact words on screen, so a line that
// is reworded goes quiet instead of saying the old words. Script() lists every line that should have one, the
// cloud checks look for each file, and Tools/Voices records whatever is missing. MotelSound.cpp plays them.
struct FVoiceLine
{
    int32 Speaker;
    FString Text;
};

struct FVoiceBook
{
    // The owner speaks twice, both times in the opening cinematic. Everyone else goes by their place in the guest table.
    static constexpr int32 Owner = -1;
    // How loud speech is before the volume setting, well above the sounds around it, and how far it carries in cm.
    static inline float Gain = .75f;
    static constexpr float Reach = 2200;
    // The rates Dot's book is recorded for: everything the desk can charge, up to a refurbished suite. Above that,
    // with the top rate raised on the debug menu, Dot reads silently.
    static constexpr int32 BookFrom = FReception::MinRate, BookTo = FReception::UsualMaxRate + FReception::RefurbBonus + FSuites::BestExtra;

    static const TCHAR* OwnerSighs() { return TEXT("Well. It looked better in the ad."); }
    static const TCHAR* OwnerBegins() { return TEXT("All right. Let's fix this place up."); }
    static const TCHAR* WalkinBye() { return TEXT("I'm ready to check out. Could I get my bill?"); }

    // The folder a speaker's recordings are in, or an empty string for someone who isn't in the cast.
    static const TCHAR* Folder(int32 Speaker)
    {
        static const TCHAR* const Names[FReception::Everyone] = {TEXT("June"), TEXT("Ben"), TEXT("Maya"), TEXT("Cal"),
            TEXT("Ria"), TEXT("Sam"), TEXT("Opal"), TEXT("Gus"), TEXT("Lena"), TEXT("Dale"), TEXT("Vern"), TEXT("Dot"),
            TEXT("Rusty"), TEXT("Marge"), TEXT("Buck"), TEXT("Saint"), TEXT("Pip"), TEXT("Ghost"), TEXT("Lorenzo")};
        return Speaker == Owner ? TEXT("Owner") : Speaker >= 0 && Speaker < FReception::Everyone ? Names[Speaker] : TEXT("");
    }
    // Lines in brackets are mimed. Buck never breaks character.
    static bool Spoken(const FString& Text) { return !Text.IsEmpty() && Text[0] != TEXT('('); }
    // Where a line's recording is, inside Content/Voices, or an empty string when nobody says it.
    static FString File(int32 Speaker, const FString& Text)
    {
        if (!Spoken(Text) || !*Folder(Speaker)) return {};
        uint32 Hash = 2166136261u;
        for (int32 I = 0; I < Text.Len(); ++I) Hash = (Hash ^ uint32(Text[I])) * 16777619u;
        return FString::Printf(TEXT("%s/%08x.wav"), Folder(Speaker), Hash);
    }

    // What the guest card at the desk says: goodbye when a bill is due, otherwise hello. The screen and the
    // voice both use this, so they always agree. Empty when nobody is at the counter.
    static FString Card(const FReception& Desk, const FRegulars& Regulars, const FVips& Vips)
    {
        const int32 Guest = Desk.Customer();
        if (Guest == INDEX_NONE) return {};
        if (Desk.Due() != INDEX_NONE)
        {
            const int32 R = FRegulars::Of(Guest), V = FVips::Of(Guest);
            return R != INDEX_NONE ? Regulars.Checkout(R) : V != INDEX_NONE ? Vips.Checkout(V) : WalkinBye();
        }
        const int32 R = FRegulars::Waiting(Desk), V = FVips::Waiting(Desk);
        return R != INDEX_NONE ? Regulars.Greeting(R) : V != INDEX_NONE ? FString(Vips.Greeting(V)) : FString(FReception::Profile(Guest).Request);
    }
    // What a regular or a VIP says on the way out. Call it once the guest books have dealt with the newest
    // receipt; Pleased says whether a VIP got their wish. Empty for a walk-in.
    static FString Parting(const FReception& Desk, const FRegulars& Regulars, bool Pleased)
    {
        if (Desk.Receipts.IsEmpty()) return {};
        const int32 Guest = Desk.Receipts.Last().Visitor;
        const int32 R = FRegulars::Of(Guest), V = FVips::Of(Guest);
        if (R != INDEX_NONE) return FRegulars::Parting(R, Regulars.Memory[R].Snubbed, Regulars.Memory[R].Visits);
        if (V != INDEX_NONE) return Pleased ? FVips::Card(V).Thanks : FVips::Card(V).Grumble;
        return {};
    }

    // Every line that has a recording, each once.
    static TArray<FVoiceLine> Script()
    {
        TArray<FVoiceLine> Lines;
        auto Add = [&Lines](int32 Speaker, const FString& Text)
        {
            if (!Spoken(Text)) return;
            for (const FVoiceLine& Line : Lines)
                if (Line.Speaker == Speaker && Line.Text == Text) return;
            Lines.Add(FVoiceLine{Speaker, Text});
        };
        Add(Owner, OwnerSighs());
        Add(Owner, OwnerBegins());
        for (int32 I = 0; I < FReception::Count; ++I)
        {
            Add(I, FReception::Profile(I).Request);
            Add(I, WalkinBye());
        }
        for (int32 R = 0; R < FRegulars::Count; ++R)
        {
            const int32 Who = FRegulars::Visitor(R);
            // Four visits go through every hello and every goodbye.
            for (int32 Visits = 0; Visits < 5; ++Visits)
                for (const bool Snubbed : {false, true})
                {
                    FRegulars Book;
                    Book.Memory[R].Visits = Visits;
                    Book.Memory[R].Snubbed = Snubbed;
                    Book.Memory[R].Seated = Snubbed ? 2 : 1;
                    Add(Who, Book.Greeting(R));
                    Add(Who, Book.Checkout(R));
                    Add(Who, FRegulars::Parting(R, Snubbed, Visits));
                    if (R != FRegulars::Dot || !Visits) continue;
                    for (int32 Rate = BookFrom; Rate <= BookTo; Rate += FReception::RateStep)
                    {
                        Book.Memory[R].LastRate = Rate;
                        Add(Who, Book.Greeting(R));
                    }
                }
        }
        for (int32 V = 0; V < FVips::Count; ++V)
        {
            const FVipCard& C = FVips::Card(V);
            for (const TCHAR* Text : {FReception::Profile(FVips::Visitor(V)).Request, C.Again, C.Glad, C.Sad, C.Thanks, C.Grumble})
                Add(FVips::Visitor(V), Text);
        }
        return Lines;
    }

    // The samples in a recording: a plain WAV file, 16 bit, mono, at the sound book's rate. Anything else gives
    // nothing, and so does the small text file Git leaves where a recording hasn't been downloaded.
    static TArray<int16> Pcm(const TArray<uint8>& Bytes)
    {
        TArray<int16> Out;
        const int32 Size = Bytes.Num();
        auto Word = [&Bytes](int32 At) { return uint32(Bytes[At]) | uint32(Bytes[At + 1]) << 8; };
        auto Long = [&Word](int32 At) { return Word(At) | Word(At + 2) << 16; };
        constexpr uint32 Riff = 0x46464952, Wave = 0x45564157, Format = 0x20746d66, Samples = 0x61746164;
        if (Size < 12 || Long(0) != Riff || Long(8) != Wave) return Out;
        bool Known = false;
        for (int32 At = 12; At + 8 <= Size;)
        {
            const uint32 Kind = Long(At), Length = Long(At + 4);
            At += 8;
            if (Length > uint32(Size - At)) return Out;
            if (Kind == Format)
            {
                if (Length < 16) return Out;
                Known = Word(At) == 1 && Word(At + 2) == 1 && Long(At + 4) == uint32(FSoundBook::Rate) && Word(At + 14) == 16;
            }
            if (Kind == Samples)
            {
                if (!Known) return Out;
                for (int32 I = 0; I + 1 < int32(Length); I += 2) Out.Add(int16(Word(At + I)));
                return Out;
            }
            // Parts are padded to an even length.
            At += int32(Length + (Length & 1));
        }
        return Out;
    }
};
