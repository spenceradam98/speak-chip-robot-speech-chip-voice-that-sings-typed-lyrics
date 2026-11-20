// The phoneme set (ARPAbet, no stress marks) and the acoustic target of each phoneme:
// three formants and bandwidths, voicing, aspiration and frication levels, and the
// frication filter. Stops and affricates are built from several of these states in Voice.cpp.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace sc
{
enum Ph : uint8_t
{
    AA, AE, AH, AO, AW, AY, EH, ER, EY, IH, IY, OW, OY, UH, UW,          // vowels
    B, CH, D, DH, F, G, HH, JH, K, L, M, N, NG, P, R, S, SH, T, TH, V, W, Y, Z, ZH,
    NumPh
};

enum class PhType : uint8_t { Vowel, Diphthong, Liquid, Glide, Nasal, Fricative, VoicedFricative, Stop, VoicedStop, Affricate, Aspirate };

// One acoustic state. Amplitudes are 0..1.
struct Target
{
    float f[3] {};     // formant frequencies (Hz)
    float b[3] {};     // bandwidths (Hz)
    float av = 0;      // voicing
    float ah = 0;      // aspiration (noise through the formants)
    float af = 0;      // frication (noise through its own band-pass)
    float ff = 4000;   // frication centre (Hz)
    float fb = 2000;   // frication bandwidth (Hz)
};

struct PhInfo
{
    const char* name;
    PhType type;
    Target t;
    float dur;          // nominal length in ms (consonants; vowels sustain)
    Target t2;          // diphthongs: the off-glide target; stops: the burst
    float locusF2;      // stops: F2 at the closure, the vowel transition starts here
};

const PhInfo& phInfo (Ph);
bool isVowel (Ph);                      // monophthong or diphthong
bool canBeNucleus (Ph);                 // vowels, plus sonorants and fricatives in vowel-less words (hmm, shh)
int phFromName (const std::string&);    // "AA", "aa", "AA1" -> AA; -1 if unknown. AX -> AH, AXR -> ER, IX -> IH
std::vector<Ph> parsePhonemes (const std::string&, bool* ok = nullptr);   // space separated; '.' entries are dropped
std::string phonemesToString (const std::vector<Ph>&);
} // namespace sc
