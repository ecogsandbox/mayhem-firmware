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

#ifndef _UI_FIREFLY_SUSPECT_ACTION
#define _UI_FIREFLY_SUSPECT_ACTION

/* Device/UI glue: the guided-flow hub for a single swept suspect. Shows the
 * suspect's frequency/power/band and offers Locate / Identify / Log / Tag /
 * Back. Locate and Identify simply push the already-built views on the
 * suspect's frequency; Log appends a row to the SD session log via
 * log_finding_sd(). This view performs no RF acquisition of its own --
 * receive-only, no TX/jam/replay calls anywhere in this guided flow. */

#include "rf_path.hpp" /* rf::Frequency */
#include "ui.hpp"
#include "ui_navigation.hpp"
#include "ui_textentry.hpp" /* text_prompt, ENTER_KEYBOARD_MODE_* */
#include "ui_widget.hpp"

#include "ui_firefly_log_sd.hpp" /* LogFinding, log_finding_sd */

#include <cstdint>
#include <string>

namespace ui::external_app::firefly {

class FireflySuspectActionView : public View {
   public:
    FireflySuspectActionView(NavigationView& nav, rf::Frequency freq, int power_dbm, const std::string& band_label);

    FireflySuspectActionView(const FireflySuspectActionView&) = delete;
    FireflySuspectActionView& operator=(const FireflySuspectActionView&) = delete;

    void focus() override;

    std::string title() const override { return "Firefly Action"; };

   private:
    NavigationView& nav_;

    rf::Frequency freq_;
    int power_dbm_;
    std::string band_label_;
    std::string operator_tag_{""};

    Text text_title{
        {UI_POS_X(0), UI_POS_Y(0), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        "Firefly Action (RX only)"};

    Text text_freq{
        {UI_POS_X(0), UI_POS_Y(1), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        ""};

    Text text_power{
        {UI_POS_X(0), UI_POS_Y(2), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        ""};

    Text text_tag{
        {UI_POS_X(0), UI_POS_Y(3), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        ""};

    Button button_locate{
        {UI_POS_X_CENTER(16), UI_POS_Y(5), UI_POS_WIDTH(16), 24},
        "Locate"};

    Button button_identify{
        {UI_POS_X_CENTER(16), UI_POS_Y(5) + 32, UI_POS_WIDTH(16), 24},
        "Identify"};

    Button button_log{
        {UI_POS_X_CENTER(16), UI_POS_Y(5) + 64, UI_POS_WIDTH(16), 24},
        "Log"};

    Button button_tag{
        {UI_POS_X_CENTER(16), UI_POS_Y(5) + 96, UI_POS_WIDTH(16), 24},
        "Tag"};

    Text text_log_status{
        {UI_POS_X(0), UI_POS_Y(13), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        ""};

    Button button_back{
        {UI_POS_X_CENTER(12), UI_POS_Y_BOTTOM(3), UI_POS_WIDTH(12), 24},
        "Back"};
};

}  // namespace ui::external_app::firefly

#endif /* _UI_FIREFLY_SUSPECT_ACTION */
