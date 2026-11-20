// Small DSP building blocks. Plain C++, no allocation.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sc
{
constexpr float kPi = 3.14159265358979f;

inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
inline float noteToHz (float note) { return 440.0f * std::exp2 ((note - 69.0f) / 12.0f); }

// Klatt's digital resonator: unity gain at DC, a peak at f with bandwidth bw.
struct Resonator
{
    float a = 1, b = 0, c = 0, y1 = 0, y2 = 0;
    void set (float f, float bw, float rate)
    {
        f = std::clamp (f, 20.0f, 0.46f * rate);
        bw = std::max (bw, 10.0f);
        const float T = 1.0f / rate;
        c = -std::exp (-2.0f * kPi * bw * T);
        b = 2.0f * std::exp (-kPi * bw * T) * std::cos (2.0f * kPi * f * T);
        a = 1.0f - b - c;
    }
    float process (float x) { const float y = a * x + b * y1 + c * y2; y2 = y1; y1 = y; return y; }
    void reset() { y1 = y2 = 0; }
};

// RBJ biquad.
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void setBandPass (float f, float bw, float rate)   // 0 dB at the peak
    {
        f = std::clamp (f, 40.0f, 0.45f * rate);
        const float q = std::clamp (f / std::max (bw, 10.0f), 0.3f, 20.0f);
        const float w = 2.0f * kPi * f / rate, alpha = std::sin (w) / (2.0f * q), a0 = 1.0f + alpha;
        b0 = alpha / a0; b1 = 0; b2 = -alpha / a0; a1 = -2.0f * std::cos (w) / a0; a2 = (1.0f - alpha) / a0;
    }
    void setLowPass (float f, float q, float rate)
    {
        f = std::clamp (f, 20.0f, 0.49f * rate);
        const float w = 2.0f * kPi * f / rate, alpha = std::sin (w) / (2.0f * q), cw = std::cos (w), a0 = 1.0f + alpha;
        b0 = (1.0f - cw) * 0.5f / a0; b1 = (1.0f - cw) / a0; b2 = b0; a1 = -2.0f * cw / a0; a2 = (1.0f - alpha) / a0;
    }
    float process (float x)   // transposed direct form II
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
};

struct OnePoleLP
{
    float a = 1, y = 0;
    void set (float f, float rate) { a = 1.0f - std::exp (-2.0f * kPi * std::min (f, 0.49f * rate) / rate); }
    float process (float x) { y += a * (x - y); return y; }
    void reset() { y = 0; }
};

// White noise: a 15-bit LFSR in chip modes (the hiss of the old chips), xorshift otherwise.
struct Noise
{
    uint32_t x = 0x9E3779B9u;
    uint16_t lfsr = 0x4001;
    float white()
    {
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        return (float) (int32_t) x * (1.0f / 2147483648.0f);
    }
    float chip()
    {
        const uint16_t bit = (uint16_t) ((lfsr ^ (lfsr >> 1)) & 1u);
        lfsr = (uint16_t) ((lfsr >> 1) | (bit << 14));
        return (lfsr & 1u) ? 0.7f : -0.7f;
    }
    void seed (uint32_t s) { x = s ? s : 0x9E3779B9u; lfsr = (uint16_t) (0x4001 ^ (s & 0x3FFF)); if (! lfsr) lfsr = 1; }
};

inline float polyBlep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
} // namespace sc
