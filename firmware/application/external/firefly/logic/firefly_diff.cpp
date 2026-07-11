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

#include "firefly_diff.hpp"

std::vector<size_t> flag(const std::vector<int8_t>& live,
                          const std::vector<int8_t>& baseline,
                          const DiffConfig& cfg,
                          const FireflyBins& bins) {
    std::vector<size_t> result;

    size_t n = live.size() < baseline.size() ? live.size() : baseline.size();
    for (size_t i = 0; i < n; ++i) {
        int delta = static_cast<int>(live[i]) - static_cast<int>(baseline[i]);
        if (delta < cfg.delta_db)
            continue;
        if (live[i] < cfg.floor_dbm)
            continue;
        if (!cfg.enabled_bands.empty()) {
            BandRole role = band_role(bins.bin_to_freq_center(i));
            if (cfg.enabled_bands.find(role) == cfg.enabled_bands.end())
                continue;
        }
        result.push_back(i);
    }

    return result;
}
