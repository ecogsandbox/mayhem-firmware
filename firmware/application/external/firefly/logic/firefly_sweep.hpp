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

#ifndef FIREFLY_SWEEP_HPP
#define FIREFLY_SWEEP_HPP

/* Framework-free pure logic: C++ stdlib only. No PortaPack/firmware headers. */

#include "firefly_bins.hpp"
#include "firefly_presets.hpp" /* BandRole, band_role */

#include <array>
#include <cstdint>
#include <set>
#include <vector>

namespace firefly {

/* Linear map of a raw log-power byte to int8 dBm, matching Looking Glass'
 * map(db,0,255,-100,20): dbm = (db*120)/255 - 100. Range [-100, 20]. */
int8_t db_to_dbm(uint8_t db);

struct SweepFoldConfig {
    uint8_t dc_skip_bins;   /* skip |offset index| < dc_skip_bins   (DC spike) */
    uint8_t edge_skip_bins; /* skip |offset index| > 128-edge_skip_bins (Nyquist edge) */
};

/* Folds one 256-bin slice into the global max-hold dBm array. `bins_max` must
 * be pre-sized to bins.count(); caller inits it to INT8_MIN ("no data"). All
 * frequency arithmetic is performed in 64-bit -- this is the structural guard
 * against the PR #3253 32-bit frequency-cast overflow. */
void fold_slice(const std::array<uint8_t, 256>& db,
                 uint64_t center_hz,
                 uint32_t sampling_rate,
                 const FireflyBins& bins,
                 std::vector<int8_t>& bins_max,
                 const SweepFoldConfig& cfg);

struct Suspect {
    std::size_t bin;
    uint64_t center_hz;
    int8_t power_dbm;
    BandRole band;
};

/* Returns suspects: every bin i where bins_max[i] >= threshold_dbm AND the
 * band gate passes (enabled_bands empty => all bands). Sorted by power_dbm
 * DESC, tie-break by bin ASC. */
std::vector<Suspect> find_suspects(const std::vector<int8_t>& bins_max,
                                    const FireflyBins& bins,
                                    int8_t threshold_dbm,
                                    const std::set<BandRole>& enabled_bands);

} /* namespace firefly */

#endif /* FIREFLY_SWEEP_HPP */
