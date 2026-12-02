# Tine Room

A tine electric piano (VST3 + AU + standalone) for the smooth minor-9th chords of 2-step garage
and liquid / jazzy jungle. A hammer strikes a tine and tonebar; the tine swings past an
electromagnetic pickup whose position sets how bell-like or barky it is. Then a built-in stereo
tremolo (auto-pan or mono), a small amp drive, a gentle high cut and stereo width. Velocity pushes
it from soft and round to a growling bark. Tuned for chords that sit behind vocals: soft attack,
long sustain. See `docs/DESIGN.md`.

![Tine Room](docs/screenshots/theme-lounge.png)

## Controls
| Section | Controls |
|---|---|
| Tine & Pickup | Tine Hardness, Pickup Position (bell to bark), Bark (velocity to drive), Tuning Stretch, live pickup-curve view |
| Envelope | Decay (key-scaled: low notes ring longer), Release (damper) |
| Tremolo | Rate, Depth (mod wheel adds more), Mode: Stereo Pan or Mono, L/R lamps |
| Amp & Output | Amp Drive, Tone (high cut), Stereo Width, Bend Range, Output, scope |

32 voices, sustain pedal (CC64), pitch bend, 14 factory presets plus user presets, 4 themes
(Lounge, Night Bus, Liquid, Tolex), 75 to 150% UI size.

**Not to be confused with** Piano Rush (bright house piano stabs with 12-bit grit). Tine Room is a
playable, sustaining electric piano for chords, not a one-key stab engine.
**Pairs with** Chord Pool, Snap Tune, dust-mote.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release            # fetches JUCE 8.0.4
# or: cmake -B build -DJUCE_DIR=/path/to/JUCE
cmake --build build --config Release
ctest --test-dir build                                # engine tests
```

macOS builds target macOS 11+ universal (Intel + Apple Silicon) and add the AU format. No AVX2
or other `-march` flags; the DSP is scalar C++. Windows builds use the static runtime. GitHub
Actions builds a macOS `.pkg` and a Windows `Setup.exe` and publishes them to a GitHub Release
on every push to `main`.

Layout: `Source/engine` is plain C++ (tine voice, pickup, tremolo, amp, presets) with tests in
`tests/`. `Source/plugin` is the JUCE wrapper, UI and themes. `tools/Snapshot.cpp` renders the
screenshots in `docs/screenshots` and smoke-tests the plugin (`-DTINEROOM_BUILD_SNAPSHOT=ON`,
needs a display or `xvfb-run` on Linux).
