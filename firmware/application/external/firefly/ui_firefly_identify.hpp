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

#ifndef _UI_FIREFLY_IDENTIFY
#define _UI_FIREFLY_IDENTIFY

/* Device/UI glue: tunes to an operator-chosen target frequency and
 * demodulates AM / NFM / WFM audio to the speaker so an operator can
 * confirm a suspect signal by ear. The per-mode acquisition sequence
 * (baseband image -> modulation -> mode-specific configuration -> sample
 * rate/bandwidth -> audio start -> headphone-volume hack -> enable)
 * mirrors Level's change_mode() exactly (see
 * external/level/ui_level.cpp:248-326). Receive-only: no TX/jam/replay
 * calls. */

#include "audio.hpp"
#include "baseband_api.hpp"
#include "event_m0.hpp"
#include "freqman.hpp" /* freqman_index_t, AM_MODULATION/NFM_MODULATION/WFM_MODULATION */
#include "message.hpp"
#include "radio_state.hpp"
#include "receiver_model.hpp"
#include "rf_path.hpp" /* rf::Frequency */
#include "ui.hpp"
#include "ui_navigation.hpp"
#include "ui_receiver.hpp" /* FrequencyKeypadView, AudioVolumeField */
#include "ui_rssi.hpp"     /* RSSI */
#include "ui_widget.hpp"

namespace ui::external_app::firefly {

class FireflyIdentifyView : public View {
   public:
    FireflyIdentifyView(NavigationView& nav, rf::Frequency target);
    ~FireflyIdentifyView();

    FireflyIdentifyView(const FireflyIdentifyView&) = delete;
    FireflyIdentifyView& operator=(const FireflyIdentifyView&) = delete;

    void focus() override;

    std::string title() const override { return "Firefly Identify"; };

   private:
    NavigationView& nav_;

    /* Default-constructed: the actual mode/baseband setup happens
     * explicitly via change_mode(), triggered once from the ctor by
     * field_mode.set_by_value() (matching Level's own ctor, where
     * field_mode.set_by_value(radio_mode) is what fires the first
     * change_mode() -- OptionsField::set_selected_index() defaults
     * trigger_change to true, so this always invokes on_change). */
    RxRadioState radio_state_{};

    rf::Frequency target_freq_;

    freqman_index_t radio_mode_{NFM_MODULATION};
    uint8_t radio_bw_{0};
    audio::Rate audio_sampling_rate_{audio::Rate::Hz_24000};

    void change_mode(freqman_index_t new_mod);
    void on_stats(const ChannelStatistics& statistics);

    Text text_title{
        {UI_POS_X(0), UI_POS_Y(0), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "Firefly Identify (RX only)"};

    Text text_subtitle{
        {UI_POS_X(0), UI_POS_Y(1), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "Listen to confirm suspect"};

    ButtonWithEncoder button_frequency{
        {UI_POS_X(0), UI_POS_Y(2), UI_POS_WIDTH(15), UI_POS_DEFAULT_HEIGHT},
        ""};

    Text text_mode_label{
        {UI_POS_X(0), UI_POS_Y(3), UI_POS_WIDTH(5), UI_POS_DEFAULT_HEIGHT},
        "MODE:"};

    OptionsField field_mode{
        {UI_POS_X(5), UI_POS_Y(3)},
        4,
        {{"AM", AM_MODULATION},
         {"NFM", NFM_MODULATION},
         {"WFM", WFM_MODULATION}}};

    Text text_bw_label{
        {UI_POS_X(12), UI_POS_Y(3), UI_POS_WIDTH(3), UI_POS_DEFAULT_HEIGHT},
        "BW:"};

    OptionsField field_bw{
        {UI_POS_X(15), UI_POS_Y(3)},
        6,
        {}};

    Text text_vol_label{
        {UI_POS_X(0), UI_POS_Y(4), UI_POS_WIDTH(5), UI_POS_DEFAULT_HEIGHT},
        "VOL:"};

    AudioVolumeField field_volume{
        {UI_POS_X(5), UI_POS_Y(4)}};

    Text text_db{
        {UI_POS_X(0), UI_POS_Y(5), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "Power: ---- dB"};

    RSSI rssi{
        {UI_POS_X_RIGHT(5), UI_POS_Y(6), UI_POS_WIDTH(5), UI_POS_HEIGHT_REMAINING(6) - 3 * UI_POS_DEFAULT_HEIGHT},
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

#endif /* _UI_FIREFLY_IDENTIFY */
