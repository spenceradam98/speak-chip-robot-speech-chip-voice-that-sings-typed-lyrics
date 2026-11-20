// Engine tests: parameter table, dictionary and letter-to-sound rules, syllables, lyric
// syntax, the formants of sung vowels, the 8-bit and 4-bit DACs, one syllable per note,
// chords sharing a syllable, keyswitches, legato glides, pitch bend, codas at note-off,
// consonants fitted to short notes, every preset stable, and CPU headroom.
#include "Engine.h"
#include "Lyrics.h"
#include "Presets.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

using namespace sc;

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d: ", __FILE__, __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

static const double fs = 48000.0;

struct Run
{
    Engine e;
    std::vector<float> L, R;
    UserDictionary dict;
    explicit Run (const char* lyric, std::initializer_list<std::pair<int, float>> ps = {})
    {
        for (auto& p : ps) e.setParam (p.first, p.second);
        e.prepare (fs, 256);
        e.setLyric (parseLyric (lyric, dict));
    }
    // render `seconds`, with events at absolute sample positions
    void render (double seconds, std::vector<std::pair<long, MidiEvent>> ev = {}, Transport tp = {})
    {
        const long total = (long) (seconds * fs);
        const long start = (long) L.size();
        L.resize ((size_t) (start + total)); R.resize (L.size());
        std::vector<MidiEvent> block;
        for (long pos = 0; pos < total; pos += 256)
        {
            const int n = (int) std::min<long> (256, total - pos);
            block.clear();
            for (auto& x : ev)
                if (x.first >= pos && x.first < pos + n) { auto m = x.second; m.offset = (int) (x.first - pos); block.push_back (m); }
            e.process (L.data() + start + pos, R.data() + start + pos, n, tp, block.data(), (int) block.size());
        }
    }
};

static MidiEvent on (int note, int vel = 100) { return { 0, 0x90, (uint8_t) note, (uint8_t) vel }; }
static MidiEvent off (int note) { return { 0, 0x80, (uint8_t) note, 0 }; }
static long at (double sec) { return (long) (sec * fs); }

static double rms (const std::vector<float>& x, double a, double b)
{
    const size_t i0 = (size_t) (a * fs), i1 = std::min (x.size(), (size_t) (b * fs));
    double s = 0; for (size_t i = i0; i < i1; ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / std::max<size_t> (1, i1 - i0));
}
static bool allFinite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }

// energy of the signal in a frequency band (sum of DFT bin powers, Hann window)
static double bandEnergy (const std::vector<float>& x, double a, double len, double f0, double f1)
{
    const size_t i0 = (size_t) (a * fs), n = (size_t) (len * fs);
    double total = 0;
    for (double f = f0; f <= f1; f += 1.0 / len)
    {
        double re = 0, im = 0;
        const double w = 2.0 * M_PI * f / fs;
        for (size_t i = 0; i < n; ++i)
        {
            const double h = 0.5 - 0.5 * std::cos (2.0 * M_PI * (double) i / (double) n);
            re += h * x[i0 + i] * std::cos (w * (double) i);
            im -= h * x[i0 + i] * std::sin (w * (double) i);
        }
        total += re * re + im * im;
    }
    return total;
}

// average pitch over a window, by autocorrelation (Hz)
static double pitchAt (const std::vector<float>& x, double a, double len = 0.05)
{
    const size_t i0 = (size_t) (a * fs), n = (size_t) (len * fs);
    double best = -1; int bestLag = 0;
    for (int lag = (int) (fs / 1000); lag < (int) (fs / 60); ++lag)
    {
        double c = 0, e1 = 0, e2 = 0;
        for (size_t i = 0; i < n; ++i) { c += x[i0 + i] * x[i0 + i + (size_t) lag]; e1 += x[i0 + i] * x[i0 + i]; e2 += x[i0 + i + (size_t) lag] * x[i0 + i + (size_t) lag]; }
        const double r = c / std::sqrt (e1 * e2 + 1e-12);
        if (r > best + 1e-9) { best = r; bestLag = lag; }
    }
    // the first lag close to the best avoids octave errors
    for (int lag = (int) (fs / 1000); lag < bestLag; ++lag)
    {
        double c = 0, e1 = 0, e2 = 0;
        for (size_t i = 0; i < n; ++i) { c += x[i0 + i] * x[i0 + i + (size_t) lag]; e1 += x[i0 + i] * x[i0 + i]; e2 += x[i0 + i + (size_t) lag] * x[i0 + i + (size_t) lag]; }
        if (c / std::sqrt (e1 * e2 + 1e-12) > best * 0.97) { bestLag = lag; break; }
    }
    // refine: the local peak near bestLag, then parabolic interpolation
    auto r = [&] (int lag) { double c = 0, e1 = 0, e2 = 0;
        for (size_t i = 0; i < n; ++i) { c += x[i0 + i] * x[i0 + i + (size_t) lag]; e1 += x[i0 + i] * x[i0 + i]; e2 += x[i0 + i + (size_t) lag] * x[i0 + i + (size_t) lag]; }
        return c / std::sqrt (e1 * e2 + 1e-12); };
    while (r (bestLag + 1) > r (bestLag)) ++bestLag;
    while (bestLag > 2 && r (bestLag - 1) > r (bestLag)) --bestLag;
    const double ra = r (bestLag - 1), rb = r (bestLag), rc = r (bestLag + 1);
    const double d = ra - 2 * rb + rc;
    const double off = std::abs (d) > 1e-12 ? 0.5 * (ra - rc) / d : 0.0;
    return fs / (bestLag + std::clamp (off, -0.5, 0.5));
}

int main()
{
    // ---- parameter table
    {
        std::set<std::string> ids;
        const auto* d = paramDefs();
        for (int i = 0; i < NumParams; ++i)
        {
            CHECK (ids.insert (d[i].id).second, "duplicate id %s", d[i].id);
            CHECK (d[i].def >= d[i].min && d[i].def <= d[i].max, "default out of range for %s", d[i].id);
            CHECK (paramIndex (d[i].id) == i, "paramIndex %s", d[i].id);
        }
    }

    // ---- dictionary, rules, user words
    {
        CHECK (builtinSize() > 850, "dictionary has %d words", builtinSize());
        UserDictionary u;
        Source s;
        CHECK (phonemesToString (pronounce ("Robot", u, &s)) == "R OW B AA T" && s == Source::Dictionary, "robot from the dictionary");
        CHECK (phonemesToString (pronounce ("robots", u, &s)) == "R OW B AA T S", "plural");
        CHECK (phonemesToString (pronounce ("dancing", u, &s)) == "D AE N S IH NG", "-ing");
        CHECK (phonemesToString (pronounce ("glows", u, &s)) == "G L OW Z", "plural of a dictionary word gets Z");
        CHECK (phonemesToString (pronounce ("kissed", u, &s)) == "K IH S T", "-ed after S is T");
        // rules
        auto rule = [&] (const char* w, const char* want) {
            const auto got = phonemesToString (letterToSound (upperKey (w)));
            CHECK (got == want, "rules: %s -> %s (want %s)", w, got.c_str(), want);
        };
        rule ("cat", "K AE T");
        rule ("ship", "SH IH P");
        rule ("bake", "B EY K");
        rule ("thin", "TH IH N");
        rule ("phone", "F OW N");
        rule ("glitch", "G L IH CH");
        rule ("knee", "N IY");
        rule ("blip", "B L IH P");
        pronounce ("zorbulon", u, &s);
        CHECK (s == Source::Rules, "unknown word falls back to rules");
        u["ROBOT"] = parsePhonemes ("R OW B AH T");
        CHECK (phonemesToString (pronounce ("robot", u, &s)) == "R OW B AH T" && s == Source::User, "user dictionary wins");
        bool ok = false;
        parsePhonemes ("HH AH0 L OW1", &ok);
        CHECK (ok, "stress digits accepted");
        parsePhonemes ("HH QQ", &ok);
        CHECK (! ok, "unknown phoneme flagged");
    }

    // ---- syllables
    {
        UserDictionary u;
        auto count = [&] (const char* w) { return (int) syllabify (pronounce (w, u)).size(); };
        CHECK (count ("robot") == 2, "robot 2");
        CHECK (count ("together") == 3, "together 3");
        CHECK (count ("electric") == 3, "electric 3");
        CHECK (count ("computer") == 3, "computer 3");
        CHECK (count ("strength") == 1, "strength 1");
        CHECK (count ("shh") == 1, "shh 1");
        auto syl = syllabify (pronounce ("electric", u));
        CHECK (syl.size() == 3 && syl[2].onset.size() == 2 && syl[2].onset[0] == T && syl[2].onset[1] == R, "e-lec-tric: TR is an onset");
        auto hmm = syllabify (pronounce ("hmm", u));
        CHECK (hmm.size() == 1 && hmm[0].nucleus == M, "hmm sustains M");

        auto l = parseLyric ("hello world\n{R OW . B AA T} +\n808", u);
        CHECK (l->numLines == 3, "3 lines (%d)", l->numLines);
        CHECK (l->syllables.size() == 2 + 1 + 2 + 1 + 3, "syllable count %d", (int) l->syllables.size());
        CHECK (l->syllables[5].melisma, "+ is a melisma");
        CHECK (l->syllables[3].nucleus == OW && l->syllables[4].nucleus == AA, "explicit phonemes with a break");
        CHECK (l->words.back().text == "8" && l->syllables.back().nucleus == EY, "digits are sung (eight)");
        CHECK (l->firstSyllableOfLine (1) == 3 && l->firstSyllableOfLine (2) == 6, "line starts");
        CHECK (l->words[0].charStart == 0 && l->words[0].charEnd == 5, "word positions");
    }

    // ---- vowels have their formants (clean mode, 110 Hz)
    {
        auto vowel = [&] (const char* text) {
            Run r (text, { { Mode, 0 }, { VibDepth, 0 }, { Tone, 1.0f } });
            r.render (0.6, { { 0, on (45) } });
            return r.L;
        };
        const auto iy = vowel ("{IY}"), aa = vowel ("{AA}"), uw = vowel ("{UW}");
        const double iyHi = bandEnergy (iy, 0.3, 0.2, 1900, 2500), iyLo = bandEnergy (iy, 0.3, 0.2, 900, 1300);
        const double aaHi = bandEnergy (aa, 0.3, 0.2, 1900, 2500), aaLo = bandEnergy (aa, 0.3, 0.2, 900, 1300);
        CHECK (iyHi > 3 * iyLo, "IY has F2 near 2200 (%.3g vs %.3g)", iyHi, iyLo);
        CHECK (aaLo > 3 * aaHi, "AA has F2 near 1100 (%.3g vs %.3g)", aaLo, aaHi);
        const double uwF1 = bandEnergy (uw, 0.3, 0.2, 250, 400), uwMid = bandEnergy (uw, 0.3, 0.2, 600, 800);
        CHECK (uwF1 > 3 * uwMid, "UW has a low F1");
        CHECK (std::abs (pitchAt (aa, 0.4) - 110.0) < 2.0, "pitch 110 Hz (%.1f)", pitchAt (aa, 0.4));
        double pk = 0; for (float v : aa) pk = std::max (pk, (double) std::abs (v));
        CHECK (pk > 0.2 && pk < 0.9, "clean level (peak %.2f)", pk);
    }

    // ---- the chip DACs
    {
        for (int m = 1; m <= 2; ++m)
        {
            Run r ("ah", { { Mode, (float) m }, { Tone, 1.0f } });
            r.render (0.5, { { 0, on (57) } });
            std::set<float> levels (r.L.begin(), r.L.end());
            const size_t maxLevels = m == 1 ? 255 : 15;
            CHECK (levels.size() <= maxLevels && levels.size() > maxLevels / 3, "mode %d: %d output levels", m, (int) levels.size());
            double pk = 0; for (float v : r.L) pk = std::max (pk, (double) std::abs (v));
            CHECK (pk > 0.2 && pk <= 1.0, "mode %d level (peak %.2f)", m, pk);
            // the output only changes at the chip's clock (10 kHz or 8 kHz): count value changes
            int changes = 0; for (size_t i = 1; i < r.L.size(); ++i) if (r.L[i] != r.L[i - 1]) ++changes;
            const double rate = m == 1 ? 10000 : 8000;
            CHECK (changes <= rate * 0.5 + 10, "mode %d holds samples at the chip rate (%d changes)", m, changes);
        }
        // stepped pitch: whole-sample periods at 10 kHz
        Run r ("ah", { { Mode, 1 }, { ChipPitch, 1 }, { VibDepth, 0 }, { Tone, 1.0f } });
        r.render (0.5, { { 0, on (81) } });   // A5 880 Hz: period 11.36 -> 11 samples = 909 Hz
        CHECK (std::abs (pitchAt (r.L, 0.3) - 909.1) < 12, "stepped chip pitch (%.1f)", pitchAt (r.L, 0.3));
    }

    // ---- one syllable per note, coda at note-off, chords share a syllable
    {
        Run r ("robot dance", { { Mode, 0 } });
        r.render (0.05);
        CHECK (r.e.nextSyllable.load() == 0, "starts at the first syllable");
        r.render (1.6, { { at (0.0), on (60) }, { at (0.3), off (60) }, { at (0.5), on (62) }, { at (0.8), off (62) }, { at (1.0), on (64) }, { at (1.3), off (64) } });
        CHECK (r.e.nextSyllable.load() == 0, "three notes sang ro-bot-dance and looped (%d)", r.e.nextSyllable.load());
        // after "bot" (note-off at 0.8) the T plays: noise energy after the vowel stops
        const double vowelHf = bandEnergy (r.L, 0.70, 0.06, 3500, 5500), codaHf = bandEnergy (r.L, 0.86, 0.06, 3500, 5500);
        CHECK (codaHf > 3 * vowelHf, "coda T bursts after note-off (%.3g vs %.3g)", codaHf, vowelHf);

        Run p ("one two three", { { Voices, 1 } });
        p.render (0.4, { { at (0.0), on (60) }, { at (0.005), on (64) }, { at (0.01), on (67) } });
        CHECK (p.e.nextSyllable.load() == 1, "a chord takes one syllable (%d)", p.e.nextSyllable.load());
        int active = 0; for (int i = 0; i < Engine::kMaxVoices; ++i) active += p.e.voice (i).isActive() ? 1 : 0;
        CHECK (active == 3, "poly: three voices (%d)", active);
    }

    // ---- keyswitches, loop off, melisma
    {
        Run r ("one two three\nfour five", { { LoopLyrics, 0 } });
        r.render (0.2, { { at (0.0), on (60) }, { at (0.05), off (60) }, { at (0.1), on (60) }, { at (0.15), off (60) } });
        CHECK (r.e.nextSyllable.load() == 2, "two notes advance two");
        r.render (0.1, { { at (0.0), on (Engine::kKeyNextLine) } });
        CHECK (r.e.nextSyllable.load() == 3, "next-line key jumps to four (%d)", r.e.nextSyllable.load());
        r.render (0.1, { { at (0.0), on (Engine::kKeyRestart) } });
        CHECK (r.e.nextSyllable.load() == 0, "restart key");
        for (int k = 0; k < 7; ++k) r.render (0.1, { { at (0.0), on (60) }, { at (0.05), off (60) } });
        CHECK (r.e.singing.load() == -1 || r.e.nextSyllable.load() >= 4, "loop off holds at the end");

        Run m ("go + +");
        m.render (0.6, { { at (0.0), on (60) }, { at (0.2), on (62) }, { at (0.25), off (60) }, { at (0.4), on (64) }, { at (0.45), off (62) } });
        CHECK (m.e.lastOnsetMs() == 0, "melisma adds no consonants");
        CHECK (allFinite (m.L), "melisma finite");

        Run t ("a b c");
        Transport tp; tp.hasInfo = true; tp.playing = false;
        t.render (0.1, { { at (0.0), on (60) }, { at (0.05), off (60) } }, tp);
        tp.playing = true;
        t.render (0.05, {}, tp);
        CHECK (t.e.nextSyllable.load() == 0, "host play restarts the lyric");
    }

    // ---- legato glide and pitch bend
    {
        Run r ("ah ah", { { Mode, 0 }, { Glide, 200 }, { VibDepth, 0 } });
        r.render (1.0, { { at (0.0), on (57) }, { at (0.4), on (69) }, { at (0.45), off (57) } });
        const double p1 = pitchAt (r.L, 0.3), mid = pitchAt (r.L, 0.43, 0.02), p2 = pitchAt (r.L, 0.9);
        CHECK (std::abs (p1 - 220) < 4 && std::abs (p2 - 440) < 8, "glide ends on pitch (%.1f, %.1f)", p1, p2);
        CHECK (mid > 235 && mid < 420, "glide passes through the middle (%.1f)", mid);

        Run b ("ah", { { Mode, 0 }, { VibDepth, 0 }, { BendRange, 12 } });
        b.render (0.6, { { at (0.0), on (57) }, { at (0.3), { 0, 0xE0, 0x7F, 0x7F } } });
        CHECK (std::abs (pitchAt (b.L, 0.5) - 440) < 10, "bend up an octave (%.1f)", pitchAt (b.L, 0.5));
    }

    // ---- consonants fit the notes
    {
        Run fast ("strength strength strength strength strength strength strength strength", { { Mode, 0 } });
        std::vector<std::pair<long, MidiEvent>> ev;
        for (int k = 0; k < 8; ++k) { ev.push_back ({ at (k * 0.12), on (60) }); ev.push_back ({ at (k * 0.12 + 0.1), off (60) }); }
        fast.render (1.2, ev);
        Run slow ("strength strength strength strength", { { Mode, 0 } });
        ev.clear();
        for (int k = 0; k < 4; ++k) { ev.push_back ({ at (k * 0.9), on (60) }); ev.push_back ({ at (k * 0.9 + 0.8), off (60) }); }
        slow.render (3.8, ev);
        CHECK (fast.e.lastOnsetMs() < 0.7 * slow.e.lastOnsetMs(), "fast notes squeeze the onset (%.0f vs %.0f ms)", fast.e.lastOnsetMs(), slow.e.lastOnsetMs());
        CHECK (fast.e.noteLengthMs() < 150 && slow.e.noteLengthMs() > 600, "note length tracked (%.0f, %.0f)", fast.e.noteLengthMs(), slow.e.noteLengthMs());
        Run fixed ("strength strength strength strength strength strength strength strength", { { Mode, 0 }, { FitNotes, 0 } });
        ev.clear();
        for (int k = 0; k < 8; ++k) { ev.push_back ({ at (k * 0.12), on (60) }); ev.push_back ({ at (k * 0.12 + 0.1), off (60) }); }
        fixed.render (1.2, ev);
        CHECK (fixed.e.lastOnsetMs() > 1.3 * fast.e.lastOnsetMs(), "Fit to Notes off keeps full consonants");
    }

    // ---- every preset in every mode stays finite and makes sound; sustain pedal; all notes off
    {
        for (const auto& p : factoryPresets())
        {
            Run r ("this is your computer speaking + shh hmm", {});
            const auto v = presetValues (p);
            for (int i = 0; i < NumParams; ++i) r.e.setParam (i, v[(size_t) i]);
            std::vector<std::pair<long, MidiEvent>> ev;
            for (int k = 0; k < 10; ++k) { ev.push_back ({ at (k * 0.25), on (48 + (k * 5) % 24, 30 + k * 9) }); ev.push_back ({ at (k * 0.25 + 0.22), off (48 + (k * 5) % 24) }); }
            ev.push_back ({ at (1.0), { 0, 0xE0, 0, 0x30 } });
            r.render (3.0, ev);
            double pk = 0; for (float x : r.L) pk = std::max (pk, (double) std::abs (x));
            CHECK (allFinite (r.L) && pk > 0.02 && pk < 1.5, "preset %s (peak %.2f)", p.name, pk);
            CHECK (rms (r.L, 2.8, 3.0) < 1e-3, "preset %s goes quiet", p.name);
        }
        Run s ("ah ah");
        s.render (1.0, { { at (0.0), { 0, 0xB0, 64, 127 } }, { at (0.0), on (60) }, { at (0.1), off (60) } });
        CHECK (rms (s.L, 0.8, 1.0) > 0.01, "sustain pedal holds the note");
        s.render (0.6, { { at (0.0), { 0, 0xB0, 64, 0 } } });
        CHECK (rms (s.L, 1.4, 1.6) < 1e-3, "pedal up releases");
    }

    // ---- CPU: six voices, clean and 8-bit
    {
        for (int m = 0; m < 2; ++m)
        {
            Run r ("la la la la la la", { { Voices, 1 }, { Mode, (float) m } });
            std::vector<std::pair<long, MidiEvent>> ev;
            for (int k = 0; k < 6; ++k) ev.push_back ({ k * 10, on (48 + k * 4) });
            const auto t0 = std::chrono::steady_clock::now();
            r.render (10.0, ev);
            const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            std::printf ("cpu: mode %d, 6 voices, 10 s of audio in %.3f s (%.1f%% of real time)\n", m, secs, secs * 10.0);
            CHECK (secs < 2.0, "CPU headroom (%.2f s for 10 s)", secs);
        }
    }

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
