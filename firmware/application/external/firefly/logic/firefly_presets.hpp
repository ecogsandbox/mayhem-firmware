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

#ifndef FIREFLY_PRESETS_HPP
#define FIREFLY_PRESETS_HPP

/* Framework-free pure logic: C++ stdlib only. No PortaPack/firmware headers. */

#include <cstdint>
#include <string>
#include <vector>

enum class BandRole {
    Unknown,
    ISM433,
    ISM915,
    AnalogVideoLow,
    Cellular,
    WiFiBT_2G4,
    WiFi5,
    AnalogVideoHigh
};

struct FreqRange {
    uint64_t start;
    uint64_t stop;
    std::string label;
};

/* Parses one FreqRange per non-empty, non-comment line of `start,stop,label`. */
std::vector<FreqRange> parse_ranges(const std::string& text);

/* Provisional band classification table, first-match wins. To be reconciled
 * with the design-doc band table in Phase 1. */
BandRole band_role(uint64_t freq_hz);

#endif /* FIREFLY_PRESETS_HPP */
