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
#include "firefly_presets.hpp"

TEST_SUITE_BEGIN("FireflyPresets");

TEST_CASE("band_role classifies known bands and defaults to Unknown") {
    CHECK(band_role(433'900'000ULL) == BandRole::ISM433);
    CHECK(band_role(5'800'000'000ULL) == BandRole::AnalogVideoHigh);
    CHECK(band_role(100'000'000ULL) == BandRole::Unknown);
}

TEST_CASE("parse_ranges parses lines, skips blanks and comments") {
    auto ranges = parse_ranges("2400000000,2483500000,WiFi/BT\n# comment\n");
    CHECK(ranges.size() == 1);
    CHECK(ranges[0].start == 2'400'000'000ULL);
    CHECK(ranges[0].stop == 2'483'500'000ULL);
    CHECK(ranges[0].label == "WiFi/BT");
}

TEST_CASE("parse_ranges skips blank/whitespace-only lines among valid entries") {
    auto ranges = parse_ranges("100,200,A\n\n   \n300,400,B\n");
    CHECK(ranges.size() == 2);
    CHECK(ranges[0].label == "A");
    CHECK(ranges[1].start == 300ULL);
    CHECK(ranges[1].stop == 400ULL);
    CHECK(ranges[1].label == "B");
}

TEST_CASE("parse_ranges skips malformed lines without throwing") {
    std::vector<FreqRange> ranges;
    CHECK_NOTHROW(ranges = parse_ranges(
                      "abc,200,Label\n"
                      "100,200,Good\n"
                      "100,99999999999999999999,Overflow\n"));
    CHECK(ranges.size() == 1);
    CHECK(ranges[0].start == 100ULL);
    CHECK(ranges[0].stop == 200ULL);
    CHECK(ranges[0].label == "Good");
}

TEST_CASE("parse_ranges strips trailing CR from CRLF-terminated lines") {
    auto ranges = parse_ranges("100,200,Label\r\n");
    CHECK(ranges.size() == 1);
    CHECK(ranges[0].label == "Label");
    CHECK(ranges[0].label.find('\r') == std::string::npos);
}

TEST_SUITE_END();
