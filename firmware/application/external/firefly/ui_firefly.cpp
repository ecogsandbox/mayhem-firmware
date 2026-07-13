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
#include "ui_firefly_fpv_scan.hpp"
#include "ui_firefly_identify.hpp"
#include "ui_firefly_locate.hpp"
#include "ui_firefly_log_sd.hpp"
#include "ui_firefly_sweep.hpp"
#include "portapack.hpp"
#include "receiver_model.hpp"

namespace ui::external_app::firefly {

FireflyView::FireflyView(NavigationView& nav)
    : nav_{nav} {
    add_children({&text_title,
                  &text_placeholder,
                  &button_sweep,
                  &button_locate,
                  &button_identify,
                  &button_fpv_scan,
                  &button_guided,
                  &text_log_path,
                  &button_done});

    text_log_path.set("Log: " + log_file_path().string());

    button_sweep.on_select = [&nav](Button&) { nav.push<FireflySweepView>(); };

    // Manual Locate entry: open the Locate (RSSI proximity) view directly on the
    // current target frequency. The operator sets the exact frequency inside the
    // view via its own frequency field. (Do NOT chain through a FrequencyKeypadView
    // here and push from its on_changed: the keypad's Save calls on_changed then
    // nav.pop(), which would immediately pop the just-pushed Locate view.)
    button_locate.on_select = [&nav](Button&) {
        nav.push<FireflyLocateView>(portapack::receiver_model.target_frequency());
    };

    // Manual Identify entry: open the AM/NFM/WFM audio-demod view directly on the
    // current target frequency, for the same nav double-pop reason noted above --
    // do NOT chain through a FrequencyKeypadView's on_changed here either.
    button_identify.on_select = [&nav](Button&) {
        nav.push<FireflyIdentifyView>(portapack::receiver_model.target_frequency());
    };

    // Manual FPV scan entry: opens the 5.8 GHz analog-video channel scan
    // directly. Unlike Locate/Identify, this view sweeps its own fixed
    // 40-channel table rather than the current target frequency, so there's
    // no frequency argument (and no keypad-chain double-pop hazard) here.
    button_fpv_scan.on_select = [&nav](Button&) {
        nav.push<FireflyFpvScanView>();
    };

    // Guided-flow entry point: opens the Sweep view directly (same
    // direct-push pattern as the manual buttons above -- no keypad-chain
    // double-pop hazard). From there the operator selects a suspect and
    // drives Locate/Identify/Log via FireflySuspectActionView.
    button_guided.on_select = [&nav](Button&) {
        nav.push<FireflySweepView>();
    };

    button_done.on_select = [&nav](Button&) { nav.pop(); };
}

void FireflyView::focus() {
    button_done.focus();
}

}  // namespace ui::external_app::firefly
