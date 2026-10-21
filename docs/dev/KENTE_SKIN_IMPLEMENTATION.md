# Approved analog Kente skin

October 11, 2026. User-approved direction: Kente blended into the background with a tint, warm bronze/black materials, brass knob edges, restrained amber lighting, and the cleaner existing analog layouts.

## Edits

- Started with A01 Heritage EQ, checked its actual rendered editor against the approved concept, then applied the same finish to A02–A10 in order.
- Added a generated background PNG containing continuous Kente material, without baked-in controls, labels, borders, or meter states.
- Added a generated transparent black/brass knob-cap PNG without a pointer or scale. Native JUCE pointers, ticks, arcs, values, and attachments remain live.
- Embedded both assets in every analog plugin and the analog rack. Runtime loading uses JUCE BinaryData; installed plugins do not depend on repository paths.
- Blended the patterned material through translucent dark panels, with an additional charcoal tint. The pattern continues beneath controls instead of appearing only around panel borders.
- Added thin brass outlines to the panels, toolbar keys, readouts, and meter windows. Removed ornamental panel screws from this skin.
- Changed illuminated keys and meters to warm amber; retained the five EQ band identification colors.
- Enlarged numeric values and primary captions slightly, retaining the established control coordinates, minimum size, and fixed aspect ratio.
- Cached the composed backdrop once per editor and the knob sprite at 256 × 256 once per module, preserving alpha. No image decoding occurs in audio processing.
- Matched the small reel, valve, and plate illustration frames to the warm chassis. These three illustrations remain native vector drawings.
- Strengthened the render harness to reject a missing embedded backdrop or knob cap and to check that each rotary control displays its actual parameter value, including after preset loading.

The digital bundle, DSP, factory preset values, parameter IDs, state format, licensing settings, and installation folders were not changed by this skin pass.

## Assets and previews

- Background: [KENTE_BRONZE_TEXTURE.png](../../assets/skins/analog/KENTE_BRONZE_TEXTURE.png).
- Knob cap: [BLACK_BRASS_KNOB_CAP.png](../../assets/skins/analog/BLACK_BRASS_KNOB_CAP.png), with genuine alpha transparency.
- Approved design concept: [A01-approved-concept.png](../ui-evidence/kente-skin/A01-approved-concept.png).
- Actual plugin previews: [analog gallery](../ui-evidence/analog-redesign/index.html), with normal/minimum-size views for A01–A10.

The concept is a visual reference. Production panels and working controls are drawn independently over the new texture, so parameter changes never expose baked-in labels or pointers. A single shared material and knob cap keep the bundle consistent; individual layouts remain tailored to each processor.

## Generation record

Used the built-in imagegen tool. The generated preview was approved before implementation. The two production assets were saved into the repository; the original artwork was retained. Production prompts are recorded in [KENTE_ASSET_PROMPTS.md](KENTE_ASSET_PROMPTS.md).

## Validation

- All ten A01–A10 Release editor-render, VST3, and Standalone targets built successfully.
- All ten `analog-ui` CTest checks passed (10/10). The embedded texture and knob cap loaded in each plugin; all 169 parameter bindings were represented and knob values matched the actual parameter state. Control hit areas stayed inside the faceplates without overlaps.
- Rendered every plugin at 1200 × 750 and 1008 × 630, and reviewed the resulting skins and label/readout clearances.
- Rendered A01 with `Chest And Clarity` and A06 with `In Your Face`; parameter values, knob positions, and selected choices followed preset loading.
- Rebuilt the R01 editor-render, VST3, and Standalone targets. Rendered the Heritage EQ module embedded in the rack and confirmed the skin loaded and fit the module view.
- Rebuilt and ran `Amanorsac.Analog.EngineAudit`: passed (1/1). This regression covers audio behavior, numerical safety, parameter audibility, bypass/mix/sidechain behavior, presets/state, and rack routing/fidelity.
- Verified the knob PNG has real alpha transparency (zero at the corner, 253 at the center).
- `git diff --check` passed.

Actual final snapshots are saved under `docs/ui-evidence/kente-skin/A01-final.png` through `A10-final.png`, with corresponding `-small-final.png` files. The gallery's current images were refreshed from those renders. The approved concept remains separately named so it cannot be mistaken for the functioning editor.

Local binaries are in `build/win-x64/AmanorsacAxx_artefacts/Release/VST3` and `Standalone`, with `Axx` replaced by A01–A10. R01 uses the corresponding `AmanorsacR01_artefacts` directory. Licence enforcement remains OFF in the existing development build configuration.

Local builds are not a DAW installation. Full host/DPI and screen-reader verification are outside this pass.
