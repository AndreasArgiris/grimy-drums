// Offline test: renders a synthetic 90 BPM drum loop through every factory preset.
#include "../Source/Presets.h"
#include <cstdio>
#include <cstdlib>

using namespace grimy;

static std::vector<float> makeLoop (double sr, double bpm, int bars)
{
    const int n = (int) (sr * 60.0 / bpm * 4 * bars);
    std::vector<float> x ((size_t) n, 0.0f);
    uint32_t r = 1;
    auto rnd = [&] { r = r * 1664525u + 1013904223u; return (float) (r >> 8) / 16777216.0f * 2 - 1; };
    const double s16 = sr * 60.0 / bpm / 4;
    for (int step = 0; step < bars * 16; ++step)
    {
        const int st = (int) (step * s16);
        const int pos = step % 16;
        if (pos == 0 || pos == 10)      // kick
            for (int i = 0; i < (int) (0.4 * sr) && st + i < n; ++i)
            { const double t = i / sr; x[(size_t) (st + i)] += 0.8f * (float) (std::sin (2 * kPi * (50 + 120 * std::exp (-t * 30)) * t) * std::exp (-t * 7)); }
        if (pos == 4 || pos == 12)      // snare
            for (int i = 0; i < (int) (0.25 * sr) && st + i < n; ++i)
            { const double t = i / sr; x[(size_t) (st + i)] += 0.5f * (float) ((rnd() * 0.8 + 0.4 * std::sin (2 * kPi * 190 * t)) * std::exp (-t * 18)); }
        for (int i = 0; i < (int) (0.05 * sr) && st + i < n; ++i)   // hats every 16th
        { const double t = i / sr; x[(size_t) (st + i)] += (pos % 2 ? 0.12f : 0.2f) * rnd() * (float) std::exp (-t * 90); }
    }
    return x;
}

int main()
{
    const double sr = 44100, bpm = 90;
    const auto loop = makeLoop (sr, bpm, 4);
    const int n = (int) loop.size(), block = 512;
    int failures = 0;

    // validate preset tables
    const auto* defs = paramDefs();
    for (auto& p : factoryPresets())
        for (auto& kv : p.values)
        {
            const int idx = paramIndex (kv.first);
            if (idx < 0) { std::printf ("BAD KEY %s in %s\n", kv.first, p.name); ++failures; continue; }
            if (kv.second < defs[idx].min || kv.second > defs[idx].max)
            { std::printf ("OUT OF RANGE %s=%g in %s\n", kv.first, kv.second, p.name); ++failures; }
        }

    auto peakRms = [] (const std::vector<float>& v, float& pk, float& rms)
    { pk = 0; double s = 0; for (float f : v) { pk = std::max (pk, std::abs (f)); s += f * f; } rms = (float) std::sqrt (s / v.size()); };

    float inPk, inRms; peakRms (loop, inPk, inRms);
    std::printf ("input: peak %.1f dB  rms %.1f dB\n", gainToDb (inPk), gainToDb (inRms));

    for (int pi = 0; pi < (int) factoryPresets().size(); ++pi)
    {
        float vals[NumParams]; presetValues (pi, vals);
        EngineParams ep; valuesToEngine (vals, ep);

        GrimyEngine eng; eng.prepare (sr, block);
        std::vector<float> L (loop), R (loop);
        float maxGr = 0;
        for (int s0 = 0; s0 < n; s0 += block)
        {
            const int len = std::min (block, n - s0);
            float* ch[2] { L.data() + s0, R.data() + s0 };
            Transport tr; tr.playing = true; tr.bpm = bpm; tr.ppq = s0 * bpm / 60.0 / sr;
            eng.process (ch, 2, len, ep, tr);
            maxGr = std::max (maxGr, eng.getGainReductionDb());
        }
        bool finite = true; for (float f : L) if (! std::isfinite (f)) finite = false;
        float pk, rms; peakRms (L, pk, rms);
        const bool ok = finite && pk < 4.0f && rms > 1e-4f;
        if (! ok) ++failures;
        std::printf ("%-38s peak %6.1f dB  rms %6.1f dB  GR %4.1f dB  %s\n",
                     factoryPresets()[(size_t) pi].name, gainToDb (pk), gainToDb (rms), maxGr, ok ? "OK" : "FAIL");
    }

    // swing check: an impulse on the 2nd 16th (offbeat) should move by (0.6-0.5)*0.5 beat
    {
        EngineParams ep; ep.swingOn = true; ep.swing = 0.60f;
        GrimyEngine eng; eng.prepare (sr, block);
        const double s16 = sr * 60.0 / bpm / 4;
        std::vector<float> x ((size_t) (s16 * 8), 0.0f);
        x[(size_t) (s16 * 1)] = 1.0f; x[(size_t) (s16 * 2)] = 1.0f;   // offbeat + onbeat
        std::vector<float> y (x);
        for (int s0 = 0; s0 < (int) y.size(); s0 += block)
        {
            const int len = std::min (block, (int) y.size() - s0);
            float* ch[2] { y.data() + s0, y.data() + s0 };
            Transport tr; tr.playing = true; tr.bpm = bpm; tr.ppq = s0 * bpm / 60.0 / sr;
            eng.process (ch, 1, len, ep, tr);
        }
        int found[2] { -1, -1 }, k = 0;
        for (int i = 0; i < (int) y.size() && k < 2; ++i) if (std::abs (y[(size_t) i]) > 0.5f) { found[k++] = i; i += 100; }
        const int expectedOff = (int) (s16 * 1 + 0.10 * 2 * s16);
        std::printf ("swing 60%%: offbeat hit at %d (expected ~%d), onbeat at %d (expected %d)\n",
                     found[0], expectedOff, found[1], (int) (s16 * 2));
        if (std::abs (found[0] - expectedOff) > 2 || std::abs (found[1] - (int) (s16 * 2)) > 2) ++failures;
    }

    std::printf (failures ? "FAILURES: %d\n" : "ALL OK\n", failures);
    return failures ? 1 : 0;
}
