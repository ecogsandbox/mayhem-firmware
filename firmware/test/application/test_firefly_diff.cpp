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
#include "firefly_diff.hpp"

TEST_SUITE_BEGIN("FireflyDiff");

TEST_CASE("flag returns indices exceeding delta and floor thresholds, all bands enabled") {
    std::vector<int8_t> base = {-100, -100, -60};
    std::vector<int8_t> live = {-100, -85, -58};
    FireflyBins bins(2'400'000'000ULL, 1'000'000ULL, 3); // any bins; all bands enabled
    DiffConfig cfg{10, -90, {}};                          // {} = all bands enabled
    auto flagged = flag(live, base, cfg, bins);
    CHECK(flagged == std::vector<size_t>{1});
}

TEST_CASE("flag suppresses a bin whose band is not in enabled_bands") {
    std::vector<int8_t> base = {-100, -100, -60};
    std::vector<int8_t> live = {-100, -85, -58};
    // bin 1 center = 2'400'000'000 + 1*1'000'000 + 500'000 = 2'401'500'000 -> WiFiBT_2G4
    FireflyBins bins(2'400'000'000ULL, 1'000'000ULL, 3);
    DiffConfig cfg{10, -90, {BandRole::ISM433}}; // excludes WiFiBT_2G4
    auto flagged = flag(live, base, cfg, bins);
    CHECK(flagged.empty());
}

TEST_SUITE_END();
