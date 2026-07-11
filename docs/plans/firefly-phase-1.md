# Firefly Phase 1 — Sweep + presets (bite-sized plan)

Goal: a Sweep view that runs a stepped wide sweep over a chosen preset, folds
spectrum frames into a `FireflyBins` array with max-hold, shows a waterfall, and
lists suspects by an absolute threshold, each tagged by `band_role`.
(Baseline diff arrives in Phase 4; Phase 1 uses an absolute threshold only.)

**Reuse (do not reimplement):** Looking Glass acquisition
(`ui_looking_glass_app.cpp` `GlassView`), `ChannelSpectrum` FIFO +
`baseband_api::spectrum_streaming_start/stop`, `ReceiverModel`. See
`docs/plans/firefly-reference-map.md` §1, §7, §8.
**Watch:** the PR #3253 frequency-cast site (`get_freq_from_bin_pos`, lines 94–102);
port the 64-bit cast fix into Firefly's sweep mapping if bins land on wrong freqs.

## Pre-work
- **P1.0 Reconcile band table.** Replace the *provisional* table in
  `firefly_presets.cpp` with the design-doc band table (`band_role` was flagged
  provisional in Phase 0). Update tests. Pure-logic, host-tested — no device needed.

## Tasks
- **1.1 Sweep controller skeleton.** New `firefly/ui_firefly_sweep.{hpp,cpp}`.
  Mirror `GlassView`'s tune loop: set `ReceiverModel` sample rate/gains, step
  `f_center` across the preset range, `spectrum_streaming_start`, and receive
  `ChannelSpectrum` frames via a message handler. No display yet — log frame
  counts. Verify on device that frames arrive across the range.
- **1.2 Fold frames → bins (max-hold).** Map each spectrum slice's bins to
  `FireflyBins` indices (reuse Phase 0 `firefly_bins`) and keep a per-bin
  max-hold `int8` dBm array over repeated passes. Extract the slice→bin mapping
  into a pure, host-tested helper so the arithmetic (and any #3253-class cast)
  is unit-tested off-device.
- **1.3 Preset selection.** Ship default freqman-style range files to SD under a
  Firefly folder; load with `firefly_presets::parse_ranges`. UI to pick a preset
  (band-limited presets keep the sweep fast — Risk G). Default to a 2.4 GHz / 5.8 GHz
  TSCM-relevant preset.
- **1.4 Waterfall.** Reuse the `ui_spectrum` Waterfall widget to render the sweep.
- **1.5 Suspect list.** Flag bins above an absolute threshold (tunable), tag each
  with `band_role(center_freq)`, show freq + power + band tag. (Phase 4 swaps the
  absolute threshold for `firefly_diff` against a saved baseline.)
- **1.6 #3253 check.** If bins map to visibly wrong frequencies, port the 64-bit
  frequency-cast fix; add a host test capturing the corrected mapping.

## RAM watch (per Risk G)
Sweep adds the max-hold bin array (~5.8 KB) + waterfall buffer. Measure free RAM
with the Sweep view open; if tight, drop bin resolution or trim the waterfall.

## Acceptance (bench)
A known **433 MHz** transmitter appears in the suspect list at a plausible power
and with the correct band tag (`ISM433`). Not done on a successful build alone.

## Notes
- Keep all new pure arithmetic (slice→bin, thresholding) in
  `external/firefly/logic/` with host tests; only radio/UI glue touches the framework.
- Receive-only: no TX paths introduced.
