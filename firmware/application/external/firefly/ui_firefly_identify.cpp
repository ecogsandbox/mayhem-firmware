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

#include "ui_firefly_identify.hpp"

#include "string_format.hpp"
#include "ui_freqman.hpp" /* freqman_set_bandwidth_option() */

using namespace portapack;

namespace ui::external_app::firefly {

FireflyIdentifyView::FireflyIdentifyView(NavigationView& nav, rf::Frequency target)
    : nav_{nav}, target_freq_{target} {
    add_children({&text_title,
                  &text_subtitle,
                  &button_frequency,
                  &text_mode_label,
                  &field_mode,
                  &text_bw_label,
                  &field_bw,
                  &text_vol_label,
                  &field_volume,
                  &text_db,
                  &rssi,
                  &button_done});

    rssi.set_vertical_rssi(true);

    button_frequency.set_text("<" + to_string_short_freq(target_freq_) + " MHz>");
    button_frequency.on_select = [this](ButtonWithEncoder&) {
        auto new_view = nav_.push<FrequencyKeypadView>(target_freq_);
        // on_changed only retunes and updates the button label -- do NOT push
        // a view from inside the keypad's on_changed (that caused a prior
        // nav double-pop bug elsewhere in this project).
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

    field_mode.on_change = [this](size_t, OptionsField::value_t v) {
        change_mode(static_cast<freqman_index_t>(v));
    };
    // Reflect the default mode into the manual selector. Per OptionsField::
    // set_selected_index()'s trigger_change defaulting to true, this always
    // fires field_mode.on_change -- i.e. this is what performs the initial
    // change_mode() call/acquisition setup (mirrors how LevelView's own ctor
    // relies on field_mode.set_by_value(radio_mode) to do the same).
    field_mode.set_by_value(radio_mode_);

    button_done.on_select = [this](Button&) { nav_.pop(); };
}

FireflyIdentifyView::~FireflyIdentifyView() {
    audio::output::stop();
    receiver_model.disable();
    baseband::shutdown();

    // Restore the default sampling rate/bandwidth as a safety net for
    // whatever view is opened next (mirrors FireflyLocateView's teardown).
    receiver_model.set_sampling_rate(3072000);
    receiver_model.set_baseband_bandwidth(1750000);
}

void FireflyIdentifyView::focus() {
    button_frequency.focus();
}

void FireflyIdentifyView::change_mode(freqman_index_t new_mod) {
    field_bw.on_change = [this](size_t, OptionsField::value_t) {};

    radio_mode_ = new_mod;

    // Teardown-then-setup on each mode change, mirroring Level's
    // change_mode() (ui_level.cpp:248-326) exactly.
    audio::output::stop();
    receiver_model.disable();
    baseband::shutdown();

    switch (new_mod) {
        case NFM_MODULATION:
            audio_sampling_rate_ = audio::Rate::Hz_24000;
            freqman_set_bandwidth_option(new_mod, field_bw);
            baseband::run_image(portapack::spi_flash::image_tag_nfm_audio);
            receiver_model.set_modulation(ReceiverModel::Mode::NarrowbandFMAudio);
            receiver_model.set_nbfm_configuration(field_bw.selected_index_value());
            // bw 16k (2) default, matches Level.
            field_bw.set_by_value(2);
            field_bw.on_change = [this](size_t index, OptionsField::value_t n) {
                radio_bw_ = index;
                receiver_model.set_nbfm_configuration(n);
            };
            break;
        case WFM_MODULATION:
            audio_sampling_rate_ = audio::Rate::Hz_48000;
            freqman_set_bandwidth_option(new_mod, field_bw);
            baseband::run_image(portapack::spi_flash::image_tag_wfm_audio);
            receiver_model.set_modulation(ReceiverModel::Mode::WidebandFMAudio);
            receiver_model.set_wfm_configuration(field_bw.selected_index_value());
            // bw 200k (0) default, matches Level.
            field_bw.set_by_value(0);
            field_bw.on_change = [this](size_t index, OptionsField::value_t n) {
                radio_bw_ = index;
                receiver_model.set_wfm_configuration(n);
            };
            break;
        case AM_MODULATION:
        default:
            radio_mode_ = AM_MODULATION;
            audio_sampling_rate_ = audio::Rate::Hz_12000;
            freqman_set_bandwidth_option(AM_MODULATION, field_bw);
            baseband::run_image(portapack::spi_flash::image_tag_am_audio);
            receiver_model.set_modulation(ReceiverModel::Mode::AMAudio);
            // bw DSB (0) default, matches Level.
            field_bw.set_by_value(0);
            receiver_model.set_am_configuration(0);
            field_bw.on_change = [this](size_t index, OptionsField::value_t n) {
                radio_bw_ = index;
                receiver_model.set_am_configuration(n);
            };
            break;
    }

    // Reset receiver model to the same defaults used by every other Firefly
    // view (also fixes the Level-documented AM/NFM/WFM<->SPEC distortion bug).
    receiver_model.set_sampling_rate(3072000);
    receiver_model.set_baseband_bandwidth(1750000);
    receiver_model.set_target_frequency(target_freq_);

    audio::set_rate(audio_sampling_rate_);
    audio::output::start();
    receiver_model.set_headphone_volume(receiver_model.headphone_volume());  // WM8731 hack.

    receiver_model.enable();
}

void FireflyIdentifyView::on_stats(const ChannelStatistics& statistics) {
    rssi.set_db(statistics.max_db);
    text_db.set("Power: " + to_string_dec_int(statistics.max_db) + " dB");
}

}  // namespace ui::external_app::firefly
