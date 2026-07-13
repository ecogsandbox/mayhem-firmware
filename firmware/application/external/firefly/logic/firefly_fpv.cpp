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

#include "firefly_fpv.hpp"

namespace firefly {

namespace {

// 5.8 GHz analog-video channel table, verbatim from FPV Detect
// (fpv_detect/ui_fpv_detect.hpp). Band-major order A, B, E, F, R; channels 1..8.
constexpr std::array<FpvChannel, kFpvTotalChannels> kChannels{{
    {'A', 1, 5'865'000'000ULL}, {'A', 2, 5'845'000'000ULL}, {'A', 3, 5'825'000'000ULL}, {'A', 4, 5'805'000'000ULL},
    {'A', 5, 5'785'000'000ULL}, {'A', 6, 5'765'000'000ULL}, {'A', 7, 5'745'000'000ULL}, {'A', 8, 5'725'000'000ULL},
    {'B', 1, 5'733'000'000ULL}, {'B', 2, 5'752'000'000ULL}, {'B', 3, 5'771'000'000ULL}, {'B', 4, 5'790'000'000ULL},
    {'B', 5, 5'809'000'000ULL}, {'B', 6, 5'828'000'000ULL}, {'B', 7, 5'847'000'000ULL}, {'B', 8, 5'866'000'000ULL},
    {'E', 1, 5'705'000'000ULL}, {'E', 2, 5'685'000'000ULL}, {'E', 3, 5'665'000'000ULL}, {'E', 4, 5'645'000'000ULL},
    {'E', 5, 5'885'000'000ULL}, {'E', 6, 5'905'000'000ULL}, {'E', 7, 5'925'000'000ULL}, {'E', 8, 5'945'000'000ULL},
    {'F', 1, 5'740'000'000ULL}, {'F', 2, 5'760'000'000ULL}, {'F', 3, 5'780'000'000ULL}, {'F', 4, 5'800'000'000ULL},
    {'F', 5, 5'820'000'000ULL}, {'F', 6, 5'840'000'000ULL}, {'F', 7, 5'860'000'000ULL}, {'F', 8, 5'880'000'000ULL},
    {'R', 1, 5'658'000'000ULL}, {'R', 2, 5'695'000'000ULL}, {'R', 3, 5'732'000'000ULL}, {'R', 4, 5'769'000'000ULL},
    {'R', 5, 5'806'000'000ULL}, {'R', 6, 5'843'000'000ULL}, {'R', 7, 5'880'000'000ULL}, {'R', 8, 5'917'000'000ULL},
}};

uint64_t abs_diff(uint64_t a, uint64_t b) {
    return a > b ? a - b : b - a;
}

}  // namespace

std::size_t fpv_channel_count() {
    return kFpvTotalChannels;
}

const FpvChannel& fpv_channel(std::size_t i) {
    if (i >= kFpvTotalChannels)
        i = kFpvTotalChannels - 1;
    return kChannels[i];
}

FpvNearest nearest_fpv_channel(uint64_t freq_hz) {
    std::size_t best = 0;
    uint64_t best_delta = abs_diff(freq_hz, kChannels[0].freq_hz);
    for (std::size_t i = 1; i < kFpvTotalChannels; ++i) {
        const uint64_t d = abs_diff(freq_hz, kChannels[i].freq_hz);
        if (d < best_delta) {
            best_delta = d;
            best = i;
        }
    }
    return {best, best_delta};
}

bool is_fpv_video_freq(uint64_t freq_hz, uint64_t tol_hz) {
    return nearest_fpv_channel(freq_hz).delta_hz <= tol_hz;
}

}  // namespace firefly
