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

#include "ui_firefly_suspect_action.hpp"

#include "ui_firefly_identify.hpp"
#include "ui_firefly_locate.hpp"

#include "string_format.hpp"

namespace ui::external_app::firefly {

FireflySuspectActionView::FireflySuspectActionView(
    NavigationView& nav, rf::Frequency freq, int power_dbm, const std::string& band_label)
    : nav_(nav),
      freq_(freq),
      power_dbm_(power_dbm),
      band_label_(band_label) {
    add_children({&text_title,
                  &text_freq,
                  &text_power,
                  &text_tag,
                  &button_locate,
                  &button_identify,
                  &button_log,
                  &button_tag,
                  &text_log_status,
                  &button_back});

    const double mhz = static_cast<double>(freq_) / 1e6;
    text_freq.set("FREQ: " + to_string_decimal(static_cast<float>(mhz), 3) + " MHz");
    text_power.set("PWR: " + to_string_dec_int(power_dbm_) + " dBm  BAND: " + band_label_);
    text_tag.set("TAG: " + operator_tag_);

    // Locate/Identify: push the already-built guided-flow views directly on
    // this suspect's frequency. Do NOT chain through a FrequencyKeypadView's
    // on_changed here (see ui_firefly.cpp) -- that would double-pop this view.
    button_locate.on_select = [this](Button&) {
        nav_.push<FireflyLocateView>(freq_);
    };

    button_identify.on_select = [this](Button&) {
        nav_.push<FireflyIdentifyView>(freq_);
    };

    button_log.on_select = [this](Button&) {
        LogFinding finding{
            static_cast<uint64_t>(freq_),
            power_dbm_,
            band_label_,
            "SWEEP",
            operator_tag_};
        text_log_status.set(log_finding_sd(finding) ? "logged" : "log failed");
    };

    button_tag.on_select = [this](Button&) {
        text_prompt(nav_, operator_tag_, 16, ENTER_KEYBOARD_MODE_ALPHA, [this](std::string& value) {
            operator_tag_ = value;
            text_tag.set("TAG: " + operator_tag_);
        });
    };

    button_back.on_select = [this](Button&) {
        nav_.pop();
    };
}

void FireflySuspectActionView::focus() {
    button_back.focus();
}

}  // namespace ui::external_app::firefly
