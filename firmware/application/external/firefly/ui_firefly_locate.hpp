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

#ifndef _UI_FIREFLY_LOCATE
#define _UI_FIREFLY_LOCATE

/* Device/UI glue: tunes to an operator-chosen target frequency in Capture
 * mode (mirrors Level SPEC / Detector RX acquisition) and reads
 * ChannelStatistics at the ~10 Hz DisplayFrameSync/statistics cadence to
 * drive a large dB readout, the shared RSSI bar meter, the RSSIGraph
 * scrolling history, and an optional rising audio tone. This is RSSI
 * proximity only: signal strength rises as the operator gets physically
 * closer to (or better aimed at) the target -- it is NOT a bearing/direction
 * indicator. That constraint is surfaced directly in the UI copy.
 * Receive-only: no TX/jam/replay calls. */

#include "audio.hpp"
#include "baseband_api.hpp"
#include "event_m0.hpp"
#include "message.hpp"
#include "radio_state.hpp"
#include "receiver_model.hpp"
#include "rf_path.hpp" /* rf::Frequency */
#include "ui.hpp"
#include "ui_navigation.hpp"
#include "ui_receiver.hpp" /* FrequencyKeypadView */
#include "ui_rssi.hpp"     /* RSSI, RSSIGraph */
#include "ui_spectrum.hpp" /* filter_bandwidth_for_sampling_rate */
#include "ui_widget.hpp"

#include "logic/firefly_locate.hpp" /* ::firefly::power_to_tone_hz, ::firefly::SignalSmoother */

#include <cstdint>

namespace ui::external_app::firefly {

/* Modest capture bandwidth for a fixed-frequency proximity read, matching
 * Detector RX's DETECTOR_BW. Wide enough to tolerate a little drift/detuning
 * but narrow enough to keep the reading representative of the target. */
#define FIREFLY_LOCATE_BW 750000

class FireflyLocateView : public View {
   public:
    FireflyLocateView(NavigationView& nav, rf::Frequency target);
    ~FireflyLocateView();

    FireflyLocateView(const FireflyLocateView&) = delete;
    FireflyLocateView& operator=(const FireflyLocateView&) = delete;

    void focus() override;

    std::string title() const override { return "Firefly Locate"; };

   private:
    NavigationView& nav_;

    /* Default-constructed: mode is set explicitly below in start_capture(),
     * matching Level/Detector's convention (see their ui_level.cpp /
     * ui_detector_rx.cpp change_mode()). */
    RxRadioState radio_state_{};

    rf::Frequency target_freq_;

    /* Pure-logic helpers live in `::firefly` (global namespace), which this
     * view's own enclosing namespace (`ui::external_app::firefly`) would
     * otherwise shadow -- always fully qualify as `::firefly::...`. */
    ::firefly::SignalSmoother smoother_{1, 4};

    bool tone_enabled_{false};
    int32_t beep_squelch_{-80};

    void start_capture();
    void on_stats(const ChannelStatistics& statistics);

    Text text_title{
        {UI_POS_X(0), UI_POS_Y(0), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "Firefly Locate (RX only)"};

    /* Hard project constraint: this disclaimer MUST be prominent and MUST
     * ship with this exact meaning -- RSSI proximity is operator-aimed, not
     * a computed bearing. */
    Text text_disclaimer{
        {UI_POS_X(0), UI_POS_Y(1), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "RSSI proximity, operator-aimed"};

    Text text_disclaimer2{
        {UI_POS_X(0), UI_POS_Y(2), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "Not a bearing."};

    ButtonWithEncoder button_frequency{
        {UI_POS_X(0), UI_POS_Y(3), UI_POS_WIDTH(15), UI_POS_DEFAULT_HEIGHT},
        ""};

    Text text_beep_squelch{
        {UI_POS_X(15), UI_POS_Y(3), UI_POS_WIDTH(4), UI_POS_DEFAULT_HEIGHT},
        "Bip>"};

    NumberField field_beep_squelch{
        {UI_POS_X(19), UI_POS_Y(3)},
        4,
        {-100, 20},
        1,
        ' ',
    };

    Checkbox check_tone{
        {UI_POS_X(0), UI_POS_Y(4)},
        4,
        "Tone"};

    /* Large(st available)/prominent dB readout: full-width row, high-contrast
     * style, updated every ChannelStatistics tick. */
    Text text_db{
        {UI_POS_X(0), UI_POS_Y(5), UI_POS_WIDTH(30), UI_POS_HEIGHT(2)},
        "Power: ---- dB"};

    Text text_smoothed_peak{
        {UI_POS_X(0), UI_POS_Y(7), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        ""};

    RSSIGraph rssi_graph{
        {UI_POS_X(0), UI_POS_Y(8), UI_POS_WIDTH_REMAINING(5), UI_POS_HEIGHT_REMAINING(8) - 3 * UI_POS_DEFAULT_HEIGHT},
    };

    RSSI rssi{
        {UI_POS_X_RIGHT(5), UI_POS_Y(8), UI_POS_WIDTH(5), UI_POS_HEIGHT_REMAINING(8) - 3 * UI_POS_DEFAULT_HEIGHT},
    };

    Button button_done{
        {UI_POS_X_CENTER(12), UI_POS_Y_BOTTOM(3), UI_POS_WIDTH(12), 24},
        "Done"};

    MessageHandlerRegistration message_handler_stats{
        Message::ID::ChannelStatistics,
        [this](const Message* const p) {
            this->on_stats(static_cast<const ChannelStatisticsMessage*>(p)->statistics);
        }};
};

}  // namespace ui::external_app::firefly

#endif /* _UI_FIREFLY_LOCATE */
