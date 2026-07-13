# Firefly Phase 4 — Baseline capture + diff — bite-sized plan

Goal: capture an RF baseline for a site and diff live sweeps against it so only
NEW signals surface. Reuses the Phase 0 pure `firefly_diff` and
`firefly_baseline_io` (both already host-tested). Build-verified only (no HackRF);
field acceptance (a newly planted 5.8 GHz camera surfaces as NEW against a clean
baseline while ambient WiFi does not) is a deferred gate.

## Pure logic (framework-free, host-tested)
- **P4.1 `baseline_matches_grid`** (add to `firefly_baseline_io`): a diff is only
  valid if the saved baseline was captured on the same bin grid as the live sweep.
  `bool baseline_matches_grid(const Baseline&, uint64_t start_hz, uint64_t bin_size_hz, std::size_t count)`
  → true iff start/bin_size/count all match. Host-tested. (firefly_diff itself is
  already tested from Phase 0.)

## Device glue (build-verified)
- **P4.2 SD baseline wrapper** (thin, device-only): around the pure
  serialize/parse:
  - `write_baseline_sd(path, const Baseline&)` → `serialize()` then `File` write.
  - `read_baseline_sd(path)` → `File` read then `parse()` → `optional<Baseline>`.
  Store baselines under an SD `/FIREFLY/BASELINE/` folder, one file per site/preset.
- **P4.3 Sweep view integration:**
  - "Save baseline" action: build a `Baseline{start,bin_size,samples=bins_max_,unix_time}`
    from the current sweep grid and write it to SD.
  - "Diff mode" toggle: load the baseline for the current grid
    (`baseline_matches_grid` gate; warn if mismatched), and when building the
    suspect list, run `firefly::flag(live=bins_max_, baseline.samples, cfg, bins)`
    so only NEW bins (rise >= delta_db, above floor, in enabled band) are shown.
  - Expose `delta_db` and `floor_dbm` as settable fields (DiffConfig).
  - Absolute-threshold mode (Phase 1) remains when diff is off.

## Constraints
- Receive-only. Reuse the tested pure modules; the SD wrapper stays thin.
- The diff requires baseline & live on the SAME grid — enforce via baseline_matches_grid.

## Acceptance (deferred to hardware)
In a live-WiFi room, a newly planted 5.8 GHz analog camera surfaces as NEW against
a clean baseline while the ambient WiFi (present in the baseline) does not.
