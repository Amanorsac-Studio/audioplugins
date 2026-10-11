# Plugin Sound and Preset Audit: what changed

**Project:** Amanorsac Studio Mixing Suite
**Date:** October 11, 2026
**Answers:** [PLUGIN_SOUND_AND_PRESET_AUDIT.md](PLUGIN_SOUND_AND_PRESET_AUDIT.md)

Every finding in the audit is either fixed and measured, or listed below as
deliberately left alone with the reason. The measurements are automated and
run in both release workflows, so none of this can quietly regress.

## 1. PULSE LIMITER

Rebuilt on a new module, `src/common/dsp/TruePeakLimiter.h`.

- **True peak is real.** A polyphase windowed-sinc detector interpolates
  between samples at 2x, 4x, 8x or 16x (the OVERSAMPLING control). With TRUE
  PEAK off it reads sample peaks, which is now a different result, as it must be.
- **Look-ahead is real.** The gain is a sliding minimum over the look-ahead
  window followed by a moving average, so the reduction arrives before the
  peak and never steps. The audio is delayed by exactly the window plus the
  detector's eight samples, and the host is told that number.
- **TARGET LUFS is a measurement.** A BS.1770 K-weighted meter (400 ms
  momentary, 3 s short-term) reads the output and trims the drive toward the
  target, slowly and within +/-12 dB. It has an on/off switch, **TARGET**, which
  is off by default so the default settings pass audio at the level it arrived.
- Defaults changed: THRESHOLD 0 dB (was -8), TARGET LUFS -14 (was -9), TARGET off.

Measured (`AmanorsacD04EngineMeasurements`): hot pink noise stays under a
-1.0 dBTP ceiling at -0.97 dBTP and under -0.3 at -0.27; the inter-sample peaks
of a 12 kHz tone are caught at -1.00 dBTP while sample-peak mode lets them
reach +1.87 dBTP; the reported latency equals the measured delay to the sample;
a -14 LUFS target lands at -14.0 LUFS; a heavily limited tone has no clicks;
64- and 1024-sample buffers give identical output; silence in gives silence out.

## 2. PRISM EQ

- **Slopes are real.** Cuts are Butterworth cascades of up to eight sections.
  Measured: 6 → 4.4, 24 → 23.6, 48 → 48.2, 96 → 96.4 dB/oct.
- **QUALITY and OVERSAMPLING do what they say.** Eco runs at the base rate;
  Normal and High oversample 2x/4x/8x with polyphase IIR half-band filters and
  report their latency (4 samples at 4x); Linear Phase builds one zero-phase
  FIR from every static stereo band (about 85 ms, 2048 samples at 48 kHz) and
  reports that. Both controls are back on the panel.
- **Auto gain is measured**, not a heuristic: the wet level over the last
  second is matched to the input within +/-12 dB. With +8 dB and +6 dB shelves
  engaged the level changes by -0.02 dB.
- The display draws the same cascades the engine runs.

## 3. Gain staging

A new tool, `AmanorsacGainMatch`, loads every factory preset of all twenty
products through the very engine the plug-in runs, plays pink noise at -18 dBFS
RMS, and measures the level change. It rewrote the banks so every preset with
an output control comes back within +/-1 dB (SPECTRA's six band make-ups move
together). PERFORM LIVE and VOCAL RACK presets were measured the same way inside
their checks and given an `out_gain` correction.

The causes of the boosts were fixed in the engines, not only papered over in
the banks:

- IRON PRE, CONSOLE ONE, REELSAT and VALVE DRIVE drove their stages harder with
  DRIVE and left the extra level in. Each stage is now compensated to unity at a
  mixing level whatever the drive, so DRIVE changes the colour, not the volume.
  Defaults moved from +3.3/+4.5/+4.4/+7.8 dB to -1.6/-1.2/0.0/-0.7 dB (the
  residue is the high-pass filters taking low end out of pink noise).
- SILK PASSIVE EQ's output stage lifted the level 1.6 dB at its default DRIVE; it is
  compensated the same way and now sits at -0.02 dB.
- PLATE FOUR's wet tail was 11.5 dB under the dry; it now sits 2.5 dB under at
  100 % wet. PLATE FOUR and SPACEVERB mix with an equal-power crossfade.
- FREQ SHAPER blended the dry signal against the zones' sum, which has the
  crossover's phase, so the blend cancelled; it now blends against the zones'
  own dry split. DIRECT defaults to off because the zones already carry the
  whole signal.

Audition presets (listen, delta, solo, freeze, mono check) are reported but
never adjusted. Presets of products with no output control (de-esser,
resonance, delay, reverb, shaper) are reported; after the engine fixes all but a
handful sit within +/-2 dB, and those are feedback-heavy delay and infinite
reverb settings.

## 4. The three compressors

`DynamicsGainComputer` has a real quadratic soft knee (Giannoulis, Massberg and
Reiss, 2012). The models differ on purpose now:

- **STRIKE FET**: near-hard 2 dB knee, release as set.
- **LUMEN OPTO**: 10 dB knee and a two-stage recovery. The fast stage is 35 % of
  RELEASE; the slow stage owns half the recovery and stretches from RELEASE to
  five times RELEASE the longer the cell has been working.
- **BUSFORGE VCA**: the KNEE switch is a 12 dB curve or none (it used to shift
  the threshold 1.5 dB). AUTO RELEASE is programme-dependent: 80 ms fast stage,
  slow stage from 120 ms after a brief grab to 900 ms after a sustained one.

## 6. Dynamic EQ timing

PRISM and FLUX now detect per sample and smooth the gain per sample. Filter
coefficients refresh every 16 samples on a counter that runs across blocks, and
a band remembers the shape it was designed for so a moved control refreshes at
once. Measured: 64- and 1024-sample buffers give output identical to the last
bit, and a tone through FLUX shows no stepping.

## Left alone, and why

- **5. Oversampled colour paths.** The saturators were made level-neutral in
  this pass; their aliasing was not measured and no oversampling was added.
  Heritage's oversampled colour path is the template when that work is done.
- **7. RESONANCE CTRL detection frequencies.** Unchanged.
- **Compressor defaults.** STRIKE FET, LUMEN OPTO and BUSFORGE VCA reduce
  -18 dBFS pink noise by 2 to 4 dB at their defaults. A compressor at its
  defaults is expected to compress; the factory presets are matched.

## Where the checks live

| Check | Covers |
| --- | --- |
| `tests/digital/EngineMeasurements.cpp` (D01, D02, D04) | slopes, oversampling, linear phase, auto gain, true peak, loudness, latency, buffer independence |
| `tests/dsp/GainMatchTool.cpp` | every factory bank, +/-1 dB; `--fix` rewrites the banks |
| `tests/perform/PerformLiveCheck.cpp`, `tests/vocalrack/VocalRackCheck.cpp` | level per preset, +/-1.5 dB |
| `tests/dsp/AnalogEngineAudit.cpp` | every analog control audible, bypass, presets load |
