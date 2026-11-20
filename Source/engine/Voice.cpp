#include "Voice.h"

namespace sc
{
namespace
{
// The chip modes' excitation: a short damped pulse at the start of every pitch period.
const float kPulse[] = { 0.0f, 1.0f, 0.8f, -0.2f, -0.85f, -0.65f, 0.05f, 0.35f, 0.25f, 0.0f, -0.12f, -0.08f };
constexpr int kPulseLen = (int) (sizeof (kPulse) / sizeof (kPulse[0]));

float quantLog (float f, float stepsPerOctave)
{
    if (f <= 0) return f;
    return 100.0f * std::exp2 (std::round (std::log2 (f / 100.0f) * stepsPerOctave) / stepsPerOctave);
}
float quantLevel (float a, float levels) { return std::round (std::clamp (a, 0.0f, 1.0f) * levels) / levels; }

Target lerp (const Target& a, const Target& b, float x)
{
    Target t;
    for (int i = 0; i < 3; ++i) { t.f[i] = a.f[i] + (b.f[i] - a.f[i]) * x; t.b[i] = a.b[i] + (b.b[i] - a.b[i]) * x; }
    t.av = a.av + (b.av - a.av) * x; t.ah = a.ah + (b.ah - a.ah) * x; t.af = a.af + (b.af - a.af) * x;
    t.ff = a.ff + (b.ff - a.ff) * x; t.fb = a.fb + (b.fb - a.fb) * x;
    return t;
}

void approach (Target& c, const Target& t, float kf, float ka)
{
    for (int i = 0; i < 3; ++i) { c.f[i] += (t.f[i] - c.f[i]) * kf; c.b[i] += (t.b[i] - c.b[i]) * kf; }
    c.ff += (t.ff - c.ff) * kf; c.fb += (t.fb - c.fb) * kf;
    c.av += (t.av - c.av) * ka; c.ah += (t.ah - c.ah) * ka; c.af += (t.af - c.af) * ka;
}

Target withFormants (Target t, const Target& from)
{
    for (int i = 0; i < 3; ++i) { t.f[i] = from.f[i]; t.b[i] = from.b[i]; }
    return t;
}
} // namespace

void Voice::setRate (float rate, int m)
{
    if (rate == sr && m == mode) return;
    const bool modeChanged = m != mode;
    sr = rate;
    mode = m;
    kRate = std::max (1, (int) std::lround (sr / 6000.0f));
    frameLen = std::max (1, (int) std::lround (sr * (mode == 2 ? 0.0125f : 0.010f)));
    r4.set (3500, 250, sr);
    if (modeChanged)
    {
        r1.reset(); r2.reset(); r3.reset(); r4.reset(); fric.reset(); tilt.reset();
        framePos = 0;
        framePrev = frameNext = cur;
    }
}

void Voice::push (const Target& t, float ms, float tauF, float tauA)
{
    if (numSegs >= kMaxSegs) return;
    segs[(size_t) numSegs++] = { t, ms < 0 ? -1 : std::max (1, (int) (ms * 0.001f * sr)), tauF, tauA };
}

void Voice::appendPh (Ph p, const Target* next, float scale, bool isCoda)
{
    const auto& in = phInfo (p);
    const float d = in.dur * scale;
    switch (in.type)
    {
        case PhType::Vowel:
        case PhType::Diphthong:
            push (in.t, std::max (40.0f, 120.0f * scale), 25, 15);   // a vowel inside an onset or coda (rare)
            break;
        case PhType::Liquid: case PhType::Glide:
            push (in.t, d, 18, 12);
            break;
        case PhType::Nasal:
            push (in.t, d, 10, 8);
            break;
        case PhType::Fricative: case PhType::VoicedFricative:
            push (in.t, d, 15, 6);
            break;
        case PhType::Aspirate:
        {
            Target t = next ? withFormants (in.t, *next) : in.t;
            t.av = 0; t.ah = 0.75f; t.af = 0;
            push (t, d, 5, 8);
            break;
        }
        case PhType::Stop: case PhType::VoicedStop: case PhType::Affricate:
        {
            const bool voiced = in.type == PhType::VoicedStop || p == JH;
            Target closure = in.t;
            closure.f[1] = in.locusF2;
            closure.af = 0; closure.ah = 0;
            closure.av = voiced ? 0.12f : 0.0f;
            push (closure, std::max (12.0f, (in.type == PhType::Affricate ? 50.0f : in.dur) * scale), 10, 3);
            Target burst = withFormants (in.t2, closure);
            burst.av = voiced ? 0.2f : 0.0f;
            push (burst, std::max (6.0f, 12.0f * std::sqrt (scale)), 4, 0.8f);
            if (in.type == PhType::Affricate)
            {
                Target f = in.t;
                push (f, d, 10, 4);
            }
            else if (! voiced)
            {
                Target asp = next ? withFormants (in.t, *next) : closure;
                asp.av = 0; asp.af = 0; asp.ah = isCoda ? 0.25f : 0.5f;
                push (asp, (isCoda ? 20.0f : 35.0f) * scale, 12, 3);
            }
            break;
        }
    }
}

void Voice::appendNucleus (Ph p)
{
    const auto& in = phInfo (p);
    const bool vowel = isVowel (p);
    Target t = in.t;
    if (! vowel && t.av < 0.6f && t.af < 0.1f) t.av = 0.6f;   // a sung nasal or liquid gets some body
    push (t, -1, vowel ? 30.0f : 15.0f, vowel ? 15.0f : 8.0f);
}

void Voice::appendOffglide (float scale)
{
    const auto& in = phInfo (nucleus);
    if (in.type == PhType::Diphthong) push (in.t2, std::max (35.0f, 90.0f * scale), 30, 20);
}

void Voice::appendEnd (float releaseMs)
{
    Target t = numSegs > 0 ? segs[(size_t) numSegs - 1].t : cur;
    t.av = t.ah = t.af = 0;
    push (t, releaseMs * 1.5f + 5.0f, 30, std::max (1.0f, releaseMs * 0.25f));
}

void Voice::beginSegs()
{
    segIndex = 0;
    segPos = 0;
}

void Voice::start (int note, float g, const Syllable& syl, bool nucleusOnly, float compress, bool glide, const VoiceSettings& s)
{
    const bool wasSilent = ! active;
    numSegs = 0;
    const float scale = s.consonantScale * compress;
    const Target& nucT = phInfo (syl.nucleus).t;
    float onsetMs = 0;
    if (! nucleusOnly)
    {
        const int before = numSegs;
        for (size_t i = 0; i < syl.onset.size(); ++i)
        {
            // aspiration and the stop releases look ahead to the next vowel's formants
            appendPh (syl.onset[i], &nucT, scale, false);
        }
        for (int i = before; i < numSegs; ++i) onsetMs += (float) segs[(size_t) i].len * 1000.0f / sr;
    }
    lastOnsetMs = onsetMs;
    appendNucleus (syl.nucleus);
    beginSegs();

    nucleus = syl.nucleus;
    numCoda = 0;
    for (auto p : syl.coda) if (numCoda < kMaxCoda) coda[(size_t) numCoda++] = p;

    noteNumber = note;
    targetNote = (float) note;
    if (wasSilent || ! glide) curNote = (float) note;
    glideMs = s.glideMs;
    gain = g;
    held = true;
    active = true;
    sustained = false;
    sinceStart = 0;
    age = 0;
    envTarget = 1.0f;
    if (wasSilent)
    {
        env = 0;
        cur = segs[0].t;           // start from the first state's shape, silent
        cur.av = cur.ah = cur.af = 0;
        eff = framePrev = frameNext = cur;
        vibPhase = 0;
        phase = 0.999f;            // first pitch period starts at once
        pulsePos = kPulseLen;
        r1.reset(); r2.reset(); r3.reset(); r4.reset(); fric.reset(); tilt.reset();
    }
}

void Voice::legato (int note, const Syllable* next, float compress, const VoiceSettings& s)
{
    targetNote = (float) note;
    noteNumber = note;
    glideMs = s.glideMs;
    held = true;
    sustained = false;
    if (next == nullptr || next->melisma) { lastOnsetMs = 0; return; }   // melisma: the vowel carries on
    const float scale = s.consonantScale * compress;
    numSegs = 0;
    appendOffglide (scale);
    for (int i = 0; i < numCoda; ++i) appendPh (coda[(size_t) i], nullptr, scale, true);
    const Target& nucT = phInfo (next->nucleus).t;
    float onsetMs = 0;
    const int before = numSegs;
    for (auto p : next->onset) appendPh (p, &nucT, scale, false);
    for (int i = before; i < numSegs; ++i) onsetMs += (float) segs[(size_t) i].len * 1000.0f / sr;
    lastOnsetMs = onsetMs;
    appendNucleus (next->nucleus);
    beginSegs();
    nucleus = next->nucleus;
    numCoda = 0;
    for (auto p : next->coda) if (numCoda < kMaxCoda) coda[(size_t) numCoda++] = p;
}

void Voice::release (float compress, const VoiceSettings& s)
{
    if (! active || ! held) return;
    held = false;
    const float scale = s.consonantScale * compress;
    numSegs = 0;
    appendOffglide (scale);
    for (int i = 0; i < numCoda; ++i) appendPh (coda[(size_t) i], nullptr, scale, true);
    appendEnd (s.releaseMs);
    beginSegs();
}

void Voice::kill()
{
    if (! active) return;
    held = false;
    numSegs = 0;
    appendEnd (4.0f);
    beginSegs();
}

void Voice::control (const VoiceSettings& s)
{
    const float kms = 1000.0f * (float) kRate / sr;   // ms per control tick

    // advance through the states
    if (segIndex < numSegs)
    {
        const auto& sg = segs[(size_t) segIndex];
        if (sg.len >= 0 && segPos >= sg.len)
        {
            if (segIndex + 1 < numSegs) { ++segIndex; segPos = 0; }
            else if (! held) { active = false; return; }
        }
    }
    const auto& sg = segs[(size_t) std::min (segIndex, std::max (0, numSegs - 1))];
    Target target = sg.t;
    const float kf = 1.0f - std::exp (-kms / std::max (0.5f, sg.tauF));
    const float ka = 1.0f - std::exp (-kms / std::max (0.3f, sg.tauA));
    approach (cur, target, kf, ka);

    // attack envelope (only from silence; consonants shape everything else)
    env += (envTarget - env) * (1.0f - std::exp (-kms / std::max (0.3f, s.attackMs * 0.35f)));

    // pitch: exponential glide, bend, vibrato fading in after the delay
    const float gk = glideMs <= 1.0f ? 1.0f : 1.0f - std::exp (-kms / (glideMs * 0.33f));
    curNote += (targetNote - curNote) * gk;
    vibPhase += s.vibRate * kms * 0.001f;
    if (vibPhase >= 1.0f) vibPhase -= 1.0f;
    const float sinceMs = (float) sinceStart * 1000.0f / sr;
    const float vibFade = std::clamp ((sinceMs - s.vibDelayMs) / 250.0f, 0.0f, 1.0f);
    const float vib = (s.vibDepth * vibFade + s.mod * 0.5f) * std::sin (2.0f * kPi * vibPhase);
    const float f0 = noteToHz (curNote + s.bend + vib);
    period = std::max (2.0f, sr / f0);
    if (mode != 0 && s.steppedPitch) period = std::round (period);

    // chip modes: latch frames
    if (mode == 0) eff = cur;
    else
    {
        frameMaxAv = std::max (frameMaxAv, cur.av);
        frameMaxAh = std::max (frameMaxAh, cur.ah);
        frameMaxAf = std::max (frameMaxAf, cur.af);
        framePos += kRate;
        if (framePos >= frameLen)
        {
            framePos -= frameLen;
            framePrev = frameNext;
            Target q = cur;
            const float steps = mode == 1 ? 24.0f : 6.0f, levels = mode == 1 ? 32.0f : 8.0f;
            for (int i = 0; i < 3; ++i) q.f[i] = quantLog (q.f[i], steps);
            q.ff = quantLog (q.ff, steps);
            // short bursts must survive the frame: amplitudes take the frame's peak
            q.av = quantLevel (std::max (cur.av, frameMaxAv * 0.8f), levels);
            q.ah = quantLevel (std::max (cur.ah, frameMaxAh * 0.8f), levels);
            q.af = quantLevel (std::max (cur.af, frameMaxAf * 0.9f), levels);
            frameNext = q;
            frameMaxAv = frameMaxAh = frameMaxAf = 0;
        }
        eff = mode == 1 ? lerp (framePrev, frameNext, (float) framePos / (float) frameLen) : frameNext;
    }

    const float fr = s.formantRatio;
    r1.set (eff.f[0] * fr, eff.b[0], sr);
    r2.set (eff.f[1] * fr, eff.b[1], sr);
    r3.set (eff.f[2] * fr, eff.b[2], sr);
    fric.setBandPass (eff.ff * fr, eff.fb, sr);
    tilt.set (mode == 0 ? 1200.0f + 7000.0f * s.buzz * s.buzz : 2500.0f + 3000.0f * s.buzz, sr);
}

float Voice::tick (const VoiceSettings& s)
{
    if (! active) return 0.0f;
    if (kCount <= 0)
    {
        kCount = kRate;
        control (s);
        if (! active) return 0.0f;
    }
    --kCount;
    ++segPos;
    ++sinceStart;
    ++age;

    // glottal source
    const float dt = 1.0f / period;
    phase += dt;
    if (phase >= 1.0f) { phase -= 1.0f; pulsePos = 0; }
    float src;
    if (mode == 0)
    {
        const float oq = 0.72f - 0.32f * s.buzz;
        if (phase < oq) { const float x = phase / oq; src = 2.0f * x - 3.0f * x * x; }
        else src = 0.0f;
        float t = phase - oq; if (t < 0) t += 1.0f;
        src += 0.5f * polyBlep (t, dt);
        src *= 1.6f;
    }
    else
    {
        src = pulsePos < kPulseLen ? kPulse[pulsePos] : 0.0f;
        ++pulsePos;
        src += s.buzz * 0.35f * (phase < 0.5f ? 1.0f : -1.0f);
        src *= 1.4f;
    }
    src = tilt.process (src);

    const float n = mode == 0 ? noise.white() : noise.chip();
    const float voicedMod = phase < 0.5f ? 1.0f : 0.4f;   // frication in voiced fricatives pulses with the glottis
    const float av = eff.av * env;
    const float ah = (eff.ah + s.breath * 0.3f * eff.av) * env;
    const float af = eff.af * env * (eff.av > 0.2f ? voicedMod : 1.0f);

    float x = src * av * 0.25f + n * ah * 0.08f;
    x = r1.process (x);
    x = r2.process (x);
    x = r3.process (x);
    if (mode == 0) x = r4.process (x);
    const float y = x + fric.process (n * af) * 0.35f;
    if (! std::isfinite (y)) { r1.reset(); r2.reset(); r3.reset(); r4.reset(); fric.reset(); return 0.0f; }
    return y * gain;
}
} // namespace sc
