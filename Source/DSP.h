// Sourstrings DSP engine: a chain of weird modules driven by a "Recipe".
#pragma once
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>
#include <cstdint>

namespace sour
{
constexpr float kPi    = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float clamp01 (float x) { return std::min (1.0f, std::max (0.0f, x)); }
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }
inline float semis (float s) { return std::pow (2.0f, s / 12.0f); }

//==============================================================================
// Everything an effect is made of. Floats are 0..1 unless noted.
struct Recipe
{
    float drive = 0, fold = 0, crush = 0;
    float ring = 0, ringHz = 200, ringLfo = 0;
    float fshift = 0, fshiftHz = 0;                   // Hz, signed
    int   filterType = 0;                             // 0 none 1 acid 2 formant 3 S&H 4 comb
    float cutoff = 0.5f, res = 0.3f, fEnv = 0, fLfo = 0;
    float laser = 0, laserSpeed = 0.5f, laserAuto = 0; // laserAuto: retriggers per second
    float stutter = 0, stutterRate = 4;               // Hz
    float pitchMix = 0, pitchSemi = 0, pitch2Semi = 0;
    int   modType = 0;                                // 0 none 1 chorus 2 flanger 3 phaser
    float modDepth = 0.5f, modFb = 0, modMix = 0.5f;
    float delayMix = 0, delayTime = 0.35f, delayFb = 0.3f, delayPitch = 0, delayShiftHz = 0, pingpong = 0;
    int   reverse = 0;
    float verbMix = 0, verbSize = 0.5f, shimmer = 0, damp = 0.3f;
    float chaos = 0;
    float lfoRate = 0.5f;                             // Hz
    float trim = 1.0f;                                // per-effect output level

    // Smooth the continuous values toward t; switch-type values are copied.
    void glideTo (const Recipe& t, float a)
    {
        float* f[]       = { &drive, &fold, &crush, &ring, &ringHz, &ringLfo, &fshift, &fshiftHz, &cutoff, &res, &fEnv, &fLfo,
                             &laser, &laserSpeed, &laserAuto, &stutter, &stutterRate, &pitchMix, &pitchSemi, &pitch2Semi,
                             &modDepth, &modFb, &modMix, &delayMix, &delayTime, &delayFb, &delayPitch, &delayShiftHz, &pingpong,
                             &verbMix, &verbSize, &shimmer, &damp, &chaos, &lfoRate, &trim };
        const float* g[] = { &t.drive, &t.fold, &t.crush, &t.ring, &t.ringHz, &t.ringLfo, &t.fshift, &t.fshiftHz, &t.cutoff, &t.res, &t.fEnv, &t.fLfo,
                             &t.laser, &t.laserSpeed, &t.laserAuto, &t.stutter, &t.stutterRate, &t.pitchMix, &t.pitchSemi, &t.pitch2Semi,
                             &t.modDepth, &t.modFb, &t.modMix, &t.delayMix, &t.delayTime, &t.delayFb, &t.delayPitch, &t.delayShiftHz, &t.pingpong,
                             &t.verbMix, &t.verbSize, &t.shimmer, &t.damp, &t.chaos, &t.lfoRate, &t.trim };
        for (size_t i = 0; i < sizeof (f) / sizeof (f[0]); ++i)
            *f[i] += (*g[i] - *f[i]) * a;
        filterType = t.filterType;
        modType    = t.modType;
        reverse    = t.reverse;
    }
};

//==============================================================================
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s & 0xFFFFFF) / 16777215.0f; }
    float bip()  { return next() * 2.0f - 1.0f; }
};

struct DelayLine
{
    std::vector<float> buf;
    int w = 0, mask = 0;

    void init (int minSize)
    {
        int n = 16;
        while (n < minSize) n <<= 1;
        buf.assign ((size_t) n, 0.0f);
        mask = n - 1;
        w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    // Read the sample written d samples ago (d >= 1), linear interpolation.
    float read (float d) const
    {
        d = std::min (std::max (d, 1.0f), (float) (mask - 2));
        float rp = (float) w - d;
        if (rp < 0) rp += (float) (mask + 1);
        const int i0 = (int) rp;
        const float fr = rp - (float) i0;
        const float a = buf[(size_t) (i0 & mask)], b = buf[(size_t) ((i0 + 1) & mask)];
        return a + (b - a) * fr;
    }
};

// Topology-preserving state variable filter.
struct SVF
{
    float ic1 = 0, ic2 = 0, k = 1, a1 = 0, a2 = 0, a3 = 0;
    float lp = 0, bp = 0, hp = 0;
    void set (float fc, float q, float sr)
    {
        fc = std::min (std::max (fc, 15.0f), sr * 0.45f);
        const float g = std::tan (kPi * fc / sr);
        k  = 1.0f / std::max (q, 0.3f);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void process (float v0)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1;
        ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1; hp = v0 - k * v1 - v2;
    }
    void reset() { ic1 = ic2 = 0; }
};

// Granular two-head pitch shifter.
struct PitchShifter
{
    DelayLine d;
    float phase = 0, win = 2000;
    void init (float sr) { d.init ((int) (sr * 0.25f)); win = sr * 0.06f; phase = 0; }
    void clear() { d.clear(); }
    float process (float x, float ratio)
    {
        d.push (x);
        phase += (1.0f - ratio) / win;
        phase -= std::floor (phase);
        float p2 = phase + 0.5f;
        p2 -= std::floor (p2);
        const float s1 = std::sin (kPi * phase), s2 = std::sin (kPi * p2);
        return d.read (1.0f + phase * win) * s1 * s1 + d.read (1.0f + p2 * win) * s2 * s2;
    }
};

// IIR Hilbert transformer (two allpass chains, ~90 degrees apart).
struct Hilbert
{
    struct AP { float a = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
                float process (float x) { const float y = a * (x + y2) - x2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; } };
    std::array<AP, 4> A, B;
    float bDelay = 0;
    Hilbert()
    {
        const float ca[4] = { 0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f };
        const float cb[4] = { 0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f };
        for (int i = 0; i < 4; ++i) { A[(size_t) i].a = ca[i] * ca[i]; B[(size_t) i].a = cb[i] * cb[i]; }
    }
    void clear() { for (auto& f : A) f.x1 = f.x2 = f.y1 = f.y2 = 0; for (auto& f : B) f.x1 = f.x2 = f.y1 = f.y2 = 0; bDelay = 0; }
    void process (float x, float& re, float& im)
    {
        float a = x, b = x;
        for (auto& f : A) a = f.process (a);
        for (auto& f : B) b = f.process (b);
        re = a; im = bDelay; bDelay = b;
    }
};

struct FreqShifter
{
    Hilbert h;
    double ph = 0;
    float process (float x, float hz, float sr)
    {
        float re, im;
        h.process (x, re, im);
        ph += (double) hz / (double) sr;
        ph -= std::floor (ph);
        const float a = (float) (ph * 6.283185307179586);
        return re * std::cos (a) - im * std::sin (a);
    }
    void clear() { h.clear(); ph = 0; }
};

// 8-line feedback delay network reverb.
struct Reverb
{
    static constexpr int N = 8;
    DelayLine lines[N];
    float lens[N] {}, lp[N] {};
    float sr = 48000, ph = 0;

    void init (float s)
    {
        sr = s;
        const float base[N] = { 0.0297f, 0.0371f, 0.0411f, 0.0437f, 0.0533f, 0.0599f, 0.0677f, 0.0743f };
        for (int i = 0; i < N; ++i) { lens[i] = base[i] * sr; lines[i].init ((int) (lens[i] * 2.3f + 256)); }
        clear();
    }
    void clear() { for (int i = 0; i < N; ++i) { lines[i].clear(); lp[i] = 0; } ph = 0; }

    void process (float inL, float inR, float size, float damp, bool freeze, float& outL, float& outR)
    {
        const float scale = 0.45f + size * 1.5f;
        float fb = freeze ? 1.0f : std::min (0.55f + 0.445f * size, 0.996f);
        const float dampC = freeze ? 1.0f : (1.0f - 0.85f * damp);
        ph += 0.37f / sr;
        if (ph > 1) ph -= 1;

        float s[N];
        for (int i = 0; i < N; ++i)
        {
            const float mod = std::sin (kTwoPi * (ph + (float) i * 0.125f)) * 12.0f;
            s[i] = lines[i].read (lens[i] * scale + mod + 20.0f);
            lp[i] += (s[i] - lp[i]) * dampC;
            s[i] = lp[i];
        }
        // fast Hadamard (orthonormal)
        for (int len = 1; len < N; len <<= 1)
            for (int i = 0; i < N; i += len << 1)
                for (int j = i; j < i + len; ++j)
                {
                    const float a = s[j], b = s[j + len];
                    s[j] = a + b; s[j + len] = a - b;
                }
        const float norm = 0.35355339f;
        outL = outR = 0;
        for (int i = 0; i < N; ++i)
        {
            const float v = s[i] * norm;
            const float in = freeze ? 0.0f : ((i & 1) ? inR : inL) * 0.4f;
            lines[i].push (v * fb + in);
            if (i & 1) outR += v; else outL += v;
        }
        outL *= 0.5f; outR *= 0.5f;
    }
};

//==============================================================================
class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        ps1.init (sr); ps2.init (sr); shimPS.init (sr);
        psDL.init (sr); psDR.init (sr);
        stutterBuf.init ((int) (sr * 5));
        laserComb.init ((int) (sr * 0.05f));
        comb.init ((int) (sr * 0.05f));
        modL.init ((int) (sr * 0.05f)); modR.init ((int) (sr * 0.05f));
        dL.init ((int) (sr * 4.5f)); dR.init ((int) (sr * 4.5f));
        verb.init (sr);
        reset();
    }

    void reset()
    {
        ps1.clear(); ps2.clear(); shimPS.clear(); psDL.clear(); psDR.clear();
        stutterBuf.clear(); laserComb.clear(); comb.clear(); modL.clear(); modR.clear();
        dL.clear(); dR.clear(); verb.clear();
        fsMain.clear(); fsDL.clear(); fsDR.clear();
        acid.reset(); sh.reset(); for (auto& f : formant) f.reset();
        for (auto& a : apL) a = 0;
        for (auto& a : apR) a = 0;
        env = envSlow = 0; zt = 2; cooldown = 0; held = 0; crushPh = 0;
        stCounter = 0; stActive = false; stElapsed = 0;
        echoFbL = echoFbR = 0; echoLpL = echoLpR = 0; revPh = 0;
        lastRevL = lastRevR = 0; phFbL = phFbR = 0; flFbL = flFbR = 0;
        toneL = toneR = 0; dcxL = dcxR = dcyL = dcyR = 0;
        timeSm = cur.delayTime;
    }

    // Called once per block: requested recipe for the requested effect index.
    void setTarget (const Recipe& r, int effectIndex, bool freezeOn)
    {
        tgt = r;
        requested = effectIndex;
        freeze = freezeOn;
    }

    void process (float* L, float* R, int n, float mix, float outGain, float tone)
    {
        if (active < 0) { active = requested; cur = tgt; timeSm = cur.delayTime; }
        if (requested == active)
            cur.glideTo (tgt, 1.0f - std::exp (-(float) n / (0.04f * sr)));

        const float toneHz = 700.0f * std::pow (2.0f, tone * 4.9f);
        const float toneC  = 1.0f - std::exp (-kTwoPi * toneHz / sr);
        const float fadeStep = 1.0f / (0.02f * sr);

        for (int i = 0; i < n; ++i)
        {
            // effect-switch crossfade (wet only)
            if (requested != active)
            {
                fade -= fadeStep;
                if (fade <= 0) { fade = 0; reset(); active = requested; cur = tgt; timeSm = cur.delayTime; }
            }
            else if (fade < 1) fade = std::min (1.0f, fade + fadeStep);

            const float dryL = L[i], dryR = R[i];
            float wL, wR;
            tick (0.5f * (dryL + dryR), wL, wR);

            // tone + DC block
            toneL += (wL - toneL) * toneC; toneR += (wR - toneR) * toneC;
            dcyL = toneL - dcxL + 0.9995f * dcyL; dcxL = toneL;
            dcyR = toneR - dcxR + 0.9995f * dcyR; dcxR = toneR;
            wL = dcyL * fade * cur.trim; wR = dcyR * fade * cur.trim;

            float oL = (dryL * (1 - mix) + wL * mix) * outGain;
            float oR = (dryR * (1 - mix) + wR * mix) * outGain;
            if (! std::isfinite (oL) || ! std::isfinite (oR)) { reset(); oL = oR = 0; }
            L[i] = soft (oL); R[i] = soft (oR);
        }
    }

private:
    static float soft (float y)
    {
        const float a = std::abs (y);
        if (a < 0.9f) return y;
        const float c = 0.9f + 0.1f * std::tanh ((a - 0.9f) * 10.0f);
        return y < 0 ? -c : c;
    }

    void tick (float x, float& outL, float& outR)
    {
        const Recipe& r = cur;

        // ---- control: LFO, chaos, envelope --------------------------------
        lfoPh += r.lfoRate / sr; if (lfoPh >= 1) lfoPh -= 1;
        const float lfo = std::sin (kTwoPi * lfoPh);
        const float lfoQ = std::cos (kTwoPi * lfoPh);

        const float chaosRate = 0.7f + r.chaos * 9.0f;
        chaosCount -= chaosRate / sr;
        if (chaosCount <= 0) { chaosCount += 1; chaosT1 = rng.bip(); chaosT2 = rng.bip(); }
        const float cc = 1.0f - std::exp (-kTwoPi * chaosRate * 1.5f / sr);
        c1 += (chaosT1 - c1) * cc; c2 += (chaosT2 - c2) * cc;
        const float ch1 = c1 * r.chaos, ch2 = c2 * r.chaos;

        const float ax = std::abs (x);
        env     += (ax - env) * (ax > env ? 0.02f : 0.0004f);
        envSlow += (ax - envSlow) * 0.0002f;
        const float envN = std::min (1.0f, env * 5.0f);

        // ---- distortion family --------------------------------------------
        if (r.drive > 0.001f)
        {
            const float g = 1.0f + r.drive * r.drive * 40.0f;
            x = std::tanh (x * g) / (1.0f + r.drive * 1.2f);
        }
        if (r.fold > 0.001f)
        {
            const float g = 1.0f + r.fold * 7.0f;
            x = lerp (x, std::sin (x * g * kPi * 0.5f) * 0.7f, std::min (1.0f, r.fold * 1.5f));
        }
        if (r.crush > 0.001f)
        {
            const float hold = 1.0f + r.crush * r.crush * 40.0f;
            crushPh += 1.0f;
            if (crushPh >= hold) { crushPh -= hold; held = x; }
            const float levels = std::pow (2.0f, 16.0f - r.crush * 13.0f);
            x = lerp (x, std::round (held * levels) / levels, std::min (1.0f, r.crush * 3.0f));
        }

        // ---- ring mod & frequency shift -----------------------------------
        if (r.ring > 0.001f)
        {
            const float f = r.ringHz * (1.0f + r.ringLfo * lfo * 0.6f) * std::pow (2.0f, ch1 * 2.0f);
            ringPh += f / sr; ringPh -= std::floor (ringPh);
            x = lerp (x, x * std::sin (kTwoPi * ringPh) * 1.4f, r.ring);
        }
        if (r.fshift > 0.001f)
            x = lerp (x, fsMain.process (x, r.fshiftHz * (1.0f + ch1), sr), r.fshift);

        // ---- filters -------------------------------------------------------
        switch (r.filterType)
        {
            case 1: // acid resonant lowpass
            {
                const float base = 60.0f * std::pow (2.0f, r.cutoff * 8.0f);
                const float oct = r.fEnv * envN * 5.0f + r.fLfo * lfo * 2.5f + ch2 * 2.0f;
                acid.set (base * std::pow (2.0f, oct), 0.7f + r.res * r.res * 18.0f, sr);
                acid.process (x * 1.5f);
                x = std::tanh (acid.lp * 1.3f);
                break;
            }
            case 2: // vowel formants
            {
                static const float F[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 },
                                               { 570, 840, 2410 },  { 300, 870, 2240 } };
                float pos = 2.0f + lfo * r.fLfo * 2.0f + (envN - 0.3f) * r.fEnv * 3.0f + ch2 * 2.0f;
                pos = std::min (3.999f, std::max (0.0f, pos));
                const int p0 = (int) pos; const float pf = pos - (float) p0;
                const float q = 6.0f + r.res * 14.0f;
                float y = 0;
                const float gains[3] = { 1.0f, 0.7f, 0.45f };
                for (int k = 0; k < 3; ++k)
                {
                    formant[k].set (lerp (F[p0][k], F[p0 + 1][k], pf), q, sr);
                    formant[k].process (x);
                    y += formant[k].bp * formant[k].k * gains[k];
                }
                x = std::tanh (y * 3.0f);
                break;
            }
            case 3: // sample & hold robot filter
            {
                shCount -= r.lfoRate * 4.0f / sr;
                if (shCount <= 0) { shCount += 1; shTarget = rng.next(); }
                shVal += (shTarget - shVal) * 0.003f;
                sh.set (150.0f * std::pow (2.0f, shVal * 6.5f + r.cutoff * 1.5f), 1.0f + r.res * 15.0f, sr);
                sh.process (x);
                x = std::tanh (sh.lp * 0.6f + sh.bp * sh.k * 2.0f);
                break;
            }
            case 4: // tuned metallic comb
            {
                const float step = std::round (lfo * r.fLfo * 12.0f + ch2 * 7.0f);
                const float f = 55.0f * std::pow (2.0f, r.cutoff * 5.0f) * semis (step);
                const float c = comb.read (sr / f);
                const float y = x * 0.5f + c * (0.5f + r.res * 0.48f);
                comb.push (std::tanh (y));
                x = y * 0.7f;
                break;
            }
            default: break;
        }

        // ---- lasers --------------------------------------------------------
        {
            float zap = 0, combOut = 0;
            if (r.laser > 0.001f)
            {
                cooldown -= 1.0f;
                bool trig = (env > envSlow * 1.7f + 0.01f && cooldown <= 0);
                if (r.laserAuto > 0.01f)
                {
                    autoPh += r.laserAuto / sr;
                    if (autoPh >= 1) { autoPh -= 1; trig = trig || envN > 0.02f; }
                }
                if (trig) { zt = 0; cooldown = 0.07f * sr; zapAmp = std::min (1.0f, 0.3f + env * 4.0f); }
                const float zapLen = 0.6f - r.laserSpeed * 0.55f;
                if (zt < 1.0f)
                {
                    zt += 1.0f / (zapLen * sr);
                    const float f = 4200.0f * std::pow (0.018f, std::min (zt, 1.0f)) * (1.0f + ch1 * 0.5f);
                    zapPh += f / sr; zapPh -= std::floor (zapPh);
                    const float e = (1.0f - zt) * (1.0f - zt);
                    zap = std::sin (kTwoPi * zapPh) * e * zapAmp * 0.5f;
                    combOut = laserComb.read (sr / f) * e;
                }
            }
            laserComb.push (std::tanh (x * 0.4f + combOut * 0.88f));
            x += r.laser * (zap + combOut * 0.6f);
        }

        // ---- stutter / beat-repeat glitch -----------------------------------
        stutterBuf.push (x);
        if (r.stutter > 0.001f)
        {
            if (--stCounter <= 0)
            {
                stCounter = std::max (64, (int) (sr / std::max (0.3f, r.stutterRate)));
                stActive = rng.next() < r.stutter;
                const int div = 1 << (int) (rng.next() * 3.99f); // 1,2,4,8
                stSlice = std::max (128, stCounter / div);
                const float pick = rng.next();
                stSpeed = pick < 0.6f ? 1.0f : (pick < 0.75f ? 2.0f : (pick < 0.9f ? 0.5f : -1.0f));
                if (r.stutter < 0.5f) stSpeed = 1.0f;
                stElapsed = 0;
            }
            if (stActive)
            {
                float idx = std::fmod ((float) stElapsed * stSpeed, (float) stSlice);
                if (idx < 0) idx += (float) stSlice;
                const float d = (float) stElapsed + (float) stSlice - idx;
                const float edge = std::min (1.0f, std::min (idx, (float) stSlice - idx) / 64.0f);
                x = stutterBuf.read (d) * edge;
            }
            ++stElapsed;
        }
        else stActive = false;

        // ---- pitch voices --------------------------------------------------
        if (r.pitchMix > 0.001f)
        {
            float y = ps1.process (x, semis (r.pitchSemi + ch1 * 0.6f));
            if (std::abs (r.pitch2Semi) > 0.01f)
                y = y * 0.65f + ps2.process (x, semis (r.pitch2Semi + ch2 * 0.6f)) * 0.65f;
            x = x * (1.0f - 0.6f * r.pitchMix) + y * r.pitchMix;
        }

        // ---- stereo modulation (chorus/flanger/phaser) ---------------------
        float L = x, R = x;
        if (r.modType == 1)
        {
            modL.push (L); modR.push (R);
            const float base = 0.007f * sr, dep = r.modDepth * 0.006f * sr;
            const float wl = modL.read (base + dep * (1 + lfo) + ch1 * 0.002f * sr);
            const float wr = modR.read (base + dep * (1 + lfoQ) + ch2 * 0.002f * sr);
            L = lerp (L, (L + wl) * 0.75f, r.modMix * 2.0f > 1 ? 1.0f : r.modMix * 2.0f);
            R = lerp (R, (R + wr) * 0.75f, r.modMix * 2.0f > 1 ? 1.0f : r.modMix * 2.0f);
        }
        else if (r.modType == 2)
        {
            const float base = 0.0003f * sr, dep = r.modDepth * 0.0045f * sr;
            const float wl = modL.read (base + dep * (0.5f + 0.5f * lfo));
            const float wr = modR.read (base + dep * (0.5f + 0.5f * lfoQ));
            modL.push (std::tanh (L + wl * r.modFb));
            modR.push (std::tanh (R + wr * r.modFb));
            L = (L + wl) * 0.65f; R = (R + wr) * 0.65f;
        }
        else if (r.modType == 3)
        {
            auto coef = [this] (float fc) { const float t = std::tan (kPi * std::min (fc, sr * 0.45f) / sr); return (t - 1) / (t + 1); };
            const float aL = coef (250.0f * std::pow (2.0f, (0.5f + 0.5f * lfo) * r.modDepth * 4.5f + ch1));
            const float aR = coef (250.0f * std::pow (2.0f, (0.5f + 0.5f * lfoQ) * r.modDepth * 4.5f + ch2));
            float yl = L + phFbL * r.modFb, yr = R + phFbR * r.modFb;
            for (int s = 0; s < 6; ++s)
            {
                float o = aL * yl + apL[s]; apL[s] = yl - aL * o; yl = o;
                o = aR * yr + apR[s]; apR[s] = yr - aR * o; yr = o;
            }
            phFbL = std::tanh (yl); phFbR = std::tanh (yr);
            L = (L + yl) * 0.6f; R = (R + yr) * 0.6f;
        }

        // ---- echo ------------------------------------------------------------
        timeSm += (r.delayTime - timeSm) * 0.0005f;
        {
            const float tS = std::min (4.0f, std::max (0.01f, timeSm)) * sr * (1.0f + ch2 * 0.04f);
            float yL, yR;
            if (r.reverse)
            {
                revPh += 1.0f / tS; if (revPh >= 1) revPh -= 1;
                float p2 = revPh + 0.5f; if (p2 >= 1) p2 -= 1;
                const float s1 = std::sin (kPi * revPh), s2 = std::sin (kPi * p2);
                yL = dL.read (1 + 2 * revPh * tS) * s1 * s1 + dL.read (1 + 2 * p2 * tS) * s2 * s2;
                yR = dR.read (1 + 2 * p2 * tS) * s1 * s1 + dR.read (1 + 2 * revPh * tS) * s2 * s2;
            }
            else
            {
                yL = dL.read (tS);
                yR = dR.read (tS * (1.0f + 0.013f * (1.0f - r.pingpong)));
            }
            float fL = yL, fR = yR;
            if (std::abs (r.delayPitch) > 0.01f)
            {
                const float ratio = semis (r.delayPitch);
                fL = psDL.process (fL, ratio); fR = psDR.process (fR, ratio);
            }
            if (std::abs (r.delayShiftHz) > 0.01f)
            {
                fL = fsDL.process (fL, r.delayShiftHz, sr);
                fR = fsDR.process (fR, r.delayShiftHz, sr);
            }
            echoLpL += (fL - echoLpL) * 0.45f; echoLpR += (fR - echoLpR) * 0.45f;
            const float fb = std::min (r.delayFb, 0.97f), pp = r.pingpong;
            const float nL = L + fb * ((1 - pp) * echoLpL + pp * echoLpR);
            const float nR = R * (1 - pp) + fb * ((1 - pp) * echoLpR + pp * echoLpL);
            dL.push (std::tanh (nL)); dR.push (std::tanh (nR));
            if (r.delayMix > 0.001f)
            {
                L = L * (1 - 0.3f * r.delayMix) + yL * r.delayMix;
                R = R * (1 - 0.3f * r.delayMix) + yR * r.delayMix;
            }
        }

        // ---- reverb + shimmer ---------------------------------------------
        if (r.verbMix > 0.001f || freeze)
        {
            float inL = L, inR = R;
            if (r.shimmer > 0.001f)
            {
                const float s = shimPS.process (0.5f * (lastRevL + lastRevR), 2.0f) * r.shimmer * 0.6f;
                inL = std::tanh (inL + s); inR = std::tanh (inR + s);
            }
            float rl, rr;
            verb.process (inL, inR, r.verbSize, r.damp, freeze, rl, rr);
            lastRevL = rl; lastRevR = rr;
            const float m = freeze ? std::max (r.verbMix, 0.7f) : r.verbMix;
            L = L * (1 - 0.5f * m) + rl * m * 1.6f;
            R = R * (1 - 0.5f * m) + rr * m * 1.6f;
        }

        outL = L; outR = R;
    }

    float sr = 48000;
    Recipe cur, tgt;
    int requested = 0, active = -1;
    bool freeze = false;
    float fade = 1;
    Rng rng;

    PitchShifter ps1, ps2, shimPS, psDL, psDR;
    FreqShifter fsMain, fsDL, fsDR;
    DelayLine stutterBuf, laserComb, comb, modL, modR, dL, dR;
    SVF acid, sh, formant[3];
    Reverb verb;
    float apL[6] {}, apR[6] {};

    float lfoPh = 0, ringPh = 0, chaosCount = 0, chaosT1 = 0, chaosT2 = 0, c1 = 0, c2 = 0;
    float env = 0, envSlow = 0, held = 0, crushPh = 0;
    float shCount = 0, shTarget = 0.5f, shVal = 0.5f;
    float zt = 2, cooldown = 0, autoPh = 0, zapPh = 0, zapAmp = 0;
    int stCounter = 0, stSlice = 1024, stElapsed = 0; bool stActive = false; float stSpeed = 1;
    float timeSm = 0.35f, revPh = 0, echoFbL = 0, echoFbR = 0, echoLpL = 0, echoLpR = 0;
    float lastRevL = 0, lastRevR = 0, phFbL = 0, phFbR = 0, flFbL = 0, flFbR = 0;
    float toneL = 0, toneR = 0, dcxL = 0, dcxR = 0, dcyL = 0, dcyR = 0;
};
} // namespace sour
