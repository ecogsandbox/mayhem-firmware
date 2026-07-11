# Firefly Reference Map (Task B3)

Resolved against the pinned checkout **v2.4.0** (commit `5c719645`, SHA verified
against upstream `portapack-mayhem/mayhem-firmware` v2.4.0). Worktree:
`/Users/me/firefly-work`. All paths are repo-relative and verified to exist.

> Note: `git describe` reports `nightly-tag-2026-03-25` because that tag and
> `v2.4.0` point at the *same commit*; the pin is correct by SHA.

Firefly must **reuse** these acquisition paths, not reimplement them.

---

## 1. Wideband stepped sweep + waterfall — Looking Glass  *(Phase 1)*
- `firmware/application/apps/ui_looking_glass_app.cpp` / `.hpp`
- Class `GlassView`. Imitate/call:
  - `on_channel_spectrum(const ChannelSpectrum&)` — per-slice FFT ingest (~line 206)
  - `get_freq_from_bin_pos(uint16_t)` — bin→frequency mapping (lines 94–102)
  - `retune()` — `radio::set_tuning_frequency` + `baseband::spectrum_streaming_start` (~line 117)
  - `on_range_changed()` — computes `each_bin_size`, `looking_glass_step`, `f_center_ini` (~254)
  - sweep advance: `f_center += looking_glass_step` (~line 235)

## 2. Single-frequency RSSI meter + history graph — Level / Detector  *(Phase 2)*
- `firmware/application/external/level/ui_level.cpp` / `.hpp` / `main.cpp`
- `firmware/application/external/detector_rx/ui_detector_rx.*`
- Class `LevelView`: `on_statistics_update(const ChannelStatistics&)`,
  `set_display_freq(int64_t)`, `change_mode(freqman_index_t)`, `map(...)` value scaling.
  Uses `receiver_model` + `RxRadioState`.

## 3. Range scan / stop-on-active + freqman — Scanner / Recon  *(Phase 4/5)*
- `firmware/application/external/scanner/ui_scanner.*`
- `firmware/application/apps/ui_recon.*`, `ui_recon_settings.*` (built-in, not external)
- Freqman backing: `firmware/application/freqman.cpp/.hpp`, `freqman_db.cpp/.hpp`

## 4. Analog demod AM/NFM/WFM — Analog Audio  *(Phase 3)*
- `firmware/application/apps/analog_audio_app.cpp` / `.hpp`
- `receiver_model.set_modulation(...)` + `set_am_configuration` /
  `set_nbfm_configuration` / `set_wfm_configuration`

## 5. 5.8 GHz analog video detection — FPV Detect  *(Phase 3/4)*
- `firmware/application/external/fpv_detect/ui_fpv_detect.*`

## 6. External-app scaffolding / build / registration  *(Task 0.1)*
- App-info struct: `firmware/common/external_app.hpp`
  (`application_information_t`, `CURRENT_HEADER_VERSION = 0x03`, `app_location_t`)
- Build glue: `firmware/application/external/external.cmake`,
  `firmware/application/external/external.ld`
- Address helper: `firmware/tools/external_app_info.py`
  (ranges 0xADB00000–0xAE020000; per-app addresses live in `external.ld`)

**Template app: `level`** — minimal 3-file single-`View` RX app that already uses
`receiver_model`, `RxRadioState`, `app_settings::SettingsManager`, `baseband_api`
(exactly Firefly's surface). `tuner`/`detector_rx` are alternatives.

**Files that register a new external app** (model = `level`, ~5 edit sites):
1. `external/firefly/main.cpp` — `initialize_app(NavigationView&)` in
   `namespace ui::external_app::firefly` + the
   `__attribute__((section(".external_app.app_firefly.application_information")))
   application_information_t` struct (app_name, icon bitmap, `icon_color`,
   `menu_location = app_location_t::RX`, `m4_app_tag`).
2. `external/firefly/ui_firefly.cpp` + `.hpp` — the `View` subclass.
3. `external/external.cmake` — TWO edits: add sources to `set(EXTCPPSRC ...)`
   (level at lines 231–233) AND add `firefly` to `set(EXTAPPLIST ...)` (~line 345, level ~400).
4. `external/external.ld` — TWO edits: a `ram_external_app_firefly (rwx) : org = 0xAD..., len = 32k`
   MEMORY entry (level at line 74) AND a matching `.external_app_firefly` output section with
   `KEEP(*(.external_app.app_firefly.application_information)); *(*ui*external_app*firefly*);`
   (level at lines 413–417).

## 7. Radio control — `ReceiverModel`  *(all phases)*
- `firmware/application/receiver_model.hpp` / `.cpp`
- `set_target_frequency(rf::Frequency)` / `target_frequency()`,
  `set_sampling_rate(uint32_t)`, `set_baseband_bandwidth(uint32_t)`,
  `set_lna(uint8_t)`, `set_vga(uint8_t)`, `set_rf_amp(bool)`,
  `set_modulation(Mode)`, `set_squelch_level(...)`, `enable()` / `disable()`.
- Raw tuning: `radio::set_tuning_frequency` in `firmware/application/radio.cpp`.

## 8. Spectrum frames to the app — ChannelSpectrum / baseband_api  *(Phase 1)*
- Message types: `firmware/common/message.hpp` — `struct ChannelSpectrum` (~345),
  `ChannelSpectrumFIFO`, `ChannelSpectrumConfigMessage`, `SpectrumStreamingConfigMessage`;
  IDs `ChannelSpectrumConfig = 15`, `SpectrumStreamingConfig = 16`.
- App-side subscriber: `firmware/application/ui/ui_spectrum.hpp` / `.cpp`
  (subscribe to `Message::ID::ChannelSpectrum`).
- Control API: `firmware/application/baseband_api.hpp` —
  `spectrum_streaming_start()` / `spectrum_streaming_stop()` (~131), `set_spectrum(...)` (~100).
- `SpectrumCollector` itself lives in the M4 baseband sources (not in this app checkout);
  apps interact only via the `ChannelSpectrum` FIFO. Reference consumer: `GlassView::on_channel_spectrum`.

## 9. SD card read/write — `class File`  *(Phase 4/5)*
- `firmware/application/file.hpp` (class `File` ~line 308) / `file.cpp`
- `open(path, read_only=true, create=false)`, `create(path)`, `close()`,
  `read(void*, Size)`, `write(const void*, Size)`, `seek(uint64_t)`, `tell()`,
  `truncate()`, `eof()`, `write_line(std::string)`, static `read_file(path)`,
  `open_fatfs(path, BYTE mode)`. Returns `Result<T,Error>` / `Optional<Error>`.

## 10. Host unit-test harness  *(Tasks 0.2–0.5)*
- Framework: **doctest** — vendored at `firmware/test/include/doctest.h`;
  test mains use `#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN`.
- Layout: `firmware/test/CMakeLists.txt` (`enable_testing()`, custom target
  `build_tests` → `application_test` + `baseband_test`).
  - `firmware/test/application/` — `CMakeLists.txt`, `main.cpp`, `test_*.cpp`
    (match style of `test_freqman_db.cpp`, `test_utility.cpp`), helpers
    `mock_file.hpp`, `linker_stubs.cpp`. Compiled `g++ -std=c++17`.
- **Add a test:** append the new `test_firefly_*.cpp` to the
  `add_executable(application_test ...)` list in
  `firmware/test/application/CMakeLists.txt` (also add the firefly logic `.cpp`).
- **Build + run** (from a CMake build dir configured at `firmware/`):
  ```
  cmake ..
  make build_tests
  ctest            # or run ./test/application/application_test directly
  ```

## 11. Looking Glass frequency-cast bug (upstream PR #3253)  *(watch in Phase 1)*
- `firmware/application/apps/ui_looking_glass_app.cpp`,
  `GlassView::get_freq_from_bin_pos(uint16_t pos)` lines **94–102**.
  - line 98 (single-pass) and line 100 (multi-pass) evaluate `pos`×range products
    in 32-bit before assigning to 64-bit `rf::Frequency`.
  - Fix = force 64-bit (`rf::Frequency`/`int64_t`) casts on those products.
    Also review `on_range_changed()` (~254–286) and `f_center += looking_glass_step` (~235).
  - Port this single fix into Firefly's sweep code if the mapping looks off; do **not** move the pin.
