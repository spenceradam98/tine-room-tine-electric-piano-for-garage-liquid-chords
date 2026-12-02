// Small scalar DSP building blocks (no SIMD intrinsics, no -march flags).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace tr
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
inline double noteHz (double note) { return 440.0 * std::pow (2.0, (note - 69.0) / 12.0); }

// Per-sample multiplier for an exponential segment that falls ~40 dB in `ms`.
inline float expCoef (double fs, double ms) { return (float) std::exp (-4.6 / std::max (1.0, ms * 0.001 * fs)); }

inline float fastTanh (float x)
{
    x = std::clamp (x, -4.5f, 4.5f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// The electromagnetic pickup: output follows the flux through the coil as the tine moves past
// it. `offset` is how far the tine sits off the pickup's centre line. Centred (0), the curve is
// symmetric: small swings are clean and big swings fold into odd harmonics (bell). Off-centre,
// the curve is lopsided, which adds even harmonics and the growl (bark).
// Normalised so its small-signal gain is 1 at every offset.
struct PickupCoil
{
    float offset = 0, zero = 0, invGain = 1;
    void set (float off)
    {
        offset = off;
        zero = off / std::sqrt (off * off + 1.0f);
        invGain = std::pow (off * off + 1.0f, 1.5f);
    }
    float process (float u) const
    {
        const float a = u + offset;
        return (a / std::sqrt (a * a + 1.0f) - zero) * invGain;
    }
};
inline float pickupCurve (float u, float offset) { PickupCoil p; p.set (offset); return p.process (u); }

struct OnePole
{
    float a = 0, z = 0;
    void setHz (double fs, double hz) { a = (float) std::exp (-kTwoPi * hz / fs); }
    void reset() { z = 0; }
    float lp (float x) { z = x + a * (z - x); return z; }
    float hp (float x) { return x - lp (x); }
};

// RBJ biquad, transposed direct form II.
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void lowPass (double fs, double hz, double q)
    {
        hz = std::clamp (hz, 20.0, fs * 0.45);
        const double w = kTwoPi * hz / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q), a0 = 1.0 + al;
        b0 = (float) ((1.0 - c) * 0.5 / a0); b1 = (float) ((1.0 - c) / a0); b2 = b0;
        a1 = (float) (-2.0 * c / a0); a2 = (float) ((1.0 - al) / a0);
    }
    void bandPass (double fs, double hz, double q)
    {
        hz = std::clamp (hz, 20.0, fs * 0.45);
        const double w = kTwoPi * hz / fs, al = std::sin (w) / (2.0 * q), a0 = 1.0 + al;
        b0 = (float) (al / a0); b1 = 0; b2 = -b0;
        a1 = (float) (-2.0 * std::cos (w) / a0); a2 = (float) ((1.0 - al) / a0);
    }
    void reset() { z1 = z2 = 0; }
    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

// Sine by complex rotation: one multiply-add pair per sample, no sin() calls.
struct Phasor
{
    float re = 1, im = 0, cr = 1, ci = 0;
    void setHz (double fs, double hz)
    {
        const double w = kTwoPi * hz / fs;
        cr = (float) std::cos (w); ci = (float) std::sin (w);
        const float m = 1.0f / std::sqrt (re * re + im * im);   // keep it on the unit circle
        re *= m; im *= m;
    }
    void start (double phase) { re = (float) std::cos (phase); im = (float) std::sin (phase); }
    float next()
    {
        const float r = re * cr - im * ci;
        im = re * ci + im * cr;
        re = r;
        return im;
    }
};

// Small deterministic RNG.
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) ((double) s * (2.0 / 4294967296.0) - 1.0); }
};
} // namespace tr
