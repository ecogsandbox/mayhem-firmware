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

#ifndef _UI_FIREFLY
#define _UI_FIREFLY

#include "ui.hpp"
#include "ui_navigation.hpp"
#include "ui_widget.hpp"

namespace ui::external_app::firefly {

class FireflyView : public View {
   public:
    FireflyView(NavigationView& nav);

    void focus() override;

    std::string title() const override { return "Firefly"; };

   private:
    NavigationView& nav_;

    // Layout note: rows below are on a strict 16px grid (UI_POS_Y(n) = n*16)
    // sized to clear button_done, which -- like every other Firefly view --
    // sits at the fixed UI_POS_Y_BOTTOM(3) app convention (row 17, y=272 on a
    // 320px-tall screen). Adding button_guided/text_log_path here required
    // tightening the whole column (was 32px-spaced starting at row 9) to fit
    // seven rows of content above that fixed floor.
    Text text_title{
        {UI_POS_X_CENTER(16), UI_POS_Y(1), UI_POS_WIDTH(16), 16},
        "Firefly"};

    Text text_placeholder{
        {UI_POS_X_CENTER(24), UI_POS_Y(3), UI_POS_WIDTH(24), 16},
        "TSCM sweep - placeholder"};

    Button button_sweep{
        {UI_POS_X_CENTER(12), UI_POS_Y(5), UI_POS_WIDTH(12), 24},
        "Sweep"};

    // Manual entry point: opens FireflyLocateView directly on the current target
    // frequency; the operator sets the exact frequency inside the view.
    Button button_locate{
        {UI_POS_X_CENTER(12), UI_POS_Y(7), UI_POS_WIDTH(12), 24},
        "Locate"};

    // Manual entry point: opens FireflyIdentifyView directly on the current target
    // frequency so an operator can demod AM/NFM/WFM audio to the speaker and
    // confirm a suspect by ear.
    Button button_identify{
        {UI_POS_X_CENTER(12), UI_POS_Y(9), UI_POS_WIDTH(12), 24},
        "Identify"};

    // Manual FPV scan entry: opens FireflyFpvScanView directly, which sweeps
    // the 40-entry 5.8 GHz analog-video channel table for carrier power on
    // its own (it does not use the current target frequency).
    Button button_fpv_scan{
        {UI_POS_X_CENTER(12), UI_POS_Y(11), UI_POS_WIDTH(12), 24},
        "5.8G FPV"};

    // Guided-flow entry point: opens the Sweep view, where the operator picks
    // a suspect (field_suspect_sel_ / "Act >") and drives Locate/Identify/Log
    // from FireflySuspectActionView. Pushed directly, same as the manual
    // buttons above -- no keypad-chain double-pop hazard.
    Button button_guided{
        {UI_POS_X_CENTER(12), UI_POS_Y(13), UI_POS_WIDTH(12), 24},
        "Guided"};

    // Session-log path affordance: shows where log_finding_sd() writes its
    // CSV rows, so the operator knows where to pull the export from.
    Text text_log_path{
        {UI_POS_X(0), UI_POS_Y(15), UI_POS_WIDTH(30), UI_POS_DEFAULT_HEIGHT},
        ""};

    Button button_done{
        {UI_POS_X_CENTER(12), UI_POS_Y_BOTTOM(3), UI_POS_WIDTH(12), 24},
        "Done"};
};

}  // namespace ui::external_app::firefly

#endif
