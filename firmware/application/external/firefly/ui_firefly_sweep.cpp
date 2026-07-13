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

#include "string_format.hpp"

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

void FireflySweepView::refresh_suspects() {
    suspects_ = ::firefly::find_suspects(bins_max_, bins_, threshold_dbm_, {});
    if (suspects_.size() > kSuspectRows)
        suspects_.resize(kSuspectRows);
    update_suspect_labels();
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

    bins_max_.assign(bins_.count(), INT8_MIN);

    f_center_ini_ = f_start_ + static_cast<rf::Frequency>(kBasebandBandwidth) / 2;
    f_center_ = f_center_ini_;

    add_children({&text_title,
                  &text_status,
                  &text_threshold_label,
                  &field_threshold,
                  &text_header,
                  &button_done});
    for (auto& line : suspect_lines_)
        add_child(&line);

    field_threshold.set_value(threshold_dbm_, false);
    field_threshold.on_change = [this](int32_t v) {
        threshold_dbm_ = static_cast<int8_t>(v);
    };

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
