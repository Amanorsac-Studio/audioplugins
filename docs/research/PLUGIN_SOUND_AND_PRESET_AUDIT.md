# Plugin Sound and Factory Preset Audit

**Project:** Amanorsac Studio Mixing Suite  
**Date:** October 10, 2026  
**Scope:** Read-only source review and research; findings and recommendations only.

## Main finding

The reported dissatisfaction has plausible technical causes. Factory presets need better source matching, but several DSP features also need improvement. Adding presets or changing their names would leave the underlying problems in place.

This audit reviewed processing code, factory preset banks, preset loading, and test coverage, alongside primary audio DSP sources. It did not include listening to the user's mixes, rendering comparison audio, running new measurements, or verifying that installed plugin binaries match the reviewed source. Audible consequences below are hypotheses unless identified as an implementation fact.

No plugin code, preset banks, or configuration files were edited. This report is the only artifact created in response to the request for a Markdown file.

## Prioritized implementation findings

### 1. PULSE LIMITER: true-peak detection and loudness targeting

**Priority: 1 — correct before approving mastering presets.**

In `AnchorDSP::processLimiter`, the true-peak path uses straight-line interpolation between adjacent samples. Interpolated values cannot exceed the absolute maximum of the endpoints, so this does not detect reconstruction overshoots between samples. Increasing the selected interpolation count does not turn this into filtered oversampling.

The final ceiling enforcement clamps samples, introducing hard clipping whenever the delayed, gain-adjusted signal exceeds the ceiling. The lookahead path delays audio, but its gain control needs validation against future peaks across the full lookahead window.

The `target_lufs` parameter changes drive through a fixed offset. The function does not measure programme loudness or establish that the output achieves the selected LUFS target.

**Recommendations:**

- Implement filtered oversampling for true-peak detection.
- Design lookahead gain scheduling to attenuate approaching peaks smoothly and preserve the requested ceiling.
- Measure processed-output true peaks with an independent implementation.
- Implement actual loudness measurement and a defined target workflow, or describe the control according to its actual behavior.
- Validate transient distortion, release behavior, stereo linking, and ceiling compliance on music and synthetic signals.

**Evidence:** [AnchorDSP.cpp](../../src/common/dsp/AnchorDSP.cpp), `processLimiter` around line 1522.

**Research basis:** [ITU-R BS.1770 — programme loudness and true-peak measurement](https://www.itu.int/rec/R-REC-BS.1770).

### 2. PRISM EQ: exposed quality controls do not reach the DSP

**Priority: 1 — restore agreement between controls and processing.**

The reviewed PRISM processing function does not read `processing_quality`, `oversampling`, or the numbered band slope parameters. Its filters use the existing biquad paths regardless of those settings.

The factory preset **Master Polish** requests linear-phase processing and 4x oversampling, but the reviewed PRISM path implements neither. Its requested filter slope also does not determine the number of filter stages.

**Recommendations:**

- Implement each advertised processing mode and filter slope, or remove the unsupported choices until implemented.
- Verify frequency response, phase response, actual slope, and reported latency.
- Use linear phase where its tradeoffs suit the task; do not treat it as automatically superior for every source.
- Add parameter-effect checks that confirm the intended behavior rather than only confirming that the stored parameter changes.

**Evidence:** [AnchorDSP.cpp](../../src/common/dsp/AnchorDSP.cpp), `processPrism` around line 348; [PRISM preset bank](../../presets/factory/D01_factory.json); [PRISM specification](../../specs/plugins/D01.json).

**Research basis:** [FabFilter processing-mode documentation](https://prod.fabfilter.com/help/pro-q/using/processingmode).

### 3. Fixed preset boosts and approximate gain compensation

**Priority: 1 — make comparisons trustworthy and presets predictable.**

Some compressor presets apply substantial fixed input and makeup boosts. For example, the FET preset **In Your Face** specifies +6 dB input and +8 dB makeup. This is not necessarily a +14 dB output increase because gain reduction and saturation also affect the signal, but it is a substantial change to gain staging.

The same threshold and makeup setting can behave very differently on quiet and loud recordings. PRISM's automatic gain compensation is also a heuristic: it multiplies the sum of static band gains by -0.35. It does not account for band frequency, bandwidth, or the source spectrum, and is not measured loudness matching.

**Recommendations:**

- Calibrate preset output levels against representative source material.
- Offer loudness-matched auditioning, with bounded and smoothed compensation.
- Document the expected input level or intended gain-reduction range.
- Provide input/output trim locks while browsing presets.
- Keep creative aggression presets, but clearly distinguish them from subtle corrective presets.

**Evidence:** [FET preset bank](../../presets/factory/A06_factory.json); [VCA preset bank](../../presets/factory/A08_factory.json); [AnchorDSP.cpp](../../src/common/dsp/AnchorDSP.cpp), PRISM automatic-gain calculation around line 440.

**Research basis:** [FabFilter explanation of compressor threshold and ratio](https://www.fabfilter.com/learn/compression/basic-compressor-controls).

### 4. FET, opto, and VCA compression: simplified shared behavior

**Priority: 2 — improve musical response and model differentiation.**

The three analog compressors use the same envelope follower and gain computer, with parameter-dependent differences. The VCA soft-knee selection shifts the threshold by 1.5 dB rather than implementing a curved knee. Its auto-release option selects a fixed 180 ms release rather than adapting recovery to the programme.

Sharing primitives is reasonable, but the reviewed implementation does not establish the distinct dynamic behavior associated with each model. This may contribute to similar-feeling presets; listening and calibration are needed to assess the audible result.

**Recommendations:**

- Implement a real soft-knee gain curve.
- Develop program-dependent recovery and appropriate detector behavior.
- Give FET, opto, and VCA models deliberately distinct transient and recovery behavior.
- Calibrate against approved references across multiple input levels.
- Evaluate attack preservation, pumping, recovery after large transients, and stereo image stability.

**Evidence:** [AnchorDSP.cpp](../../src/common/dsp/AnchorDSP.cpp), `processAnalogCompressor` around line 1256; [DynamicsPrimitives.h](../../src/common/dsp/DynamicsPrimitives.h).

**Research basis:** [Giannoulis, Massberg, and Reiss — Digital Dynamic Range Compressor Design: A Tutorial and Analysis](https://eecs.qmul.ac.uk/~josh/documents/2012/GiannoulisMassbergReiss-dynamicrangecompression-JAES2012.pdf).

### 5. Coloration paths: anti-aliasing coverage is inconsistent

**Priority: 2 — reduce unwanted artifacts while retaining character.**

Heritage includes real oversampling for its nonlinear character stage. Several other reviewed paths apply nonlinear functions directly at the session sample rate, including saturation in Iron, Console, Tape, Valve, and analog compressor processing.

Nonlinear processing creates harmonics that can fold into the audible spectrum. Whether these artifacts are objectionable depends on the source, drive, sample rate, and algorithm; this review did not measure their level.

**Recommendations:**

- Add suitable oversampling or another validated anti-aliasing method to the nonlinear paths.
- Measure aliasing at several drive levels and sample rates before selecting quality modes.
- Align dry and wet paths when processing introduces latency.
- Compare matched-level versions on cymbals, bright vocals, bass, and full mixes.

**Evidence:** [AnchorDSP.cpp](../../src/common/dsp/AnchorDSP.cpp), nonlinear processing functions and Heritage oversampling path.

**Research basis:** [JUCE oversampling documentation](https://docs.juce.com/master/classjuce_1_1dsp_1_1Oversampling.html); [DAFx — Antialiasing Piecewise Polynomial Waveshapers](https://www.dafx.de/paper-archive/2023/DAFx23_paper_61.pdf).

### 6. Dynamic EQ: block-resolution gain decisions

**Priority: 2 — improve timing consistency and transitions.**

PRISM and FLUX scan a block's detector signal and use the resulting envelope state to calculate a single EQ gain for that block. They then process the block using that filter setting. This creates a potential dependence on DAW buffer size and can apply a late-block detection result to earlier samples in the same block.

**Recommendations:**

- Use continuous control envelopes with a defined update rate and stable, smoothed filter transitions.
- Verify identical-source behavior across small and large DAW buffer sizes.
- Measure transient response and listen for modulation artifacts during rapidly changing gain reduction.
- Evaluate adaptive thresholds on varied input levels rather than assuming adaptation alone makes presets source-independent.

**Evidence:** [AnchorDSP.cpp](../../src/common/dsp/AnchorDSP.cpp), `processPrism` and `processFlux` around lines 348 and 444.

**Research basis:** [FabFilter dynamic EQ documentation](https://www.fabfilter.com/help/pro-q/using/dynamic-eq), including level-adaptive threshold behavior.

### 7. RESONANCE CTRL: sparse, predetermined detection frequencies

**Priority: 3 — improve corrective precision.**

The reviewed implementation uses four detector bands spaced logarithmically across the selected frequency range. It does not locate and follow arbitrary resonance peaks. Its corrective coverage can therefore miss a narrow problem between the detector frequencies.

**Recommendations:**

- Evaluate a denser detector bank or spectral peak tracking.
- Distinguish persistent excess resonances from desirable musical harmonics.
- Limit reduction and provide an audition path for the removed material.
- Validate on tonal instruments and vocals as well as noisy sources.

**Evidence:** [AnchorDSP.h](../../src/common/dsp/AnchorDSP.h), `resonanceBandCount`; [AnchorDSP.cpp](../../src/common/dsp/AnchorDSP.cpp), `processResonance` around line 1640.

## Why the presets can feel one-directional

The banks contain different settings, but largely prescribe fixed solutions: cut a particular frequency, boost another, or compress above a fixed threshold. A source label such as “Vocal” does not establish that the recording needs those changes.

A preset that helps a dark vocal can make a bright vocal harsh. A compressor preset may barely affect a quiet recording and overcompress a loud one. These are source-matching limitations rather than proof that every fixed preset is ineffective.

Preset loading also resets every parameter to its default before applying the preset's stored values. This creates a defined state, but it can discard input/output calibration and other settings the user wanted to preserve while auditioning.

**Evidence:** [PresetManager.cpp](../../src/common/presets/PresetManager.cpp), `applyParameterValues` around line 253.

### Recommended preset structure

| Intent | Useful alternatives |
| --- | --- |
| Vocal tone | Dark vocal lift / bright vocal soften / thin vocal body |
| Drums | Preserve attack / control peaks / deliberate pumping |
| Bass | Sub control / midrange definition / gentle density |
| Mix bus | Transparent control / subtle warmth / restrained glue |

For each family:

- Provide gentle, medium, and strong variants.
- Add an intensity control that scales relevant processing in a musically defined way.
- State the problem the preset addresses and when it is unsuitable.
- Include input calibration or a suggested gain-reduction range.
- Preserve user-selected trim settings through optional preset locks.
- Consider a learn stage that estimates thresholds from the source and then holds them steady.
- Offer matched-loudness comparison so users can judge tone, dynamics, and clarity.

## Validation needed before approving new sound and presets

Existing tests include useful stability and functionality coverage. The digital preset check confirms loading, setting changes, and finite audio. Those checks do not establish that a preset improves a mix. The repository also records an unavailable approved audio-reference corpus in its known issues; that document contains some outdated statements, so its current status should be confirmed.

**Evidence:** [DigitalPresetCheck.cpp](../../tests/digital/DigitalPresetCheck.cpp); [Known issues](../dev/KNOWN_ISSUES.md).

Recommended acceptance work:

1. **Build a reference corpus:** diverse vocals, drums, bass, instruments, and complete mixes, including material where a preset should make little or no change.
2. **Measure DSP behavior:** filter response and phase, compressor curves and recovery, true peaks, loudness, aliasing, latency, and buffer-size consistency.
3. **Compare blindly at matched loudness:** judge clarity, tonal balance, transient preservation, unwanted distortion, pumping, and stereo stability.
4. **Review presets in context:** audition on both isolated tracks and full mixes, at several input levels.
5. **Define acceptance by intent:** a repair preset should address its stated problem without unnecessary collateral changes; a creative preset should produce its promised character predictably.

[ITU-R BS.1116](https://www.itu.int/rec/R-REC-BS.1116-3-201502-I/en) offers a controlled listening-assessment framework for small audio impairments. Creative preference testing should also include practical musical judgments; impairment assessment alone does not determine whether an effect is desirable.

## Recommended order of work

1. Correct PULSE LIMITER's true-peak and loudness behavior.
2. Make PRISM EQ's quality and slope controls perform their stated functions.
3. Establish reliable gain staging and matched-loudness auditioning.
4. Improve the three analog compressor models.
5. Address anti-aliasing and dynamic-EQ timing.
6. Rebuild and approve the affected preset families against real recordings.
7. Expand resonance detection after the higher-priority foundations are reliable.

Start with PULSE LIMITER, PRISM EQ, and the analog compressors. Validate transparent operation first, develop distinctive character next, and approve presets only when they repeatedly help their stated use case.
