#include "Phonemes.h"

#include <cctype>
#include <sstream>

namespace sc
{
namespace
{
// vowel / sonorant target
Target V (float f1, float f2, float f3, float b1, float b2, float b3, float av = 1.0f)
{
    Target t; t.f[0] = f1; t.f[1] = f2; t.f[2] = f3; t.b[0] = b1; t.b[1] = b2; t.b[2] = b3; t.av = av; return t;
}
// fricative target: formants (for coarticulation and voicing) plus a frication band
Target Fr (float f1, float f2, float f3, float af, float ff, float fb, float av = 0.0f)
{
    Target t = V (f1, f2, f3, 90, 150, 250, av); t.af = af; t.ff = ff; t.fb = fb; return t;
}
// a stop's burst
Target Burst (float af, float ff, float fb) { Target t = V (250, 1500, 2500, 100, 200, 300, 0); t.af = af; t.ff = ff; t.fb = fb; return t; }

const Target none {};

// Formant values after Peterson & Barney and Klatt (1980), male voice.
const PhInfo table[NumPh] = {
    { "AA", PhType::Vowel,     V (730, 1090, 2440, 90, 110, 160), 0, none, 0 },
    { "AE", PhType::Vowel,     V (660, 1720, 2410, 80, 100, 150), 0, none, 0 },
    { "AH", PhType::Vowel,     V (620, 1220, 2550, 80, 100, 150), 0, none, 0 },
    { "AO", PhType::Vowel,     V (570, 840, 2410, 80, 90, 150), 0, none, 0 },
    { "AW", PhType::Diphthong, V (700, 1220, 2600, 90, 110, 160), 0, V (400, 950, 2300, 70, 90, 150), 0 },
    { "AY", PhType::Diphthong, V (700, 1220, 2600, 90, 110, 160), 0, V (330, 2000, 2700, 60, 90, 150), 0 },
    { "EH", PhType::Vowel,     V (530, 1840, 2480, 70, 100, 150), 0, none, 0 },
    { "ER", PhType::Vowel,     V (470, 1270, 1540, 80, 100, 100), 0, none, 0 },
    { "EY", PhType::Diphthong, V (480, 1720, 2520, 70, 100, 150), 0, V (330, 2100, 2700, 60, 90, 150), 0 },
    { "IH", PhType::Vowel,     V (400, 1920, 2560, 60, 90, 150), 0, none, 0 },
    { "IY", PhType::Vowel,     V (310, 2200, 2960, 50, 80, 150), 0, none, 0 },
    { "OW", PhType::Diphthong, V (540, 1100, 2300, 80, 90, 150), 0, V (450, 900, 2300, 70, 90, 150), 0 },
    { "OY", PhType::Diphthong, V (550, 960, 2400, 80, 90, 150), 0, V (360, 1820, 2450, 60, 90, 150), 0 },
    { "UH", PhType::Vowel,     V (450, 1100, 2350, 70, 90, 150), 0, none, 0 },
    { "UW", PhType::Vowel,     V (330, 960, 2200, 60, 90, 150), 0, none, 0 },

    { "B",  PhType::VoicedStop, V (200, 900, 2100, 60, 120, 200, 0.12f), 45, Burst (0.45f, 1200, 2000), 900 },
    { "CH", PhType::Affricate,  Fr (300, 1800, 2600, 0.85f, 3000, 1500), 70, Burst (0.8f, 4000, 2500), 1700 },
    { "D",  PhType::VoicedStop, V (200, 1700, 2600, 60, 120, 200, 0.12f), 45, Burst (0.6f, 4500, 2500), 1700 },
    { "DH", PhType::VoicedFricative, Fr (270, 1290, 2540, 0.15f, 4500, 4000, 0.5f), 60, none, 0 },
    { "F",  PhType::Fricative,  Fr (340, 1100, 2080, 0.3f, 6000, 4000), 90, none, 0 },
    { "G",  PhType::VoicedStop, V (200, 1900, 2400, 60, 120, 200, 0.12f), 45, Burst (0.6f, 2200, 1200), 1900 },
    { "HH", PhType::Aspirate,   V (500, 1500, 2500, 200, 200, 300, 0.0f), 60, none, 0 },
    { "JH", PhType::Affricate,  Fr (270, 1800, 2600, 0.5f, 3000, 1500, 0.45f), 60, Burst (0.6f, 4000, 2500), 1700 },
    { "K",  PhType::Stop,       V (200, 1900, 2400, 60, 120, 200, 0.0f), 55, Burst (0.8f, 2200, 1200), 1900 },
    { "L",  PhType::Liquid,     V (330, 1050, 2800, 50, 100, 280, 0.8f), 70, none, 0 },
    { "M",  PhType::Nasal,      V (270, 1050, 2200, 100, 300, 300, 0.55f), 70, none, 0 },
    { "N",  PhType::Nasal,      V (270, 1500, 2500, 100, 300, 300, 0.55f), 70, none, 0 },
    { "NG", PhType::Nasal,      V (270, 1900, 2600, 100, 300, 300, 0.55f), 70, none, 0 },
    { "P",  PhType::Stop,       V (200, 900, 2100, 60, 120, 200, 0.0f), 55, Burst (0.6f, 1200, 2000), 900 },
    { "R",  PhType::Liquid,     V (330, 1060, 1380, 70, 100, 120, 0.85f), 70, none, 0 },
    { "S",  PhType::Fricative,  Fr (320, 1700, 2600, 0.9f, 6500, 1500), 100, none, 0 },
    { "SH", PhType::Fricative,  Fr (300, 1800, 2600, 0.85f, 3000, 1500), 100, none, 0 },
    { "T",  PhType::Stop,       V (200, 1700, 2600, 60, 120, 200, 0.0f), 55, Burst (0.8f, 4500, 2500), 1700 },
    { "TH", PhType::Fricative,  Fr (320, 1290, 2540, 0.22f, 5000, 4000), 90, none, 0 },
    { "V",  PhType::VoicedFricative, Fr (220, 1100, 2080, 0.2f, 5000, 4000, 0.5f), 70, none, 0 },
    { "W",  PhType::Glide,      V (290, 610, 2150, 50, 80, 60, 0.8f), 60, none, 0 },
    { "Y",  PhType::Glide,      V (260, 2070, 3020, 40, 250, 500, 0.8f), 60, none, 0 },
    { "Z",  PhType::VoicedFricative, Fr (240, 1700, 2600, 0.55f, 6500, 1500, 0.45f), 80, none, 0 },
    { "ZH", PhType::VoicedFricative, Fr (240, 1800, 2600, 0.5f, 3000, 1500, 0.45f), 80, none, 0 },
};
} // namespace

const PhInfo& phInfo (Ph p) { return table[p < NumPh ? p : AH]; }

bool isVowel (Ph p) { return p <= UW; }

bool canBeNucleus (Ph p)
{
    const auto t = phInfo (p).type;
    return isVowel (p) || t == PhType::Liquid || t == PhType::Nasal || t == PhType::Fricative || t == PhType::VoicedFricative;
}

int phFromName (const std::string& raw)
{
    std::string s;
    for (char c : raw) if (std::isalpha ((unsigned char) c)) s += (char) std::toupper ((unsigned char) c);
    if (s.empty()) return -1;
    if (s == "AX") return AH;
    if (s == "AXR") return ER;
    if (s == "IX") return IH;
    if (s == "UX") return UW;
    for (int i = 0; i < NumPh; ++i)
        if (s == table[i].name) return i;
    return -1;
}

std::vector<Ph> parsePhonemes (const std::string& text, bool* ok)
{
    std::vector<Ph> out;
    bool good = true;
    std::istringstream in (text);
    std::string tok;
    while (in >> tok)
    {
        if (tok == ".") continue;
        const int p = phFromName (tok);
        if (p < 0) good = false;
        else out.push_back ((Ph) p);
    }
    if (ok) *ok = good && ! out.empty();
    return out;
}

std::string phonemesToString (const std::vector<Ph>& v)
{
    std::string s;
    for (auto p : v) { if (! s.empty()) s += ' '; s += phInfo (p).name; }
    return s;
}
} // namespace sc
