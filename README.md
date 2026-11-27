# GRIMY DRUMS: Drum Bus Processor (VST3 / AU)

Plugin για το **insert του drum bus στο mixer του FL Studio**, με 14 factory presets
που βγαίνουν από το «ΜΕΡΟΣ Α: Κλασικά Drum Machines, Samplers & Master Kit» και το
«ΜΕΡΟΣ Β: Έτοιμα Genre & Producer Presets».

## Πώς φτιάχνεις το .vst3

### Α) Χωρίς να εγκαταστήσεις τίποτα (GitHub, προτείνεται)
1. Φτιάξε δωρεάν λογαριασμό στο github.com → **New repository** (π.χ. `grimy-drums`).
2. **Add file → Upload files** και ανέβασε **όλο** το περιεχόμενο αυτού του φακέλου
   (μαζί με τον κρυφό φάκελο `.github`). Αν δεν φαίνεται ο `.github`, σύρε ολόκληρο τον φάκελο.
3. Πήγαινε στην καρτέλα **Actions**. Το build ξεκινά μόνο του και θέλει περίπου 10–15 λεπτά.
4. Άνοιξε το run που τελείωσε και, στο **Artifacts**, κατέβασε το `GrimyDrums-Windows-VST3`
   (ή `GrimyDrums-macOS-VST3-AU` για Mac).

### Β) Τοπικά σε Windows
1. Εγκατάσταση: **Visual Studio 2022 Community** (workload *Desktop development with C++*),
   **CMake** και **Git**.
2. Μέσα στον φάκελο:
   ```
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64
   cmake --build build --config Release --target GrimyDrums_VST3
   ```
3. Το plugin βγαίνει στο `build\GrimyDrums_artefacts\Release\VST3\Grimy Drums.vst3`.

(Το JUCE 8.0.4 κατεβαίνει αυτόματα. Αν το έχεις ήδη: `-DJUCE_DIR=C:\path\to\JUCE`.)

## Εγκατάσταση στο FL Studio
1. Αντέγραψε τον φάκελο **`Grimy Drums.vst3`** στο `C:\Program Files\Common Files\VST3\`
   (σε Mac: `~/Library/Audio/Plug-Ins/VST3/`).
2. Στο FL: **Options → Manage plugins → Find installed plugins**.
3. Στο mixer track των drums (το bus) → slot → **Grimy Drums**.
4. Διαλέγεις preset από το dropdown. Τα presets φαίνονται και στη λίστα presets του wrapper του FL.

## Χειριστήρια
| Χειριστήριο | Τι κάνει |
|---|---|
| **SWING** + ON | Audio swing συγχρονισμένο στο tempo του FL: μετακινεί τα off-beat 16ths (ή 8ths) πάνω στο swing grid. Δουλεύει όταν παίζει το transport. |
| **GLUE** + ON | Ένταση του bus compressor: 50% = όπως το preset, 0–100% = ±12 dB threshold. Το ON/OFF κλείνει compressor και limiter. |
| **MIX** | Dry/Wet όλου του plugin (parallel). Το swing εφαρμόζεται μετά το mix. |
| **BYPASS** | Bypass, συνδεδεμένο με το bypass του host. |
| **NOTES** | Οι πλήρεις ρυθμίσεις του preset, όπως στο αρχείο σου, μαζί με το τι εφαρμόζεται στο bus. |
| **CHARACTER** | In Drive (καυτό gain στους «μετατροπείς»), Pitch, Wow/Flutter, Bits, Sample Rate, Saturation (Tape/Soft Clip/Amp), Attack/Sustain (envelope), Crackle, Hiss |
| **FILTER / EQ** | HPF, LPF 12/24 dB + Resonance, Env→Cutoff (velocity→filter), Low shelf, 3 peaks, High shelf |
| **GLUE / LIMIT** | Threshold, Ratio, Attack, Release, Auto Release, Makeup, Parallel Mix, Key LPF (sidechain από το kick), Limiter |
| **SPACE / OUT** | Reverb Room/Plate/Spring (Decay, Pre-delay, HPF, LPF, Mix), Mono, Swing Grid 1/16–1/8, Output |

Διπλό κλικ σε knob = default. Το παράθυρο αλλάζει μέγεθος από τη γωνία.

## Τι γίνεται με τις ρυθμίσεις «ανά όργανο»
Ένα drum bus δέχεται όλα τα τύμπανα **μαζί**, άρα πράγματα όπως «Snare -3 ticks»,
«Kick Pitch -2 st», «Kick LPF 2.2 kHz» ή «Hats +12 ticks» δεν γίνεται να εφαρμοστούν
μόνο στο ένα όργανο. Σε κάθε preset:
- ό,τι αφορά όλο το bus (bit/rate, swing, bus compression, saturation, EQ, reverb, wow, κ.λπ.)
  μπαίνει **ακριβώς** με τις τιμές του αρχείου.
- ό,τι είναι ανά όργανο αναφέρεται στο NOTES, με οδηγία πού να το βάλεις στο FL
  (π.χ. ένα δεύτερο instance στο κανάλι του kick, ή micro-timing στο Piano Roll/Channel).

Ειδικές μετατροπές:
- **SP-1200 Pitch Trick** (+6 st → 26.04 kHz → -6 st): δίνει ενεργό rate 26.04/√2 = **18.41 kHz**.
- **S950 Bandwidth 12 kHz**: sample rate 24 kHz.
- **GR στόχοι** (MPC3000 3.5 dB, Portishead 6–8 dB, Premier limiter 2–3 dB): τα thresholds είναι
  βαθμονομημένα για drum bus με peak γύρω στα -6 dBFS. Αν το bus σου είναι πιο σιγά ή πιο δυνατά,
  γύρνα το **GLUE** μέχρι να διαβάσεις το σωστό GR (η ένδειξη «GR» είναι πάνω δεξιά).
- **J Dilla sidechain**: το GLUE ακούει μόνο τα χαμηλά (Key LPF 120 Hz), άρα το kick «αντλεί» όλο το bus.
- **MPC2000 Time Stretch** δεν υλοποιείται.

## Δομή κώδικα
```
Source/DSP/GrimyEngine.h   ο DSP (καθαρή C++, χωρίς JUCE)
Source/ParamDefs.h         όλες οι παράμετροι (ranges, defaults)
Source/Presets.h           τα 14 presets + κείμενα NOTES
Source/PluginProcessor.*   JUCE AudioProcessor
Source/PluginEditor.*      UI
Source/GrimyLookAndFeel.h  knobs, διακόπτες, χρώματα
tests/engine_test.cpp      offline τεστ όλων των presets και του swing
```
Νέο preset: πρόσθεσε μια εγγραφή στο `Source/Presets.h`.
