// The Speak Chip engine: no JUCE, unit tested. Owns the voices, the lyric cursor, the MIDI
// handling (mono legato or poly chords, glide, bend, sustain, keyswitches) and the output
// stage (the chip DAC, the tone filter and the output level).
//
// Threading: the message thread parses lyrics and hands them over with setLyric(); the audio
// thread takes the new one at the start of a block (try_lock, never waits) and hands the old
// one back for the message thread to free in collectGarbage(). Nothing on the audio thread
// allocates or frees.
#pragma once

#include "Lyrics.h"
#include "Params.h"
#include "Voice.h"

#include <array>
#include <atomic>
#include <memory>
#include <mutex>

namespace sc
{
struct Transport
{
    bool hasInfo = false;
    bool playing = false;
};

struct MidiEvent { int offset; uint8_t status, d1, d2; };

class Engine
{
public:
    static constexpr int kMaxVoices = 6;
    static constexpr int kKeyRestart = 12, kKeyBack = 14, kKeyNextLine = 16;   // C0, D0, E0 (middle C = C4 = 60)
    static constexpr int kLowestSungNote = 24;                                 // notes below this are keyswitches

    Engine();

    void prepare (double sampleRate, int maxBlock);
    void setParam (int index, float value) { params[(size_t) index] = value; }
    float param (int index) const { return params[(size_t) index]; }

    // ---- message thread
    void setLyric (std::shared_ptr<const Lyric>);
    void collectGarbage();
    void requestRestart() { cmdRestart.store (true); }
    void requestStep (int delta) { cmdStep.fetch_add (delta); }
    void requestNextLine() { cmdNextLine.store (true); }

    // ---- audio thread
    void process (float* outL, float* outR, int n, const Transport&, const MidiEvent* events, int numEvents);

    // ---- read by the UI and the tests
    std::atomic<int> singing { -1 };       // syllable index being sung (-1 none)
    std::atomic<int> nextSyllable { 0 };   // the syllable the next note will take
    std::atomic<float> outLevel { 0.0f };
    std::atomic<float> pitchNow { 0.0f };  // MIDI note of the first active voice (glides included)
    float noteLengthMs() const { return estLenMs; }
    float lastCompress() const { return compressUsed; }
    float lastOnsetMs() const { return voices[0].lastOnsetMs; }
    const Voice& voice (int i) const { return voices[(size_t) i]; }

private:
    void handle (const MidiEvent&);
    void noteOn (int note, int vel);
    void noteOff (int note);
    void allOff (bool hard);
    void render (float* L, float* R, int from, int to);
    const Syllable& takeSyllable (bool& isRepeat);
    float compressFor (const Syllable&) const;
    void updateSettings();
    void applyCommands();
    void noteLengthSample (float ms);

    double sr = 48000;
    std::array<float, NumParams> params {};
    std::array<Voice, kMaxVoices> voices;
    VoiceSettings vs;
    int mode = -1;
    double chipRate = 10000, chipPhase = 0;
    float chipHeld = 0;
    Biquad toneL;
    bool toneOn = true;
    float outGain = 1;

    std::shared_ptr<const Lyric> lyric;
    std::shared_ptr<const Lyric> pending, retired;
    std::mutex lyricLock;
    std::atomic<bool> cmdRestart { false }, cmdNextLine { false };
    std::atomic<int> cmdStep { 0 };

    int cursor = 0;            // next syllable
    int lastSung = -1;
    long long now = 0;         // samples since prepare
    long long lastAdvance = -1000000;
    Syllable fallback;         // sung when there are no lyrics: "ah"

    // mono note stack
    std::array<int, 16> stack {};
    int stackSize = 0;
    long long monoOnTime = 0;
    std::array<long long, kMaxVoices> onTime {};

    bool sustain = false;
    float bendNorm = 0;
    float estLenMs = 400, compressUsed = 1;
    bool wasPlaying = false;
};
} // namespace sc
