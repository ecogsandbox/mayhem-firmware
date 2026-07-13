/*
 * Copyright (C) 2026 Firefly contributors
 *
 * This file is part of PortaPack.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; see the file COPYING.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street,
 * Boston, MA 02110-1301, USA.
 */

#ifndef _UI_FIREFLY_SWEEP
#define _UI_FIREFLY_SWEEP

/* Device/UI glue: drives a stepped wideband sweep (mirrors GlassView's
 * acquisition in apps/ui_looking_glass_app.cpp), folds each ChannelSpectrum
 * slice into a global max-hold array via the pure firefly::fold_slice
 * helper, and periodically refreshes a suspect list via
 * firefly::find_suspects. Receive-only: no TX/jam/replay calls. */

#include "ui.hpp"
#include "ui_widget.hpp"
#include "ui_navigation.hpp"
#include "portapack.hpp"
#include "baseband_api.hpp"
#include "radio_state.hpp"
#include "receiver_model.hpp"
#include "event_m0.hpp"
#include "message.hpp"
#include "rf_path.hpp" /* rf::Frequency */

#include "logic/firefly_bins.hpp"
#include "logic/firefly_presets.hpp"          /* BandRole, FreqRange, parse_ranges */
#include "logic/firefly_presets_defaults.hpp" /* BuiltinPreset, kBuiltinPresets, kDefaultPresetIndex */
#include "logic/firefly_sweep.hpp"            /* fold_slice, find_suspects, SweepFoldConfig, Suspect */
#include "logic/firefly_baseline_io.hpp"      /* Baseline, serialize, parse, baseline_matches_grid */
#include "logic/firefly_diff.hpp"             /* DiffConfig, flag */
#include "ui_firefly_baseline_sd.hpp"         /* write_baseline_sd, read_baseline_sd (SD glue) */
#include "ui_firefly_suspect_action.hpp"      /* FireflySuspectActionView -- guided flow, suspect->action */

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ui::external_app::firefly {

class FireflySweepView : public View {
   public:
    FireflySweepView(NavigationView& nav);
    ~FireflySweepView();

    FireflySweepView(const FireflySweepView&) = delete;
    FireflySweepView& operator=(const FireflySweepView&) = delete;

    void focus() override;
    void on_show() override;
    void on_hide() override;

    std::string title() const override { return "Firefly Sweep"; };

   private:
    /* Phase-1 default grid: the "2.4G WiFi/BT" built-in preset -- a fast,
     * small-grid sweep. The operator can switch to any other preset
     * (built-in or SD-loaded) via field_preset_; see apply_preset(). */
    static constexpr uint64_t kBinSizeHz = 1'000'000ULL;
    static constexpr uint64_t kDefaultStartHz = ::firefly::kBuiltinPresets[::firefly::kDefaultPresetIndex].start_hz;
    static constexpr uint64_t kDefaultStopHz = ::firefly::kBuiltinPresets[::firefly::kDefaultPresetIndex].stop_hz;
    static constexpr std::size_t kBinCount = static_cast<std::size_t>((kDefaultStopHz - kDefaultStartHz) / kBinSizeHz);

    /* SD-card overlay file: freqman-style `start,stop,label` lines, parsed
     * via the host-tested firefly::parse_ranges(). Optional -- absent or
     * empty file just leaves the built-ins as the only presets. */
    static constexpr const char16_t* kSdPresetsPath = u"/FIREFLY/PRESETS.TXT";

    /* Baseline captures live here, one file per grid (named by the grid's
     * start frequency -- see baseline_path()). Parent directory is created
     * on demand by write_baseline_sd(). */
    static constexpr const char16_t* kBaselineDir = u"/FIREFLY/BASELINE";

    /* Acquisition parameters, mirroring GlassView's
     * LOOKING_GLASS_MAX_SAMPLERATE / LOOKING_GLASS_SLICE_WIDTH_MAX and its
     * per-slice step (LOOKING_GLASS_SLICE_WIDTH_MAX * (256-6)/256, rounded). */
    static constexpr uint32_t kSampleRate = 20'000'000;
    static constexpr uint32_t kBasebandBandwidth = 20'000'000;
    static constexpr rf::Frequency kStepHz = 19'062'500;

    /* Dropped from 8 to 6 visible rows in Phase 5 to reclaim two rows (11,12)
     * for the suspect-selection controls (field_suspect_sel_ / button_act_)
     * without a full layout overhaul -- the view must still fit in 320px. */
    static constexpr std::size_t kSuspectRows = 6;

    /* Upper bound on sweep bins, clamping a pathological SD preset range.
     * 6000 comfortably covers the widest real range (70 MHz-6 GHz = 5930 bins). */
    static constexpr std::size_t kMaxSweepBins = 6000;

    NavigationView& nav_;

    /* Sets SpectrumAnalysis mode on construction (via ReceiverModel::initialize()).
     * Note: RxRadioState has no destructor and restores nothing — teardown is the
     * explicit stop/disable/shutdown in ~FireflySweepView(). */
    RxRadioState radio_state_{ReceiverModel::Mode::SpectrumAnalysis};

    /* NB: FireflyBins and BandRole live at global scope (see firefly_bins.hpp
     * / firefly_presets.hpp); only fold_slice/find_suspects/SweepFoldConfig/
     * Suspect live in `namespace firefly` (firefly_sweep.hpp). Since this
     * view itself lives in `namespace ui::external_app::firefly`, references
     * to the pure-logic namespace below are fully qualified as `::firefly::`
     * to avoid resolving to this enclosing namespace of the same name. */
    FireflyBins bins_{kDefaultStartHz, kBinSizeHz, kBinCount};
    std::vector<int8_t> bins_max_;
    int8_t threshold_dbm_{-80};
    ::firefly::SweepFoldConfig fold_cfg_{8, 2};

    /* FireflyBins doesn't expose its start_hz, so the current grid's start is
     * tracked here (set alongside bins_ in apply_preset()) for baseline
     * save/load naming and grid-match checks. */
    uint64_t bins_start_hz_{kDefaultStartHz};

    /* Diff-against-baseline mode: when enabled, refresh_suspects() loads the
     * baseline for the current grid and flags bins that rose delta_db above
     * it (via the pure global-namespace flag()), instead of the absolute
     * threshold_dbm_ path. Falls back to the absolute path if no matching
     * baseline is present. */
    bool diff_enabled_{false};
    DiffConfig diff_cfg_{10, -90, {}};

    rf::Frequency f_start_{static_cast<rf::Frequency>(kDefaultStartHz)};
    rf::Frequency f_end_{static_cast<rf::Frequency>(kDefaultStartHz + kBinCount * kBinSizeHz)};
    rf::Frequency f_center_ini_{0};
    rf::Frequency f_center_{0};
    uint32_t pass_count_{0};

    std::vector<::firefly::Suspect> suspects_{};

    /* Selectable sweep ranges: built-in table (always present) plus an
     * optional overlay parsed from an SD preset file. Index-addressed by
     * field_preset_'s option values; see load_presets()/apply_preset(). */
    std::vector<FreqRange> presets_{};

    ChannelSpectrumFIFO* fifo_{};

    void retune();
    void on_channel_spectrum(const ChannelSpectrum& spectrum);
    void refresh_suspects();
    void update_status();
    void update_suspect_labels();
    void load_presets();
    void apply_preset(std::size_t index);
    static const char* band_role_label(BandRole band);
    std::filesystem::path baseline_path() const;
    void save_baseline();

    Text text_title{
        {UI_POS_X(0), UI_POS_Y(0), UI_POS_WIDTH(30), 16},
        "Firefly Sweep (RX only)"};

    Text text_status{
        {UI_POS_X(0), UI_POS_Y(1), UI_POS_WIDTH(30), 16},
        ""};

    Text text_preset_label{
        {UI_POS_X(0), UI_POS_Y(2), UI_POS_WIDTH(9), 16},
        "RANGE:"};

    OptionsField field_preset{
        {UI_POS_X(9), UI_POS_Y(2)},
        20,
        {}};

    Text text_threshold_label{
        {UI_POS_X(0), UI_POS_Y(3), UI_POS_WIDTH(9), 16},
        "THRESH:"};

    NumberField field_threshold{
        {UI_POS_X(9), UI_POS_Y(3)},
        4,
        {-100, 0},
        5,
        ' '};

    Text text_header{
        {UI_POS_X(0), UI_POS_Y(4), UI_POS_WIDTH(30), 16},
        "FREQ MHz    dBm  BAND"};

    std::array<Text, kSuspectRows> suspect_lines_{{
        {{UI_POS_X(0), UI_POS_Y(5), UI_POS_WIDTH(30), 16}, ""},
        {{UI_POS_X(0), UI_POS_Y(6), UI_POS_WIDTH(30), 16}, ""},
        {{UI_POS_X(0), UI_POS_Y(7), UI_POS_WIDTH(30), 16}, ""},
        {{UI_POS_X(0), UI_POS_Y(8), UI_POS_WIDTH(30), 16}, ""},
        {{UI_POS_X(0), UI_POS_Y(9), UI_POS_WIDTH(30), 16}, ""},
        {{UI_POS_X(0), UI_POS_Y(10), UI_POS_WIDTH(30), 16}, ""},
    }};

    /* Guided-flow suspect selection: pick an index into suspects_ (0..
     * kSuspectRows-1, matching the visible rows above) and push
     * FireflySuspectActionView on it. Compact single row, reclaimed from
     * dropping kSuspectRows 8->6 above. */
    Text text_sel_label{
        {UI_POS_X(0), UI_POS_Y(11), UI_POS_WIDTH(5), 16},
        "SEL:"};

    NumberField field_suspect_sel{
        {UI_POS_X(5), UI_POS_Y(11)},
        2,
        {0, static_cast<int32_t>(kSuspectRows) - 1},
        1,
        ' '};

    Button button_act{
        {UI_POS_X(9), UI_POS_Y(11), UI_POS_WIDTH(10), 16},
        "Act >"};

    Checkbox field_diff{
        {UI_POS_X(0), UI_POS_Y(13)},
        8,
        "Diff"};

    Button button_save_baseline{
        {UI_POS_X(9), UI_POS_Y(13), UI_POS_WIDTH(20), 16},
        "Save baseline"};

    Text text_delta_label{
        {UI_POS_X(0), UI_POS_Y(14), UI_POS_WIDTH(9), 16},
        "DELTA:"};

    NumberField field_delta_db{
        {UI_POS_X(9), UI_POS_Y(14)},
        4,
        {0, 60},
        1,
        ' '};

    Text text_floor_label{
        {UI_POS_X(0), UI_POS_Y(15), UI_POS_WIDTH(9), 16},
        "FLOOR:"};

    NumberField field_floor_dbm{
        {UI_POS_X(9), UI_POS_Y(15)},
        4,
        {-100, 0},
        5,
        ' '};

    Text text_diff_note{
        {UI_POS_X(0), UI_POS_Y(16), UI_POS_WIDTH(30), 16},
        ""};

    Button button_done{
        {UI_POS_X_CENTER(12), UI_POS_Y_BOTTOM(3), UI_POS_WIDTH(12), 24},
        "Done"};

    MessageHandlerRegistration message_handler_spectrum_config{
        Message::ID::ChannelSpectrumConfig,
        [this](const Message* const p) {
            const auto message = *reinterpret_cast<const ChannelSpectrumConfigMessage*>(p);
            this->fifo_ = message.fifo;
        }};

    MessageHandlerRegistration message_handler_frame_sync{
        Message::ID::DisplayFrameSync,
        [this](const Message* const) {
            if (this->fifo_) {
                ChannelSpectrum channel_spectrum;
                while (fifo_->out(channel_spectrum)) {
                    this->on_channel_spectrum(channel_spectrum);
                }
            }
        }};
};

}  // namespace ui::external_app::firefly

#endif /* _UI_FIREFLY_SWEEP */
