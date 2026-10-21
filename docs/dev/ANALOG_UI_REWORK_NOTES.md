# Analog bundle UI rework

Date: October 11, 2026.

## Direction and scope

Reworked the analog collection in A01–A10 order. The design retains physical knobs, illuminated keys, analog gain-reduction meters, and product accents, with a cleaner graphite metal chassis and more precise control placement.

The initial layout pass used native JUCE backdrops and product illustrations. Following the user's approval of the bronze-tinted Kente concept, the analog backdrops now use actual generated bitmap material and black/brass knob caps. Borders, legends, live pointers, controls, and hit areas remain in one coordinate system and scale together. The original bitmap artwork remains in the repository as reference. See [Kente skin implementation](KENTE_SKIN_IMPLEMENTATION.md) for the asset files, edit record, generation prompts, and validation.

## Shared edits

- New `AnalogWorkbench.h` supplies a cached tinted Kente backdrop, consistent input/output rails, panel geometry, captions, parameter readouts, and layout helpers.
- Reduced repeated logos, ornamental frames, screws, and large decorative areas.
- Established one 1440 × 900 layout canvas, 1200 × 750 default window, and 1008 × 630 minimum window for all ten plugins.
- Retained the shared preset toolbar, modified-state indicator, A/B, copy/paste, undo/redo, and preset-management dialogs.
- Added persistent numeric values with units beneath knobs. Double-click a value or knob to type; Ctrl/Cmd-click a knob to restore its default.
- Reworked knob materials with generated black/brass caps, live ivory pointers, fine ticks, and amber/band-colored value arcs.
- Corrected knob pointer/value-arc placement to use the slider's normalized mapping, including skewed frequency and timing ranges.
- Put bypass in the same lower-right location across the collection.
- Retained stable parameter IDs, ranges, defaults, automation attachments, state/preset formats, licensing integration, and the surface API used by the rack.
- Left DSP and factory preset values unchanged.

## Per-plugin edits

| Order | Plugin | Layout and asset changes |
| --- | --- | --- |
| A01 | Heritage EQ | Five aligned band strips with explicit enabled states and frequency/gain/Q-or-slope values; consolidated filter, character, stereo, auto-gain, and oversampling strip. |
| A02 | Iron Pre | Separate transformer and tone/loading panels; aligned drive/saturation and tone knobs; horizontal transformer/impedance/mode choices; pad and polarity controls beside each other. |
| A03 | Console One | Clear channel-stage and EQ hierarchy; aligned low/high gains around the mid-frequency/gain column; relocated bypass to remove the old overlap. |
| A04 | Reelsat | Smaller vector reel asset; formula/speed selection beside the transport; evenly spaced character controls and modulation/noise row. |
| A05 | Valve Drive | Smaller vector valve chamber; separated pre/post emphasis controls with full labels; spaced harmonic controls into two rows. |
| A06 | Strike FET | Dedicated GR panel, equal-sized attack/release/makeup/saturation controls, and a clear ratio row; separated input HPF from sidechain HPF and external sidechain. |
| A07 | Lumen Opto | GR panel above primary gain/recovery controls; separate response/tube-color/link row. |
| A08 | Busforge VCA | GR panel, aligned primary compressor controls, and a separate ratio/knee/auto-release/link strip. |
| A09 | Silk Passive EQ | Three separate low/mid/high sections with readable independent boost/cut values; output-stage/drive strip; removed the cramped decorative VU row. |
| A10 | Plate Four | Compact vector plate asset, horizontal character choices, two aligned rows of controls, and a separate era/tension/treble strip. |

## Verification

The editor render harness now checks actual child parameter bindings, keeps interactive controls within the faceplate, and rejects overlapping control hit areas. This prevents a visual refactor from silently dropping a parameter or placing it outside the usable surface.

Completed verification:

- All ten Release VST3 and Standalone targets built successfully in `build/win-x64`.
- All ten `analog-ui` CTest layout checks passed; all 169 distinct analog parameter bindings remain represented.
- Rendered each plugin at 1200 × 750 and 1008 × 630. Reviewed both sizes and adjusted lower-strip readout clearances.
- Rendered factory presets on Heritage EQ and Strike FET to check that preset selection updates the knobs and numeric values.
- Rebuilt and rendered the rack to confirm the new surface dimensions embed correctly.
- Rebuilt and ran `Amanorsac.Analog.EngineAudit`: passed with zero failed CTest checks. This covers analog audio behavior, numerical safety, bypass/mix/sidechain behavior, factory preset loading, state recall, and rack fidelity/routing.
- `git diff --check` passed.

Use the [preview gallery](../ui-evidence/analog-redesign/index.html) to switch between all ten plugins and their default/minimum window sizes. These are real editor snapshots, not design mockups. The gallery is local and can be opened in a browser.

| Product | Default preview | Minimum-size preview |
| --- | --- | --- |
| Heritage EQ | [A01](../ui-evidence/analog-redesign/A01.png) | [A01 small](../ui-evidence/analog-redesign/A01-small.png) |
| Iron Pre | [A02](../ui-evidence/analog-redesign/A02.png) | [A02 small](../ui-evidence/analog-redesign/A02-small.png) |
| Console One | [A03](../ui-evidence/analog-redesign/A03.png) | [A03 small](../ui-evidence/analog-redesign/A03-small.png) |
| Reelsat | [A04](../ui-evidence/analog-redesign/A04.png) | [A04 small](../ui-evidence/analog-redesign/A04-small.png) |
| Valve Drive | [A05](../ui-evidence/analog-redesign/A05.png) | [A05 small](../ui-evidence/analog-redesign/A05-small.png) |
| Strike FET | [A06](../ui-evidence/analog-redesign/A06.png) | [A06 small](../ui-evidence/analog-redesign/A06-small.png) |
| Lumen Opto | [A07](../ui-evidence/analog-redesign/A07.png) | [A07 small](../ui-evidence/analog-redesign/A07-small.png) |
| Busforge VCA | [A08](../ui-evidence/analog-redesign/A08.png) | [A08 small](../ui-evidence/analog-redesign/A08-small.png) |
| Silk Passive EQ | [A09](../ui-evidence/analog-redesign/A09.png) | [A09 small](../ui-evidence/analog-redesign/A09-small.png) |
| Plate Four | [A10](../ui-evidence/analog-redesign/A10.png) | [A10 small](../ui-evidence/analog-redesign/A10-small.png) |

Local binaries live under `build/win-x64/AmanorsacAxx_artefacts/Release/VST3` and `Standalone`, with `Axx` replaced by each product ID. Licence enforcement remains OFF in this existing development configuration; this pass did not change licensing settings.

## Files

- [AnalogWorkbench.h](../../src/common/ui/AnalogWorkbench.h): shared cached Kente backdrop and layout/control helpers.
- [AnalogChassis.h](../../src/common/ui/AnalogChassis.h): knob material and normalized pointer placement.
- [HeritageEditor.cpp](../../src/common/ui/HeritageEditor.cpp): A01 layout.
- [AnalogPageEditor.cpp](../../src/common/ui/AnalogPageEditor.cpp): A02–A10 layouts and native product illustrations.
- [EditorRender.cpp](../../tests/ui/EditorRender.cpp): render and parameter/bounds validation.
- [CMakeLists.txt](../../CMakeLists.txt): registers the ten analog layout checks.

## Limits

This pass changes the analog editor layouts and appearance. It does not implement the DSP recommendations in the sound audit or redesign the digital bundle. Live DAW interaction, screen-reader behavior, and the complete Windows DPI matrix require separate verification. Building local plugins does not install them into the user's DAW folders or replace an installer package.
