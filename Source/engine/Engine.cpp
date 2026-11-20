#include "Engine.h"

#include <cstring>

namespace sc
{
int paramIndex (const char* id)
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i)
        if (std::strcmp (d[i].id, id) == 0) return i;
    return -1;
}

namespace
{
constexpr float kVoiceLevel = 1.0f;
constexpr float kModeLevel[3] = { 0.7f, 0.55f, 0.5f };   // calibrated so a held "ah" peaks around -6 dBFS in every mode
constexpr double kChordWindowMs = 30.0;    // notes this close together share a syllable

float nominalMs (Ph p)
{
    const auto& in = phInfo (p);
    switch (in.type)
    {
        case PhType::Stop: return in.dur + 12 + 35;
        case PhType::VoicedStop: return in.dur + 12;
        case PhType::Affricate: return 50 + 12 + in.dur;
        case PhType::Vowel: case PhType::Diphthong: return 120;
        default: return in.dur;
    }
}
} // namespace

Engine::Engine()
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) params[(size_t) i] = d[i].def;
    fallback.nucleus = AH;
}

void Engine::prepare (double sampleRate, int)
{
    sr = sampleRate;
    mode = -1;
    for (auto& v : voices) v.kill();
    stackSize = 0;
    now = 0;
    lastAdvance = -1000000;
    toneL.reset();
    updateSettings();
}

void Engine::setLyric (std::shared_ptr<const Lyric> l)
{
    std::lock_guard<std::mutex> g (lyricLock);
    pending = std::move (l);
}

void Engine::collectGarbage()
{
    std::lock_guard<std::mutex> g (lyricLock);
    retired.reset();
}

void Engine::updateSettings()
{
    const int m = (int) std::lround (params[Mode]);
    const float clock = params[ChipClock];
    const double rate = m == 0 ? sr : (m == 1 ? 10000.0 : 8000.0) * clock;
    if (m != mode || std::abs (rate - chipRate) > 1e-3)
    {
        mode = m;
        chipRate = rate;
        for (auto& v : voices) v.setRate ((float) rate, m);
    }
    vs.mode = m;
    vs.steppedPitch = params[ChipPitch] > 0.5f;
    vs.formantRatio = std::exp2 (params[Formant] / 12.0f);
    vs.buzz = params[Buzz];
    vs.breath = params[Breath];
    vs.vibRate = params[VibRate];
    vs.vibDepth = params[VibDepth] / 100.0f;
    vs.vibDelayMs = params[VibDelay];
    vs.attackMs = params[Attack];
    vs.releaseMs = params[Release];
    vs.consonantScale = params[Consonants];
    vs.glideMs = params[Glide];
    vs.bend = bendNorm * params[BendRange];

    const float tone = params[Tone];
    toneOn = tone < 0.999f;
    if (toneOn) toneL.setLowPass (700.0f * std::exp2 (tone * 4.8f), 0.6f, (float) sr);
    outGain = dbToGain (params[Output]);
}

void Engine::applyCommands()
{
    // a new lyric, if the message thread has one ready
    if (lyricLock.try_lock())
    {
        if (pending)
        {
            retired = std::move (lyric);
            lyric = std::move (pending);
            pending.reset();
            const int n = (int) lyric->syllables.size();
            if (cursor > n) cursor = 0;
            if (lastSung >= n) lastSung = -1;
        }
        lyricLock.unlock();
    }
    const int n = lyric ? (int) lyric->syllables.size() : 0;
    if (cmdRestart.exchange (false)) { cursor = 0; lastAdvance = -1000000; }
    if (const int step = cmdStep.exchange (0); step != 0 && n > 0)
    {
        cursor = ((cursor + step) % n + n) % n;
        lastAdvance = -1000000;
    }
    if (cmdNextLine.exchange (false) && n > 0)
    {
        const int curLine = lyric->syllables[(size_t) std::min (cursor, n - 1)].line;
        const int f = lyric->firstSyllableOfLine (curLine + 1);
        cursor = f < 0 ? 0 : f;
        lastAdvance = -1000000;
    }
    nextSyllable.store (cursor);
}

const Syllable& Engine::takeSyllable (bool& isRepeat)
{
    isRepeat = false;
    const int n = lyric ? (int) lyric->syllables.size() : 0;
    if (n == 0) return fallback;
    if (lastSung >= 0 && lastSung < n && (double) (now - lastAdvance) < kChordWindowMs * 0.001 * sr)
    {
        isRepeat = true;   // part of a chord: same syllable
        return lyric->syllables[(size_t) lastSung];
    }
    int idx = cursor;
    if (idx >= n) idx = params[LoopLyrics] > 0.5f ? 0 : n - 1;
    cursor = idx + 1;
    if (cursor >= n && params[LoopLyrics] > 0.5f) cursor = 0;
    lastSung = idx;
    lastAdvance = now;
    singing.store (idx);
    nextSyllable.store (cursor);
    return lyric->syllables[(size_t) idx];
}

float Engine::compressFor (const Syllable& s) const
{
    if (params[FitNotes] < 0.5f || s.melisma) return 1.0f;
    float ms = 0;
    for (auto p : s.onset) ms += nominalMs (p);
    for (auto p : s.coda) ms += nominalMs (p);
    ms *= params[Consonants];
    if (ms <= 1.0f) return 1.0f;
    // consonants may take at most 45% of the notes being played
    return std::clamp (0.45f * estLenMs / ms, 0.25f, 1.0f);
}

void Engine::noteLengthSample (float ms)
{
    ms = std::clamp (ms, 40.0f, 2000.0f);
    estLenMs = 0.5f * estLenMs + 0.5f * ms;
}

void Engine::noteOn (int note, int vel)
{
    if (note < kLowestSungNote)
    {
        const int n = lyric ? (int) lyric->syllables.size() : 0;
        if (note == kKeyRestart) cursor = 0;
        else if (note == kKeyBack && n > 0) cursor = lastSung >= 0 ? lastSung : std::max (0, cursor - 1);   // sing the last syllable again
        else if (note == kKeyNextLine && n > 0)
        {
            const int curLine = lyric->syllables[(size_t) std::min (cursor, n - 1)].line;
            const int f = lyric->firstSyllableOfLine (curLine + 1);
            cursor = f < 0 ? 0 : f;
        }
        lastAdvance = -1000000;
        nextSyllable.store (cursor);
        return;
    }

    const float v = (float) vel / 127.0f;
    const float gain = kVoiceLevel * ((1.0f - params[VelSens]) + params[VelSens] * v);
    bool repeat = false;
    const Syllable& syl = takeSyllable (repeat);
    const bool poly = params[Voices] > 0.5f;

    if (! poly)
    {
        auto& voice = voices[0];
        const bool legatoHeld = stackSize > 0 && voice.isActive() && voice.isHeld();
        if (legatoHeld) noteLengthSample ((float) ((now - monoOnTime) * 1000.0 / sr));
        const float c = compressFor (syl);
        compressUsed = c;
        if (legatoHeld)
        {
            if (repeat) voice.glideTo (note);
            else voice.legato (note, &syl, c, vs);
        }
        else
        {
            const bool glide = params[GlideMode] > 0.5f && voice.isActive();
            voice.start (note, gain, syl, syl.melisma, c, glide, vs);
        }
        monoOnTime = now;
        // push to the stack (remove a duplicate first)
        for (int i = 0; i < stackSize; ++i)
            if (stack[(size_t) i] == note) { for (int k = i; k + 1 < stackSize; ++k) stack[(size_t) k] = stack[(size_t) k + 1]; --stackSize; break; }
        if (stackSize < (int) stack.size()) stack[(size_t) stackSize++] = note;
        return;
    }

    // poly: a free voice, else the oldest released one, else the oldest
    int pick = -1;
    for (int i = 0; i < kMaxVoices && pick < 0; ++i) if (voices[(size_t) i].isActive() && voices[(size_t) i].getNote() == note) pick = i;
    for (int i = 0; i < kMaxVoices && pick < 0; ++i) if (! voices[(size_t) i].isActive()) pick = i;
    if (pick < 0)
    {
        long long best = -1;
        for (int i = 0; i < kMaxVoices; ++i) if (! voices[(size_t) i].isHeld() && voices[(size_t) i].age > best) { best = voices[(size_t) i].age; pick = i; }
        if (pick < 0) for (int i = 0; i < kMaxVoices; ++i) if (voices[(size_t) i].age > best) { best = voices[(size_t) i].age; pick = i; }
    }
    const float c = compressFor (syl);
    compressUsed = c;
    voices[(size_t) pick].start (note, gain * 0.6f, syl, syl.melisma, c, false, vs);
    onTime[(size_t) pick] = now;
}

void Engine::noteOff (int note)
{
    if (note < kLowestSungNote) return;
    const bool poly = params[Voices] > 0.5f;
    if (! poly)
    {
        auto& voice = voices[0];
        const bool wasTop = stackSize > 0 && stack[(size_t) stackSize - 1] == note;
        for (int i = 0; i < stackSize; ++i)
            if (stack[(size_t) i] == note) { for (int k = i; k + 1 < stackSize; ++k) stack[(size_t) k] = stack[(size_t) k + 1]; --stackSize; break; }
        if (! wasTop) return;
        if (stackSize > 0) { voice.glideTo (stack[(size_t) stackSize - 1]); return; }   // back to the held note, same vowel
        noteLengthSample ((float) ((now - monoOnTime) * 1000.0 / sr));
        if (sustain) { voice.sustained = true; return; }
        voice.release (compressUsed, vs);
        return;
    }
    for (int i = 0; i < kMaxVoices; ++i)
    {
        auto& v = voices[(size_t) i];
        if (v.isActive() && v.isHeld() && v.getNote() == note)
        {
            noteLengthSample ((float) ((now - onTime[(size_t) i]) * 1000.0 / sr));
            if (sustain) v.sustained = true;
            else v.release (compressUsed, vs);
        }
    }
}

void Engine::allOff (bool hard)
{
    stackSize = 0;
    for (auto& v : voices) { if (hard) v.kill(); else v.release (1.0f, vs); }
}

void Engine::handle (const MidiEvent& e)
{
    const int type = e.status & 0xF0;
    if (type == 0x90 && e.d2 > 0) noteOn (e.d1, e.d2);
    else if (type == 0x80 || (type == 0x90 && e.d2 == 0)) noteOff (e.d1);
    else if (type == 0xE0)
    {
        bendNorm = ((float) ((e.d2 << 7) | e.d1) - 8192.0f) / 8192.0f;
        vs.bend = bendNorm * params[BendRange];
    }
    else if (type == 0xB0)
    {
        if (e.d1 == 1) vs.mod = (float) e.d2 / 127.0f;
        else if (e.d1 == 64)
        {
            sustain = e.d2 >= 64;
            if (! sustain)
                for (auto& v : voices)
                    if (v.sustained && v.isHeld()) v.release (compressUsed, vs);
        }
        else if (e.d1 == 120) allOff (true);
        else if (e.d1 == 123) allOff (false);
    }
}

void Engine::render (float* L, float* R, int from, int to)
{
    float peak = 0;
    if (mode == 0)
    {
        for (int i = from; i < to; ++i)
        {
            float s = 0;
            for (auto& v : voices) if (v.isActive()) s += v.tick (vs);
            L[i] = s * kModeLevel[0];
        }
    }
    else
    {
        const float levels = mode == 1 ? 127.0f : 7.0f;
        const double inc = chipRate / sr;
        for (int i = from; i < to; ++i)
        {
            chipPhase += inc;
            while (chipPhase >= 1.0)
            {
                chipPhase -= 1.0;
                float s = 0;
                for (auto& v : voices) if (v.isActive()) s += v.tick (vs);
                s *= kModeLevel[mode];
                chipHeld = std::round (std::clamp (s, -1.0f, 1.0f) * levels) / levels;   // the chip's DAC
            }
            L[i] = chipHeld;
        }
    }
    for (int i = from; i < to; ++i)
    {
        float s = toneOn ? toneL.process (L[i]) : L[i];
        s *= outGain;
        L[i] = R[i] = s;
        peak = std::max (peak, std::abs (s));
    }
    outLevel.store (std::max (peak, outLevel.load() * 0.95f));
    now += to - from;
}

void Engine::process (float* outL, float* outR, int n, const Transport& tp, const MidiEvent* events, int numEvents)
{
    updateSettings();
    applyCommands();
    if (tp.hasInfo)
    {
        if (tp.playing && ! wasPlaying && params[RestartPlay] > 0.5f) { cursor = 0; lastAdvance = -1000000; nextSyllable.store (0); }
        wasPlaying = tp.playing;
    }
    int pos = 0;
    for (int e = 0; e < numEvents; ++e)
    {
        const int at = std::clamp (events[e].offset, pos, n);
        if (at > pos) { render (outL, outR, pos, at); pos = at; }
        handle (events[e]);
    }
    if (pos < n) render (outL, outR, pos, n);

    int active = -1;
    for (int i = 0; i < kMaxVoices; ++i) if (voices[(size_t) i].isActive()) { active = i; break; }
    pitchNow.store (active >= 0 ? voices[(size_t) active].currentPitch() : 0.0f);
    if (active < 0) singing.store (-1);
}
} // namespace sc
