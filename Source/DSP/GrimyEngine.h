// =============================================================================
//  GRIMY DRUMS - Drum Bus Processor
//  Pure C++ DSP engine (no framework dependency) so it can be unit-tested.
// =============================================================================
#pragma once

#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <array>

namespace grimy
{
constexpr double kPi = 3.14159265358979323846;

inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)  { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
template <typename T> inline T clampv (T v, T lo, T hi) { return std::min (hi, std::max (lo, v)); }

// -----------------------------------------------------------------------------
//  Parameters (real-world units)
// -----------------------------------------------------------------------------
struct EngineParams
{
    // Input / converter
    float inDriveDb   = 0.0f;    // 0..+12 dB, hits the "converter" hot, auto-compensated
    float pitchSemi   = 0.0f;    // -12..+12 st (granular, lo-fi)
    float wowPercent  = 0.0f;    // 0..3 % pitch wobble (wow & flutter)
    float bits        = 24.0f;   // 4..24 (24 = clean)
    float rateHz      = 48000.0f;// 4000..48000 (>= host rate = off)

    // Filters
    float hpfHz       = 20.0f;
    float lpfHz       = 20000.0f;
    float lpfRes      = 0.0f;    // 0..1
    int   lpfSlope    = 0;       // 0 = 12 dB/oct, 1 = 24 dB/oct
    float envToCutoff = 0.0f;    // -1..1 (velocity -> cutoff emulation)

    // Transient (envelope)
    float attackDb    = 0.0f;    // -12..+12
    float sustainDb   = 0.0f;    // -24..+12

    // EQ
    float lsFreq = 80.0f,   lsGain = 0.0f;
    float p1Freq = 100.0f,  p1Gain = 0.0f, p1Q = 1.0f;
    float p2Freq = 400.0f,  p2Gain = 0.0f, p2Q = 1.0f;
    float p3Freq = 2500.0f, p3Gain = 0.0f, p3Q = 1.0f;
    float hsFreq = 10000.0f, hsGain = 0.0f;

    // Saturation
    int   satType   = 0;         // 0 Tape, 1 Soft Clip, 2 Amp
    float satDriveDb = 0.0f;     // 0..+18
    float satMix    = 1.0f;      // 0..1

    // Compressor (GLUE)
    bool  glueOn     = true;
    float glue       = 0.5f;     // macro 0..1 (0.5 = preset threshold)
    float thresholdDb = 0.0f;    // -40..0
    float ratio      = 1.0f;     // 1..20
    float attackMs   = 10.0f;
    float releaseMs  = 100.0f;
    bool  autoRelease = false;
    float makeupDb   = 0.0f;
    float compMix    = 1.0f;     // parallel compression (0..1)
    float keyHz      = 20000.0f; // sidechain detector LPF (kick-keyed pumping), 20k = off

    // Reverb
    int   verbType   = 0;        // 0 Room, 1 Plate, 2 Spring
    float verbDecay  = 0.5f;     // s
    float verbPreMs  = 10.0f;
    float verbHpf    = 150.0f;
    float verbLpf    = 8000.0f;
    float verbMix    = 0.0f;

    // Vinyl / tape noise
    float crackle = 0.0f;        // 0..1
    float hiss    = 0.0f;        // 0..1

    bool  mono    = false;

    // Limiter
    bool  limiterOn = false;
    float limDriveDb = 0.0f;     // gain into limiter (~= gain reduction)

    // Global
    float mix      = 1.0f;
    float outDb    = 0.0f;

    // Swing groove (tempo-synced audio swing)
    bool  swingOn  = false;
    float swing    = 0.5f;       // 0.50..0.75
    int   swingRes = 0;          // 0 = 1/16, 1 = 1/8
};

struct Transport
{
    bool   playing = false;
    double bpm     = 120.0;
    double ppq     = 0.0;        // position (quarter notes) at the block start
};

// -----------------------------------------------------------------------------
//  Building blocks
// -----------------------------------------------------------------------------
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1[2] { 0, 0 }, z2[2] { 0, 0 };

    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }

    void setIdentity() { b0 = 1; b1 = b2 = a1 = a2 = 0; }

    void setPeak (double sr, double f, double q, double gainDb)
    {
        if (std::abs (gainDb) < 0.01) { setIdentity(); return; }
        f = clampv (f, 10.0, sr * 0.49);
        const double A = std::pow (10.0, gainDb / 40.0), w = 2 * kPi * f / sr;
        const double alpha = std::sin (w) / (2 * std::max (0.1, q)), c = std::cos (w);
        const double a0 = 1 + alpha / A;
        b0 = (1 + alpha * A) / a0; b1 = -2 * c / a0; b2 = (1 - alpha * A) / a0;
        a1 = -2 * c / a0;          a2 = (1 - alpha / A) / a0;
    }

    void setShelf (double sr, double f, double gainDb, bool high)
    {
        if (std::abs (gainDb) < 0.01) { setIdentity(); return; }
        f = clampv (f, 10.0, sr * 0.49);
        const double A = std::pow (10.0, gainDb / 40.0), w = 2 * kPi * f / sr;
        const double c = std::cos (w), s = std::sin (w);
        const double alpha = s / 2 * std::sqrt (2.0);   // S = 1
        const double sq = 2 * std::sqrt (A) * alpha;
        double a0;
        if (! high)
        {
            a0 = (A + 1) + (A - 1) * c + sq;
            b0 = A * ((A + 1) - (A - 1) * c + sq) / a0;
            b1 = 2 * A * ((A - 1) - (A + 1) * c) / a0;
            b2 = A * ((A + 1) - (A - 1) * c - sq) / a0;
            a1 = -2 * ((A - 1) + (A + 1) * c) / a0;
            a2 = ((A + 1) + (A - 1) * c - sq) / a0;
        }
        else
        {
            a0 = (A + 1) - (A - 1) * c + sq;
            b0 = A * ((A + 1) + (A - 1) * c + sq) / a0;
            b1 = -2 * A * ((A - 1) + (A + 1) * c) / a0;
            b2 = A * ((A + 1) + (A - 1) * c - sq) / a0;
            a1 = 2 * ((A - 1) - (A + 1) * c) / a0;
            a2 = ((A + 1) - (A - 1) * c - sq) / a0;
        }
    }

    inline float process (float x, int ch)
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return (float) y;
    }
};

// Topology-preserving SVF (Zavalishin) – modulation friendly
struct SVF
{
    double g = 0, k = 1.414, a1 = 0, a2 = 0, a3 = 0;
    double ic1[2] { 0, 0 }, ic2[2] { 0, 0 };

    void reset() { ic1[0] = ic1[1] = ic2[0] = ic2[1] = 0; }

    void set (double sr, double f, double q)
    {
        f = clampv (f, 10.0, sr * 0.48);
        g = std::tan (kPi * f / sr);
        k = 1.0 / std::max (0.3, q);
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    // returns lp, writes hp
    inline void tick (float x, int ch, float& lp, float& hp)
    {
        const double v3 = x - ic2[ch];
        const double v1 = a1 * ic1[ch] + a2 * v3;
        const double v2 = ic2[ch] + a2 * ic1[ch] + a3 * v3;
        ic1[ch] = 2 * v1 - ic1[ch];
        ic2[ch] = 2 * v2 - ic2[ch];
        lp = (float) v2;
        hp = (float) (x - k * v1 - v2);
    }
};

struct OnePoleLP
{
    float a = 0, z[2] { 0, 0 };
    void set (double sr, double f) { a = (float) std::exp (-2 * kPi * clampv (f, 5.0, sr * 0.49) / sr); }
    void reset() { z[0] = z[1] = 0; }
    inline float process (float x, int ch) { z[ch] = x + a * (z[ch] - x); return z[ch]; }
};

struct DelayLine
{
    std::vector<float> buf;
    int mask = 0, w = 0;

    void prepare (int minSize)
    {
        int n = 1; while (n < minSize) n <<= 1;
        buf.assign ((size_t) n, 0.0f); mask = n - 1; w = 0;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
    inline void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    // d = delay in samples (>= 1 means the most recent pushed sample is d=1)
    inline float read (double d) const
    {
        d = clampv (d, 1.0, (double) mask - 2);
        const double rp = (double) w - d;
        const int i0 = (int) std::floor (rp);
        const float fr = (float) (rp - i0);
        const float s0 = buf[(size_t) (i0 & mask)], s1 = buf[(size_t) ((i0 + 1) & mask)];
        return s0 + fr * (s1 - s0);
    }
};

// -----------------------------------------------------------------------------
//  Reverb: 4-line FDN with diffusers; Room / Plate / Spring flavours
// -----------------------------------------------------------------------------
class SmallVerb
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto& l : lines) l.prepare ((int) (0.2 * sr) + 4);
        for (auto& a : diff)  a.prepare ((int) (0.05 * sr) + 4);
        pre.prepare ((int) (0.25 * sr) + 4);
        reset();
    }

    void reset()
    {
        for (auto& l : lines) l.reset();
        for (auto& a : diff)  a.reset();
        pre.reset(); inHp.reset(); inLp.reset();
        for (auto& d : damp) d.reset();
    }

    void configure (int type, float decayS, float preMs, float hpf, float lpf)
    {
        static const double room[4]   { 0.0193, 0.0239, 0.0287, 0.0331 };
        static const double plate[4]  { 0.0297, 0.0371, 0.0411, 0.0437 };
        static const double spring[4] { 0.0401, 0.0457, 0.0519, 0.0611 };
        const double* L = type == 0 ? room : (type == 1 ? plate : spring);
        for (int i = 0; i < 4; ++i)
        {
            len[i] = L[i] * sr;
            fb[i]  = std::pow (10.0, -3.0 * L[i] / std::max (0.05f, decayS));
        }
        static const double dRoom[4]   { 0.0047, 0.0036, 0.0127, 0.0093 };
        static const double dSpring[4] { 0.0013, 0.0017, 0.0021, 0.0029 };
        const double* D = type == 2 ? dSpring : dRoom;
        for (int i = 0; i < 4; ++i) dlen[i] = D[i] * sr;
        dcoef = type == 1 ? 0.7f : (type == 2 ? 0.75f : 0.6f);
        predelay = std::max (1.0, preMs * 0.001 * sr);
        inHp.set (sr, hpf, 0.707);
        inLp.set (sr, std::min (lpf, type == 2 ? 3500.0f : 20000.0f), 0.707);
        for (auto& d : damp) d.set (sr, type == 1 ? 9000.0 : (type == 2 ? 3000.0 : 6000.0));
    }

    // mono in -> stereo out
    inline void process (float in, float& outL, float& outR)
    {
        float lp, hp;
        inHp.tick (in, 0, lp, hp);
        float x = hp;
        inLp.tick (x, 1, lp, hp);
        x = lp;
        pre.push (x);
        x = pre.read (predelay);

        for (int i = 0; i < 4; ++i)        // series allpass diffusers
        {
            const float d = diff[(size_t) i].read (dlen[i]);
            const float v = x + dcoef * d;
            diff[(size_t) i].push (v);
            x = d - dcoef * v;
        }

        float o[4];
        for (int i = 0; i < 4; ++i) o[i] = damp[(size_t) i].process (lines[(size_t) i].read (len[i]), 0);
        // Householder 4x4
        const float s = 0.5f * (o[0] + o[1] + o[2] + o[3]);
        for (int i = 0; i < 4; ++i)
            lines[(size_t) i].push ((float) (fb[i] * (o[i] - s)) + x * 0.5f);

        outL = 0.6f * (o[0] + o[2]);
        outR = 0.6f * (o[1] + o[3]);
    }

private:
    double sr = 44100;
    std::array<DelayLine, 4> lines, diff;
    DelayLine pre;
    double len[4] {}, fb[4] {}, dlen[4] {}, predelay = 1;
    float dcoef = 0.6f;
    SVF inHp, inLp;
    std::array<OnePoleLP, 4> damp;
};

// -----------------------------------------------------------------------------
//  Granular pitch shifter (2 crossfaded taps) – classic sampler-ish artifacts
// -----------------------------------------------------------------------------
class PitchShifter
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        window = 0.060 * sr;
        for (auto& d : dl) d.prepare ((int) (window * 2.5) + 8);
        reset();
    }
    void reset() { for (auto& d : dl) d.reset(); phase = 0; }

    inline void process (float* s, int numCh, float semis)
    {
        const double ratio = std::pow (2.0, semis / 12.0);
        phase += (1.0 - ratio) / window;
        phase -= std::floor (phase);
        const double ph2 = std::fmod (phase + 0.5, 1.0);
        const float g1 = (float) std::sin (kPi * phase), g2 = (float) std::sin (kPi * ph2);
        for (int c = 0; c < numCh; ++c)
        {
            dl[(size_t) c].push (s[c]);
            s[c] = g1 * dl[(size_t) c].read (1.0 + phase * window)
                 + g2 * dl[(size_t) c].read (1.0 + ph2 * window);
        }
    }

private:
    double sr = 44100, window = 2000, phase = 0;
    std::array<DelayLine, 2> dl;
};

// -----------------------------------------------------------------------------
//  The engine
// -----------------------------------------------------------------------------
class GrimyEngine
{
public:
    void prepare (double sampleRate, int /*maxBlock*/)
    {
        sr = sampleRate;
        pitch.prepare (sr);
        for (auto& d : wowDl)   d.prepare ((int) (0.05 * sr) + 8);
        for (auto& d : swingDl) d.prepare ((int) (1.0 * sr) + 8);
        verb.prepare (sr);
        reset();
    }

    void reset()
    {
        pitch.reset();
        for (auto& d : wowDl) d.reset();
        for (auto& d : swingDl) d.reset();
        verb.reset();
        hpf.reset(); lpfA.reset(); lpfB.reset();
        ls.reset(); p1.reset(); p2.reset(); p3.reset(); hs.reset();
        keyLp.reset(); tapeLp.reset(); ampHp.reset(); ampLp.reset(); hissLp.reset();
        holdPhase = 1.0; held[0] = held[1] = 0;
        envFilt = 0; tFast = tSlow = sShort = sLong = 0;
        compEnvDb = 0; compSlowDb = 0; limGain = 1;
        wowPh1 = wowPh2 = 0;
        swingW = 0;
        crackEnv = 0; crackVal = 0;
        smoothMix = -1; smoothOut = -1;
    }

    float getGainReductionDb() const { return lastGrDb; }

    void process (float* const* ch, int numCh, int n, const EngineParams& p, const Transport& tr)
    {
        numCh = std::min (numCh, 2);
        if (numCh <= 0 || n <= 0) return;

        updateCoefficients (p);

        const float inG     = dbToGain (p.inDriveDb);
        const bool  doPitch = std::abs (p.pitchSemi) > 0.01f;
        const bool  doWow   = p.wowPercent > 0.001f;
        const bool  doBits  = p.bits < 23.5f;
        const bool  doRate  = p.rateHz < sr * 0.98;
        const float q       = std::pow (2.0f, p.bits - 1.0f);
        const double holdInc = p.rateHz / sr;
        const bool  doTrans = std::abs (p.attackDb) > 0.01f || std::abs (p.sustainDb) > 0.01f;
        const float satG    = dbToGain (p.satDriveDb);
        const bool  doSat   = p.satMix > 0.001f && (p.satDriveDb > 0.01f || p.satType == 1);
        const bool  doComp  = p.glueOn && p.ratio > 1.01f;
        const float thr     = p.thresholdDb + 24.0f * (0.5f - p.glue);   // GLUE macro: +-12 dB
        const float makeup  = dbToGain (p.makeupDb + (p.glue - 0.5f) * 0.25f * 24.0f * (1.0f - 1.0f / std::max (1.0f, p.ratio)));
        const bool  doVerb  = p.verbMix > 0.001f;
        const bool  doLim   = p.glueOn && p.limiterOn;
        const float limIn   = dbToGain (p.limDriveDb);
        const float ceilG   = dbToGain (-0.3f);

        // wow & flutter: delay excursion that yields the requested pitch deviation
        const double wowF1 = 0.55, wowF2 = 5.8;
        const double dev   = p.wowPercent * 0.01;
        const double amp1  = (dev * 0.8) / (2 * kPi * wowF1) * sr;
        const double amp2  = (dev * 0.2) / (2 * kPi * wowF2) * sr;
        const double wowCentre = amp1 + amp2 + 2.0;

        // compressor time constants
        const float atkC = std::exp (-1.0f / (float) (std::max (0.05f, p.attackMs) * 0.001 * sr));
        const float relC = std::exp (-1.0f / (float) (std::max (5.0f, p.releaseMs) * 0.001 * sr));
        const float relSlow = std::exp (-1.0f / (float) (std::max (5.0f, p.releaseMs * 6.0f) * 0.001 * sr));
        const float limRel = std::exp (-1.0f / (float) (0.08 * sr));

        // transient followers
        const float c1ms   = std::exp (-1.0f / (float) (0.0005 * sr));
        const float c20ms  = std::exp (-1.0f / (float) (0.020 * sr));
        const float c40ms  = std::exp (-1.0f / (float) (0.040 * sr));
        const float c250ms = std::exp (-1.0f / (float) (0.250 * sr));
        const float envFC  = std::exp (-1.0f / (float) (0.060 * sr));

        // smoothing of mix / output
        const float tgtMix = clampv (p.mix, 0.0f, 1.0f), tgtOut = dbToGain (p.outDb);
        if (smoothMix < 0) { smoothMix = tgtMix; smoothOut = tgtOut; }
        const float smC = std::exp (-1.0f / (float) (0.02 * sr));

        // swing
        const double ppqPerSample = tr.bpm / (60.0 * sr);
        const double period = p.swingRes == 0 ? 0.5 : 1.0;                   // ppq per pair
        const double swingDelaySamples = (clampv (p.swing, 0.5f, 0.75f) - 0.5) * period * 60.0 / std::max (20.0, tr.bpm) * sr;
        const double leadPhase = (0.003 * tr.bpm / 60.0) / period;           // 3 ms lead in phase units
        const float  swingSlew = (float) (1.0 / (0.003 * sr));
        const bool   doSwing = p.swingOn && tr.playing && p.swing > 0.501f && tr.bpm > 1.0;

        float gr = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            float s[2], dry[2];
            for (int c = 0; c < 2; ++c)
                s[c] = dry[c] = ch[std::min (c, numCh - 1)][i];

            // 1. Input drive into the "converter" (soft clip, compensated)
            if (p.inDriveDb > 0.01f)
                for (int c = 0; c < 2; ++c) s[c] = std::tanh (s[c] * inG) / inG;

            // 2. Pitch (resample emulation)
            if (doPitch) pitch.process (s, 2, p.pitchSemi);

            // 3. Wow & flutter
            if (doWow)
            {
                wowPh1 += wowF1 / sr; if (wowPh1 >= 1) wowPh1 -= 1;
                wowPh2 += wowF2 / sr; if (wowPh2 >= 1) wowPh2 -= 1;
                const double d = wowCentre + amp1 * std::sin (2 * kPi * wowPh1) + amp2 * std::sin (2 * kPi * wowPh2);
                for (int c = 0; c < 2; ++c) { wowDl[(size_t) c].push (s[c]); s[c] = wowDl[(size_t) c].read (d); }
            }

            // 4. Sample-rate reduction + bit depth (no anti-alias filter -> aliasing "ring")
            if (doRate)
            {
                holdPhase += holdInc;
                if (holdPhase >= 1.0)
                {
                    holdPhase -= 1.0;
                    for (int c = 0; c < 2; ++c) held[c] = doBits ? std::round (s[c] * q) / q : s[c];
                }
                s[0] = held[0]; s[1] = held[1];
            }
            else if (doBits)
            {
                for (int c = 0; c < 2; ++c) s[c] = std::round (s[c] * q) / q;
            }

            // 5. Filters (HPF -> LPF, LPF cutoff can follow the envelope)
            if (p.envToCutoff != 0.0f && (i & 15) == 0)
            {
                const float e = std::min (1.0f, envFilt * 2.0f);
                const double f = lpfBase * std::pow (2.0, p.envToCutoff * 3.0 * e);
                lpfA.set (sr, f, lpfQA);
                if (p.lpfSlope == 1) lpfB.set (sr, f, lpfQB);
            }
            for (int c = 0; c < 2; ++c)
            {
                float lp, hp;
                if (doHpf) { hpf.tick (s[c], c, lp, hp); s[c] = hp; }
                if (doLpf)
                {
                    lpfA.tick (s[c], c, lp, hp); s[c] = lp;
                    if (p.lpfSlope == 1) { lpfB.tick (s[c], c, lp, hp); s[c] = lp; }
                }
            }
            {
                const float a = std::max (std::abs (dry[0]), std::abs (dry[1]));
                envFilt = a > envFilt ? a : envFC * envFilt + (1 - envFC) * a;
            }

            // 6. Transient shaper (sampler envelope emulation)
            if (doTrans)
            {
                const float a = 0.5f * (std::abs (s[0]) + std::abs (s[1])) + 1.0e-9f;
                tFast  = a > tFast  ? c1ms  * tFast  + (1 - c1ms)  * a : c40ms  * tFast  + (1 - c40ms)  * a;
                tSlow  = a > tSlow  ? c20ms * tSlow  + (1 - c20ms) * a : c40ms  * tSlow  + (1 - c40ms)  * a;
                sShort = a > sShort ? a : c40ms  * sShort + (1 - c40ms)  * a;
                sLong  = a > sLong  ? a : c250ms * sLong  + (1 - c250ms) * a;
                const float tr01 = clampv (tFast / (tSlow + 1.0e-9f) - 1.0f, 0.0f, 1.0f);
                const float su01 = clampv (1.0f - sShort / (sLong + 1.0e-9f), 0.0f, 1.0f);
                const float g = dbToGain (p.attackDb * tr01 + p.sustainDb * su01);
                s[0] *= g; s[1] *= g;
            }

            // 7. EQ
            for (int c = 0; c < 2; ++c)
            {
                float x = s[c];
                x = ls.process (x, c); x = p1.process (x, c); x = p2.process (x, c);
                x = p3.process (x, c); x = hs.process (x, c);
                s[c] = x;
            }

            // 8. Saturation
            if (doSat)
            {
                for (int c = 0; c < 2; ++c)
                {
                    const float x = s[c];
                    float y;
                    if (p.satType == 0)        // Tape: asymmetric tanh + HF softening
                    {
                        const float b = 0.08f;
                        y = (std::tanh (x * satG + b) - std::tanh (b)) / std::sqrt (satG);
                        y = tapeLp.process (y, c);
                    }
                    else if (p.satType == 1)   // Soft clipper
                    {
                        const float v = x * satG;
                        y = (v >  1.0f ?  2.0f / 3.0f : v < -1.0f ? -2.0f / 3.0f : v - v * v * v / 3.0f) * 1.5f / satG;
                        y = std::max (y, -std::abs (x) * 4.0f);
                    }
                    else                        // Amp / SansAmp style
                    {
                        float lp, hp;
                        ampHp.tick (x, c, lp, hp);
                        const float v = hp * satG * 2.0f;
                        y = (v > 0 ? std::tanh (v) : std::tanh (v * 0.6f) / 0.6f) * 0.5f;
                        ampLp.tick (y, c, lp, hp);
                        y = lp / std::sqrt (satG);
                    }
                    s[c] = x + p.satMix * (y - x);
                }
            }

            // 9. GLUE compressor (stereo linked, optional kick-keyed detector, parallel mix)
            if (doComp)
            {
                float k0 = s[0], k1 = s[1];
                if (doKey) { k0 = keyLp.process (k0, 0); k1 = keyLp.process (k1, 1); }
                const float lvl = gainToDb (std::max (std::abs (k0), std::abs (k1)));
                const float over = lvl - thr, knee = 6.0f;
                float red;
                if (over <= -knee * 0.5f) red = 0.0f;
                else if (over >= knee * 0.5f) red = over * (1.0f - 1.0f / p.ratio);
                else { const float t = over + knee * 0.5f; red = (1.0f - 1.0f / p.ratio) * t * t / (2.0f * knee); }

                if (red > compEnvDb) compEnvDb = atkC * compEnvDb + (1 - atkC) * red;
                else
                {
                    if (p.autoRelease)
                    {
                        compSlowDb = red > compSlowDb ? 0.999f * compSlowDb + 0.001f * red : relSlow * compSlowDb + (1 - relSlow) * red;
                        const float fast = relC * compEnvDb + (1 - relC) * red;
                        compEnvDb = std::max (fast, compSlowDb * 0.7f);
                    }
                    else compEnvDb = relC * compEnvDb + (1 - relC) * red;
                }
                const float g = dbToGain (-compEnvDb) * makeup;
                gr = std::max (gr, compEnvDb);
                for (int c = 0; c < 2; ++c) s[c] = s[c] + p.compMix * (s[c] * g - s[c]);
            }

            // 10. Reverb (send from bus, added back)
            if (doVerb)
            {
                float rl, rr;
                verb.process (0.5f * (s[0] + s[1]), rl, rr);
                s[0] += p.verbMix * rl; s[1] += p.verbMix * rr;
            }

            // 11. Vinyl crackle & hiss
            if (p.crackle > 0.0f || p.hiss > 0.0f)
            {
                const float density = p.crackle * 25.0f / (float) sr;
                if (rnd01() < density) { crackVal = (rnd01() * 2 - 1) * (0.02f + 0.08f * rnd01()) * p.crackle; crackEnv = 1.0f; }
                const float cr = crackVal * crackEnv * (rnd01() * 2 - 1);
                crackEnv *= 0.93f;
                for (int c = 0; c < 2; ++c)
                {
                    const float h = hissLp.process ((rnd01() * 2 - 1), c) * 0.01f * p.hiss;
                    s[c] += cr + h;
                }
            }

            // 12. Mono
            if (p.mono) { const float m = 0.5f * (s[0] + s[1]); s[0] = s[1] = m; }

            // 13. Limiter (instant attack, 80 ms release, -0.3 dBFS ceiling)
            if (doLim)
            {
                s[0] *= limIn; s[1] *= limIn;
                const float pk = std::max (std::abs (s[0]), std::abs (s[1]));
                const float need = pk > ceilG ? ceilG / pk : 1.0f;
                limGain = need < limGain ? need : limRel * limGain + (1 - limRel) * need;
                s[0] *= limGain; s[1] *= limGain;
            }

            // 14. Dry/Wet + output
            smoothMix = smC * smoothMix + (1 - smC) * tgtMix;
            smoothOut = smC * smoothOut + (1 - smC) * tgtOut;
            for (int c = 0; c < 2; ++c) s[c] = (dry[c] + smoothMix * (s[c] - dry[c])) * smoothOut;

            // 15. Swing groove: off-beat 16ths (or 8ths) are delayed onto the swing grid
            {
                float target = 0.0f;
                if (doSwing)
                {
                    const double pos = tr.ppq + i * ppqPerSample;
                    double ph = std::fmod (pos, period) / period; if (ph < 0) ph += 1.0;
                    if (ph >= 0.5 - leadPhase && ph < 1.0 - leadPhase) target = 1.0f;
                }
                swingW += clampv (target - swingW, -swingSlew, swingSlew);
                for (int c = 0; c < 2; ++c)
                {
                    swingDl[(size_t) c].push (s[c]);
                    if (swingW > 0.0f)
                    {
                        const float d = swingDl[(size_t) c].read (1.0 + swingDelaySamples);
                        s[c] = s[c] + swingW * (d - s[c]);
                    }
                }
            }

            for (int c = 0; c < numCh; ++c)
                ch[c][i] = std::isfinite (s[c]) ? s[c] : 0.0f;
        }

        lastGrDb = gr;
    }

private:
    void updateCoefficients (const EngineParams& p)
    {
        doHpf = p.hpfHz > 21.0f;
        hpf.set (sr, p.hpfHz, 0.707);

        doLpf = p.lpfHz < 19900.0f || p.envToCutoff != 0.0f;
        const double resQ = 0.707 * std::pow (10.0, clampv (p.lpfRes, 0.0f, 1.0f) * 1.0);
        lpfQA = p.lpfSlope == 1 ? 0.54 : resQ;
        lpfQB = resQ * 1.3;
        lpfBase = p.lpfHz;
        lpfA.set (sr, lpfBase, lpfQA);
        lpfB.set (sr, lpfBase, lpfQB);

        ls.setShelf (sr, p.lsFreq, p.lsGain, false);
        p1.setPeak (sr, p.p1Freq, p.p1Q, p.p1Gain);
        p2.setPeak (sr, p.p2Freq, p.p2Q, p.p2Gain);
        p3.setPeak (sr, p.p3Freq, p.p3Q, p.p3Gain);
        hs.setShelf (sr, p.hsFreq, p.hsGain, true);

        doKey = p.keyHz < 19000.0f;
        keyLp.set (sr, p.keyHz);
        tapeLp.set (sr, 15000.0);
        ampHp.set (sr, 90.0, 0.707);
        ampLp.set (sr, 5500.0, 0.8);
        hissLp.set (sr, 6000.0);

        if (p.verbType != lastVerbType || p.verbDecay != lastVerb[0] || p.verbPreMs != lastVerb[1]
            || p.verbHpf != lastVerb[2] || p.verbLpf != lastVerb[3])
        {
            verb.configure (p.verbType, p.verbDecay, p.verbPreMs, p.verbHpf, p.verbLpf);
            lastVerbType = p.verbType;
            lastVerb[0] = p.verbDecay; lastVerb[1] = p.verbPreMs; lastVerb[2] = p.verbHpf; lastVerb[3] = p.verbLpf;
        }
    }

    inline float rnd01() { rng = rng * 1664525u + 1013904223u; return (float) (rng >> 8) / 16777216.0f; }

    double sr = 44100;
    PitchShifter pitch;
    std::array<DelayLine, 2> wowDl, swingDl;
    SmallVerb verb;

    SVF hpf, lpfA, lpfB, ampHp, ampLp;
    Biquad ls, p1, p2, p3, hs;
    OnePoleLP keyLp, tapeLp, hissLp;
    bool doHpf = false, doLpf = false, doKey = false;
    double lpfQA = 0.707, lpfQB = 0.707, lpfBase = 20000;

    double holdPhase = 1.0; float held[2] { 0, 0 };
    float envFilt = 0, tFast = 0, tSlow = 0, sShort = 0, sLong = 0;
    float compEnvDb = 0, compSlowDb = 0, limGain = 1, lastGrDb = 0;
    double wowPh1 = 0, wowPh2 = 0;
    float swingW = 0;
    float crackEnv = 0, crackVal = 0;
    float smoothMix = -1, smoothOut = -1;
    uint32_t rng = 22222u;

    int lastVerbType = -1; float lastVerb[4] { -1, -1, -1, -1 };
};

} // namespace grimy
