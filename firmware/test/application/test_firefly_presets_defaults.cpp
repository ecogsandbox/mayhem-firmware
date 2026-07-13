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

#include "doctest.h"
#include "firefly_presets_defaults.hpp"

#include <cstring>

TEST_SUITE_BEGIN("FireflyPresetsDefaults");

TEST_CASE("built-in preset table is well-formed") {
    CHECK(firefly::kBuiltinPresetCount == 4);
    for (std::size_t i = 0; i < firefly::kBuiltinPresetCount; ++i) {
        const auto& p = firefly::kBuiltinPresets[i];
        CHECK(p.label != nullptr);
        CHECK(p.stop_hz > p.start_hz);
    }
}

TEST_CASE("Sub-GHz ISM preset covers the Phase 1 433 MHz acceptance target") {
    bool found = false;
    for (std::size_t i = 0; i < firefly::kBuiltinPresetCount; ++i) {
        const auto& p = firefly::kBuiltinPresets[i];
        if (std::strcmp(p.label, "Sub-GHz ISM") == 0) {
            found = true;
            CHECK(p.start_hz <= 433'920'000ULL);
            CHECK(p.stop_hz >= 433'920'000ULL);
        }
    }
    CHECK(found);
}

TEST_CASE("default preset index selects 2.4G WiFi/BT") {
    REQUIRE(firefly::kDefaultPresetIndex < firefly::kBuiltinPresetCount);
    CHECK(std::strcmp(firefly::kBuiltinPresets[firefly::kDefaultPresetIndex].label, "2.4G WiFi/BT") == 0);
}

TEST_SUITE_END();
