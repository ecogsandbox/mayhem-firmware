# Firefly — On-Device Acceptance Checklist

All Phases 0–5 were built **build-verified only** (no HackRF available). Everything
below is deferred hardware verification. Flash the firmware built from this branch
(or drop `firefly.ppma` on an SD card whose device runs the matching firmware),
then work through the gates. Use the known-emitter kit from the plan (§F).

## Setup
- [ ] Build: `docker run --rm --platform linux/amd64 -e VERSION_STRING=v2.4.0 -v <repo>:/havoc portapack-dev make -j8`.
- [ ] Copy `build/firmware/application/firefly.ppma` → SD `/APPS/`. Flash
      `build/firmware/portapack-mayhem-firmware.bin` to the HackRF (this build has
      **DOOM disabled** to fit the 1 MB flash — the `.ppma` must match the flashed firmware).
- [ ] Boot H4M: "Firefly" appears in the RX menu, opens, navigates back cleanly.
- [ ] Note free RAM with Firefly open (app uses ~71% of its 32 KB slice statically;
      sweep bin arrays are heap). Confirm no OOM on the full 70 M–6 GHz preset.
- [ ] Confirm the app loads at `external.ld` org `0xAE040000`.

## Phase 1 — Sweep + presets
- [ ] With the "Sub-GHz ISM" preset, a known **433 MHz** transmitter appears in the
      suspect list at plausible power, tagged `ISM433`.
- [ ] A full sweep pass wraps correctly; suspect list refreshes each pass.
- [ ] DC/edge skip aligns with the real FFT layout (no phantom DC spike suspect).
- [ ] Open Sweep → Done → open another RX app: no hang (sample-rate reset works).
- [ ] Preset switching (2.4G / 5.x / Full) re-grids the sweep without crash.

## Phase 2 — Locate (RSSI proximity)
- [ ] With a directional antenna, the dB reading rises smoothly approaching a
      planted transmitter and falls retreating; the tone pitch tracks it.
- [ ] "RSSI proximity / Not a bearing" disclaimer is visible.
- [ ] Frequency-keypad re-tune round-trips; teardown leaves a sane radio state.

## Phase 3 — Identify + FPV scan
- [ ] A planted FM audio bug is audible via NFM/WFM at plausible volume; AM works.
- [ ] Mode switching AM↔NFM↔WFM has no audio glitch/hang.
- [ ] A 5.8 GHz analog video source registers as a detected carrier on its channel
      in the FPV scan; tune the per-channel dwell/threshold for real sensitivity.

## Phase 4 — Baseline capture + diff
- [ ] Sweep one full pass, Save baseline → `/FIREFLY/BASELINE/<start>_<count>.FBL`
      is written (status shows "baseline saved").
- [ ] In a live-WiFi room, a newly planted 5.8 GHz analog camera surfaces as NEW
      against a clean baseline (Diff ON) while ambient WiFi does not.
- [ ] `delta_db` / `floor_dbm` defaults (10 / −90) give sensible sensitivity.

## Phase 5 — Guided flow + logging
- [ ] Full guided run for three planted emitters at once (2.4 GHz WiFi camera,
      5.8 GHz analog camera, BLE beacon): each detected → Located → Identified where
      possible → logged.
- [ ] Suspect selector + "Act >" opens the action hub; Locate/Identify launch on the
      suspect frequency; Log writes a row; operator-tag entry works.
- [ ] `/FIREFLY/LOG/session.csv` has a header + well-formed rows; RTC timestamps sane.

## Known constraints / notes
- **Receive-only**: no TX/jam/replay anywhere. Single-channel RSSI proximity only
  (not a bearing). RF-active detection only — dormant/non-transmitting devices
  cannot be found.
- **Flash edge**: firmware is at the 1 MB HackRF limit (DOOM disabled to fit).
- **Provisional band table** in `band_role` (design doc not in tree) — reconcile.
- **Authorization**: sweep only owned or client-authorized premises.
