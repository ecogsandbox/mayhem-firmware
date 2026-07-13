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

#ifndef _UI_FIREFLY_FPV_SCAN
#define _UI_FIREFLY_FPV_SCAN

/* Device/UI glue: sweeps the 40-entry 5.8 GHz analog-video (FPV) channel
 * table (`::firefly::fpv_channel(i)`), retuning to each channel in turn and
 * sampling Capture-mode ChannelStatistics.max_db to look for carrier power.
 * This is a SIMPLE per-channel power scan -- unlike FPV Detect's candidate/
 * lock/confidence state machine, we only track a per-channel dB reading and
 * flag channels at or above an operator-settable threshold as "carrier
 * present." The acquisition sequence (baseband image -> Capture modulation
 * -> sample rate/bandwidth -> audio start -> headphone-volume hack ->
 * enable) mirrors our own Firefly Locate view exactly (see
 * ui_firefly_locate.cpp). Receive-only: no TX/jam/replay calls. This detects
 * an analog-video CARRIER by power only -- it does NOT decode/verify video. */

#include "audio.hpp"
#include "baseband_api.hpp"
#include "event_m0.hpp"
#include "message.hpp"
#include "radio_state.hpp"
#include "receiver_model.hpp"
#include "rf_path.hpp" /* rf::Frequency */
#include "ui.hpp"
#include "ui_navigation.hpp"
#include "ui_rssi.hpp"     /* RSSI, RSSIGraph */
#include "ui_spectrum.hpp" /* filter_bandwidth_for_sampling_rate */
#include "ui_widget.hpp"

#include "logic/firefly_fpv.hpp" /* ::firefly::fpv_channel, ::firefly::kFpvTotalChannels */

#include <array>
#include <cstdint>

namespace ui::external_app::firefly {

/* Modest capture bandwidth for a per-channel power read, matching FPV
 * Detect's DETECT_BW / our own Locate view's capture bandwidth. */
#define FIREFLY_FPV_SCAN_BW 750000

/* How many ~display-frame ticks to dwell on a channel before retuning to
 * the next one. A little more settle time than FPV Detect's scan dwell
 * since this view takes a single snapshot per channel rather than running
 * a multi-sample verification pass. */
#define FIREFLY_FPV_SCAN_DWELL_FRAMES 2

/* Number of strongest detected channels shown in the results list. */
#define FIREFLY_FPV_SCAN_TOP_N 6

class FireflyFpvScanView : public View {
   public:
    FireflyFpvScanView(NavigationView& nav);
    ~FireflyFpvScanView();

    FireflyFpvScanView(const FireflyFpvScanView&) = delete;
    FireflyFpvScanView& operator=(const FireflyFpvScanView&) = delete;

    void focus() override;

    std::string title() const override { return "Firefly FPV Scan"; };

   private:
    NavigationView& nav_;

    /* Default-constructed: mode is set explicitly below in start_capture(),
     * matching Locate/Level/Detector's convention. */
    RxRadioState radio_state_{};

    /* Pure-logic helpers live in `::firefly` (global namespace), which this
     * view's own enclosing namespace (`ui::external_app::firefly`) would
     * otherwise shadow -- always fully qualify as `::firefly::...`. */

    /* Index into the 40-entry ::firefly::fpv_channel() table of the channel
     * we're currently tuned to. */
    std::size_t scan_index_{0};

    /* Countdown of ticks left to dwell on the current channel before we
     * retune to the next one. */
    uint8_t dwell_frames_left_{FIREFLY_FPV_SCAN_DWELL_FRAMES};

    /* Last power sample (dB) recorded for each of the 40 FPV channels.
     * Seeded to a very low sentinel so unmeasured channels never appear as
     * "detected." */
    std::array<int8_t, ::firefly::kFpvTotalChannels> channel_db_{};

    int32_t threshold_db_{-70};

    void start_capture();
    void on_stats(const ChannelStatistics& statistics);
    void on_timer();
    void step_scan();
    void update_status_text();
    void update_results_text();

    Text text_title{
        {UI_POS_X(0), UI_POS_Y(0), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "Firefly FPV Scan (RX only)"};

    /* Hard project constraint: this disclaimer MUST be prominent -- this
     * view detects an analog-video carrier by power only, not decoded
     * video. */
    Text text_disclaimer{
        {UI_POS_X(0), UI_POS_Y(1), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "Carrier power only, not video."};

    Text text_status{
        {UI_POS_X(0), UI_POS_Y(2), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "Scanning..."};

    Text text_threshold_label{
        {UI_POS_X(0), UI_POS_Y(3), UI_POS_WIDTH(5), UI_POS_DEFAULT_HEIGHT},
        "Thr>"};

    NumberField field_threshold{
        {UI_POS_X(5), UI_POS_Y(3)},
        4,
        {-100, 20},
        1,
        ' ',
    };

    Text text_power{
        {UI_POS_X(0), UI_POS_Y(4), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "Power: ---- dB"};

    Text text_results_header{
        {UI_POS_X(0), UI_POS_Y(5), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "No FPV carrier detected."};

    std::array<Text, FIREFLY_FPV_SCAN_TOP_N> text_results_{{
        {{UI_POS_X(0), UI_POS_Y(6), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT}, ""},
        {{UI_POS_X(0), UI_POS_Y(7), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT}, ""},
        {{UI_POS_X(0), UI_POS_Y(8), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT}, ""},
        {{UI_POS_X(0), UI_POS_Y(9), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT}, ""},
        {{UI_POS_X(0), UI_POS_Y(10), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT}, ""},
        {{UI_POS_X(0), UI_POS_Y(11), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT}, ""},
    }};

    RSSIGraph rssi_graph{
        {UI_POS_X(0), UI_POS_Y(12), UI_POS_WIDTH_REMAINING(5), UI_POS_HEIGHT_REMAINING(12) - 3 * UI_POS_DEFAULT_HEIGHT},
    };

    RSSI rssi{
        {UI_POS_X_RIGHT(5), UI_POS_Y(12), UI_POS_WIDTH(5), UI_POS_HEIGHT_REMAINING(12) - 3 * UI_POS_DEFAULT_HEIGHT},
    };

    Button button_done{
        {UI_POS_X_CENTER(12), UI_POS_Y_BOTTOM(3), UI_POS_WIDTH(12), 24},
        "Done"};

    MessageHandlerRegistration message_handler_stats{
        Message::ID::ChannelStatistics,
        [this](const Message* const p) {
            this->on_stats(static_cast<const ChannelStatisticsMessage*>(p)->statistics);
        }};

    MessageHandlerRegistration message_handler_frame_sync{
        Message::ID::DisplayFrameSync,
        [this](const Message* const) {
            this->on_timer();
        }};
};

}  // namespace ui::external_app::firefly

#endif /* _UI_FIREFLY_FPV_SCAN */
