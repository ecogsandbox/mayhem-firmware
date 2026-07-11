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

#ifndef FIREFLY_DIFF_HPP
#define FIREFLY_DIFF_HPP

/* Framework-free pure logic: C++ stdlib only. No PortaPack/firmware headers. */

#include <cstdint>
#include <set>
#include <vector>

#include "firefly_bins.hpp"
#include "firefly_presets.hpp"

struct DiffConfig {
    int delta_db;
    int floor_dbm;
    std::set<BandRole> enabled_bands; /* empty means "all bands enabled" */
};

/* Returns sorted indices (0-based, over the shorter of `live`/`baseline`)
 * where live[i] rose at least `cfg.delta_db` above baseline[i], live[i] is
 * at or above `cfg.floor_dbm`, and the bin's band passes the band gate. */
std::vector<size_t> flag(const std::vector<int8_t>& live,
                          const std::vector<int8_t>& baseline,
                          const DiffConfig& cfg,
                          const FireflyBins& bins);

#endif /* FIREFLY_DIFF_HPP */
