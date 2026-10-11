# Plugin UI Audit

**Project:** Amanorsac Studio Mixing Suite  
**Date:** October 10, 2026  
**Scope:** Findings and recommendations. No plugin source, presets, or configuration edited.

## Assessment

The suite has a recognizable identity: hardware-inspired analog faceplates and graph-led digital interfaces. The largest improvement would be making the interface a more trustworthy and efficient mixing tool: accurate feedback, readable values, consistent comparison controls, and fewer hidden actions.

The visual direction can be retained. Fix measurement accuracy and workflow before undertaking a visual redesign.

## Evidence and limitations

- Inspected the current editor routing, shared chassis, digital displays, analog controls, and relevant DSP telemetry.
- Generated and visually inspected default editor snapshots for all 20 individual processors using the existing `build/win-x64/Release/Amanorsac*EditorRender.exe` executables.
- Inspected PRISM at its 1152 x 768 default size and at 768 x 512.
- Attempted a reduced-width analog render; the existing analog executable retained its default size. Reduced-size analog behavior therefore remains a source-review finding, not a verified screenshot result.
- Existing binaries are dated September 18–19, 2026. They were not rebuilt, so snapshots describe those binaries; code findings describe the current source. Neither proves what is installed in the user's DAW.
- Digital snapshots use synthetic audio supplied by the render harness. Analog snapshots show initial states and do not validate live meter ballistics.
- No live DAW interaction, keyboard traversal, screen-reader session, DPI matrix, preset dialog interaction, or rack/perform/vocal-rack visual audit was performed.
- Render outputs were written to `%TEMP%/amanorsac-ui-audit-20261010`. This Markdown report is the only new project artifact.

Priority definitions: **P1** = feedback or behavior that can materially mislead a mixing decision; **P2** = significant workflow, readability, or layout problem; **P3** = polish and consistency.

## Prioritized review

| Priority | Before | After — recommended | Why |
| --- | --- | --- | --- |
| P1 | Shared digital GR meter reads the analog compressor telemetry field. | Feed it processor-specific measured reduction, or hide it where reduction is inapplicable. | A meter that stays at zero during processing misleads the user. |
| P1 | PRISM/FLUX response drawing uses a fixed 96 kHz design rate. | Derive the graph from the current DSP sample rate and filter coefficients. | The displayed curve should match the processing, particularly near high frequencies. |
| P1 | PULSE presents true-peak and LUFS controls without the corresponding validated DSP/measurement behavior. | Implement the promised behavior and show actual loudness/true-peak readings. | The interface currently creates more confidence than its measurement path supports. |
| P2 | Digital labels and hit areas shrink with a fixed canvas. | Use a compact layout with minimum readable type and practical hit areas. | At 768 px width, some controls are difficult to read or select. |
| P2 | Digital values are painted labels; knobs have no text boxes. | Click a value to enter an exact number with units. | Precise adjustments should not depend on dragging. |
| P2 | Analog double-click opens value entry; digital double-click resets. | Establish and document one interaction convention across the suite. | Switching plugins should not change the meaning of a familiar gesture. |
| P2 | Digital top bar lacks the analog A/B, undo, redo, and modified-preset feedback. | Share a compact toolbar for comparison, history, save, and preset state. | Auditioning improvements should be fast and reversible. |
| P2 | Digital preset menu omits an explicit Default entry; save/paste failures are ignored. | Add Default/Reset, visible errors, and success confirmation. | Users need a reliable way back and clear outcomes. |
| P2 | Analog controls generally show printed scale legends rather than persistent exact values. | Offer a precision view with current values beneath knobs. | Preset results and gain staging should be inspectable without touching controls. |
| P2 | Several rendered analog layouts have overlaps or clipped content. | Correct local spacing and verify minimum/default/large sizes. | These are visible defects in otherwise coherent faceplates. |
| P2 | Graph controls and custom click areas lack explicit keyboard/accessibility handling in the reviewed paths. | Add accessible names, roles, actions, focus indication, and numeric alternatives. | Core functions should remain usable without precise mouse dragging. |
| P3 | Large decorative regions and repeated branding consume working space. | Offer a compact mode, retaining the hardware appearance as a full view. | Many users need to see the DAW and several plugin instances simultaneously. |
| P3 | Slot steppers emphasize maximum capacity rather than active processing. | Show active count and directly selectable band/tap summaries. | Users need to know what is processing now, not only how many slots exist. |

## Detailed findings

### 1. Digital gain-reduction feedback is not connected to the digital engines

**Confirmed source finding — P1.**

`DigitalChassis::Surface::tick()` reads `processor.getGainReductionDb()`. That accessor returns `AnchorDSP::gainReductionDb()`, backed by `analogGainReduction`. The reviewed DSP sets that field in analog compressor processing. Digital band activity uses separate telemetry.

The shared output strip paints a GR meter on every digital product, including delay, reverb, and imager. The inspected digital renders show 0.0 dB in this strip. In addition, its fill computes `shownReduction / 20`, whereas the analog reduction convention is nonpositive dB. Simply connecting a negative-valued reduction source would still produce an empty bar unless the sign convention is handled.

The limiter graph has a separate estimated reduction calculation based on input/output peaks and parameter offsets. It is not a reading of the actual limiter gain envelope, and it does not fully account for the DSP's drive calculation or latency alignment.

**Recommendation:** define per-processor telemetry with explicit units and sign conventions. Display actual limiter gain reduction, band-specific dynamic activity, and reduction only where meaningful. Replace irrelevant GR space with useful input/output, correlation, or wet-level feedback.

**Evidence:** [DigitalChassis.cpp](../../src/common/ui/DigitalChassis.cpp), `tick` around line 379 and `drawOutput` around line 900; [PluginProcessor.h](../../src/common/audio/PluginProcessor.h), line 63; [AnchorDSP.h](../../src/common/dsp/AnchorDSP.h); [DigitalDisplays.cpp](../../src/common/ui/DigitalDisplays.cpp), `LimiterDisplay`.

### 2. EQ graphs should represent the actual engine

**Confirmed source finding — P1.**

The current EQ display computes filter response using `displayRate = 96000.0`. The audio DSP designs its filters at the session sample rate. These responses need not match at 44.1 or 48 kHz, especially near Nyquist. The display already has access to the analysis sample rate through `rate()`.

PRISM also continues to expose a filter-slope control that the reviewed DSP does not use. Its graph draws the fixed filter shape. This means changing the slope setting can change the displayed number without producing the promised processing change.

**Correction/clarification to the earlier sound audit:** the current digital chassis explicitly hides PRISM's unimplemented processing-quality and oversampling controls. They remain parameters in the contract/presets, but they are not visible in the current chassis. The earlier report's suggestion that all those controls were exposed was too broad. The visible slope control remains an issue.

**Recommendation:** share a response model with the DSP or expose the actual coefficient response. Distinguish static settings from live dynamic response and verify the graph at 44.1, 48, and 96 kHz. Validate supported slopes before displaying them as effective choices.

**Evidence:** [DigitalDisplays.cpp](../../src/common/ui/DigitalDisplays.cpp), `displayRate` around line 559 and `response` around line 576; [DigitalChassis.cpp](../../src/common/ui/DigitalChassis.cpp), `notYetImplemented` around line 107; [AnchorDSP.cpp](../../src/common/dsp/AnchorDSP.cpp), `processPrism`.

### 3. Small-size readability and target size need a separate layout

**Visually observed and source-confirmed — P2.**

The digital UI uses a 1536 x 1024 canvas, transformed to the window width. Control labels are drawn at 12.5 canvas units: approximately 9.4 logical pixels at the default 1152 px width and 6.25 at the minimum 768 px width, before any additional fitted-text shrinkage. This is a readability problem even though the layout remains geometrically intact.

Some slot arrows are 26 x 30 canvas units, becoming 13 x 15 at minimum width. Graph node targets shrink too. Display captions and axis labels are especially difficult to read in the reduced PRISM render.

**Recommendation:** create a compact arrangement with fewer controls visible at once, rather than shrinking every element. As design targets, aim for roughly 11–12 logical pixels for secondary labels, 13–14 for important values, and at least 24–28 logical pixels for small desktop click targets. These are proposed product targets, not claims of a native-platform compliance requirement. Expand invisible hit areas where needed.

Offer remembered UI size presets and verify at common Windows DPI settings. Preserve the graph's usable height and remove decorative footer space before shrinking labels.

**Evidence:** [DigitalChassis.cpp](../../src/common/ui/DigitalChassis.cpp), canvas constants, `placeControls`, `drawSection`, and `resized`; PRISM default and minimum-size renders.

### 4. Exact entry and gesture behavior differ across the suite

**Confirmed source finding — P2.**

Digital sliders use `NoTextBox`, while their displayed values are painted into the parent surface. Their double-click behavior resets to the parameter default. The analog `HeritageKnob` opens a value-entry callout on double-click and uses Ctrl/Cmd-click to reset. It also provides a drag value bubble and Shift-adjusted wheel movement.

**Recommendation:** choose one shared convention. For example: drag to adjust, Shift for fine adjustment, click the numeric value to type, and Ctrl/Cmd-click to reset. Describe it in tooltips and a short help menu. Keep values available at rest, particularly threshold, makeup, input/output trim, frequency, Q, and timing.

**Evidence:** [DigitalChassis.cpp](../../src/common/ui/DigitalChassis.cpp), slider construction around line 636; [AnalogChassis.h](../../src/common/ui/AnalogChassis.h), `HeritageKnob` around line 430.

### 5. Digital preset and comparison workflow trails the analog workflow

**Confirmed source finding — P2.**

The analog toolbar exposes A/B, copy/paste, undo/redo, and modified-preset feedback. The digital toolbar provides preset arrows, a preset area, and a dots menu containing save, folder, and copy/paste actions. Its displayed name uses `currentName()` without a modified indicator.

The digital preset menu lists categories and matching category entries but does not explicitly add the Default item. Default remains reachable through stepping; it should also be directly selectable.

Digital save and paste callbacks ignore returned errors. Naming a saved preset “Default,” for example, can fail without the UI reporting why.

**Recommendation:** use a shared toolbar with A/B, undo/redo, a modified marker, Default/Reset, save/manage actions, and visible success/error feedback. Add preset search and descriptions as the banks grow. Include optional trim locks and matched-loudness auditioning to support the sound recommendations in the previous audit.

**Evidence:** [DigitalChassis.cpp](../../src/common/ui/DigitalChassis.cpp), `refresh`, `showPresetMenu`, `showOptionsMenu`, and `askForPresetName` around lines 686–755; [AnalogChassis.h](../../src/common/ui/AnalogChassis.h), shared toolbar and preset menu.

### 6. Specific layout defects observed in the analog renders

**Visual findings — P2. Verify against a fresh build before making fixes.**

| Before | After — recommended | Why |
| --- | --- | --- |
| Console One's bypass button extends from the center deck toward the output section and is abbreviated “BYP.” | Place a full, clearly bounded bypass control in the common toolbar or output area. | It appears misaligned and weakens the otherwise clear panel boundaries. |
| Valve Drive's PRE/POST controls have crowded adjacent legends and labels. | Increase vertical clearance and use “Pre emphasis” / “Post emphasis” with exact values. | The current arrangement is difficult to parse. |
| Silk Passive EQ's small VU faces show crowded/overlapping scale text. | Simplify the small-scale markings or enlarge the meters. | Decorative meter detail becomes illegible at the rendered size. |
| Several analog units reserve large meter/illustration/nameplate areas while control values remain implicit. | Provide a compact precision view with less decoration and persistent values. | More of the working area would support mixing decisions. |

**Evidence:** A03, A05, and A09 default renders; [AnalogPageEditor.cpp](../../src/common/ui/AnalogPageEditor.cpp), `buildConsoleOne`, `buildValveDrive`, and `buildPassiveEq`.

### 7. Meter styling should not imply a measurement that is not present

**Confirmed source finding — P2.**

The reviewed analog level VU sources map block peak readings into needle deflection. A moving needle alone does not establish calibrated VU measurement. A conventional VU display needs a defined reference level and appropriate detection/ballistics; the current peak-derived source should be identified accurately.

Several hero visuals are illustrative. For example, the generic scope synthesizes a sine-shaped path influenced by output level; it is not the captured waveform. These visuals can remain as character, but should not be confused with measurement.

**Recommendation:** distinguish artwork from analysis. Calibrate or relabel meter modes, provide numeric peak readings and reference-level information, and reserve measurement-style graphs for measured data or a verified model of processing.

**Evidence:** [AnalogPageEditor.cpp](../../src/common/ui/AnalogPageEditor.cpp), `vuDeflection`, `levelVu`, and `HeroVisual::drawScope`.

### 8. Accessibility and discoverability need an explicit pass

**Source-review finding; live verification outstanding — P2.**

The current digital display base explicitly declines keyboard focus. The reviewed graph interactions use mouse events. The preset click area is a custom component, and several custom buttons have empty names. Digital control labels are painted separately from the controls, with no explicit accessible naming in their construction path.

This does not establish that every standard JUCE control is inaccessible; standard controls provide infrastructure. It does establish that the custom interactions need explicit naming, actions, keyboard alternatives, and verification.

**Recommendation:** provide names and units, appropriate roles and actions, visible focus, predictable Tab order, keyboard adjustment, and numerical alternatives to graph dragging. Add help for bypass, polarity, sidechain filtering, adaptive/learn behavior, mono checking, and saturation calibration.

JUCE provides an accessibility handler with role, action, value, and descriptive interfaces. Use that foundation for custom components. [JUCE AccessibilityHandler documentation](https://docs.juce.com/master/classjuce_1_1AccessibilityHandler.html)

**Evidence:** [DigitalDisplays.cpp](../../src/common/ui/DigitalDisplays.cpp), `Base`; [DigitalChassis.cpp](../../src/common/ui/DigitalChassis.cpp), control construction and `ClickArea`.

## Product-specific recommendations

| Product | Main UI recommendation |
| --- | --- |
| PRISM EQ | Match curves to the engine, resolve the slope control, improve minimum-size readability, and make exact value entry available. |
| FLUX DYNAMIC EQ | Clearly distinguish configured range, live reduction, learned threshold, and active band count. |
| SPECTRA MULTIBAND | Distinguish active bands from six-band capacity and inactive crossovers; show per-band reduction and provide direct band selection. |
| PULSE LIMITER | Show measured gain reduction, true peak, and loudness; align labels with verified DSP behavior. |
| AIR DE-ESSER | Prioritize live reduction and detector audition; explain focus, bandwidth, sensitivity, and split mode. |
| RESONANCE CTRL | Show actual detector/reduction behavior and explicit learn/freeze status; avoid implying denser detection than the engine provides. |
| FREQ SHAPER | Explain the displayed curve and harmonic units, and provide direct zone selection with active/solo status. |
| ORBIT DELAY | Show host BPM and musical note divisions while sync is enabled; add a readable tap overview and exact timing entry. |
| SPACEVERB PRO | Explain damping scales, distinguish illustrative decay from measured response, and expose clear send/insert guidance. |
| WIDE IMAGER | Make correlation and mono compatibility easy to read; clearly distinguish global width from the selected band's width. |
| HERITAGE EQ | Retain the five-column organization; add persistent values and improve compact readability. |
| IRON PRE | Explain transformer A/B/C character, gain calibration, and drive versus saturation. |
| CONSOLE ONE | Fix bypass placement and prioritize accurate metering and gain staging. |
| REELSAT | Offer compact controls with smaller reels and clearer relationships between input, saturation, speed, and output. |
| VALVE DRIVE | Resolve PRE/POST crowding and clarify emphasis, bias, density, and even/odd controls. |
| STRIKE FET | Keep the simple control grouping; show exact timing values and input/GR calibration. |
| LUMEN OPTO | Explain response and recovery behavior; distinguish input trim from gain/makeup. |
| BUSFORGE VCA | Clarify knee and release behavior; visually identify when auto release overrides manual timing. |
| SILK PASSIVE EQ | Fix small VU scale crowding and explain simultaneous boost/cut behavior with readable values. |
| PLATE FOUR | Explain character A/B/C/D and quality choices; offer compact controls with a smaller chamber illustration. |

These are design recommendations based on inspected interfaces and code, not results of usability sessions with customers.

## What to retain

- A consistent analog chassis and dedicated product accent colors.
- The five-column Heritage EQ layout.
- Graph-led digital workflows with draggable nodes, thresholds, crossovers, and taps.
- Visible units on many digital values.
- Categorized presets and the analog comparison/history toolbar.
- Distinct visual identities for the analog and digital bundles, while sharing interaction conventions.

## Suggested acceptance checks for future improvements

1. **Feedback accuracy:** compare displayed curves and meters with independently measured response and DSP telemetry.
2. **Sizing:** inspect minimum, default, and large windows at 100%, 125%, 150%, and 200% Windows display scaling.
3. **Precision workflow:** enter exact frequency/timing/gain values, fine-adjust, reset, and confirm consistent behavior across families.
4. **Preset workflow:** load Default, modify, compare A/B, undo/redo, save, encounter invalid names, paste invalid data, and recover clearly.
5. **Active-state clarity:** select inactive slots, bypass bands/modules, change active counts, enable external sidechain without a routed signal, and enable learn/freeze modes.
6. **Accessibility:** verify keyboard traversal, focus indication, and Narrator names/values/actions for custom components.
7. **DAW coexistence:** confirm shortcuts and keyboard focus do not unintentionally interfere with host transport and navigation.

For graph workflow references, [FabFilter's display and workflow documentation](https://www.fabfilter.com/help/pro-q/using/eqdisplay) describes direct manipulation and fine-adjustment patterns. Adopt useful interaction principles while keeping Amanorsac's visual identity.

## Recommended implementation order

1. Repair misleading meters, curves, and processing labels.
2. Standardize the toolbar, exact entry, and preset feedback.
3. Improve small-size readability and fix visible layout defects.
4. Clarify active slots, mode dependencies, and control meaning.
5. Verify accessibility, DPI behavior, and live DAW interactions.
6. Add compact views and refine decoration after workflow is reliable.

The highest-value UI change is making it easy to answer: **What is this plugin doing, how much is it doing, and is the result better at the same loudness?**
