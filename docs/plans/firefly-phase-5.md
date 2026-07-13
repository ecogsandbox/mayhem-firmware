# Firefly Phase 5 — Guided flow, logging, export — bite-sized plan

Goal: a hybrid Home menu (Guided + Manual), a guided state machine
(Sweep → Suspects → Locate → Identify → Log), and a CSV session log on SD with
export. Build-verified only (no HackRF); field acceptance (a full guided run for a
2.4 GHz WiFi camera + 5.8 GHz analog camera + BLE beacon at once) is deferred.

## Pure logic (framework-free, host-tested)
- **P5.1 `firefly_log`** — CSV formatting for the session log:
  - `csv_header()` → the column header line
    (`timestamp,frequency_hz,power_dbm,band_role,mode,operator_tag`).
  - `format_csv_row(timestamp, freq_hz, power_dbm, band_role_str, mode_str, operator_tag)`
    → one RFC4180-safe CSV line (quote+escape fields containing comma/quote/newline).
  - a `band_role_name(BandRole)` / mode-name helper if useful.
  All stdlib-only, doctest-covered (incl. an operator_tag with a comma and a quote).

## Device glue (build-verified)
- **P5.2 CSV log SD writer** — append rows to `/FIREFLY/LOG/<session>.csv`
  (create with header if new; append thereafter, via `File`). Read `rtc_time` for
  the timestamp (also backfill the baseline timestamp deferred from Phase 4).
- **P5.3 Guided flow controller** — a small state machine view sequencing
  Sweep → pick a suspect → Locate → Identify → write a log row → next. Wire the
  Sweep suspect list to be selectable (deferred from Phase 2/3): selecting a
  suspect opens Locate/Identify on its frequency and records it.
- **P5.4 Hybrid Home menu** — `FireflyView` becomes Guided (start the guided flow)
  + Manual entries (the existing Sweep/Locate/Identify/FPV buttons) + an
  "Export/Log" affordance.
- **P5.5 RAM** — the app is ~60% of its 32 KB `external.ld` slice. If Phase 5
  pushes it over, bump `ram_external_app_firefly` region `len` (there is headroom
  to 64 KB before the next app region at 0xAE050000). Re-measure after building.

## Constraints
- Receive-only. Pure CSV logic stays framework-free + host-tested.
- Log columns exactly: timestamp, frequency, power_dbm, band_role, mode, operator_tag.

## Acceptance (deferred to hardware)
A full guided run completes for three planted emitters at once (2.4 GHz WiFi
camera, 5.8 GHz analog camera, BLE beacon): each detected, located, identified
where possible, and written to the CSV log.
