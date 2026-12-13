// The 108 Sourstrings effects: 27 archetypes x 4 weirdness tiers.
// Index 0 is the mildest, index 107 the most unhinged.
#pragma once
#include "DSP.h"
#include "EffectTrim.h"

namespace sour
{
constexpr int kNumArchetypes = 27;
constexpr int kNumTiers      = 4;
constexpr int kNumEffects    = kNumArchetypes * kNumTiers; // 108

inline const char* tierName (int tier)
{
    static const char* names[] = { "SPACE", "COSMIC", "ACID", "MELTDOWN" };
    return names[tier & 3];
}

// names[archetype][tier]
inline const char* effectBaseName (int index)
{
    static const char* names[kNumArchetypes][kNumTiers] = {
        { "Moon Hall",        "Crater Hall",      "Nebula Cathedral",  "Infinite Void" },
        { "Star Shimmer",     "Angel Dust",       "Supernova Choir",   "Heaven Overflow" },
        { "Satellite Echo",   "Orbit Bounce",     "Pulsar Ping",       "Echo Singularity" },
        { "Ion Chorus",       "Plasma Choir",     "Twin Suns",         "Clone Army" },
        { "Comet Flange",     "Jet Stream",       "Warp Tunnel",       "Hyperdrive Rip" },
        { "Orbit Phase",      "Rings of Saturn",  "Phase Vortex",      "Wormhole Spin" },
        { "Space Tape",       "Zero-G Wobble",    "Melting Cassette",  "Gravity Sickness" },
        { "Deep Orbit",       "Low Gravity",      "Gas Giant",         "Core Collapse" },
        { "Halo",             "Fairy Dust",       "Crystal Spire",     "Glass Galaxy" },
        { "Backwards Moon",   "Time Rewind",      "Reverse Cosmos",    "Entropy Undo" },
        { "Spiral Arm",       "Rising Galaxy",    "Escher Stairs",     "Infinite Climb" },
        { "Acid Rain",        "Sour Wah",         "Lemon Squelch",     "Acid Bath" },
        { "Acid Drip",        "Toxic Bubble",     "Squelch Bomb",      "Acid Meltdown" },
        { "Robot Mouth",      "Talking Nebula",   "Martian Choir",     "Screaming Planet" },
        { "Random Stars",     "Data Rain",        "Glitch Computer",   "Broken AI" },
        { "Ring Bells",       "Metal Moon",       "Clang Station",     "Tin Can Galaxy" },
        { "Barber Pole",      "Doppler Drift",    "Endless Riser",     "Alien Siren" },
        { "Pew Pew",          "Laser Tag",        "Death Ray",         "Laser Storm" },
        { "Laser Ping",       "Photon Swarm",     "Blaster Squadron",  "Ion Cannon Barrage" },
        { "Folded Sun",       "Plasma Fuzz",      "Solar Flare",       "Fusion Reactor" },
        { "8-Bit Moon",       "Pixel Galaxy",     "Broken Satellite",  "Dead Signal" },
        { "Metal Tube",       "Space Pipe",       "Robot Throat",      "Resonance Cascade" },
        { "Stutter Star",     "Glitch Orbit",     "Time Shatter",      "Reality Crash" },
        { "Frozen Comet",     "Ice Planet",       "Cryo Sleep",        "Absolute Zero" },
        { "Alien Hello",      "UFO Landing",      "Abduction",         "Probe Voice" },
        { "Event Horizon",    "Spaghettify",      "Hawking Radiation", "Singularity Feast" },
        { "Chaos Seed",       "Quantum Foam",     "Multiverse",        "TOTAL SOUR" },
    };
    return names[index % kNumArchetypes][index / kNumArchetypes];
}

inline Recipe makeRecipe (int index)
{
    index = std::min (std::max (index, 0), kNumEffects - 1);
    const int tier = index / kNumArchetypes;
    const int a    = index % kNumArchetypes;
    const float t  = (float) (tier + 1) / (float) kNumTiers; // 0.25 .. 1
    Recipe r;
    r.chaos = 0.035f * (float) (tier * tier);

    switch (a)
    {
        case 0: // hall
            r.verbMix = 0.35f + 0.4f * t; r.verbSize = 0.55f + 0.42f * t; r.damp = 0.5f - 0.3f * t;
            r.modType = 1; r.modDepth = 0.2f * t; r.modMix = 0.3f; r.lfoRate = 0.3f;
            if (tier >= 2) { r.shimmer = 0.2f * (float) (tier - 1); r.pitchMix = 0.25f; r.pitchSemi = -12; }
            if (tier == 3) { r.verbSize = 0.995f; r.fshift = 0.2f; r.fshiftHz = -3; }
            break;
        case 1: // shimmer
            r.verbMix = 0.4f + 0.35f * t; r.verbSize = 0.7f + 0.28f * t; r.shimmer = 0.3f + 0.6f * t; r.damp = 0.2f;
            if (tier >= 2) { r.delayMix = 0.2f; r.delayTime = 0.38f; r.delayFb = 0.5f; r.delayPitch = 12; }
            if (tier == 3) { r.pitchMix = 0.35f; r.pitchSemi = -12; r.pitch2Semi = 19; }
            break;
        case 2: // echo
            r.delayMix = 0.35f + 0.2f * t; r.delayTime = 0.28f + 0.2f * t; r.delayFb = 0.35f + 0.5f * t;
            r.pingpong = 0.5f + 0.5f * t; r.verbMix = 0.15f + 0.2f * t;
            if (tier >= 2) { r.modType = 1; r.modDepth = 0.6f; r.lfoRate = 2.0f; }
            if (tier == 3) { r.delayFb = 0.95f; r.delayShiftHz = 5; }
            break;
        case 3: // chorus
            r.modType = 1; r.modDepth = 0.4f + 0.6f * t; r.modMix = 0.5f; r.lfoRate = 0.6f + 1.5f * t;
            r.verbMix = 0.2f + 0.2f * t;
            if (tier >= 2) { r.pitchMix = 0.35f; r.pitchSemi = 0.15f * (float) tier; r.pitch2Semi = -0.2f * (float) tier; }
            if (tier == 3) { r.ring = 0.25f; r.ringHz = 30; r.pitchSemi = 7; }
            break;
        case 4: // flanger
            r.modType = 2; r.modDepth = 0.5f + 0.5f * t; r.modFb = 0.5f + 0.45f * t; r.lfoRate = 0.12f + 0.9f * t * t;
            r.verbMix = 0.15f + 0.1f * t;
            if (tier == 3) { r.lfoRate = 6.0f; r.drive = 0.35f; r.fold = 0.2f; }
            break;
        case 5: // phaser
            r.modType = 3; r.modDepth = 0.6f + 0.4f * t; r.modFb = 0.3f + 0.6f * t; r.lfoRate = 0.2f + 2.0f * t;
            r.verbMix = 0.2f + 0.15f * t;
            if (tier >= 2) { r.fold = 0.2f * t; r.delayMix = 0.25f; r.delayTime = 0.3f; r.delayFb = 0.5f; }
            break;
        case 6: // tape warble
            r.modType = 1; r.modDepth = 1.0f; r.modMix = 0.5f; r.lfoRate = 0.2f + 0.6f * t;
            r.delayMix = 0.3f; r.delayTime = 0.45f; r.delayFb = 0.4f + 0.3f * t; r.chaos += 0.1f + 0.3f * t;
            r.verbMix = 0.2f;
            if (tier == 3) { r.pitchMix = 0.4f; r.pitchSemi = -0.7f; r.crush = 0.2f; }
            break;
        case 7: // octave down
            r.pitchMix = 0.5f + 0.4f * t; r.pitchSemi = -12; r.verbMix = 0.3f + 0.3f * t; r.verbSize = 0.8f;
            r.drive = 0.2f * t;
            if (tier >= 2) r.pitch2Semi = -24;
            if (tier == 3) { r.crush = 0.3f; r.filterType = 1; r.cutoff = 0.45f; r.res = 0.6f; r.fEnv = 0.6f; }
            break;
        case 8: // octave up
            r.pitchMix = 0.4f + 0.4f * t; r.pitchSemi = 12; r.verbMix = 0.4f; r.verbSize = 0.85f; r.shimmer = 0.2f * t;
            if (tier >= 1) r.pitch2Semi = 19;
            if (tier == 3) { r.pitch2Semi = 24; r.ring = 0.2f; r.ringHz = 880; }
            break;
        case 9: // reverse
            r.delayMix = 0.5f + 0.3f * t; r.reverse = 1; r.delayTime = 0.4f + 0.4f * t; r.delayFb = 0.3f + 0.5f * t;
            r.verbMix = 0.3f + 0.3f * t; r.verbSize = 0.8f;
            if (tier == 2) r.delayPitch = 12;
            if (tier == 3) { r.delayPitch = -12; r.shimmer = 0.5f; }
            break;
        case 10: // pitch spiral delay
        {
            const float steps[4] = { 5, 7, 12, -7 };
            r.delayMix = 0.45f + 0.2f * t; r.delayTime = 0.25f; r.delayFb = 0.6f + 0.33f * t; r.delayPitch = steps[tier];
            r.pingpong = 0.7f; r.verbMix = 0.25f;
            if (tier == 3) { r.delayFb = 0.9f; r.delayShiftHz = 3; }
            break;
        }
        case 11: // acid envelope wah
            r.filterType = 1; r.cutoff = 0.15f; r.res = 0.6f + 0.35f * t; r.fEnv = 0.6f + 0.4f * t;
            r.drive = 0.2f + 0.4f * t; r.verbMix = 0.1f + 0.15f * t;
            if (tier >= 2) { r.delayMix = 0.25f; r.delayTime = 0.18f; r.delayFb = 0.5f; }
            if (tier == 3) r.fold = 0.35f;
            break;
        case 12: // acid LFO squelch
            r.filterType = 1; r.cutoff = 0.2f; r.res = 0.75f + 0.24f * t; r.fLfo = 0.5f + 0.5f * t; r.lfoRate = 1.0f + 5.0f * t;
            r.drive = 0.4f + 0.5f * t; r.crush = 0.1f * (float) tier;
            r.delayMix = 0.2f; r.pingpong = 1; r.delayTime = 0.125f; r.delayFb = 0.45f; r.verbMix = 0.12f;
            if (tier == 3) { r.stutter = 0.25f; r.stutterRate = 8; }
            break;
        case 13: // formant talk box
            r.filterType = 2; r.fLfo = 0.5f + 0.5f * t; r.lfoRate = 0.3f + 2.0f * t; r.fEnv = 0.3f; r.res = 0.3f + 0.5f * t;
            r.drive = 0.2f * t; r.verbMix = 0.2f;
            if (tier >= 2) { r.ring = 0.2f; r.ringHz = 80; }
            if (tier == 3) { r.pitchMix = 0.4f; r.pitchSemi = -12; r.drive = 0.6f; }
            break;
        case 14: // sample & hold
            r.filterType = 3; r.res = 0.6f + 0.35f * t; r.lfoRate = 1.0f + 2.5f * t; r.cutoff = 0.4f;
            r.delayMix = 0.2f + 0.2f * t; r.delayTime = 0.16f; r.delayFb = 0.4f; r.verbMix = 0.15f;
            if (tier >= 2) r.crush = 0.25f * t;
            if (tier == 3) { r.stutter = 0.35f; r.stutterRate = 6; }
            break;
        case 15: // ring mod bells
        {
            const float hz[4] = { 330, 520, 900, 1500 };
            r.ring = 0.4f + 0.5f * t; r.ringHz = hz[tier]; r.ringLfo = 0.1f + 0.5f * t; r.lfoRate = 0.4f + t;
            r.verbMix = 0.35f; r.verbSize = 0.8f;
            if (tier == 3) r.fold = 0.4f;
            break;
        }
        case 16: // frequency-shift barber pole
        {
            const float hz[4] = { 1.5f, 4.0f, -12.0f, 40.0f };
            r.delayShiftHz = hz[tier]; r.delayMix = 0.5f; r.delayFb = 0.7f + 0.25f * t; r.delayTime = 0.2f;
            r.fshift = 0.3f * t; r.fshiftHz = 3; r.verbMix = 0.3f;
            break;
        }
        case 17: // laser zap
            r.laser = 0.6f + 0.4f * t; r.laserSpeed = 0.3f + 0.6f * t; r.verbMix = 0.25f;
            r.delayMix = 0.25f * t; r.delayTime = 0.22f; r.delayFb = 0.4f;
            if (tier == 3) { r.laserAuto = 6; r.fold = 0.2f; }
            break;
        case 18: // laser swarm
            r.laser = 0.7f + 0.3f * t; r.laserAuto = 2.0f + 6.0f * t; r.laserSpeed = 0.5f + 0.4f * t;
            r.delayMix = 0.4f; r.pingpong = 1; r.delayTime = 0.15f; r.delayFb = 0.5f + 0.4f * t; r.verbMix = 0.3f;
            if (tier == 3) { r.fshift = 0.3f; r.fshiftHz = 37; }
            break;
        case 19: // wavefold fuzz in space
            r.fold = 0.3f + 0.7f * t; r.drive = 0.3f + 0.4f * t; r.verbMix = 0.3f + 0.3f * t; r.verbSize = 0.8f;
            if (tier >= 2) { r.modType = 3; r.modDepth = 0.8f; r.modFb = 0.6f; r.lfoRate = 0.8f; }
            if (tier == 3) { r.ring = 0.25f; r.ringHz = 66; }
            break;
        case 20: // bitcrush
            r.crush = 0.3f + 0.65f * t; r.drive = 0.2f; r.delayMix = 0.3f; r.delayTime = 0.3f; r.delayFb = 0.5f + 0.3f * t;
            r.verbMix = 0.2f;
            if (tier == 3) { r.stutter = 0.25f; r.stutterRate = 5; }
            break;
        case 21: // comb resonator
            r.filterType = 4; r.cutoff = 0.3f + 0.1f * (float) tier; r.res = 0.7f + 0.28f * t; r.fLfo = 0.1f + 0.6f * t;
            r.lfoRate = 0.3f + 3.0f * t; r.verbMix = 0.3f;
            if (tier == 3) r.fold = 0.3f;
            break;
        case 22: // stutter glitch
            r.stutter = 0.3f + 0.65f * t; r.stutterRate = 2.0f + 6.0f * t; r.delayMix = 0.2f; r.delayTime = 0.25f;
            r.delayFb = 0.35f; r.verbMix = 0.2f;
            if (tier >= 2) { r.pitchMix = 0.3f; r.pitchSemi = 12; }
            if (tier == 3) r.crush = 0.4f;
            break;
        case 23: // freeze drone pad
            r.verbMix = 0.7f + 0.3f * t; r.verbSize = 0.97f + 0.025f * t; r.shimmer = 0.3f + 0.6f * t; r.damp = 0.1f;
            r.pitchMix = 0.3f; r.pitchSemi = -12; r.modType = 1; r.modDepth = 0.5f; r.lfoRate = 0.2f;
            if (tier == 3) { r.fshift = 0.25f; r.fshiftHz = -1.5f; }
            break;
        case 24: // alien voice
            r.fshift = 0.5f + 0.5f * t; r.fshiftHz = 80.0f + 120.0f * t; r.filterType = 2; r.fLfo = 0.6f;
            r.lfoRate = 1.5f + 3.0f * t; r.ring = 0.3f * t; r.ringHz = 47; r.verbMix = 0.3f;
            if (tier == 3) { r.laser = 0.35f; r.laserSpeed = 0.8f; }
            break;
        case 25: // black hole
            r.pitchMix = 0.6f + 0.4f * t; r.pitchSemi = -12; r.pitch2Semi = -24; r.crush = 0.2f * t;
            r.verbMix = 0.6f + 0.3f * t; r.verbSize = 0.97f + 0.02f * t; r.drive = 0.4f;
            r.delayMix = 0.3f; r.delayFb = 0.7f; r.delayPitch = -12; r.delayTime = 0.5f;
            if (tier == 3) { r.fshift = 0.3f; r.fshiftHz = -7; }
            break;
        case 26: // chaos engine
        default:
            r.chaos = 0.4f + 0.6f * t; r.filterType = 1; r.res = 0.8f; r.fLfo = 0.5f; r.cutoff = 0.35f; r.lfoRate = 2.0f + 3.0f * t;
            r.stutter = 0.2f + 0.5f * t; r.stutterRate = 4.0f + 4.0f * t; r.laser = 0.3f * t; r.laserAuto = 3.0f * t;
            r.pitchMix = 0.3f; r.pitchSemi = 7; r.reverse = tier & 1; r.delayMix = 0.35f; r.delayPitch = 12;
            r.delayFb = 0.6f; r.delayTime = 0.3f; r.crush = 0.3f * t; r.fold = 0.3f * t; r.ring = 0.3f * t; r.ringHz = 123;
            r.verbMix = 0.4f; r.verbSize = 0.9f; r.shimmer = 0.4f;
            break;
    }
    r.trim = kTrim[index];
    return r;
}

// The user's knobs, all 0..1 except pitch (semitones) and drive/chaos (0..1 additive).
struct Knobs
{
    float weird = 0.5f, rate = 0.5f, depth = 0.5f, space = 0.5f, feedback = 0.5f;
    float drive = 0, pitch = 0, chaos = 0;
};

inline Recipe applyKnobs (Recipe r, const Knobs& k)
{
    const float w = k.weird * 2.0f; // 1.0 = effect as designed
    r.fold     = clamp01 (r.fold * w);
    r.crush    = clamp01 (r.crush * w);
    r.ring     = clamp01 (r.ring * w);
    r.fshift   = clamp01 (r.fshift * w);
    r.laser    = clamp01 (r.laser * w);
    r.stutter  = clamp01 (r.stutter * w);
    r.shimmer  = clamp01 (r.shimmer * w);
    r.pitchMix = clamp01 (r.pitchMix * w);
    r.res      = std::min (0.99f, std::max (0.0f, r.res + (w - 1.0f) * 0.2f));
    r.chaos    = clamp01 (r.chaos * w + k.chaos);

    const float rateMul = std::pow (2.0f, (k.rate - 0.5f) * 4.0f); // 0.25x .. 4x
    r.lfoRate *= rateMul; r.laserAuto *= rateMul; r.stutterRate *= rateMul;
    r.laserSpeed = clamp01 (r.laserSpeed + (k.rate - 0.5f) * 0.5f);

    const float d = k.depth * 2.0f;
    r.modDepth = clamp01 (r.modDepth * d);
    r.fLfo     = clamp01 (r.fLfo * d);
    r.fEnv     = clamp01 (r.fEnv * d);
    r.ringLfo  = clamp01 (r.ringLfo * d);

    r.verbMix  = clamp01 (r.verbMix * 2.0f * k.space + std::max (0.0f, k.space - 0.5f) * 0.4f);
    r.verbSize = std::min (0.995f, std::max (0.0f, r.verbSize + (k.space - 0.5f) * 0.3f));

    r.delayFb  = std::min (0.97f, r.delayFb * 2.0f * k.feedback);
    r.modFb    = std::min (0.95f, r.modFb * 2.0f * k.feedback);

    r.drive    = clamp01 (r.drive + k.drive);

    // pitch knob transposes every pitch-ish thing
    if (r.pitchMix > 0.001f) { r.pitchSemi += k.pitch; if (std::abs (r.pitch2Semi) > 0.01f) r.pitch2Semi += k.pitch; }
    else if (std::abs (k.pitch) > 0.5f) { r.pitchMix = 0.5f; r.pitchSemi = k.pitch; }
    if (std::abs (r.delayPitch) > 0.01f) r.delayPitch += k.pitch;
    const float pm = semis (k.pitch);
    r.ringHz *= pm; r.fshiftHz *= pm;
    return r;
}
} // namespace sour
