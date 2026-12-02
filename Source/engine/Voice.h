// One tine voice: a hammer strikes a tine (a stiff cantilever, so its overtones are
// inharmonic: 1, 6.27 and 17.55 times the fundamental) that is coupled to a tonebar, which
// keeps the fundamental ringing long. The tine moves in front of an electromagnetic pickup
// whose curve gives the bell (centred) or the bark (off-centre, driven hard).
#pragma once

#include "Dsp.h"
#include "Params.h"

#include <cstdint>

namespace tr
{
struct VoiceSettings
{
    float hardness = 0.35f, pickup = 0.4f, bark = 0.5f, decayS = 5, releaseMs = 280;
    float stretch = 2, width = 0.6f, bend = 0;   // bend in semitones
};

constexpr double kMode2 = 6.267;    // clamped-free beam, second mode
constexpr double kMode3 = 17.55;    // third mode

class TineVoice
{
public:
    bool active = false, keyDown = false, sustained = false, releasing = false;
    int note = -1;
    uint64_t order = 0;
    float gl = 1, gr = 1;   // keyboard pan

    double pitch() const { return note + vs.stretch * (note - 60) / 1200.0 + vs.bend; }   // in semitones

    void start (int key, float velocity, const VoiceSettings& s, double sampleRate, uint64_t ord, uint32_t seed)
    {
        fs = sampleRate; note = key; vel = std::clamp (velocity, 0.0f, 1.0f); order = ord; vs = s;
        active = true; keyDown = true; sustained = false; releasing = false;
        rng.s = 0x9E3779B9u ^ (seed * 2654435761u);
        if (rng.s == 0) rng.s = 1;

        const float h = vs.hardness;
        amp = 0.12f + 0.88f * std::pow (vel, 1.4f);
        a1 = amp;
        a2 = amp * (0.06f + 0.4f * h) * (0.35f + 0.9f * (1.0f - vs.pickup)) * (0.15f + 0.85f * vel * vel);
        a3 = amp * 0.25f * h * h * vel;
        nAmp = amp * (0.05f + 0.25f * h) * vel;

        // the hammer's felt makes the attack soft; harder felt or harder playing is quicker
        const double attMs = 0.4 + 6.0 * (1.0 - h) * (1.0 - 0.6 * vel);
        attK = 1.0f - expCoef (fs, attMs);
        att = 0;
        nK = expCoef (fs, 6.0 + 10.0 * (1.0 - h));
        damp = 1; dampK = 1;
        lastPickup = -1;

        p1.start (0); p2.start (0.3); p3.start (1.1);
        update (s);
        const double f = noteHz (pitch());
        noise.bandPass (fs, std::min (2500.0, 4.0 * f) + 600.0 * h, 1.2);
        noise.reset();
    }

    // Called at control rate: live parameter changes and pitch bend.
    void update (const VoiceSettings& s)
    {
        vs = s;
        const double f = noteHz (pitch());
        const double nyq = fs * 0.45;
        p1.setHz (fs, f);
        p2.setHz (fs, std::min (f * kMode2, nyq));
        p3.setHz (fs, std::min (f * kMode3, nyq));
        on2 = f * kMode2 < nyq ? 1.0f : 0.0f;
        on3 = f * kMode3 < nyq ? 1.0f : 0.0f;

        // decay is per key: low notes ring longer, as on the real thing
        const double t1 = std::clamp ((double) vs.decayS * std::pow (2.0, -(note - 48) / 20.0), 0.25, 40.0);
        const double t2 = std::min (t1, (0.25 + 0.6 * (1.0 - vs.hardness)) * std::pow (2.0, -(note - 60) / 24.0));
        k1 = (float) std::exp (-6.9 / (t1 * fs));
        k2 = (float) std::exp (-6.9 / (std::max (0.03, t2) * fs));
        k3 = (float) std::exp (-6.9 / (0.06 * fs));

        drive = 0.35f + 3.0f * vs.bark * std::pow (vel, 1.5f);
        if (vs.pickup != lastPickup) { lastPickup = vs.pickup; pick.set (vs.pickup * 1.1f); }
        invDrive = 0.25f / drive;
        if (releasing && ! fastStop) dampK = expCoef (fs, vs.releaseMs);

        const float pan = std::clamp ((note - 60) / 30.0f, -1.0f, 1.0f) * vs.width * 0.7f;
        const float a = (pan + 1.0f) * (float) kPi * 0.25f;
        gl = std::cos (a) * 1.41421356f; gr = std::sin (a) * 1.41421356f;
    }

    void release() { releasing = true; keyDown = false; sustained = false; fastStop = false; dampK = expCoef (fs, vs.releaseMs); }
    void stopFast() { releasing = true; keyDown = false; sustained = false; fastStop = true; dampK = expCoef (fs, 40.0); }

    float render()
    {
        float x = a1 * p1.next() + on2 * a2 * p2.next();
        if (a3 > 1.0e-7f) { x += on3 * a3 * p3.next(); a3 *= k3; }
        if (nAmp > 1.0e-7f) { x += nAmp * noise.process (rng.bi()); nAmp *= nK; }
        a1 *= k1; a2 *= k2;
        att += (1.0f - att) * attK;
        x *= att * damp;
        if (releasing)
        {
            damp *= dampK;
            a2 *= dampK; a3 *= dampK;   // the damper kills the high modes first
            if (damp < 1.0e-3f) active = false;
        }
        if (att > 0.9f && (a1 + a2 + a3 + nAmp) * damp < 2.0e-5f) active = false;
        return pick.process (x * drive) * invDrive;
    }

    float level() const { return (a1 + a2) * damp; }

private:
    double fs = 48000;
    VoiceSettings vs;
    float vel = 0, amp = 0;
    Phasor p1, p2, p3;
    float a1 = 0, a2 = 0, a3 = 0, k1 = 1, k2 = 1, k3 = 1, on2 = 1, on3 = 1;
    float nAmp = 0, nK = 0;
    float att = 0, attK = 1, damp = 1, dampK = 1;
    float drive = 1, invDrive = 0.25f, lastPickup = -1;
    PickupCoil pick;
    bool fastStop = false;
    Biquad noise;
    Rng rng;
};
} // namespace tr
