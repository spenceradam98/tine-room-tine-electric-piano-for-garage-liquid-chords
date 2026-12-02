// Tine Room engine: plain C++, no JUCE. 32 tine voices with sustain pedal, then the
// stereo tremolo (auto-pan or mono), a small amp drive, the tone (high cut) and width.
// Controls update every 32 samples on a free-running counter, so the output doesn't depend
// on the host's block size.
#pragma once

#include "Voice.h"

#include <array>
#include <atomic>
#include <cstdint>

namespace tr
{
struct MidiEvent
{
    enum Type { NoteOn, NoteOff, Bend, ModWheel, Sustain, AllOff };
    int offset = 0;        // sample position inside the block
    Type type = NoteOn;
    int note = 0;
    float value = 0;       // velocity 0..1, bend -1..1, mod 0..1, sustain 0/1
};

constexpr int kMaxVoices = 32;
constexpr int kControlRate = 32;
constexpr int kScopeSize = 2048;

class Engine
{
public:
    Engine();
    void prepare (double sampleRate, int maxBlock);
    void reset();
    void setParam (int index, float value) { if (index >= 0 && index < NumParams) values[(size_t) index] = value; }
    float param (int index) const { return values[(size_t) index]; }

    // Renders n samples into outL / outR (outR may be null for mono). Events sorted by offset.
    void process (float* outL, float* outR, int n, const MidiEvent* events, int numEvents);

    // ---- read by the UI (any thread)
    int activeVoices() const { return uiVoices.load(); }
    float tremoloPhase() const { return uiTrem.load(); }      // 0..1
    float lastVelocity() const { return uiVel.load(); }
    bool sustainDown() const { return sustain; }
    void copyScope (float* dest, int count) const;            // newest `count` samples

    // ---- used by tests
    double voicePitch (int note) const;                       // -1 if no voice holds it

private:
    void handle (const MidiEvent&);
    void control();
    VoiceSettings settings() const;
    TineVoice& allocate();

    double fs = 48000.0;
    std::array<float, NumParams> values {};
    std::array<TineVoice, kMaxVoices> voices;
    uint64_t orderCounter = 0;
    uint32_t seedCounter = 1;
    bool sustain = false;
    float bendTarget = 0, bendSm = 0, mod = 0;
    int ctrlCountdown = 0;

    // post chain
    double tremPhase = 0, tremInc = 0;
    float depthSm = 0.3f, driveSm = 0.2f, sideSm = 1, outSm = 1, toneSm = 7000;
    float depthT = 0.3f, driveT = 0.2f, sideT = 1, outT = 1;
    float ctlK = 0;   // per-control-tick smoothing
    Biquad toneL, toneR;
    OnePole dcL, dcR;

    std::array<float, kScopeSize> scope {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<int> uiVoices { 0 };
    std::atomic<float> uiTrem { 0 }, uiVel { 0 };
};
} // namespace tr
