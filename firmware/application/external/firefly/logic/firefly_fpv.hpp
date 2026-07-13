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

#pragma once

/* Framework-free pure logic: C++ stdlib only. No PortaPack/firmware headers. */

#include <array>
#include <cstddef>
#include <cstdint>

namespace firefly {

// One 5.8 GHz analog-video (FPV) channel: band letter, 1-based channel index
// within the band, and its center frequency in Hz.
struct FpvChannel {
    char band;      // 'A','B','E','F','R'
    uint8_t index;  // 1..8
    uint64_t freq_hz;
};

constexpr std::size_t kFpvBandCount = 5;
constexpr std::size_t kFpvChannelsPerBand = 8;
constexpr std::size_t kFpvTotalChannels = 40;

// Number of entries in the FPV channel table (always 40).
std::size_t fpv_channel_count();

// Channel at table index i (band-major order A,B,E,F,R; channels 1..8).
// i >= fpv_channel_count() clamps to the last entry; never crashes.
const FpvChannel& fpv_channel(std::size_t i);

struct FpvNearest {
    std::size_t index;  // index into the 40-channel table
    uint64_t delta_hz;  // |freq_hz - channel freq|
};

// Finds the table entry whose frequency is closest to freq_hz.
FpvNearest nearest_fpv_channel(uint64_t freq_hz);

// True if freq_hz is within tol_hz of any FPV channel's frequency.
bool is_fpv_video_freq(uint64_t freq_hz, uint64_t tol_hz);

} /* namespace firefly */
