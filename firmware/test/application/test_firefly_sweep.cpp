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
#include "firefly_sweep.hpp"

#include <climits>

using namespace firefly;

namespace {

std::array<uint8_t, 256> zero_slice() {
    std::array<uint8_t, 256> db{};
    db.fill(0);
    return db;
}

} // namespace

TEST_SUITE_BEGIN("FireflySweep");

TEST_CASE("db_to_dbm maps the raw log-power byte range to dBm") {
    CHECK(db_to_dbm(0) == -100);
    CHECK(db_to_dbm(255) == 20);
    CHECK(db_to_dbm(128) == (128 * 120) / 255 - 100); // -40
}

TEST_CASE("fold_slice places a spike at the correctly folded bin") {
    FireflyBins bins(2'400'000'000ULL, 1'000'000ULL, 50);
    std::vector<int8_t> bins_max(bins.count(), INT8_MIN);

    auto db = zero_slice();
    db[1] = 255; // offset +1 -> abs 2,400,078,125 -> bin 0

    SweepFoldConfig cfg{0, 0};
    fold_slice(db, 2'400'000'000ULL, 20'000'000U, bins, bins_max, cfg);

    CHECK(bins_max[0] == 20);
}

TEST_CASE("fold_slice dc_skip_bins suppresses the DC spike") {
    FireflyBins bins(2'400'000'000ULL, 1'000'000ULL, 50);
    std::vector<int8_t> bins_max(bins.count(), INT8_MIN);

    auto db = zero_slice();
    db[1] = 255; // offset +1, within |offset| < dc_skip_bins(2) -> skipped

    SweepFoldConfig cfg{2, 0};
    fold_slice(db, 2'400'000'000ULL, 20'000'000U, bins, bins_max, cfg);

    // If db[1] were NOT skipped, bins_max[0] would be 20 (its dbm value).
    // Bin 0 still legitimately picks up db_to_dbm(0) == -100 from other,
    // non-skipped, in-range slice entries (e.g. offset +2), so the correct
    // held value is -100, proving the DC spike itself never landed.
    CHECK(bins_max[0] == -100);
}

TEST_CASE("fold_slice max-holds across multiple slices") {
    FireflyBins bins(2'400'000'000ULL, 1'000'000ULL, 50);
    std::vector<int8_t> bins_max(bins.count(), INT8_MIN);
    SweepFoldConfig cfg{0, 0};

    auto strong = zero_slice();
    strong[1] = 255; // -> bin 0, dbm 20
    fold_slice(strong, 2'400'000'000ULL, 20'000'000U, bins, bins_max, cfg);
    CHECK(bins_max[0] == 20);

    // Weaker spike at the same bin must not lower the max-held value.
    auto weak = zero_slice();
    weak[1] = 128; // -> dbm -40
    fold_slice(weak, 2'400'000'000ULL, 20'000'000U, bins, bins_max, cfg);
    CHECK(bins_max[0] == 20);

    // A second, stronger-than-current-but-still-max spike raises nothing
    // further past 20 (byte is already saturated); verify raising works by
    // starting from a lower held value at a different bin.
    auto mid = zero_slice();
    mid[2] = 128; // offset +2 -> abs 2,400,156,250 -> bin 0 still (same 1MHz bin)
    fold_slice(mid, 2'400'000'000ULL, 20'000'000U, bins, bins_max, cfg);
    CHECK(bins_max[0] == 20); // unchanged, still the max

    // Now prove a rise: fresh bins_max, weak first, then strong.
    std::vector<int8_t> rising(bins.count(), INT8_MIN);
    fold_slice(weak, 2'400'000'000ULL, 20'000'000U, bins, rising, cfg);
    CHECK(rising[0] == -40);
    fold_slice(strong, 2'400'000'000ULL, 20'000'000U, bins, rising, cfg);
    CHECK(rising[0] == 20);
}

TEST_CASE("fold_slice PR #3253 guard: 64-bit frequency math avoids 32-bit wraparound") {
    // center_hz + offset*spacing exceeds UINT32_MAX; a 32-bit product/sum
    // would wrap and land in the wrong bin. This is the structural guard
    // against the PR #3253 32-bit frequency-cast overflow bug.
    FireflyBins bins(5'800'000'000ULL, 1'000'000ULL, 50);
    std::vector<int8_t> bins_max(bins.count(), INT8_MIN);

    auto db = zero_slice();
    db[127] = 255; // offset +127 -> abs 5,809,921,875 (> UINT32_MAX) -> bin 9

    SweepFoldConfig cfg{0, 0};
    fold_slice(db, 5'800'000'000ULL, 20'000'000U, bins, bins_max, cfg);

    CHECK(bins_max[9] == 20);
    // A wrapped 32-bit computation could plant the dbm-20 spike in some other
    // bin; nearby bins legitimately hold -100 from other in-range, zero-value
    // slice entries, but 20 (the spike's value) must appear only at bin 9.
    for (std::size_t i = 0; i < bins_max.size(); ++i) {
        if (i != 9)
            CHECK(bins_max[i] != 20);
    }
}

TEST_CASE("fold_slice skips out-of-range absolute frequencies without crashing") {
    FireflyBins bins(2'400'000'000ULL, 1'000'000ULL, 50);
    std::vector<int8_t> bins_max(bins.count(), INT8_MIN);
    SweepFoldConfig cfg{0, 0};

    // Every other slice entry is 0 (db_to_dbm(0) == -100), so the rest of the
    // slice legitimately folds into whatever valid bins it maps to -- that's
    // correct behavior, not something to suppress. What must never happen is
    // the db[200]=255 spike (dbm 20) landing anywhere, since its target
    // frequency is out of range; that's the invariant checked below.
    auto db = zero_slice();
    // offset -56 (i=200) -> abs 2,400,000,000 - 4,375,000 = 2,395,625,000,
    // below bins' start_hz -> freq_to_bin returns kInvalidBin -> skipped.
    db[200] = 255;
    fold_slice(db, 2'400'000'000ULL, 20'000'000U, bins, bins_max, cfg);
    for (auto v : bins_max)
        CHECK(v != 20);

    // A small center_hz combined with a large negative offset drives abs_hz
    // below zero; must be skipped explicitly (not just via freq_to_bin).
    auto db2 = zero_slice();
    db2[200] = 255; // offset -56, spacing 78125 -> magnitude 4,375,000
    fold_slice(db2, 1000ULL, 20'000'000U, bins, bins_max, cfg);
    for (auto v : bins_max)
        CHECK(v != 20);

    // sampling_rate == 0 -> strict no-op, no crash.
    std::vector<int8_t> before = bins_max;
    auto db3 = zero_slice();
    db3[1] = 255;
    fold_slice(db3, 2'400'000'000ULL, 0U, bins, bins_max, cfg);
    CHECK(bins_max == before);
}

TEST_CASE("find_suspects orders by power desc and applies threshold + band gate") {
    // Uniform bins engineered so bin 0 centers on ISM915 and bin 2 centers on
    // WiFiBT_2G4, with bin 1 (the below-threshold bin) landing in an unknown
    // gap band in between.
    FireflyBins bins(543'625'000ULL, 742'750'000ULL, 3);
    REQUIRE(bins.bin_to_freq_center(0) == 915'000'000ULL);
    REQUIRE(bins.bin_to_freq_center(1) == 1'657'750'000ULL);
    REQUIRE(bins.bin_to_freq_center(2) == 2'400'500'000ULL);
    REQUIRE(band_role(bins.bin_to_freq_center(0)) == BandRole::ISM915);
    REQUIRE(band_role(bins.bin_to_freq_center(1)) == BandRole::Unknown);
    REQUIRE(band_role(bins.bin_to_freq_center(2)) == BandRole::WiFiBT_2G4);

    std::vector<int8_t> bins_max = {-10, -80, 0};
    int8_t threshold_dbm = -50;

    SUBCASE("all bands enabled") {
        auto suspects = find_suspects(bins_max, bins, threshold_dbm, {});
        REQUIRE(suspects.size() == 2);
        // power DESC: bin 2 (0 dBm) then bin 0 (-10 dBm)
        CHECK(suspects[0].bin == 2);
        CHECK(suspects[0].power_dbm == 0);
        CHECK(suspects[0].band == BandRole::WiFiBT_2G4);
        CHECK(suspects[0].center_hz == 2'400'500'000ULL);
        CHECK(suspects[1].bin == 0);
        CHECK(suspects[1].power_dbm == -10);
        CHECK(suspects[1].band == BandRole::ISM915);
    }

    SUBCASE("band gate suppresses the excluded suspect") {
        std::set<BandRole> enabled = {BandRole::ISM915};
        auto suspects = find_suspects(bins_max, bins, threshold_dbm, enabled);
        REQUIRE(suspects.size() == 1);
        CHECK(suspects[0].bin == 0);
        CHECK(suspects[0].band == BandRole::ISM915);
    }
}

TEST_SUITE_END();
