/*
 * Copyright (C) 2015 Jared Boone, ShareBrained Technology, Inc.
 * Copyright (C) 2018 Furrtek
 * Copyright (C) 2023 gullradriel, Nilorea Studio Inc.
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

#include "ui_firefly.hpp"
#include "ui_firefly_locate.hpp"
#include "ui_firefly_sweep.hpp"
#include "ui_receiver.hpp" /* FrequencyKeypadView */
#include "portapack.hpp"
#include "receiver_model.hpp"

namespace ui::external_app::firefly {

FireflyView::FireflyView(NavigationView& nav)
    : nav_{nav} {
    add_children({&text_title,
                  &text_placeholder,
                  &button_sweep,
                  &button_locate,
                  &button_done});

    button_sweep.on_select = [&nav](Button&) { nav.push<FireflySweepView>(); };

    // Manual Locate entry: pick a target frequency via keypad, then open the
    // Locate (RSSI proximity) view on it. Usable standalone, without a
    // preceding sweep.
    button_locate.on_select = [&nav](Button&) {
        auto keypad = nav.push<FrequencyKeypadView>(portapack::receiver_model.target_frequency());
        keypad->on_changed = [&nav](rf::Frequency f) {
            nav.push<FireflyLocateView>(f);
        };
    };

    button_done.on_select = [&nav](Button&) { nav.pop(); };
}

void FireflyView::focus() {
    button_done.focus();
}

}  // namespace ui::external_app::firefly
