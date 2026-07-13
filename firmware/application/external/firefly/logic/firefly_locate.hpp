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

#include <cstdint>

namespace firefly {

// Linear map of a power reading (dB) to an audio tone frequency that rises
// monotonically with signal. Values outside [db_lo, db_hi] clamp to the ends.
struct ToneMap {
    int32_t db_lo; // e.g. -100
    int32_t db_hi; // e.g.  +20
    int32_t hz_lo; // e.g.  400
    int32_t hz_hi; // e.g. 2600
};
inline constexpr ToneMap kDefaultToneMap{-100, 20, 400, 2600}; // matches Level/Detector

int32_t power_to_tone_hz(int32_t db, const ToneMap& m = kDefaultToneMap);

// Integer EMA smoother for the ~10 Hz ChannelStatistics.max_db stream.
// smoothed += (sample - smoothed) * num / den  (num<den). First push seeds
// the value directly. Also tracks a running peak (max raw sample).
class SignalSmoother {
   public:
    explicit SignalSmoother(int32_t num = 1, int32_t den = 4);
    void push(int32_t db);
    int32_t value() const; // current smoothed value (0 before first push)
    int32_t peak() const;  // running max of raw pushes (INT32_MIN before first)
    bool has_value() const;
    void reset();

   private:
    int32_t num_, den_;
    int32_t value_{0};
    int32_t peak_{INT32_MIN};
    bool has_{false};
};

} /* namespace firefly */
