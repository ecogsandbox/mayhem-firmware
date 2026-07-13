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

#include "firefly_sweep.hpp"

#include <algorithm>

namespace firefly {

int8_t db_to_dbm(uint8_t db) {
    return static_cast<int8_t>((static_cast<int>(db) * 120) / 255 - 100);
}

void fold_slice(const std::array<uint8_t, 256>& db,
                 uint64_t center_hz,
                 uint32_t sampling_rate,
                 const FireflyBins& bins,
                 std::vector<int8_t>& bins_max,
                 const SweepFoldConfig& cfg) {
    if (sampling_rate == 0)
        return;

    /* All frequency arithmetic below is 64-bit -- this is the structural
     * guard against the PR #3253 32-bit frequency-cast overflow: a 32-bit
     * product/sum here would wrap and place the sample in the wrong bin. */
    const int64_t spacing_hz = static_cast<int64_t>(sampling_rate) / 256;

    for (int i = 0; i < 256; ++i) {
        const int offset = (i < 128) ? i : i - 256; // [-128,127]
        const int abs_offset_idx = (offset < 0) ? -offset : offset;

        if (abs_offset_idx < cfg.dc_skip_bins)
            continue;
        if (abs_offset_idx > 128 - cfg.edge_skip_bins)
            continue;

        const int64_t abs_hz = static_cast<int64_t>(center_hz) + static_cast<int64_t>(offset) * spacing_hz;
        if (abs_hz < 0)
            continue;

        const std::size_t b = bins.freq_to_bin(static_cast<uint64_t>(abs_hz));
        if (b == FireflyBins::kInvalidBin)
            continue;

        const int8_t dbm = db_to_dbm(db[static_cast<std::size_t>(i)]);
        if (dbm > bins_max[b])
            bins_max[b] = dbm;
    }
}

std::vector<Suspect> find_suspects(const std::vector<int8_t>& bins_max,
                                    const FireflyBins& bins,
                                    int8_t threshold_dbm,
                                    const std::set<BandRole>& enabled_bands) {
    std::vector<Suspect> result;

    for (std::size_t i = 0; i < bins_max.size(); ++i) {
        if (bins_max[i] < threshold_dbm)
            continue;

        const uint64_t center_hz = bins.bin_to_freq_center(i);
        const BandRole band = band_role(center_hz);
        if (!enabled_bands.empty() && enabled_bands.find(band) == enabled_bands.end())
            continue;

        Suspect s;
        s.bin = i;
        s.center_hz = center_hz;
        s.power_dbm = bins_max[i];
        s.band = band;
        result.push_back(s);
    }

    std::sort(result.begin(), result.end(), [](const Suspect& a, const Suspect& b) {
        if (a.power_dbm != b.power_dbm)
            return a.power_dbm > b.power_dbm;
        return a.bin < b.bin;
    });

    return result;
}

} /* namespace firefly */
