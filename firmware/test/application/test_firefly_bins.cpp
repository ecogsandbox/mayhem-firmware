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
#include "firefly_bins.hpp"

TEST_SUITE_BEGIN("FireflyBins");

TEST_CASE("freq_to_bin/bin_to_freq_center/count behave as specified") {
    FireflyBins bins(70'000'000ULL, 1'000'000ULL, 5930);
    CHECK(bins.freq_to_bin(2'400'000'000ULL) == 2330);
    CHECK(bins.bin_to_freq_center(0) == 70'500'000ULL);
    CHECK(bins.count() == 5930);
    CHECK(bins.freq_to_bin(50'000'000ULL) == FireflyBins::kInvalidBin);    // below start
    CHECK(bins.freq_to_bin(9'000'000'000ULL) == FireflyBins::kInvalidBin); // above range
}

TEST_CASE("freq_to_bin guards against a zero bin size (no div-by-zero)") {
    FireflyBins bins(70'000'000ULL, 0ULL, 10);
    CHECK(bins.freq_to_bin(100'000'000ULL) == FireflyBins::kInvalidBin);
}

TEST_SUITE_END();
