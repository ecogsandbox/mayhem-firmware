# Firefly Footprint Report (Task 0.6)

Recorded at end of Phase 0 (empty scaffold + pure logic). Numbers will grow as
views are added; re-measure at every phase gate (Risk G: RAM/flash).

## Flash (.ppma size)
| App | `.ppma` bytes | Note |
|-----|--------------|------|
| `firefly.ppma` (Phase 0, empty view) | **1048** | placeholder View only, no radio/baseband/logic |
| `level.ppma` (reference, full RSSI meter) | 27100 | comparable target once Locate/Sweep views land |

The 1 KB scaffold is expected — the empty `FireflyView` carries almost no code.
Budget headroom vs. a real RX app (~27 KB for `level`) is comfortable.

## External-app RAM slice
- `external.ld` region for Firefly: `ram_external_app_firefly (rwx) : org = 0xAE040000, len = 32k`.
- So the app's static RAM slice is **32 KB (0x8000)**.

## Coarse-bin array budget (the Phase 0 risk to retire)
Default sweep grid: start 70 MHz, 1 MHz bins, **5930 bins** (70 MHz–6 GHz), `int8` dBm.
- One bin array (live OR baseline): 5930 bytes ≈ **5.8 KB**.
- Baseline diff needs both resident: 2 × 5930 = **11 860 bytes ≈ 11.6 KB**.

11.6 KB of bin data fits within the 32 KB app slice with ~20 KB headroom for the
View, the waterfall display buffer, and stack. **Conclusion: coarse bins fit
comfortably** — the central memory risk is retired at the design level. (The
plan's "~6 KB at 1 MHz bins" refers to a single array; the diff pair is ~11.6 KB.)

Caveats to confirm on device (Phase 1):
- Whether the bin arrays live in the 32 KB app region or are heap-allocated from
  the shared framework app heap changes what "fits" means — measure actual free
  RAM with Firefly open once the Sweep view allocates them.
- The waterfall buffer size (Looking Glass-style) is the other large consumer;
  size it against remaining RAM in Phase 1.

## Human device gates (NOT verifiable in this build environment)
- [ ] `firefly.ppma` copied to SD `/APPS`, appears under RX menu, opens the
      placeholder view, navigates back without crash (H4M).
- [ ] Free-RAM readout while Firefly is open (firmware memory debug view).
- [ ] Confirm the app loads at `org 0xAE040000` on device — this is one 32 KB
      step above the highest shipping app (`p25_tx` @ 0xAE030000), which follows
      the existing convention and builds clean, but the documented range end in
      `firmware/tools/external_app_info.py` (0xAE020000) is stale, so verify the
      loader accepts this address on real hardware.

## Known pre-existing issue (out of scope, flag for follow-up)
`firmware/tools/external_app_info.py` `external_apps_address_end = 0xAE020000`
is stale — several shipping apps (`mdc_tx`, `epirb_tx`, `fpv_detect`, `p25_tx`)
already exceed it before Firefly. It only drives an informational warning, not
address relocation, so it does not block correctness. Worth a separate upstream fix.
