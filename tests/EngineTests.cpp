// Engine tests: parameter table, presets, pitch accuracy and tuning stretch, velocity pushing
// the sound from round to barking, pickup position (bell = odd, bark = even harmonics),
// key-scaled decay, release and the sustain pedal, chords, both tremolo modes, tone and width,
// block-size independence, voice stealing, silence, every preset stable at common rates, and CPU.
#include "Engine.h"
#include "Presets.h"

#include <chrono>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

using namespace tr;

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (! (cond)) { ++failures; std::printf ("FAIL %s:%d: ", __FILE__, __LINE__); std::printf (__VA_ARGS__); std::printf ("\n"); } } while (0)

struct Ev { double t; MidiEvent::Type type; int note; float value; };
struct Stereo { std::vector<float> l, r; };

static Stereo render (Engine& e, double fs, double seconds, const std::vector<Ev>& evs, int block = 256)
{
    const int total = (int) (seconds * fs);
    Stereo out { std::vector<float> ((size_t) total), std::vector<float> ((size_t) total) };
    std::vector<MidiEvent> blockEv;
    size_t next = 0;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        blockEv.clear();
        while (next < evs.size() && (int) (evs[next].t * fs) < pos + n)
        {
            MidiEvent m; m.offset = std::max (0, (int) (evs[next].t * fs) - pos); m.type = evs[next].type; m.note = evs[next].note; m.value = evs[next].value;
            blockEv.push_back (m); ++next;
        }
        e.process (out.l.data() + pos, out.r.data() + pos, n, blockEv.data(), (int) blockEv.size());
    }
    return out;
}

static std::vector<float> mid (const Stereo& s) { std::vector<float> m (s.l.size()); for (size_t i = 0; i < m.size(); ++i) m[i] = 0.5f * (s.l[i] + s.r[i]); return m; }

static double rms (const std::vector<float>& x, double fs, double t0, double t1)
{
    double s = 0; size_t a = (size_t) (t0 * fs), b = std::min (x.size(), (size_t) (t1 * fs));
    for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / (double) std::max<size_t> (1, b - a));
}
// magnitude of one frequency over a window (Hann-weighted Goertzel)
static double mag (const std::vector<float>& x, double fs, double hz, double t0, double t1)
{
    const size_t a = (size_t) (t0 * fs), b = std::min (x.size(), (size_t) (t1 * fs));
    const double w = kTwoPi * hz / fs;
    double re = 0, im = 0;
    for (size_t i = a; i < b; ++i)
    {
        const double win = 0.5 - 0.5 * std::cos (kTwoPi * (double) (i - a) / (double) (b - a));
        re += x[i] * win * std::cos (w * (double) i); im += x[i] * win * std::sin (w * (double) i);
    }
    return 2.0 * std::sqrt (re * re + im * im) / (double) (b - a);
}
static bool finite (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }
static float peak (const std::vector<float>& x) { float p = 0; for (float v : x) p = std::max (p, std::abs (v)); return p; }

// frequency from rising zero crossings with linear interpolation
static double measureHz (const std::vector<float>& x, double fs, double t0, double t1)
{
    size_t a = (size_t) (t0 * fs), b = std::min (x.size(), (size_t) (t1 * fs));
    double first = -1, last = -1; int count = 0;
    for (size_t i = a + 1; i < b; ++i)
        if (x[i - 1] < 0 && x[i] >= 0)
        {
            const double t = (double) (i - 1) + x[i - 1] / (x[i - 1] - x[i]);
            if (first < 0) first = t; else ++count;
            last = t;
        }
    return count > 0 ? count * fs / (last - first) : 0;
}

static void setup (Engine& e, double fs, std::initializer_list<std::pair<P, float>> set = {})
{
    for (int i = 0; i < NumParams; ++i) e.setParam (i, paramDefs()[i].def);
    for (const auto& s : set) e.setParam (s.first, s.second);
    e.prepare (fs, 512);
}

int main()
{
    const double fs = 48000.0;
    using T = MidiEvent::Type;
    // a clean reference voice: no tremolo, no drive, soft hammer, centred pickup, open tone
    const std::initializer_list<std::pair<P, float>> clean = { { TremDepth, 0.0f }, { AmpDrive, 0.0f }, { Bark, 0.0f }, { Pickup, 0.0f },
                                                               { Hardness, 0.0f }, { Tone, 18000 }, { Width, 0.0f }, { Stretch, 0.0f } };

    // ---- parameter table
    {
        std::set<std::string> ids;
        const auto* d = paramDefs();
        for (int i = 0; i < NumParams; ++i)
        {
            CHECK (ids.insert (d[i].id).second, "duplicate id %s", d[i].id);
            CHECK (d[i].def >= d[i].min && d[i].def <= d[i].max, "default out of range for %s", d[i].id);
            CHECK (d[i].centre == 0 || (d[i].centre > d[i].min && d[i].centre < d[i].max), "bad centre for %s", d[i].id);
            CHECK (paramIndex (d[i].id) == i, "paramIndex %s", d[i].id);
        }
        CHECK (paramIndex ("nope") == -1, "unknown id");
    }

    // ---- presets: unique names, values in range
    {
        std::set<std::string> names;
        for (const auto& p : factoryPresets())
        {
            CHECK (names.insert (p.name).second, "duplicate preset %s", p.name.c_str());
            for (int i = 0; i < NumParams; ++i)
                CHECK (p.values[(size_t) i] >= paramDefs()[i].min && p.values[(size_t) i] <= paramDefs()[i].max,
                       "preset %s param %s out of range", p.name.c_str(), paramDefs()[i].id);
        }
        CHECK (factoryPresets().size() >= 12, "at least 12 presets");
    }

    // ---- silence in, silence out
    {
        Engine e; setup (e, fs);
        auto s = render (e, fs, 0.5, {});
        CHECK (peak (s.l) == 0.0f && peak (s.r) == 0.0f, "silent with no notes");
    }

    // ---- pitch: A4 is 440 Hz, A2 is 110 Hz, with no stretch
    for (int note : { 45, 69, 81 })
    {
        Engine e; setup (e, fs, clean);
        auto s = render (e, fs, 1.5, { { 0.0, T::NoteOn, note, 0.5f } });
        const double want = noteHz (note), got = measureHz (mid (s), fs, 0.5, 1.4);
        const double cents = 1200.0 * std::log2 (got / want);
        CHECK (std::abs (cents) < 1.0, "note %d: %.3f Hz, want %.3f (%.2f ct)", note, got, want, cents);
    }

    // ---- tuning stretch: high notes go sharp, low notes flat, middle C unchanged
    {
        Engine e; setup (e, fs, clean);
        e.setParam (Stretch, 6.0f);
        render (e, fs, 0.05, { { 0.0, T::NoteOn, 84, 0.5f }, { 0.0, T::NoteOn, 36, 0.5f }, { 0.0, T::NoteOn, 60, 0.5f } });
        CHECK (std::abs (e.voicePitch (84) - (84 + 0.12)) < 1e-6, "stretch +12 ct two octaves up (%.4f)", e.voicePitch (84));
        CHECK (std::abs (e.voicePitch (36) - (36 - 0.12)) < 1e-6, "stretch -12 ct two octaves down (%.4f)", e.voicePitch (36));
        CHECK (std::abs (e.voicePitch (60) - 60.0) < 1e-9, "middle C unstretched");
    }

    // ---- pitch bend
    {
        Engine e; setup (e, fs, clean);
        render (e, fs, 0.2, { { 0.0, T::NoteOn, 60, 0.5f }, { 0.01, T::Bend, 0, 1.0f } });
        CHECK (std::abs (e.voicePitch (60) - 62.0) < 0.01, "full bend = +2 st (%.3f)", e.voicePitch (60));
    }

    // ---- velocity: louder and brighter; Bark makes hard notes grow harmonics
    {
        auto play = [&] (float vel, float bark)
        {
            Engine e; setup (e, fs, clean); e.setParam (Bark, bark); e.setParam (Pickup, 0.6f); e.setParam (Hardness, 0.5f);
            return mid (render (e, fs, 0.6, { { 0.0, T::NoteOn, 57, vel } }));
        };
        const auto soft = play (0.2f, 0.8f), hard = play (1.0f, 0.8f), hardNoBark = play (1.0f, 0.0f);
        const double f = noteHz (57);
        CHECK (rms (hard, fs, 0.05, 0.5) > 2.0 * rms (soft, fs, 0.05, 0.5), "hard notes louder");
        auto harm = [&] (const std::vector<float>& x)
        {
            double h = 0; for (int k = 2; k <= 8; ++k) h += mag (x, fs, k * f, 0.1, 0.5);
            return h + mag (x, fs, f * kMode2, 0.1, 0.5);
        };
        const double hSoft = harm (soft) / mag (soft, fs, f, 0.1, 0.5), hHard = harm (hard) / mag (hard, fs, f, 0.1, 0.5);
        CHECK (hHard > hSoft * 2.0, "hard notes brighter (%.4f vs %.4f)", hHard, hSoft);
        const double h2Bark = mag (hard, fs, 2 * f, 0.1, 0.5) / mag (hard, fs, f, 0.1, 0.5);
        const double h2Clean = mag (hardNoBark, fs, 2 * f, 0.1, 0.5) / mag (hardNoBark, fs, f, 0.1, 0.5);
        CHECK (h2Bark > 3.0 * h2Clean, "Bark adds growl at high velocity (H2/H1 %.4f vs %.4f)", h2Bark, h2Clean);
    }

    // ---- pickup: centred is odd-harmonic (bell), off-centre is even-harmonic (bark)
    {
        auto play = [&] (float pickup)
        {
            Engine e; setup (e, fs, clean); e.setParam (Bark, 1.0f); e.setParam (Pickup, pickup);
            return mid (render (e, fs, 0.6, { { 0.0, T::NoteOn, 57, 1.0f } }));
        };
        const auto bell = play (0.0f), bark = play (1.0f);
        const double f = noteHz (57);
        const double evenBell = mag (bell, fs, 2 * f, 0.1, 0.5) / mag (bell, fs, f, 0.1, 0.5);
        const double evenBark = mag (bark, fs, 2 * f, 0.1, 0.5) / mag (bark, fs, f, 0.1, 0.5);
        const double oddBell = mag (bell, fs, 3 * f, 0.1, 0.5) / mag (bell, fs, f, 0.1, 0.5);
        CHECK (evenBell < 0.01, "centred pickup has almost no 2nd harmonic (%.4f)", evenBell);
        CHECK (evenBark > 0.1, "off-centre pickup has a strong 2nd harmonic (%.4f)", evenBark);
        CHECK (oddBell > 0.02, "centred pickup driven hard adds odd harmonics (%.4f)", oddBell);
    }

    // ---- hardness: harder hammer = more of the bell partial (6.27 x f) and a quicker attack
    {
        auto play = [&] (float h)
        {
            Engine e; setup (e, fs, clean); e.setParam (Hardness, h);
            return mid (render (e, fs, 0.3, { { 0.0, T::NoteOn, 60, 0.7f } }));
        };
        const auto softH = play (0.0f), hardH = play (1.0f);
        const double f = noteHz (60);
        CHECK (mag (hardH, fs, f * kMode2, 0.0, 0.08) > 2.0 * mag (softH, fs, f * kMode2, 0.0, 0.08), "hard hammer rings the bell partial");
        CHECK (rms (hardH, fs, 0.0, 0.0015) > 1.3 * rms (softH, fs, 0.0, 0.0015), "hard hammer has a quicker attack");
    }

    // ---- decay: longer Decay rings longer; low keys ring longer than high keys
    {
        auto tail = [&] (int note, float decay)
        {
            Engine e; setup (e, fs, clean); e.setParam (Decay, decay);
            auto m = mid (render (e, fs, 3.0, { { 0.0, T::NoteOn, note, 0.7f } }));
            return rms (m, fs, 2.5, 3.0) / rms (m, fs, 0.05, 0.3);
        };
        CHECK (tail (60, 15.0f) > 3.0 * tail (60, 1.5f), "Decay knob lengthens the ring");
        CHECK (tail (40, 5.0f) > tail (84, 5.0f) * 2.0, "low keys ring longer than high keys");
    }

    // ---- release and the sustain pedal
    {
        Engine e; setup (e, fs, clean); e.setParam (Release, 100.0f);
        auto m = mid (render (e, fs, 1.0, { { 0.0, T::NoteOn, 60, 0.8f }, { 0.3, T::NoteOff, 60, 0 } }));
        CHECK (rms (m, fs, 0.55, 0.65) < 0.01 * rms (m, fs, 0.1, 0.3), "released note dies within the release time");
        CHECK (e.activeVoices() == 0, "voice freed after release (%d)", e.activeVoices());

        Engine p; setup (p, fs, clean); p.setParam (Release, 100.0f);
        auto ms = mid (render (p, fs, 1.4, { { 0.0, T::Sustain, 0, 1 }, { 0.0, T::NoteOn, 60, 0.8f }, { 0.3, T::NoteOff, 60, 0 },
                                              { 1.0, T::Sustain, 0, 0 } }));
        CHECK (rms (ms, fs, 0.55, 0.65) > 0.4 * rms (ms, fs, 0.1, 0.3), "pedal holds the note after key-up");
        CHECK (rms (ms, fs, 1.25, 1.35) < 0.01 * rms (ms, fs, 0.1, 0.3), "pedal up releases it");
    }

    // ---- a minor 9th chord: every note sounds
    {
        Engine e; setup (e, fs, clean);
        const int chord[] = { 57, 60, 64, 67, 71 };   // Am9
        std::vector<Ev> evs; for (int n : chord) evs.push_back ({ 0.0, T::NoteOn, n, 0.6f });
        auto m = mid (render (e, fs, 1.0, evs));
        CHECK (e.activeVoices() == 5, "5 voices (%d)", e.activeVoices());
        for (int n : chord) CHECK (mag (m, fs, noteHz (n), 0.2, 0.9) > 0.01, "chord note %d present", n);
        CHECK (peak (m) < 1.0f, "chord doesn't clip (%.3f)", peak (m));
    }

    // ---- tremolo: stereo pan moves the sides against each other; mono moves them together
    {
        auto env = [&] (const std::vector<float>& x, int k) { return rms (x, fs, 0.5 + k * 0.025, 0.5 + (k + 1) * 0.025); };
        auto corr = [&] (float mode)
        {
            Engine e; setup (e, fs, clean); e.setParam (TremDepth, 1.0f); e.setParam (TremRate, 2.0f); e.setParam (TremMode, mode);
            e.setParam (Decay, 20.0f);
            auto s = render (e, fs, 2.0, { { 0.0, T::NoteOn, 60, 0.6f } });
            double sl = 0, sr = 0, sll = 0, srr = 0, slr = 0; const int K = 40;
            for (int k = 0; k < K; ++k) { const double a = env (s.l, k), b = env (s.r, k); sl += a; sr += b; sll += a * a; srr += b * b; slr += a * b; }
            const double cov = slr / K - sl * sr / K / K;
            return cov / std::sqrt ((sll / K - sl * sl / K / K) * (srr / K - sr * sr / K / K));
        };
        const double pan = corr (0.0f), mono = corr (1.0f);
        CHECK (pan < -0.8, "auto-pan: sides anti-correlated (%.3f)", pan);
        CHECK (mono > 0.95, "mono tremolo: sides together (%.3f)", mono);
    }

    // ---- tone: lower Tone = darker
    {
        auto play = [&] (float tone)
        {
            Engine e; setup (e, fs, clean); e.setParam (Tone, tone); e.setParam (Hardness, 0.8f); e.setParam (Bark, 1.0f); e.setParam (Pickup, 0.8f);
            auto m = mid (render (e, fs, 0.3, { { 0.0, T::NoteOn, 72, 1.0f } }));
            return mag (m, fs, noteHz (72) * kMode2, 0.0, 0.25) / mag (m, fs, noteHz (72), 0.0, 0.25);
        };
        CHECK (play (2000) < 0.7 * play (18000), "Tone cuts highs");
    }

    // ---- width: 0 is mono, more width spreads low and high keys apart
    {
        auto side = [&] (float width)
        {
            Engine e; setup (e, fs, clean); e.setParam (Width, width);
            auto s = render (e, fs, 0.5, { { 0.0, T::NoteOn, 36, 0.6f }, { 0.0, T::NoteOn, 88, 0.6f } });
            std::vector<float> d (s.l.size()); for (size_t i = 0; i < d.size(); ++i) d[i] = s.l[i] - s.r[i];
            return rms (d, fs, 0.05, 0.45);
        };
        CHECK (side (0.0f) < 1e-6, "width 0 is mono");
        CHECK (side (1.0f) > side (0.5f) * 1.5, "more width, more side");
    }

    // ---- amp drive adds harmonics
    {
        auto play = [&] (float drive)
        {
            Engine e; setup (e, fs, clean); e.setParam (AmpDrive, drive);
            auto m = mid (render (e, fs, 0.5, { { 0.0, T::NoteOn, 48, 1.0f }, { 0.0, T::NoteOn, 55, 1.0f } }));
            return mag (m, fs, 3 * noteHz (48), 0.1, 0.45) / mag (m, fs, noteHz (48), 0.1, 0.45);
        };
        CHECK (play (1.0f) > 2.0 * play (0.0f), "Amp Drive adds harmonics");
    }

    // ---- block-size independence
    {
        const std::vector<Ev> evs = { { 0.0, T::NoteOn, 60, 0.8f }, { 0.013, T::NoteOn, 64, 0.5f }, { 0.1, T::Bend, 0, 0.5f },
                                      { 0.2, T::NoteOff, 60, 0 }, { 0.25, T::ModWheel, 0, 0.7f } };
        Engine a; setup (a, fs); auto x = render (a, fs, 0.5, evs, 64);
        Engine b; setup (b, fs); auto y = render (b, fs, 0.5, evs, 500);
        float diff = 0; for (size_t i = 0; i < x.l.size(); ++i) diff = std::max (diff, std::abs (x.l[i] - y.l[i]) + std::abs (x.r[i] - y.r[i]));
        CHECK (diff < 1e-6f, "same output at block 64 and 500 (max diff %g)", diff);
    }

    // ---- voice stealing: 60 held notes never exceeds the pool and stays stable
    {
        Engine e; setup (e, fs);
        std::vector<Ev> evs; for (int i = 0; i < 60; ++i) evs.push_back ({ i * 0.005, T::NoteOn, 30 + i, 1.0f });
        auto s = render (e, fs, 1.0, evs);
        CHECK (e.activeVoices() <= kMaxVoices, "voice pool respected (%d)", e.activeVoices());
        CHECK (finite (s.l) && finite (s.r), "stealing stays finite");
        CHECK (e.voicePitch (89) > 0, "newest note sounds after stealing");
    }

    // ---- re-striking the same key doesn't stack voices
    {
        Engine e; setup (e, fs);
        std::vector<Ev> evs; for (int i = 0; i < 10; ++i) evs.push_back ({ i * 0.1, T::NoteOn, 60, 0.7f });
        render (e, fs, 1.2, evs);
        CHECK (e.activeVoices() <= 2, "re-strike keeps 1-2 voices (%d)", e.activeVoices());
    }

    // ---- every preset, at every common rate: finite, bounded, makes sound
    for (double rate : { 44100.0, 48000.0, 88200.0, 96000.0 })
        for (const auto& p : factoryPresets())
        {
            Engine e;
            for (int i = 0; i < NumParams; ++i) e.setParam (i, p.values[(size_t) i]);
            e.prepare (rate, 512);
            std::vector<Ev> evs;
            const int chord[] = { 45, 57, 60, 64, 67, 71, 74 };
            for (int n : chord) evs.push_back ({ 0.0, T::NoteOn, n, 1.0f });
            evs.push_back ({ 0.5, T::NoteOn, 96, 1.0f }); evs.push_back ({ 0.5, T::NoteOn, 21, 1.0f });
            evs.push_back ({ 0.8, T::Bend, 0, -1.0f });
            for (int n : chord) evs.push_back ({ 1.0, T::NoteOff, n, 0 });
            auto s = render (e, rate, 1.5, evs);
            CHECK (finite (s.l) && finite (s.r), "%s @ %.0f finite", p.name.c_str(), rate);
            CHECK (peak (s.l) < 2.0f && peak (s.r) < 2.0f, "%s @ %.0f bounded (%.3f)", p.name.c_str(), rate, peak (s.l));
            CHECK (rms (s.l, rate, 0.05, 0.4) > 0.01, "%s @ %.0f makes sound", p.name.c_str(), rate);
        }

    // ---- CPU: 16 sustained voices for 10 s of audio
    {
        Engine e; setup (e, fs);
        std::vector<Ev> evs; for (int i = 0; i < 16; ++i) evs.push_back ({ 0.0, T::NoteOn, 40 + i * 3, 0.7f });
        evs.insert (evs.begin(), { 0.0, T::Sustain, 0, 1 });
        e.setParam (Decay, 20.0f);
        const auto t0 = std::chrono::steady_clock::now();
        render (e, fs, 10.0, evs, 512);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("CPU: 16 voices, 10 s rendered in %.3f s (%.0fx real time)\n", secs, 10.0 / secs);
        CHECK (secs < 2.0, "16 voices well under real time (%.3f s)", secs);
    }

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
