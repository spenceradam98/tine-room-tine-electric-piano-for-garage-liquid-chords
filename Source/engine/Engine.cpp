#include "Engine.h"

#include <cstring>

namespace tr
{
int paramIndex (const char* id)
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i)
        if (std::strcmp (d[i].id, id) == 0) return i;
    return -1;
}

Engine::Engine()
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) values[(size_t) i] = d[i].def;
}

void Engine::prepare (double sampleRate, int)
{
    fs = sampleRate > 0 ? sampleRate : 48000.0;
    ctlK = expCoef (fs / kControlRate, 30.0);
    dcL.setHz (fs, 15.0); dcR.setHz (fs, 15.0);
    reset();
}

void Engine::reset()
{
    for (auto& v : voices) v.active = false;
    sustain = false;
    bendTarget = bendSm = mod = 0;
    ctrlCountdown = 0;
    tremPhase = 0;
    depthSm = depthT = values[TremDepth];
    driveSm = driveT = values[AmpDrive];
    sideSm = sideT = values[Width] / 0.6f;
    outSm = outT = dbToGain (values[Output]);
    toneSm = values[Tone];
    toneL.lowPass (fs, toneSm, 0.6); toneR = toneL;
    toneL.reset(); toneR.reset(); dcL.reset(); dcR.reset();
    scope.fill (0.0f);
    uiVoices.store (0);
}

VoiceSettings Engine::settings() const
{
    VoiceSettings s;
    s.hardness = values[Hardness]; s.pickup = values[Pickup]; s.bark = values[Bark];
    s.decayS = values[Decay]; s.releaseMs = values[Release];
    s.stretch = values[Stretch]; s.width = values[Width]; s.bend = bendSm;
    return s;
}

TineVoice& Engine::allocate()
{
    TineVoice* best = nullptr;
    for (auto& v : voices) if (! v.active) return v;
    // steal: the quietest released voice, else the oldest
    for (auto& v : voices)
        if (v.releasing && (best == nullptr || v.level() < best->level())) best = &v;
    if (best != nullptr) return *best;
    best = &voices[0];
    for (auto& v : voices) if (v.order < best->order) best = &v;
    return *best;
}

double Engine::voicePitch (int note) const
{
    for (const auto& v : voices) if (v.active && ! v.releasing && v.note == note) return v.pitch();
    return -1;
}

void Engine::handle (const MidiEvent& e)
{
    switch (e.type)
    {
        case MidiEvent::NoteOn:
        {
            if (e.value <= 0) { MidiEvent off = e; off.type = MidiEvent::NoteOff; handle (off); break; }
            for (auto& v : voices)   // re-striking a ringing tine: let the old one go quickly
                if (v.active && v.note == e.note && ! (v.releasing)) v.stopFast();
            auto& v = allocate();
            v.start (e.note, e.value, settings(), fs, ++orderCounter, ++seedCounter);
            uiVel.store (e.value);
            break;
        }
        case MidiEvent::NoteOff:
            for (auto& v : voices)
                if (v.active && v.keyDown && v.note == e.note)
                {
                    if (sustain) { v.keyDown = false; v.sustained = true; }
                    else v.release();
                }
            break;
        case MidiEvent::Sustain:
        {
            const bool down = e.value >= 0.5f;
            if (sustain && ! down)
                for (auto& v : voices) if (v.active && v.sustained) v.release();
            sustain = down;
            break;
        }
        case MidiEvent::Bend: bendTarget = e.value * values[BendRange]; break;
        case MidiEvent::ModWheel: mod = std::clamp (e.value, 0.0f, 1.0f); break;
        case MidiEvent::AllOff:
            sustain = false;
            for (auto& v : voices) if (v.active) v.release();
            break;
    }
}

void Engine::control()
{
    // bend glides over a few ms so the wheel never zips
    bendSm = bendTarget + (bendSm - bendTarget) * expCoef (fs / kControlRate, 6.0);
    const auto s = settings();
    for (auto& v : voices) if (v.active) v.update (s);

    tremInc = values[TremRate] / fs;
    depthT = std::clamp (values[TremDepth] + mod * (1.0f - values[TremDepth]), 0.0f, 1.0f);   // mod wheel deepens it
    driveT = values[AmpDrive];
    sideT = values[Width] / 0.6f;
    outT = dbToGain (values[Output]);
    depthSm = depthT + (depthSm - depthT) * ctlK;
    driveSm = driveT + (driveSm - driveT) * ctlK;
    sideSm = sideT + (sideSm - sideT) * ctlK;
    outSm = outT + (outSm - outT) * ctlK;
    const float toneT = values[Tone];
    toneSm = toneT + (toneSm - toneT) * ctlK;
    const auto zl1 = toneL.z1, zl2 = toneL.z2, zr1 = toneR.z1, zr2 = toneR.z2;
    toneL.lowPass (fs, toneSm, 0.6); toneR = toneL;
    toneL.z1 = zl1; toneL.z2 = zl2; toneR.z1 = zr1; toneR.z2 = zr2;
}

void Engine::process (float* outL, float* outR, int n, const MidiEvent* events, int numEvents)
{
    int ev = 0, w = scopeWrite.load (std::memory_order_relaxed);
    const bool mono = (int) values[TremMode] == 1;
    for (int i = 0; i < n; ++i)
    {
        while (ev < numEvents && events[ev].offset <= i) handle (events[ev++]);
        if (ctrlCountdown <= 0) { control(); ctrlCountdown = kControlRate; }
        --ctrlCountdown;

        float l = 0, r = 0;
        for (auto& v : voices)
            if (v.active)
            {
                const float y = v.render();
                l += y * v.gl; r += y * v.gr;
            }

        // width (mid/side) on the keyboard spread, before the auto-pan so Width 0 still pans
        {
            const float m = 0.5f * (l + r), sd = 0.5f * (l - r) * sideSm;
            l = m + sd; r = m - sd;
        }

        // tremolo: auto-pan swings the two sides against each other; mono pulses both together
        const float s = (float) std::sin (kTwoPi * tremPhase);
        tremPhase += tremInc; if (tremPhase >= 1.0) tremPhase -= 1.0;
        const float d = depthSm * 0.5f;
        if (mono) { const float g = 1.0f - d * (1.0f + s); l *= g; r *= g; }
        else { l *= 1.0f - d * (1.0f + s); r *= 1.0f - d * (1.0f - s); }

        // small valve-style amp: asymmetric soft clip, level-matched at half scale
        const float g = 1.0f + 7.0f * driveSm, bias = 0.15f * driveSm;
        const float b0 = fastTanh (bias), norm = 0.5f / (fastTanh (0.5f * g + bias) - b0);
        l = (fastTanh (l * g + bias) - b0) * norm;
        r = (fastTanh (r * g + bias) - b0) * norm;

        l = toneL.process (l); r = toneR.process (r);
        l = dcL.hp (l); r = dcR.hp (r);

        l *= outSm; r *= outSm;

        if (outR != nullptr && outR != outL) { outL[i] = l; outR[i] = r; }
        else outL[i] = 0.5f * (l + r);
        scope[(size_t) w] = 0.5f * (l + r); w = (w + 1) & (kScopeSize - 1);
    }
    while (ev < numEvents) handle (events[ev++]);
    scopeWrite.store (w, std::memory_order_release);

    int count = 0;
    for (const auto& v : voices) if (v.active) ++count;
    uiVoices.store (count);
    uiTrem.store ((float) tremPhase);
}

void Engine::copyScope (float* dest, int count) const
{
    count = std::min (count, kScopeSize);
    const int w = scopeWrite.load (std::memory_order_acquire);
    for (int i = 0; i < count; ++i) dest[i] = scope[(size_t) ((w - count + i + kScopeSize) & (kScopeSize - 1))];
}
} // namespace tr
