// =============================================================================
//  GRIMY DRUMS - factory presets
//  Πηγή: "ΜΕΡΟΣ Α: Κλασικά Drum Machines, Samplers & Master Kit" και
//        "ΜΕΡΟΣ Β: Έτοιμα Genre & Producer Presets".
//  Τιμές σε πραγματικές μονάδες (Hz, dB, %, ms, st). Ό,τι δεν δηλώνεται = default.
// =============================================================================
#pragma once
#include "ParamDefs.h"
#include <vector>
#include <utility>

namespace grimy
{
struct FactoryPreset
{
    int section;              // 0 = Μέρος Α, 1 = Μέρος Β
    const char* name;
    const char* description;  // μία γραμμή κάτω από τον selector
    const char* notes;        // οι πλήρεις ρυθμίσεις όπως στο αρχείο
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> presets = {

    // ------------------------------------------------------------------ ΜΕΡΟΣ Α
    { 0, "E-mu SP-1200 (1987)",
      u8"Τραχύς, μεταλλικός, επιθετικός",
      u8"• Bit / Rate: 12-bit / 26.04 kHz (ή Bitcrush 10–11 bits, Decimator 4.0)\n"
      u8"• Pitch Trick: +6 st → Resample → -6 st\n"
      u8"• LPF Filter: Cutoff 6.5 kHz | Resonance 15%\n"
      u8"• Swing / Timing: 55% (1/16) | Snare -3 ticks\n"
      u8"• Input Drive: +4 dB (soft clip στους μετατροπείς)\n\n"
      u8"Στο plugin: το Pitch Trick (+6 st → 26.04 kHz → -6 st) δίνει ενεργό rate 26.04/√2 = 18.41 kHz, "
      u8"γι' αυτό RATE = 18.41 kHz. Τα -3 ticks του snare μπαίνουν στο κανάλι του snare στο FL.",
      { { "bits", 12 }, { "rate", 18410 }, { "lpf", 6500 }, { "lpfRes", 15 },
        { "swing", 55 }, { "swingOn", 1 }, { "inDrive", 4 } } },

    { 0, "Akai MPC60 / MkII (1988)",
      u8"Ζεστός, παχύς, «ανθρώπινο» groove",
      u8"• Bit / Rate: 12-bit / 40 kHz\n"
      u8"• Swing / Timing: 59%–62% (1/16) | Hats +12 ticks | Kick 0 ticks\n"
      u8"• Envelope: Attack 1.5 ms | Decay 350 ms\n"
      u8"• EQ: +2.5 dB @ 85 Hz (Shelf) | -1.5 dB @ 3.2 kHz\n\n"
      u8"Στο plugin: Swing 60%. Envelope → transient shaper (ήπιο attack, κόψιμο ουράς μετά τα ~350 ms). "
      u8"Τα +12 ticks των hats μπαίνουν στο κανάλι των hats.",
      { { "bits", 12 }, { "rate", 40000 }, { "swing", 60 }, { "swingOn", 1 },
        { "tAttack", -1.5f }, { "tSustain", -2 },
        { "lsFreq", 85 }, { "lsGain", 2.5f }, { "p3Freq", 3200 }, { "p3Gain", -1.5f }, { "p3Q", 1.0f } } },

    { 0, "Akai S900 / S950 (1986/88)",
      u8"Σκοτεινός, συμπαγές sub & βαρύ kick",
      u8"• Bit / Rate: 12-bit / Bandwidth 10–12 kHz (Kick/Bass) | 16 kHz (Snare)\n"
      u8"• 24dB LPF: Kick: Cutoff 2.2 kHz, Res 0% | Snare: Cutoff 8.5 kHz, Res 12%\n"
      u8"• Velocity Mod: Velocity → Filter Cutoff (+20%)\n"
      u8"• Input Gain: +5 dB (αναλογικός κορεσμός εισόδου)\n\n"
      u8"Στο plugin (bus): 12-bit, RATE 24 kHz (bandwidth 12 kHz), 24dB LPF 8.5 kHz / Res 12%, "
      u8"Env→Cutoff +20%. Το LPF 2.2 kHz του kick μπαίνει μόνο στο κανάλι του kick.",
      { { "bits", 12 }, { "rate", 24000 }, { "lpf", 8500 }, { "lpfRes", 12 }, { "lpfSlope", 1 },
        { "envCut", 20 }, { "inDrive", 5 } } },

    { 0, "Akai MPC3000 (1994)",
      u8"Καθαρός, δυναμικός, βαθύ punch",
      u8"• Bit / Rate: 16-bit / 44.1 kHz\n"
      u8"• Swing / Timing: 60%–64% (ή Quantize OFF)\n"
      u8"• 12dB LPF: Cutoff 13 kHz | Resonance 30%\n"
      u8"• Bus Compressor: Ratio 4:1 | Attack 12 ms | Release 100 ms | GR 3.5 dB\n\n"
      u8"Στο plugin: Swing 62%. Threshold -24 dB ≈ 3.5 dB GR σε drum bus γύρω στα -6 dBFS peak "
      u8"(ρύθμισε το GLUE μέχρι να δεις ~3.5 dB στο meter).",
      { { "bits", 16 }, { "rate", 44100 }, { "swing", 62 }, { "swingOn", 1 },
        { "lpf", 13000 }, { "lpfRes", 30 }, { "lpfSlope", 0 },
        { "compRatio", 4 }, { "compAtk", 12 }, { "compRel", 100 }, { "compThr", -24 }, { "compMakeup", 3 } } },

    { 0, "Akai MPC2000 / XL (1997/99)",
      u8"«Στεγνός», ευθύς, κοφτά chops",
      u8"• Bit / Rate: 16-bit / 44.1 kHz\n"
      u8"• Swing / Timing: 57% (1/16) | 16 Levels: Velocity (ghost notes)\n"
      u8"• Envelope / Mode: Attack 0 ms | Decay 45/100 | Voice Overlap: MONO\n"
      u8"• Time Stretch: +5% stretch σε low-res/texture mode (μεταλλικό artifact)\n"
      u8"• Console EQ: +3 dB @ 60 Hz | +2 dB @ 2.5 kHz | Preamp Drive +3 dB\n\n"
      u8"Στο plugin: Decay 45/100 → Sustain -6 dB (κοφτές ουρές). Voice Overlap MONO και 16 Levels "
      u8"ρυθμίζονται στο FL (Cut group / velocity).",
      { { "bits", 16 }, { "rate", 44100 }, { "swing", 57 }, { "swingOn", 1 },
        { "tAttack", 0 }, { "tSustain", -6 },
        { "lsFreq", 60 }, { "lsGain", 3 }, { "p3Freq", 2500 }, { "p3Gain", 2 }, { "inDrive", 3 } } },

    { 0, "Ensoniq ASR-10 / EPS-16+ (1990/92)",
      u8"Βρώμικα μεσαία, κινηματογραφικός όγκος",
      u8"• Bit / Rate: 16-bit / 29.7 kHz (ASR-10) ή 22 kHz (EPS-16+)\n"
      u8"• Saturation: Tape Sat / Soft Clipper (+4.5 dB drive)\n"
      u8"• Pitch Mod: LFO Pitch Depth 0.5% (αναλογική αστάθεια)\n"
      u8"• Snare Reverb: Room | Decay 0.35 sec | Pre-delay 15 ms | Mix 12%",
      { { "bits", 16 }, { "rate", 29700 }, { "satType", 0 }, { "satDrive", 4.5f }, { "satMix", 100 },
        { "wow", 0.5f }, { "verbType", 0 }, { "verbDecay", 0.35f }, { "verbPre", 15 }, { "verbMix", 12 } } },

    { 0, "Roland TR-808 & TR-909 (1980/83)",
      u8"Sub-bass & σκληρό punch",
      u8"• 808 Kick: Tune -5 st | Decay 75% | Tone 20% | LPF 250 Hz\n"
      u8"• 909 Kick: Tune 40% | Attack 75% | Decay 35% | Boost +3 dB @ 55 Hz\n"
      u8"• 909 Snare: Tune 50% | Tone 60% | Snappy 80%\n"
      u8"• Hi-Hats: HPF 450 Hz | LPF 11 kHz | Tape Saturation 15%\n\n"
      u8"Στο plugin: +3 dB @ 55 Hz, LPF 11 kHz, Tape Saturation 15% (mix), punch με Attack. "
      u8"Tune/Decay/Tone/Snappy είναι ρυθμίσεις του ίδιου του 808/909 (π.χ. FPC ή sampler στο FL).",
      { { "p1Freq", 55 }, { "p1Gain", 3 }, { "p1Q", 1.0f }, { "lpf", 11000 },
        { "satType", 0 }, { "satDrive", 6 }, { "satMix", 15 }, { "tAttack", 3 } } },

    { 0, "Master Drum Kit (Απόλυτο Preset)",
      u8"Kick S950+MPC60 · Snare SP-1200+2000XL · Hats SP-1200+MPC60",
      u8"• Kick (S950 + MPC60):\n"
      u8"   Pitch: -2 st | Bit/Rate: 12-bit / 12 kHz | LPF: 2.8 kHz (Res 5%)\n"
      u8"   ADSR: Attack 1 ms, Decay 320 ms | EQ: +3 dB @ 65 Hz, -3 dB @ 350 Hz | Timing: 0 ticks\n"
      u8"• Snare (SP-1200 + 2000XL):\n"
      u8"   Pitch: +1.5 st | Bit/Rate: 10-bit / 26 kHz | LPF: 10 kHz (Res 10%)\n"
      u8"   ADSR: Attack 0 ms, Decay 210 ms (MONO) | EQ: HPF 120 Hz, +2.5 dB @ 2.5 kHz | Timing: -3 ticks\n"
      u8"• Hi-Hats (SP-1200 + MPC60):\n"
      u8"   Pitch: -3 st | Bit/Rate: 12-bit / 26 kHz | Filter: HPF 350 Hz, LPF 9 kHz\n"
      u8"   Dynamics: Accent Vel 110 / Ghost Vel 70 | Group: Mute Group 1 | Timing: Swing 59% + 14 ticks\n\n"
      u8"Στο plugin (bus): 12-bit / 26 kHz, LPF 10 kHz Res 10%, +3 dB @ 65 Hz, -3 dB @ 350 Hz, "
      u8"+2.5 dB @ 2.5 kHz, Swing 59%. Για πλήρες αποτέλεσμα βάλε ένα instance σε κάθε κανάλι "
      u8"(kick/snare/hats) και πείραξε pitch/bits/rate/LPF ανά όργανο όπως παραπάνω.",
      { { "bits", 12 }, { "rate", 26000 }, { "lpf", 10000 }, { "lpfRes", 10 },
        { "lsFreq", 65 }, { "lsGain", 3 }, { "p2Freq", 350 }, { "p2Gain", -3 }, { "p2Q", 1.2f },
        { "p3Freq", 2500 }, { "p3Gain", 2.5f },
        { "tSustain", -3 }, { "swing", 59 }, { "swingOn", 1 } } },

    // ------------------------------------------------------------------ ΜΕΡΟΣ Β
    { 1, "DJ Premier (D&D Studios)",
      u8"Gang Starr, Nas, Biggie · 84–96 BPM",
      u8"• Setup Βάσης: Akai MPC60 (Sequencer/Swing) + Akai S950 (Ήχος) + DJ Mixer Gain\n"
      u8"• Tempo & Swing: 84–96 BPM | Swing 58%–62% (1/16) | Διπλά «σπαστά» kicks (16th-note ghost kicks πριν το 3)\n"
      u8"• Gain Staging: samples «καυτά» (+4 έως +6 dB) πριν μπουν στον sampler, για φυσικό analog saturation.\n"
      u8"• Kick: 12-bit / 12–14 kHz (S950) | LPF Cutoff 3 kHz | EQ: +3 dB @ 100–115 Hz, -4 έως -5 dB @ 300–400 Hz, +2 dB @ 2.5 kHz\n"
      u8"• Snare: Κοφτό, ξερό vinyl snare | 12-bit / 16 kHz | Decay 180–220 ms | EQ: HPF 110 Hz, +3 dB @ 200 Hz & +2.5 dB @ 3.5 kHz | Ελάχιστο/καθόλου reverb\n"
      u8"• Hi-Hats: 8th notes με velocity (110 / 75) | LPF 10 kHz | +10 ticks πίσω\n"
      u8"• Bus Processing: Parallel Compression (6:1, Fast Attack, Fast Release, Mix 25%) + Limiter (GR 2–3 dB)\n\n"
      u8"Στο plugin: In Drive +5 dB, 12-bit / 16 kHz, LPF 10 kHz, EQ +3 @ 108 Hz / -4.5 @ 350 Hz / +2.5 @ 3 kHz, "
      u8"Swing 60%, Parallel 6:1 Mix 25%, Limiter drive 2.5 dB, χωρίς reverb.",
      { { "inDrive", 5 }, { "bits", 12 }, { "rate", 16000 }, { "lpf", 10000 },
        { "p1Freq", 108 }, { "p1Gain", 3 }, { "p1Q", 1.2f },
        { "p2Freq", 350 }, { "p2Gain", -4.5f }, { "p2Q", 1.2f },
        { "p3Freq", 3000 }, { "p3Gain", 2.5f }, { "p3Q", 0.8f },
        { "tSustain", -3 }, { "swing", 60 }, { "swingOn", 1 },
        { "compRatio", 6 }, { "compAtk", 1 }, { "compRel", 50 }, { "compThr", -26 }, { "compMakeup", 8 }, { "compMix", 25 },
        { "limOn", 1 }, { "limDrive", 2.5f } } },

    { 1, "NY 90s Boom Bap",
      u8"Pete Rock, Mobb Deep, Beatnuts · 88–94 BPM",
      u8"• Setup Βάσης: E-mu SP-1200 + Akai S950 / MPC60\n"
      u8"• Tempo & Swing: 88–94 BPM | Swing 57%–60% (1/16)\n"
      u8"• Kick: 12-bit / 14 kHz | Pitch -2 st | LPF 3.5 kHz | Boost +3 dB @ 70 Hz\n"
      u8"• Snare: Layer 2 snares (βαρύ vinyl snare + κοφτό rim/clap 8 ms πιο μπροστά) | 10-bit / 26 kHz (SP ring) | Pitch +1.5 st\n"
      u8"• Hi-Hats: Pitch -2 st | LPF 9 kHz | +12 ticks πίσω από το grid\n"
      u8"• Bus Processing: Tape Saturation (+3 dB) + Bus Compression (Ratio 4:1, Attack 15 ms, Release Auto)\n\n"
      u8"Στο plugin: 12-bit / 26 kHz (SP ring), LPF 9 kHz, +3 dB @ 70 Hz, Swing 58%, Tape +3 dB, Comp 4:1 / 15 ms / Auto.",
      { { "bits", 12 }, { "rate", 26000 }, { "lpf", 9000 }, { "lsFreq", 70 }, { "lsGain", 3 },
        { "swing", 58 }, { "swingOn", 1 },
        { "satType", 0 }, { "satDrive", 3 }, { "satMix", 100 },
        { "compRatio", 4 }, { "compAtk", 15 }, { "compRel", 120 }, { "compAuto", 1 }, { "compThr", -20 }, { "compMakeup", 3 } } },

    { 1, "Portishead / Bristol Trip-Hop",
      u8"«Dummy» Sound (Geoff Barrow) · 72–82 BPM",
      u8"• Setup Βάσης: Akai S1000 / S950 + Βινύλιο Acetate + Tape/Spring Reverb\n"
      u8"• Tempo & Swing: 72–82 BPM | Swing 54%–56% (βαρύ, «συρτό» groove)\n"
      u8"• Pitch Down: όλο το drum break -3 έως -5 ημιτόνια σε χαμηλό sample rate (12–16 kHz)\n"
      u8"• Vinyl / Tape Sim: crackle, wow/flutter (pitch wobble 1.5%) και LPF στα 5–7 kHz\n"
      u8"• Kick & Snare: Σκοτεινό kick (Boost @ 60 Hz, Cut @ 400 Hz) | Snare με Spring/Plate Reverb (Decay 1.2–1.8 sec, LPF reverb 3 kHz), EQ +3 dB @ 1 kHz (παλιό ραδιόφωνο)\n"
      u8"• Compression: Βαρύ pumping (Ratio 6:1, Gain Reduction 6–8 dB)\n\n"
      u8"Στο plugin: Pitch -4 st, 12-bit / 14 kHz, Wow 1.5%, Crackle, LPF 6 kHz, Spring 1.5 s με LPF 3 kHz, "
      u8"6:1 με threshold για ~6–8 dB GR, Swing 55%.",
      { { "pitch", -4 }, { "bits", 12 }, { "rate", 14000 }, { "wow", 1.5f }, { "crackle", 40 }, { "hiss", 15 },
        { "lpf", 6000 }, { "lsFreq", 60 }, { "lsGain", 3 }, { "p2Freq", 400 }, { "p2Gain", -3 },
        { "p3Freq", 1000 }, { "p3Gain", 3 }, { "p3Q", 0.8f },
        { "verbType", 2 }, { "verbDecay", 1.5f }, { "verbLpf", 3000 }, { "verbHpf", 200 }, { "verbMix", 18 }, { "verbPre", 10 },
        { "compRatio", 6 }, { "compAtk", 8 }, { "compRel", 180 }, { "compThr", -34 }, { "compMakeup", 7 },
        { "swing", 55 }, { "swingOn", 1 } } },

    { 1, "J Dilla / Detroit Bounce",
      u8"MPC3000 · Quantize OFF · «Drunken Feel»",
      u8"• Setup Βάσης: Akai MPC3000\n"
      u8"• Tempo & Timing: 84–96 BPM | Quantize: OFF (ή διαφορετικό swing ανά κανάλι: Kick 52%, Hats 62%)\n"
      u8"• Micro-Timing:\n"
      u8"   Kick: Ελαφρώς μπροστά (-5 έως -10 ticks) με unquantized ghost kicks\n"
      u8"   Snare: Πολύ πίσω από το beat (+15 έως +25 ticks)\n"
      u8"   Hi-Hats: Unquantized, velocity (115 / 60 / 95 / 50)\n"
      u8"• Kick: LPF 800 Hz – 1.5 kHz με Resonance 35%–45% (βαθύ sub-thump)\n"
      u8"• Sidechain: Έντονο sidechain από το Kick προς το sample/μπάσο (Release 150 ms)\n\n"
      u8"Στο plugin: Swing OFF (Quantize OFF). Το GLUE ακούει μόνο τα χαμηλά (Key LPF 120 Hz), "
      u8"άρα το kick «αντλεί» όλο το bus με Release 150 ms. 16-bit / 44.1 kHz. "
      u8"Για swing ανά κανάλι βάλε ένα instance στο kick (52%) και ένα στα hats (62%).",
      { { "bits", 16 }, { "rate", 44100 }, { "swing", 52 }, { "swingOn", 0 },
        { "compKey", 120 }, { "compRatio", 4 }, { "compAtk", 3 }, { "compRel", 150 }, { "compThr", -26 }, { "compMakeup", 3 } } },

    { 1, "Wu-Tang / Gritty Raw (RZA)",
      u8"Ensoniq ASR-10 + Amp Distortion · 82–92 BPM",
      u8"• Setup Βάσης: Ensoniq ASR-10 / EPS-16+ + Amp Distortion\n"
      u8"• Tempo & Swing: 82–92 BPM (ή 100 BPM default του ASR-10) | Swing 55%–58%\n"
      u8"• Saturation / Grit: Guitar Amp / SansAmp (Drive 25%, Mix 20%) ή σκληρό Soft Clipper (+6 dB)\n"
      u8"• EQ & Χαρακτήρας: Mono τύμπανα | Boost +4 dB @ 150–250 Hz | LPF στα 7 kHz\n"
      u8"• Reverb: Σκοτεινό Room Reverb (0.4 sec) σε όλο το drum bus με Mix 15%\n\n"
      u8"Στο plugin: ASR-10 16-bit / 29.7 kHz, Amp Drive 25% (≈4.5 dB) Mix 20%, MONO, +4 dB @ 200 Hz, "
      u8"LPF 7 kHz, Room 0.4 s Mix 15%, Swing 56%. (Εναλλακτικά: SAT TYPE = Soft Clip, Drive 6 dB, Mix 100%).",
      { { "bits", 16 }, { "rate", 29700 }, { "satType", 2 }, { "satDrive", 4.5f }, { "satMix", 20 },
        { "mono", 1 }, { "p1Freq", 200 }, { "p1Gain", 4 }, { "p1Q", 0.9f }, { "lpf", 7000 },
        { "verbType", 0 }, { "verbDecay", 0.4f }, { "verbMix", 15 }, { "verbLpf", 5000 }, { "verbHpf", 100 },
        { "swing", 56 }, { "swingOn", 1 } } },

    { 1, "90s West Coast / G-Funk",
      u8"Dr. Dre · MPC3000 + TR-808 · 90–98 BPM",
      u8"• Setup Βάσης: Akai MPC3000 + Roland TR-808\n"
      u8"• Tempo & Swing: 90–98 BPM | Swing 56%–59%\n"
      u8"• Kick: Layer ακουστικού punchy kick (HPF 80 Hz) + 808 Sub Kick (Tune -5 st, Decay 65%, LPF 120 Hz)\n"
      u8"• Snare / Clap: Ακουστικό snare + 808/909 Clap (16-bit / 44.1 kHz) | +3 dB @ 5 kHz | Stereo Plate Reverb (Decay 0.8 sec, HPF 300 Hz, Mix 18%)\n"
      u8"• Hi-Hats: 16th notes με καθαρά πρίμα (HPF 500 Hz, +2 dB @ 10 kHz) και ανοιχτό hi-hat στο off-beat\n\n"
      u8"Στο plugin: 16-bit / 44.1 kHz, +3 dB @ 5 kHz, +2 dB shelf @ 10 kHz, Plate 0.8 s / HPF 300 Hz / Mix 18%, Swing 57%.",
      { { "bits", 16 }, { "rate", 44100 }, { "p3Freq", 5000 }, { "p3Gain", 3 }, { "p3Q", 1.0f },
        { "hsFreq", 10000 }, { "hsGain", 2 },
        { "verbType", 1 }, { "verbDecay", 0.8f }, { "verbHpf", 300 }, { "verbLpf", 12000 }, { "verbMix", 18 },
        { "swing", 57 }, { "swingOn", 1 }, { "tAttack", 2 } } },
    };
    return presets;
}

// Fills `out` (indexed by P) with defaults then preset overrides.
inline void presetValues (int index, float* out)
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) out[i] = d[i].def;
    const auto& ps = factoryPresets();
    if (index < 0 || index >= (int) ps.size()) return;
    for (auto& kv : ps[(size_t) index].values)
    {
        const int idx = paramIndex (kv.first);
        if (idx >= 0) out[idx] = kv.second;
    }
}
} // namespace grimy
