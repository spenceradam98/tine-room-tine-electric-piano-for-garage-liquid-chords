# Tine Room: design notes

## Voice model (`Source/engine/Voice.h`)
- **Tine and tonebar.** Three sine modes at the clamped-free beam ratios 1, 6.267 and 17.55 times
  the fundamental. The tonebar keeps the fundamental ringing (Decay); the 6.27x "bell" mode decays
  in 0.25 to 0.85 s, the 17.55x mode in 60 ms. Modes above 0.45 x fs are dropped (no aliasing).
- **Hammer.** Hardness sets the bell-mode level, a short band-passed felt thump, and the contact
  time (0.4 to 6.4 ms attack; softer felt and softer playing are slower). That is the soft attack.
- **Pickup.** `PickupCoil` in `Dsp.h`: y = a / sqrt(a^2 + 1) with a = u + offset, normalised to unit
  small-signal gain. Centred (Bell) it is symmetric, so only odd harmonics appear when driven.
  Off-centre (Bark) it is lopsided and adds the 2nd harmonic growl. The drive into it is
  0.35 + 3 x Bark x velocity^1.5, so soft notes stay round and hard notes bark.
- **Key scaling.** Decay halves every 20 semitones above C3. Tuning Stretch tunes high keys sharp
  and low keys flat in cents per octave from middle C.
- **Damper.** Release is a -40 dB fade in the set time; it also damps the high modes twice as fast.
  Re-striking a ringing key fades the old voice in 40 ms. Sustain pedal holds released keys.

## Post chain (`Source/engine/Engine.cpp`)
Voices are panned by key (Width), then: mid/side width, tremolo (Stereo Pan swings L/R against
each other, Mono pulses both; mod wheel adds depth), an asymmetric soft-clip amp level-matched at
half scale, a 12 dB/oct high cut (Tone), 15 Hz DC block, output gain.

Controls update every 32 samples on a free-running counter, so output is identical at any host
block size (tested). 32 voices; stealing takes the quietest released voice, else the oldest.

## Tests (`tests/EngineTests.cpp`, 477 checks)
Parameter table, presets, pitch accuracy (< 1 cent), stretch, bend, velocity brightness, Bark
growl, bell vs bark harmonics, hardness, key-scaled decay, release, sustain pedal, a 5-note
minor 9th chord, both tremolo modes, tone, width, amp drive, block-size independence, voice
stealing, re-strikes, every preset at 44.1 / 48 / 88.2 / 96 kHz, and CPU (16 voices ~30x real time).

## Codes
Manufacturer `Tnrm`, plugin `Tnr1` (unique across the project).
