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

#include <cstdint>

#include "doctest.h"
#include "firefly_fpv.hpp"

using namespace firefly;

TEST_SUITE_BEGIN("FireflyFpv");

TEST_CASE("fpv_channel_count is 40") {
    CHECK(fpv_channel_count() == 40);
}

TEST_CASE("fpv_channel(0) is band A channel 1 at 5865 MHz") {
    const FpvChannel& c = fpv_channel(0);
    CHECK(c.band == 'A');
    CHECK(c.index == 1);
    CHECK(c.freq_hz == 5'865'000'000ULL);
}

TEST_CASE("fpv_channel(39) is band R channel 8 at 5917 MHz") {
    const FpvChannel& c = fpv_channel(39);
    CHECK(c.band == 'R');
    CHECK(c.index == 8);
    CHECK(c.freq_hz == 5'917'000'000ULL);
}

TEST_CASE("RaceBand spot checks: R1 and R4") {
    bool found_r1 = false;
    bool found_r4 = false;
    for (std::size_t i = 0; i < fpv_channel_count(); ++i) {
        const FpvChannel& c = fpv_channel(i);
        if (c.band == 'R' && c.index == 1) {
            CHECK(c.freq_hz == 5'658'000'000ULL);
            found_r1 = true;
        }
        if (c.band == 'R' && c.index == 4) {
            CHECK(c.freq_hz == 5'769'000'000ULL);
            found_r4 = true;
        }
    }
    CHECK(found_r1);
    CHECK(found_r4);
}

TEST_CASE("nearest_fpv_channel finds exact match at RaceBand R1") {
    FpvNearest n = nearest_fpv_channel(5'658'000'000ULL);
    CHECK(n.delta_hz == 0);
    const FpvChannel& c = fpv_channel(n.index);
    CHECK(c.band == 'R');
    CHECK(c.index == 1);
}

TEST_CASE("nearest_fpv_channel finds closest channel with nonzero delta") {
    FpvNearest n = nearest_fpv_channel(5'800'500'000ULL);
    CHECK(n.delta_hz == 500'000ULL);
    const FpvChannel& c = fpv_channel(n.index);
    CHECK(c.band == 'F');
    CHECK(c.index == 4);
}

TEST_CASE("is_fpv_video_freq true within tolerance of a known channel") {
    CHECK(is_fpv_video_freq(5'800'000'000ULL, 1'000'000ULL) == true);
}

TEST_CASE("is_fpv_video_freq false when far from every channel") {
    CHECK(is_fpv_video_freq(5'000'000'000ULL, 1'000'000ULL) == false);
}

TEST_CASE("fpv_channel out-of-range index clamps to the last channel") {
    const FpvChannel& c = fpv_channel(100);
    const FpvChannel& last = fpv_channel(39);
    CHECK(c.band == last.band);
    CHECK(c.index == last.index);
    CHECK(c.freq_hz == last.freq_hz);
}

TEST_SUITE_END();
