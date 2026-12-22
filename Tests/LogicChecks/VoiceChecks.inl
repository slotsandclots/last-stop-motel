// Spoken lines: who says what, the recordings in Content/Voices and how one is read (Source/LastStopMotel/VoiceBook.h).
// Included after VipChecks.inl, whose FMotel it uses. The art and sound files aren't downloaded on GitHub, where each
// is a small text file instead, so the samples are only looked at where they are real.
#include "VoiceBook.h"
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>

// Every spoken line with its file, for Tools/Voices/record.py.
static int ListVoiceLines()
{
    for (const FVoiceLine& Line : FVoiceBook::Script())
        std::printf("VOICE\t%s\t%s\n", *FVoiceBook::File(Line.Speaker, Line.Text), *Line.Text);
    return 0;
}

static TArray<uint8> VoiceFile(int32 Channels, int32 Rate, int32 Bits, const std::vector<int16>& Data, bool Extra)
{
    std::string S = "RIFF....WAVE";
    auto Put = [&S](uint32 V, int32 Bytes) { for (int32 I = 0; I < Bytes; ++I) S += char(V >> (8 * I) & 255); };
    // A part the game has no use for, with an odd length.
    if (Extra) { S += "LIST"; Put(3, 4); S += "abc"; S += '\0'; }
    S += "fmt "; Put(16, 4); Put(1, 2); Put(uint32(Channels), 2); Put(uint32(Rate), 4); Put(0, 4); Put(0, 2); Put(uint32(Bits), 2);
    S += "data"; Put(uint32(Data.size() * 2), 4);
    for (const int16 V : Data) Put(uint16(V), 2);
    TArray<uint8> Out;
    for (const char C : S) Out.Add(uint8(C));
    return Out;
}

static void VoiceChecks()
{
    using Book = FVoiceBook;
    Section("Spoken lines");
    const TArray<FVoiceLine> Script = Book::Script();
    std::map<std::string, int32> Files;
    bool Plain = true, Cast = true;
    int32 Lines[FReception::Everyone] = {};
    for (const FVoiceLine& Line : Script)
    {
        const FString File = Book::File(Line.Speaker, Line.Text);
        ++Files[*File];
        Cast &= !File.IsEmpty() && (Line.Speaker == Book::Owner || (Line.Speaker >= 0 && Line.Speaker < FReception::Everyone));
        if (Line.Speaker >= 0) ++Lines[Line.Speaker];
        // The same words must give the same file in the game, whose letters are wider.
        for (int32 I = 0; I < Line.Text.Len(); ++I) Plain &= uint8(Line.Text[I]) < 128;
    }
    CHECK(Cast && int32(Files.size()) == Script.Num(), "every spoken line has a file name of its own");
    CHECK(Plain, "spoken lines use plain letters only");
    bool Everyone = true;
    const int32 Buck = FVips::Visitor(2);
    for (int32 I = 0; I < FReception::Everyone; ++I) Everyone &= I == Buck ? Lines[I] == 0 : Lines[I] >= 2;
    CHECK(Everyone, "everyone who stops here speaks, except Buck, who mimes");
    CHECK(Book::File(Buck, "(Waves both paws.)").IsEmpty() && Book::File(99, "Hello").IsEmpty() && Book::File(0, "").IsEmpty(),
        "mime, strangers and silence have no recording");

    // Whatever the card or a parting guest says is in the script.
    {
        auto Has = [&](int32 Who, const FString& Text) { return !Book::Spoken(Text) || Files.count(*Book::File(Who, Text)); };
        bool Said = true;
        int32 Heard = 0;
        for (int32 V = 0; V < FVips::Count; ++V)
            for (const bool Answer : {true, false})
            {
                VipSim::FMotel M;
                FRegulars None;
                M.Bring(V);
                const FString Hello = Book::Card(M.Desk, None, M.Vips);
                Said &= Hello == FString(FReception::Profile(FVips::Visitor(V)).Request) && Has(FVips::Visitor(V), Hello);
                if (!M.CheckIn(0)) continue;
                if (Answer) M.Desk.Answer(0, M.Desk.Stays[0].Ask);
                if (!M.Night()) continue;
                const FString Bye = Book::Card(M.Desk, None, M.Vips);
                Said &= Bye == FString(M.Vips.Checkout(V)) && Has(FVips::Visitor(V), Bye);
                ++Heard;
            }
        CHECK(Said && Heard >= FVips::Count, "a VIP's hello and goodbye are the words on their card");
        FReception Desk;
        FRegulars Regulars;
        FVips Vips;
        CHECK(Book::Card(Desk, Regulars, Vips) == FString(FReception::Profile(Desk.Customer()).Request), "a walk-in says what they came for");
        CHECK(Book::Parting(Desk, Regulars, true).IsEmpty(), "nobody has a last word before the first bill");
        bool Last = true;
        for (int32 R = 0; R < FRegulars::Count; ++R)
            for (int32 Visits = 1; Visits < 9; ++Visits)
                for (const bool Snubbed : {false, true})
                {
                    Desk.Receipts.Empty();
                    Desk.Receipts.Add(FReceipt{FRegulars::Visitor(R), 3, 65, 1, 5});
                    Regulars.Memory[R].Visits = Visits;
                    Regulars.Memory[R].Snubbed = Snubbed;
                    Regulars.Memory[R].LastRate = 65;
                    const FString Word = Book::Parting(Desk, Regulars, false);
                    Last &= !Word.IsEmpty() && Has(FRegulars::Visitor(R), Word) && Has(FRegulars::Visitor(R), Regulars.Greeting(R));
                }
        for (int32 V = 0; V < FVips::Count; ++V)
        {
            Desk.Receipts.Empty();
            Desk.Receipts.Add(FReceipt{FVips::Visitor(V), 3, 65, 1, 5});
            Last &= Book::Parting(Desk, Regulars, true) == FString(FVips::Card(V).Thanks) && Book::Parting(Desk, Regulars, false) == FString(FVips::Card(V).Grumble);
        }
        // Dot reads her price out of the book, whatever the desk let her pay.
        for (int32 Rate = FReception::MinRate; Rate <= Desk.MaxRate + FSuites::BestExtra + FReception::RefurbBonus; Rate += FReception::RateStep)
            for (const bool Snubbed : {false, true})
                for (int32 Visits = 1; Visits < 5; ++Visits)
                {
                    FReception Fresh;
                    Fresh.Caller = FRegulars::Visitor(FRegulars::Dot);
                    Regulars.Memory[FRegulars::Dot].LastRate = Rate;
                    Regulars.Memory[FRegulars::Dot].Snubbed = Snubbed;
                    Regulars.Memory[FRegulars::Dot].Visits = Visits;
                    const FString Hello = Book::Card(Fresh, Regulars, Vips);
                    Last &= Hello == Regulars.Greeting(FRegulars::Dot) && Hello.Contains("$") && Has(Fresh.Caller, Hello);
                }
        CHECK(Last, "regulars and VIPs have a recorded last word however the stay went");
    }

    // Reading a recording.
    {
        const std::vector<int16> Data = {0, 1, -1, 32767, -32768, 1234};
        auto Same = [&](const TArray<int16>& Got)
        {
            bool Ok = Got.Num() == int32(Data.size());
            for (int32 I = 0; Ok && I < Got.Num(); ++I) Ok = Got[I] == Data[size_t(I)];
            return Ok;
        };
        const TArray<uint8> Good = VoiceFile(1, FSoundBook::Rate, 16, Data, false);
        CHECK(Same(Book::Pcm(Good)) && Same(Book::Pcm(VoiceFile(1, FSoundBook::Rate, 16, Data, true))), "a recording's samples come out as they went in");
        CHECK(Book::Pcm(VoiceFile(2, FSoundBook::Rate, 16, Data, false)).IsEmpty() && Book::Pcm(VoiceFile(1, 48000, 16, Data, false)).IsEmpty() &&
            Book::Pcm(VoiceFile(1, FSoundBook::Rate, 8, Data, false)).IsEmpty(), "the wrong kind of recording is left alone");
        bool Safe = true;
        TArray<uint8> Cut;
        for (int32 I = 0; I < Good.Num(); ++I) { Safe &= Book::Pcm(Cut).IsEmpty(); Cut.Add(Good[I]); }
        CHECK(Safe, "a recording cut short is not played");
    }

    // The recordings themselves.
    {
        namespace fs = std::filesystem;
        const fs::path Root = MOTEL_VOICES;
        int32 Missing = 0, Stray = 0, Bad = 0, Real = 0;
        for (const FVoiceLine& Line : Script)
        {
            const FString File = Book::File(Line.Speaker, Line.Text);
            std::ifstream In(Root / *File, std::ios::binary);
            if (!In) { ++Missing; std::printf("not recorded: %s  %s\n", *File, *Line.Text); continue; }
            const std::string All((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
            if (All.rfind("version https://git-lfs", 0) == 0) continue;
            ++Real;
            TArray<uint8> Bytes;
            for (const char C : All) Bytes.Add(uint8(C));
            const TArray<int16> Wave = Book::Pcm(Bytes);
            const double Seconds = double(Wave.Num()) / FSoundBook::Rate;
            int32 Top = 0;
            for (int32 I = 0; I < Wave.Num(); ++I) Top = FMath::Max(Top, FMath::Abs(int32(Wave[I])));
            // Long enough to be the whole line, short enough not to outstay the guest, loud enough and never clipped.
            const bool Ok = Seconds > .03 * Line.Text.Len() && Seconds < 1.5 + .11 * Line.Text.Len() && Top > 8000 && Top < 32000 &&
                FMath::Abs(int32(Wave[0])) < 300 && FMath::Abs(int32(Wave.Last())) < 300;
            if (!Ok) { ++Bad; std::printf("poor recording: %s  %.2f s, peak %d  %s\n", *File, Seconds, Top, *Line.Text); }
        }
        if (fs::exists(Root))
            for (const auto& Entry : fs::recursive_directory_iterator(Root))
                if (Entry.path().extension() == ".wav" && !Files.count(fs::relative(Entry.path(), Root).generic_string()))
                {
                    ++Stray;
                    std::printf("nobody says: %s\n", Entry.path().string().c_str());
                }
        std::printf("%d lines, %d of them downloaded\n", Script.Num(), Real);
        CHECK(!Missing, "every spoken line is recorded (Tools/Voices/record.py makes the missing ones)");
        CHECK(!Stray, "no recording is left over from an old line");
        CHECK(!Bad, "every recording is whole, loud enough and free of clicks");
    }

    // The owner says each line while its caption is up, and is done before it goes.
    const double Sighs = FOpeningPlan::SighsAt, Begins = FOpeningPlan::BeginsAt();
    CHECK(FString(FOpeningPlan::Caption(Sighs)) == Book::OwnerSighs() && FString(FOpeningPlan::Caption(Sighs + 1.9)) == Book::OwnerSighs() &&
        FString(FOpeningPlan::Caption(Begins + .01)) == Book::OwnerBegins() && FString(FOpeningPlan::Caption(Begins + 1.9)) == Book::OwnerBegins(),
        "the owner's two lines are said under their captions in the opening");
    CHECK(FOpeningPlan::Hush(Sighs + .5) > .99 && FOpeningPlan::Hush(Begins + .5) > .99 && FOpeningPlan::Hush(0) == 0 && FOpeningPlan::Hush(22) == 0,
        "the opening's music steps back for the owner's lines and nothing else");
}
