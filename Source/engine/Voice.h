// One singing voice: a formant synthesiser in the style of the speech chips (Klatt-type
// cascade of three resonators fed by a glottal source and aspiration noise, plus a
// parallel frication band) driven by a queue of phoneme states.
//
// A note sings one syllable: the onset consonants play for their (fitted) lengths, the
// vowel holds for as long as the key is down, and the off-glide and coda consonants play
// at note-off. A legato note goes straight from the vowel through the old coda and the new
// onset into the new vowel while the pitch glides.
//
// In the chip modes the voice runs at the chip's sample rate (10 kHz for 8-bit, 8 kHz for
// 4-bit, times Chip Clock) and its parameters are latched into frames (10 ms interpolated
// for 8-bit, 12.5 ms stepped for 4-bit) with quantised formants and levels, the way the
// LPC and formant chips of the early 1980s updated their filters.
#pragma once

#include "Dsp.h"
#include "Lyrics.h"
#include "Phonemes.h"

#include <array>

namespace sc
{
struct VoiceSettings
{
    int mode = 1;              // 0 clean, 1 8-bit, 2 4-bit
    bool steppedPitch = false; // chip modes: whole-sample pitch periods
    float formantRatio = 1;
    float buzz = 0.5f, breath = 0.1f;
    float vibRate = 5.5f, vibDepth = 0.15f /* semitones */, vibDelayMs = 300;
    float attackMs = 5, releaseMs = 120;
    float consonantScale = 1;
    float glideMs = 80;
    float bend = 0;            // semitones, from the pitch wheel
    float mod = 0;             // mod wheel 0..1, adds vibrato
};

class Voice
{
public:
    static constexpr int kMaxSegs = 40;
    static constexpr int kMaxCoda = 8;

    void setRate (float rate, int mode);
    float rate() const { return sr; }

    // Starts a syllable. nucleusOnly: a melisma or a repeat, no onset consonants.
    void start (int note, float gain, const Syllable&, bool nucleusOnly, float compress, bool glide, const VoiceSettings&);
    // Legato: the held vowel moves on to the next syllable (or, for a melisma, only the pitch moves).
    void legato (int note, const Syllable* next, float compress, const VoiceSettings&);
    void glideTo (int note) { targetNote = (float) note; noteNumber = note; }
    void release (float compress, const VoiceSettings&);
    void kill();

    float tick (const VoiceSettings&);   // one sample at the voice's rate

    bool isActive() const { return active; }
    bool isHeld() const { return held; }
    int getNote() const { return noteNumber; }
    float currentPitch() const { return curNote; }   // MIDI note, glides included
    float lastOnsetMs = 0;                            // length of the last onset (for tests and the UI)
    long long age = 0;                                // samples since start (voice stealing)
    bool sustained = false;                           // released while the pedal was down

private:
    struct Seg { Target t; int len; float tauF, tauA; };

    void appendPh (Ph, const Target* nextVowel, float scale, bool coda);
    void appendNucleus (Ph);
    void appendOffglide (float scale);
    void appendEnd (float releaseMs);
    void push (const Target& t, float ms, float tauF, float tauA);
    void beginSegs();
    void control (const VoiceSettings&);   // k-rate update

    float sr = 48000;
    int mode = 0;
    int kRate = 8, kCount = 0;

    std::array<Seg, kMaxSegs> segs {};
    int numSegs = 0, segIndex = 0, segPos = 0;

    Target cur {}, eff {};
    Target framePrev {}, frameNext {};
    float frameMaxAv = 0, frameMaxAh = 0, frameMaxAf = 0;
    int frameLen = 100, framePos = 0;

    Resonator r1, r2, r3, r4;
    Biquad fric;
    OnePoleLP tilt;
    Noise noise;
    float phase = 0, period = 100;
    int pulsePos = 1000;

    float curNote = 60, targetNote = 60;
    int noteNumber = -1;
    float vibPhase = 0;
    long long sinceStart = 0;
    float env = 0, envTarget = 0;
    float gain = 1;
    float glideMs = 0;

    Ph nucleus = AH;
    std::array<Ph, kMaxCoda> coda {};
    int numCoda = 0;

    bool active = false, held = false;
};
} // namespace sc
