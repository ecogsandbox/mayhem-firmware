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

#include "ui_firefly_fpv_scan.hpp"

#include "oversample.hpp"
#include "string_format.hpp"

#include <cstdio>

using namespace portapack;

namespace ui::external_app::firefly {

FireflyFpvScanView::FireflyFpvScanView(NavigationView& nav)
    : nav_{nav} {
    // Unmeasured channels must never look "detected": seed well below any
    // sane threshold.
    channel_db_.fill(-128);

    add_children({&text_title,
                  &text_disclaimer,
                  &text_status,
                  &text_threshold_label,
                  &field_threshold,
                  &text_power,
                  &text_results_header,
                  &rssi,
                  &rssi_graph,
                  &button_done});
    for (auto& line : text_results_)
        add_child(&line);

    // Vertical bar mode matches Locate/Level/Detector's RSSI meter orientation.
    rssi.set_vertical_rssi(true);
    rssi.set_peak(true, 3000);
    rssi_graph.set_nb_columns(256);

    text_disclaimer.set_style(Theme::getInstance()->warning_dark);

    field_threshold.set_value(threshold_db_);
    field_threshold.on_change = [this](int32_t v) {
        threshold_db_ = v;
        update_results_text();
    };

    button_done.on_select = [this](Button&) { nav_.pop(); };

    start_capture();
    update_status_text();
    update_results_text();
}

FireflyFpvScanView::~FireflyFpvScanView() {
    audio::output::stop();
    receiver_model.disable();
    baseband::shutdown();

    // Restore the default sampling rate/bandwidth so a subsequently opened
    // view doesn't inherit our Capture-mode configuration (mirrors Locate's
    // teardown safety).
    receiver_model.set_sampling_rate(3072000);
    receiver_model.set_baseband_bandwidth(1750000);
}

void FireflyFpvScanView::focus() {
    field_threshold.focus();
}

void FireflyFpvScanView::start_capture() {
    audio::output::stop();
    receiver_model.disable();
    baseband::shutdown();

    baseband::run_image(portapack::spi_flash::image_tag_capture);
    receiver_model.set_modulation(ReceiverModel::Mode::Capture);

    baseband::set_sample_rate(FIREFLY_FPV_SCAN_BW, get_oversample_rate(FIREFLY_FPV_SCAN_BW));
    // The radio needs to know the effective sampling rate.
    auto actual_sampling_rate = get_actual_sample_rate(FIREFLY_FPV_SCAN_BW);
    receiver_model.set_sampling_rate(actual_sampling_rate);
    receiver_model.set_baseband_bandwidth(filter_bandwidth_for_sampling_rate(actual_sampling_rate));

    receiver_model.set_target_frequency(
        static_cast<rf::Frequency>(::firefly::fpv_channel(scan_index_).freq_hz));

    audio::set_rate(audio::Rate::Hz_24000);
    audio::output::start();
    receiver_model.set_headphone_volume(receiver_model.headphone_volume());  // WM8731 hack.

    receiver_model.enable();
}

void FireflyFpvScanView::on_stats(const ChannelStatistics& statistics) {
    int32_t db = statistics.max_db;
    if (db > 127) db = 127;
    if (db < -128) db = -128;
    channel_db_[scan_index_] = static_cast<int8_t>(db);

    rssi.set_db(statistics.max_db);
    rssi_graph.add_values(rssi.get_min(), rssi.get_avg(), rssi.get_max(), statistics.max_db);

    text_power.set("Power: " + to_string_dec_int(statistics.max_db) + " dB");
}

void FireflyFpvScanView::on_timer() {
    if (dwell_frames_left_ > 0) {
        --dwell_frames_left_;
        return;
    }
    step_scan();
}

void FireflyFpvScanView::step_scan() {
    scan_index_ = (scan_index_ + 1) % ::firefly::kFpvTotalChannels;
    const auto& ch = ::firefly::fpv_channel(scan_index_);
    receiver_model.set_target_frequency(static_cast<rf::Frequency>(ch.freq_hz));
    dwell_frames_left_ = FIREFLY_FPV_SCAN_DWELL_FRAMES;

    update_status_text();
    update_results_text();
}

void FireflyFpvScanView::update_status_text() {
    const auto& ch = ::firefly::fpv_channel(scan_index_);
    char buf[40];
    std::snprintf(buf, sizeof(buf), "Scanning %c%u  %sMHz",
                  ch.band,
                  static_cast<unsigned>(ch.index),
                  to_string_short_freq(ch.freq_hz).c_str());
    text_status.set(buf);
}

void FireflyFpvScanView::update_results_text() {
    struct TopEntry {
        std::size_t idx{0};
        int32_t db{-128};
    };

    std::array<TopEntry, FIREFLY_FPV_SCAN_TOP_N> top{};
    std::size_t top_count = 0;

    // Simple top-N selection over the 40-entry channel table: no need for
    // a full sort of 40 elements when we only ever display the strongest
    // FIREFLY_FPV_SCAN_TOP_N channels at or above the threshold.
    for (std::size_t i = 0; i < ::firefly::kFpvTotalChannels; ++i) {
        const int32_t db = channel_db_[i];
        if (db < threshold_db_)
            continue;

        if (top_count < FIREFLY_FPV_SCAN_TOP_N) {
            top[top_count] = {i, db};
            ++top_count;
        } else {
            std::size_t min_pos = 0;
            for (std::size_t k = 1; k < FIREFLY_FPV_SCAN_TOP_N; ++k) {
                if (top[k].db < top[min_pos].db)
                    min_pos = k;
            }
            if (db > top[min_pos].db)
                top[min_pos] = {i, db};
        }
    }

    // Insertion-sort the (at most FIREFLY_FPV_SCAN_TOP_N) entries descending
    // by power so the strongest channel is always shown first.
    for (std::size_t a = 1; a < top_count; ++a) {
        TopEntry key = top[a];
        std::size_t b = a;
        while (b > 0 && top[b - 1].db < key.db) {
            top[b] = top[b - 1];
            --b;
        }
        top[b] = key;
    }

    text_results_header.set(top_count == 0
                                 ? "No FPV carrier detected."
                                 : "Detected FPV carriers:");

    for (std::size_t i = 0; i < FIREFLY_FPV_SCAN_TOP_N; ++i) {
        if (i < top_count) {
            const auto& ch = ::firefly::fpv_channel(top[i].idx);
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%c%u  %sMHz  %ddB",
                          ch.band,
                          static_cast<unsigned>(ch.index),
                          to_string_short_freq(ch.freq_hz).c_str(),
                          static_cast<int>(top[i].db));
            text_results_[i].set(buf);
        } else {
            text_results_[i].set("");
        }
    }
}

}  // namespace ui::external_app::firefly
