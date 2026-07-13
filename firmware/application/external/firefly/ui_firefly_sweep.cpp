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

#include "ui_firefly_sweep.hpp"

#include "file.hpp" /* File::read_file, for the optional SD presets overlay */
#include "rtc_time.hpp" /* rtc_time::now/rtcToUnixUTC, for save_baseline()'s unix_time */
#include "string_format.hpp"

#include <algorithm>
#include <cstdint>

using namespace portapack;

namespace ui::external_app::firefly {

const char* FireflySweepView::band_role_label(BandRole band) {
    switch (band) {
        case BandRole::ISM433:
            return "ISM433";
        case BandRole::ISM915:
            return "ISM915";
        case BandRole::AnalogVideoLow:
            return "AVID-L";
        case BandRole::Cellular:
            return "CELL";
        case BandRole::WiFiBT_2G4:
            return "WIFI/BT";
        case BandRole::WiFi5:
            return "WIFI5";
        case BandRole::AnalogVideoHigh:
            return "AVID-H";
        case BandRole::Unknown:
        default:
            return "UNK";
    }
}

void FireflySweepView::update_status() {
    const double mhz = static_cast<double>(f_center_) / 1e6;
    text_status.set(
        "CTR: " + to_string_decimal(static_cast<float>(mhz), 3) +
        " MHz  PASS: " + to_string_dec_uint(static_cast<uint64_t>(pass_count_)));
}

void FireflySweepView::update_suspect_labels() {
    for (std::size_t i = 0; i < kSuspectRows; ++i) {
        if (i < suspects_.size()) {
            const auto& s = suspects_[i];
            const double mhz = static_cast<double>(s.center_hz) / 1e6;
            suspect_lines_[i].set(
                to_string_decimal(static_cast<float>(mhz), 3) + " MHz  " +
                to_string_dec_int(static_cast<int64_t>(s.power_dbm)) + " dBm  " +
                band_role_label(s.band));
        } else {
            suspect_lines_[i].set("");
        }
    }
}

std::filesystem::path FireflySweepView::baseline_path() const {
    // One file per grid, named by start frequency AND bin count (labels may
    // contain unsafe filename chars). Including the count disambiguates two
    // presets that share a start but differ in span.
    return std::filesystem::path{kBaselineDir} /
           (to_string_dec_uint(bins_start_hz_) + std::string{"_"} +
            to_string_dec_uint(bins_max_.size()) + std::string{".FBL"});
}

void FireflySweepView::save_baseline() {
    // Refuse to save before a full sweep pass: un-swept bins are still INT8_MIN,
    // and diffing live signal against -128 would flag every bin as "new",
    // defeating the baseline. One pass covers the whole grid (max-hold fold).
    if (pass_count_ < 1) {
        text_diff_note.set("sweep 1 pass before save");
        return;
    }
    const auto unix_time = static_cast<uint32_t>(rtc_time::rtcToUnixUTC(rtc_time::now()));
    Baseline b{bins_start_hz_, kBinSizeHz, bins_max_, unix_time};
    text_diff_note.set(write_baseline_sd(baseline_path(), b) ? "baseline saved" : "baseline SAVE FAILED");
}

void FireflySweepView::refresh_suspects() {
    if (diff_enabled_) {
        auto baseline = read_baseline_sd(baseline_path());
        if (baseline && baseline_matches_grid(*baseline, bins_start_hz_, kBinSizeHz, bins_max_.size())) {
            text_diff_note.set("");

            auto flagged = flag(bins_max_, baseline->samples, diff_cfg_, bins_);
            suspects_.clear();
            suspects_.reserve(flagged.size());
            for (auto bin : flagged) {
                if (bin >= bins_max_.size())
                    continue;  // defensive: flag() documents indices over the shorter vector
                suspects_.push_back(::firefly::Suspect{
                    bin,
                    bins_.bin_to_freq_center(bin),
                    bins_max_[bin],
                    band_role(bins_.bin_to_freq_center(bin))});
            }
            std::sort(suspects_.begin(), suspects_.end(), [](const auto& a, const auto& b) {
                return a.power_dbm > b.power_dbm;
            });
            if (suspects_.size() > kSuspectRows)
                suspects_.resize(kSuspectRows);
            update_suspect_labels();
            return;
        }
        // No baseline for this grid yet (or it no longer matches, e.g. after
        // switching presets) -- fall back to the absolute-threshold path
        // below and let the operator know why nothing is flagged as "new".
        text_diff_note.set("no baseline - showing all");
    } else {
        text_diff_note.set("");
    }

    suspects_ = ::firefly::find_suspects(bins_max_, bins_, threshold_dbm_, {});
    if (suspects_.size() > kSuspectRows)
        suspects_.resize(kSuspectRows);
    update_suspect_labels();
}

void FireflySweepView::load_presets() {
    presets_.clear();
    presets_.reserve(::firefly::kBuiltinPresetCount);

    for (std::size_t i = 0; i < ::firefly::kBuiltinPresetCount; ++i) {
        const auto& p = ::firefly::kBuiltinPresets[i];
        presets_.push_back(FreqRange{p.start_hz, p.stop_hz, p.label});
    }

    // Optional SD overlay: /FIREFLY/PRESETS.TXT, freqman-style `start,stop,label`
    // lines. Absent or empty file just leaves the built-ins in place -- not an
    // error. Reuses the already-tested firefly::parse_ranges(), which already
    // skips malformed lines rather than throwing.
    auto file_result = File::read_file(std::filesystem::path{kSdPresetsPath});
    if (file_result) {
        auto sd_ranges = parse_ranges(*file_result);
        for (auto& range : sd_ranges) {
            if (range.stop > range.start)  // guard against a degenerate hand-edited entry
                presets_.push_back(std::move(range));
        }
    }
}

void FireflySweepView::apply_preset(std::size_t index) {
    if (index >= presets_.size())
        return;

    const auto& preset = presets_[index];
    if (preset.stop <= preset.start)
        return;  // guard: never build a zero/negative-size sweep

    const uint64_t start = preset.start;
    const uint64_t stop = preset.stop;
    std::size_t count = static_cast<std::size_t>((stop - start) / kBinSizeHz);
    if (count == 0)
        return;
    // Clamp: guards against a pathological hand-edited SD preset (e.g. stop far
    // above the HackRF's 6 GHz ceiling) allocating tens of KB -> bad_alloc/crash.
    // kMaxSweepBins covers the widest legitimate range (70 MHz-6 GHz = 5930 bins).
    if (count > kMaxSweepBins)
        count = kMaxSweepBins;

    bins_ = FireflyBins{start, kBinSizeHz, count};
    bins_max_.assign(count, INT8_MIN);
    bins_start_hz_ = start;

    f_start_ = static_cast<rf::Frequency>(start);
    f_end_ = static_cast<rf::Frequency>(start + static_cast<uint64_t>(count) * kBinSizeHz);
    f_center_ini_ = f_start_ + static_cast<rf::Frequency>(kBasebandBandwidth) / 2;
    f_center_ = f_center_ini_;
    pass_count_ = 0;

    suspects_.clear();
    update_suspect_labels();
    update_status();
}

void FireflySweepView::retune() {
    // Tune rx for the next slice directly (not through the model, which
    // persists to slower storage) -- mirrors GlassView::retune().
    radio::set_tuning_frequency(f_center_);
    chThdSleepMilliseconds(5);             // stabilize freq
    baseband::spectrum_streaming_start();  // Do the RX
}

void FireflySweepView::on_channel_spectrum(const ChannelSpectrum& spectrum) {
    baseband::spectrum_streaming_stop();

    // Fold this 256-bin slice (receive-only; no TX/jam/replay anywhere in
    // this view) into the global max-hold array via the pure helper.
    ::firefly::fold_slice(spectrum.db, static_cast<uint64_t>(f_center_), spectrum.sampling_rate, bins_, bins_max_, fold_cfg_);

    f_center_ += kStepHz;
    if (f_center_ >= f_end_) {
        f_center_ = f_center_ini_;
        ++pass_count_;
        refresh_suspects();  // Full sweep completed: refresh suspect list.
    }

    update_status();
    retune();
}

void FireflySweepView::on_show() {
    baseband::spectrum_streaming_start();
}

void FireflySweepView::on_hide() {
    baseband::spectrum_streaming_stop();
}

void FireflySweepView::focus() {
    button_done.focus();
}

FireflySweepView::~FireflySweepView() {
    baseband::spectrum_streaming_stop();
    receiver_model.disable();
    // Leave the radio at a normal sample rate. Like Looking Glass, this view
    // runs the radio in 20 MHz wideband SpectrumAnalysis mode; without resetting
    // the rate here the next RX app can hang. (GlassView does the same.)
    receiver_model.set_sampling_rate(3072000);
    baseband::shutdown();
}

FireflySweepView::FireflySweepView(NavigationView& nav)
    : nav_(nav) {
    baseband::run_image(portapack::spi_flash::image_tag_wideband_spectrum);

    load_presets();

    OptionsField::options_t preset_options;
    preset_options.reserve(presets_.size());
    for (std::size_t i = 0; i < presets_.size(); ++i)
        preset_options.push_back({presets_[i].label, static_cast<OptionsField::value_t>(i)});
    field_preset.set_options(std::move(preset_options));

    add_children({&text_title,
                  &text_status,
                  &text_preset_label,
                  &field_preset,
                  &text_threshold_label,
                  &field_threshold,
                  &text_header,
                  &text_sel_label,
                  &field_suspect_sel,
                  &button_act,
                  &field_diff,
                  &button_save_baseline,
                  &text_delta_label,
                  &field_delta_db,
                  &text_floor_label,
                  &field_floor_dbm,
                  &text_diff_note,
                  &button_done});
    for (auto& line : suspect_lines_)
        add_child(&line);

    field_threshold.set_value(threshold_dbm_, false);
    field_threshold.on_change = [this](int32_t v) {
        threshold_dbm_ = static_cast<int8_t>(v);
    };

    field_diff.set_value(diff_enabled_);
    field_diff.on_select = [this](Checkbox&, bool v) {
        diff_enabled_ = v;
        refresh_suspects();  // reflect the new mode immediately, not just next pass
    };

    button_save_baseline.on_select = [this](Button&) {
        save_baseline();
    };

    field_suspect_sel.set_value(0, false);

    // Guided flow: push FireflySuspectActionView directly on the selected
    // suspect (freq/power/band) -- no FrequencyKeypadView on_changed chain
    // here, matching the rest of Firefly's nav pattern (see ui_firefly.cpp).
    button_act.on_select = [this](Button&) {
        const auto sel = static_cast<std::size_t>(field_suspect_sel.value());
        if (sel < suspects_.size()) {
            const auto& s = suspects_[sel];
            nav_.push<FireflySuspectActionView>(
                static_cast<rf::Frequency>(s.center_hz),
                static_cast<int>(s.power_dbm),
                std::string{band_role_label(s.band)});
        }
    };

    field_delta_db.set_value(diff_cfg_.delta_db, false);
    field_delta_db.on_change = [this](int32_t v) {
        diff_cfg_.delta_db = v;
    };

    field_floor_dbm.set_value(diff_cfg_.floor_dbm, false);
    field_floor_dbm.on_change = [this](int32_t v) {
        diff_cfg_.floor_dbm = v;
    };

    // Assign on_change only after set_options() above (whose forced initial
    // select of index 0 would otherwise apply the wrong preset).
    field_preset.on_change = [this](size_t, int32_t value) {
        this->apply_preset(static_cast<std::size_t>(value));
    };
    // Show the default in the field WITHOUT relying on on_change to fire, then
    // apply it explicitly. This must not depend on kDefaultPresetIndex != 0:
    // apply_preset() is what first sizes bins_max_ and sets f_center_, so a
    // default of index 0 must still initialize that state (else the first
    // fold_slice writes out of bounds and the radio tunes to 0 Hz).
    field_preset.set_selected_index(::firefly::kDefaultPresetIndex, false);
    apply_preset(::firefly::kDefaultPresetIndex);

    button_done.on_select = [this](Button&) {
        nav_.pop();
    };

    update_status();
    update_suspect_labels();

    // Sample rate & bandwidth mirror GlassView's wideband spectrum settings.
    receiver_model.set_sampling_rate(kSampleRate);
    receiver_model.set_baseband_bandwidth(kBasebandBandwidth);
    receiver_model.set_squelch_level(0);
    receiver_model.set_target_frequency(f_center_);
    baseband::set_spectrum(kBasebandBandwidth, 32);  // 32: default trigger, matches GlassView's initial value.
    receiver_model.enable();
}

}  // namespace ui::external_app::firefly
