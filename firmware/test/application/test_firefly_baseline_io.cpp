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
#include "firefly_baseline_io.hpp"

TEST_SUITE_BEGIN("FireflyBaselineIo");

TEST_CASE("serialize/parse round-trips a Baseline") {
    Baseline b{70'000'000ULL, 1'000'000ULL, {-100, -99, -98}, 1720000000};
    auto blob = serialize(b);
    auto parsed = parse(blob);
    REQUIRE(parsed.has_value());
    CHECK(parsed->start_hz == 70'000'000ULL);
    CHECK(parsed->bin_size_hz == 1'000'000ULL);
    CHECK(parsed->samples.size() == 3);
    CHECK(parsed->samples == std::vector<int8_t>{-100, -99, -98});
    CHECK(parsed->unix_time == 1720000000u);
}

TEST_CASE("parse rejects a short/bad-magic buffer") {
    CHECK(parse(std::vector<uint8_t>{0, 1, 2}).has_value() == false);
}

TEST_CASE("parse rejects a blob truncated by 1 byte") {
    Baseline b{70'000'000ULL, 1'000'000ULL, {-100, -99, -98}, 1720000000};
    auto blob = serialize(b);
    blob.pop_back();
    CHECK(parse(blob).has_value() == false);
}

TEST_CASE("baseline_matches_grid checks start/bin_size/count") {
    Baseline b{70'000'000ULL, 1'000'000ULL, {-100, -99, -98}, 1720000000};
    CHECK(baseline_matches_grid(b, 70'000'000ULL, 1'000'000ULL, 3) == true);
    CHECK(baseline_matches_grid(b, 70'000'000ULL, 1'000'000ULL, 4) == false);  // count
    CHECK(baseline_matches_grid(b, 71'000'000ULL, 1'000'000ULL, 3) == false);  // start
    CHECK(baseline_matches_grid(b, 70'000'000ULL, 2'000'000ULL, 3) == false);  // bin size
}

TEST_SUITE_END();
