# SOURSTRINGS

**Cosmic acid guitar mangler.** A VST3 (+ standalone) guitar effect with **108 effects**, ordered from mild space to totally sour.
It does void reverbs, shimmer, laser zaps, acid squelch filters, alien voices, black holes, glitch stutter and chaos.

Yellow body, pink everything else.

## The effects

There are 27 effect types and each one comes at 4 weirdness levels. That makes 108 presets, numbered from least to most weird:

| Tier | Effects | Character |
|------|---------|-----------|
| SPACE    | 001–027 | tasteful: halls, echoes, chorus, gentle lasers |
| COSMIC   | 028–054 | bigger, wobblier, pitch-shifted |
| ACID     | 055–081 | resonant squelch, folding, crushing, chaos creeping in |
| MELTDOWN | 082–108 | everything at once. 108 is **TOTAL SOUR** |

Types: hall, shimmer, ping-pong echo, chorus, flanger, phaser, tape warble, octave down, octave up, reverse delay,
pitch-spiral delay, acid envelope wah, acid LFO squelch, formant talk-box, sample & hold robot filter, ring-mod bells,
frequency-shifter barber pole, laser zap, laser swarm, wavefolder, bitcrusher, metallic comb, stutter glitch,
freeze drone, alien voice, black hole, chaos engine.

## Knobs

`WEIRD` (how far the effect goes) · `RATE` · `DEPTH` · `SPACE` · `FEEDBACK` · `DRIVE` · `PITCH` (±12 st) · `CHAOS` · `TONE` · `MIX` · `OUTPUT` · `FREEZE`.
Every knob can be automated from your DAW.

## Install (Windows)

Download `Sourstrings-win64.zip` from [Releases](../../releases). Then right-click `install.ps1` and choose **Run with PowerShell**,
or copy `Sourstrings.vst3` to `C:\Program Files\Common Files\VST3`.

## Build

Requires CMake 3.22+ and Visual Studio 2022 (Build Tools are enough).

```powershell
git clone --depth 1 https://github.com/juce-framework/JUCE.git JUCE   # optional; CMake fetches it otherwise
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

`tests/effect_test.cpp` runs all 108 effects offline, checks for NaNs and silence, and regenerates the level trims
(`effect_test.exe --calibrate > Source/EffectTrim.h`).

Built with [JUCE](https://juce.com) (AGPLv3 / commercial license).
