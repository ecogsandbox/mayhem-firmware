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

#include "ui_firefly_locate.hpp"

#include "oversample.hpp"
#include "string_format.hpp"

using namespace portapack;

namespace ui::external_app::firefly {

FireflyLocateView::FireflyLocateView(NavigationView& nav, rf::Frequency target)
    : nav_{nav}, target_freq_{target} {
    add_children({&text_title,
                  &text_disclaimer,
                  &text_disclaimer2,
                  &button_frequency,
                  &text_beep_squelch,
                  &field_beep_squelch,
                  &check_tone,
                  &text_db,
                  &text_smoothed_peak,
                  &rssi,
                  &rssi_graph,
                  &button_done});

    // Vertical bar mode matches Level/Detector's RSSI meter orientation.
    rssi.set_vertical_rssi(true);
    rssi.set_peak(true, 3000);
    rssi_graph.set_nb_columns(256);

    text_disclaimer.set_style(Theme::getInstance()->warning_dark);
    text_disclaimer2.set_style(Theme::getInstance()->warning_dark);

    button_frequency.set_text("<" + to_string_short_freq(target_freq_) + " MHz>");
    button_frequency.on_select = [this](ButtonWithEncoder&) {
        auto new_view = nav_.push<FrequencyKeypadView>(target_freq_);
        new_view->on_changed = [this](rf::Frequency f) {
            target_freq_ = f;
            receiver_model.set_target_frequency(f);  // Retune to actual freq.
            button_frequency.set_text("<" + to_string_short_freq(target_freq_) + " MHz>");
        };
    };
    button_frequency.on_change = [this]() {
        // Coarse manual nudge via rotary encoder; keypad remains the precise entry point.
        target_freq_ = target_freq_ + (button_frequency.get_encoder_delta() * 1000);
        if (target_freq_ < 1)
            target_freq_ = 1;
        button_frequency.set_encoder_delta(0);
        receiver_model.set_target_frequency(target_freq_);
        button_frequency.set_text("<" + to_string_short_freq(target_freq_) + " MHz>");
    };

    field_beep_squelch.set_value(beep_squelch_);
    field_beep_squelch.on_change = [this](int32_t v) {
        beep_squelch_ = v;
    };

    check_tone.set_value(tone_enabled_);
    check_tone.on_select = [this](Checkbox&, bool v) {
        tone_enabled_ = v;
        if (!tone_enabled_)
            baseband::request_beep_stop();
    };

    button_done.on_select = [this](Button&) { nav_.pop(); };

    start_capture();
}

FireflyLocateView::~FireflyLocateView() {
    baseband::request_beep_stop();
    audio::output::stop();
    receiver_model.disable();
    baseband::shutdown();

    // Restore the default sampling rate/bandwidth so a subsequently opened
    // view doesn't inherit our Capture-mode configuration (mirrors Level's
    // SPEC-mode teardown safety in change_mode()).
    receiver_model.set_sampling_rate(3072000);
    receiver_model.set_baseband_bandwidth(1750000);
}

void FireflyLocateView::focus() {
    button_frequency.focus();
}

void FireflyLocateView::start_capture() {
    audio::output::stop();
    receiver_model.disable();
    baseband::shutdown();

    baseband::run_image(portapack::spi_flash::image_tag_capture);
    receiver_model.set_modulation(ReceiverModel::Mode::Capture);

    baseband::set_sample_rate(FIREFLY_LOCATE_BW, get_oversample_rate(FIREFLY_LOCATE_BW));
    // The radio needs to know the effective sampling rate.
    auto actual_sampling_rate = get_actual_sample_rate(FIREFLY_LOCATE_BW);
    receiver_model.set_sampling_rate(actual_sampling_rate);
    receiver_model.set_baseband_bandwidth(filter_bandwidth_for_sampling_rate(actual_sampling_rate));

    receiver_model.set_target_frequency(target_freq_);

    audio::set_rate(audio::Rate::Hz_24000);
    audio::output::start();
    receiver_model.set_headphone_volume(receiver_model.headphone_volume());  // WM8731 hack.

    receiver_model.enable();
}

void FireflyLocateView::on_stats(const ChannelStatistics& statistics) {
    smoother_.push(statistics.max_db);

    rssi.set_db(statistics.max_db);
    rssi_graph.add_values(rssi.get_min(), rssi.get_avg(), rssi.get_max(), statistics.max_db);

    text_db.set("Power: " + to_string_dec_int(statistics.max_db) + " dB");
    text_smoothed_peak.set(
        "Smooth: " + to_string_dec_int(smoother_.value()) +
        " dB  Peak: " + to_string_dec_int(smoother_.peak()) + " dB");

    if (tone_enabled_ && statistics.max_db > beep_squelch_) {
        baseband::request_audio_beep(::firefly::power_to_tone_hz(smoother_.value()), 24000, 100);
    }
}

}  // namespace ui::external_app::firefly
