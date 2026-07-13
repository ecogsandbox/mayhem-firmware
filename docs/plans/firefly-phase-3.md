# Firefly Phase 3 — Identify (demod confirm) — bite-sized plan

Goal: an Identify view with selectable AM/NFM/WFM demod (to confirm a suspect
audibly), reachable from a suspect or manually; plus a 5.8 GHz analog-video
detection mode. Reuse Analog Audio / Level for demod; reuse/cross-link FPV Detect
for 5.8 GHz. Build-verified only (no HackRF); bench acceptance (a planted FM audio
bug is audible; a 5.8 GHz analog video carrier is detectable) is a deferred gate.

## Pure logic (framework-free, host-tested)
- **P3.1 `firefly_fpv`** — 5.8 GHz analog-video channel tables (RaceBand,
  Fatshark, Boscam A/B/E, etc.) as `{band, channel, freq_hz}`, sourced from FPV
  Detect's data (see study). Functions:
  - `fpv_channels()` → the full list.
  - `nearest_fpv_channel(freq_hz)` / `is_fpv_video_freq(freq_hz, tol_hz)` — classify
    a frequency as an FPV video channel within a tolerance.
  All integer, no framework headers, doctest-covered with a few known channels
  (e.g. RaceBand R1 5658, R4 5769, and a boundary).

## Device glue (build-verified)
- **P3.2 `ui_firefly_identify`** view:
  - ctor takes a target frequency + optional initial mode.
  - Modulation selector (OptionsField AM/NFM/WFM) that switches baseband image +
    `ReceiverModel::Mode` + config exactly like Level/Analog Audio's `change_mode`.
    Audio to the speaker; a volume control; optional audio level/spectrum.
  - Tune field to adjust the target.
  - Clean teardown (audio stop, receiver disable, sample-rate reset).
- **P3.3 5.8 GHz video mode:** a "5.8G video" action that, using `firefly_fpv`'s
  channel list, measures carrier power on each FPV channel (Capture-mode RSSI, as
  in Locate/FPV Detect) and flags channels above a threshold — an analog-video
  carrier presence indicator. (Cross-link to FPV Detect if simpler; otherwise a
  small per-channel power scan reusing Phase 2's RSSI read.)
- **P3.4 wiring:** Identify reachable manually from the home; suspect→Identify is
  part of the Phase 5 guided flow.

## Constraints
- Receive-only (demod is RX). Pure channel data stays framework-free + host-tested.
- Analog video is detected by carrier presence/power only — no video decode claim.

## Acceptance (deferred to hardware)
- A planted FM audio bug is audible via NFM/WFM.
- A 5.8 GHz analog video source registers as a detected carrier on its channel.
