# Firefly Phase 0 — bite-sized sub-plan

Goal: a booting empty Firefly `.ppma` plus fully unit-tested pure logic for
bins, presets, diff, and baseline serialization. STOP for human review at the end.

## Ground rules (from the master plan + discovered constraints)
- **Receive-only.** No TX/jam/replay code anywhere.
- **Pure logic is framework-free.** Everything in
  `firmware/application/external/firefly/logic/` includes only the C++ stdlib —
  no PortaPack headers — so it compiles on the host with `g++ -std=c++17`.
- **Dedicated test target.** Firefly host tests build as a standalone doctest
  executable `firefly_test` (NOT bolted onto the rotted stock `application_test`).
  Registered with ctest; added to the `build_tests` aggregate.
- **Container is the toolchain.** Build/test via the `portapack-dev` image
  (colima, vz+Rosetta, amd64). Wrapper: `scripts/run-host-tests.sh [ctest-regex]`.

## Module layout
```
firmware/application/external/firefly/
  logic/                        # pure, host-testable, no PortaPack includes
    firefly_bins.hpp/.cpp       # freq<->bin index, bin container
    firefly_presets.hpp/.cpp    # parse range lists, band_role(freq)
    firefly_diff.hpp/.cpp       # flag suspect bins vs baseline
    firefly_baseline_io.hpp/.cpp# serialize/parse baseline blob <-> bytes
  main.cpp  ui_firefly.hpp/.cpp # device UI + radio glue (framework) — Task 0.1
firmware/test/application/
  firefly_test_main.cpp         # doctest main for firefly_test
  test_firefly_bins.cpp
  test_firefly_presets.cpp
  test_firefly_diff.cpp
  test_firefly_baseline_io.cpp
```

## Task order (TDD: failing test -> minimal impl -> pass -> commit)
1. **0.2 firefly_bins** — `FireflyBins(start_hz, bin_size_hz, count)`;
   `freq_to_bin`, `bin_to_freq_center`, `count`; out-of-range -> sentinel.
   Test anchors: `freq_to_bin(2.4GHz)==2330` (start 70MHz, 1MHz bins),
   `bin_to_freq_center(0)==70'500'000`, `count()==5930`.
2. **0.3 firefly_presets** — `parse_ranges(text)` -> `{start,stop,label}` tolerant
   of blanks/`#`comments; `band_role(freq)` -> `BandRole`. Enum must include the
   test literals `ISM433`, `AnalogVideoHigh`, plus roles from the design band table
   (SubGHz ISM, analog video low/high, cellular, WiFi/BT 2.4G, WiFi5, Unknown).
3. **0.4 firefly_diff** — `flag(live, baseline, cfg, bins)` -> indices where
   `live[i]-baseline[i] >= cfg.delta_db` AND `live[i] >= cfg.floor_dbm` AND the
   bin's frequency is in an enabled band. Uses FireflyBins + band_role.
4. **0.5 firefly_baseline_io** — `serialize(Baseline)->bytes`, `parse(bytes)->optional<Baseline>`;
   header {magic, version, bin_size_hz, start_hz, count, unix_time} + int8 array.
   Reject bad magic / truncated buffer. Buffer-based (SD `File` wrapper is Phase 4).
5. **0.1 scaffold** — copy the `level` external app as template, rename to Firefly,
   empty `FireflyView`, register in external.cmake + external.ld, build `firefly.ppma`.
   (Runs after the baseline firmware build is confirmed green.)
6. **0.6 footprint** — `.ppma` size + (device) free-RAM note; confirm ~6 KB bin
   arrays fit; write `docs/plans/firefly-phase-1.md`.

## Acceptance
- `ctest -R firefly_test` green for bins, presets, diff, baseline_io.
- `firefly.ppma` builds (device boot/RAM = human gate).
- Footprint recorded; Phase 1 plan written. **Then STOP.**
