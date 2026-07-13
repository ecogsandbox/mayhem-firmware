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

#ifndef FIREFLY_BASELINE_IO_HPP
#define FIREFLY_BASELINE_IO_HPP

/* Framework-free pure logic: C++ stdlib only. No PortaPack/firmware headers. */

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

struct Baseline {
    uint64_t start_hz;
    uint64_t bin_size_hz;
    std::vector<int8_t> samples;
    uint32_t unix_time;
};

/* Binary layout (little-endian, manually packed):
 *   magic:       4 bytes 'F','R','F','L'
 *   version:     uint8_t = 1
 *   bin_size_hz: uint64_t
 *   start_hz:    uint64_t
 *   count:       uint32_t (number of samples)
 *   unix_time:   uint32_t
 *   samples:     count * int8_t
 */
std::vector<uint8_t> serialize(const Baseline& b);

/* Returns std::nullopt if the buffer is shorter than the header, the magic
 * is wrong, or the buffer length != header + count. */
std::optional<Baseline> parse(const std::vector<uint8_t>& blob);

/* True iff the baseline was captured on the given bin grid (same start_hz,
 * bin_size_hz, and sample count). A diff against a live sweep is only
 * meaningful when the grids match bin-for-bin. */
bool baseline_matches_grid(const Baseline& b, uint64_t start_hz, uint64_t bin_size_hz, std::size_t count);

#endif /* FIREFLY_BASELINE_IO_HPP */
