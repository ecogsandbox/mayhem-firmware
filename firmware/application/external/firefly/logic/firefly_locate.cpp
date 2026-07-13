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

#include "firefly_locate.hpp"

namespace firefly {

int32_t power_to_tone_hz(int32_t db, const ToneMap& m) {
    if (m.db_hi == m.db_lo)
        return m.hz_lo; // degenerate map: guard divide-by-zero
    if (db <= m.db_lo)
        return m.hz_lo;
    if (db >= m.db_hi)
        return m.hz_hi;

    int32_t db_span = m.db_hi - m.db_lo;
    int32_t hz_span = m.hz_hi - m.hz_lo;
    return m.hz_lo + (db - m.db_lo) * hz_span / db_span;
}

SignalSmoother::SignalSmoother(int32_t num, int32_t den) : num_(num), den_(den) {
    // Sanitize the smoothing fraction to 0 < num_ < den_. This prevents a
    // div-by-zero (den_ == 0) and guarantees the unforced step
    // (delta * num_ / den_) never overshoots the target regardless of caller
    // input, so convergence is monotonic for both rising and falling streams.
    if (den_ < 2)
        den_ = 4;
    if (num_ < 1)
        num_ = 1;
    if (num_ >= den_)
        num_ = den_ - 1;
}

void SignalSmoother::push(int32_t db) {
    if (db > peak_)
        peak_ = db;

    if (!has_) {
        value_ = db;
        has_ = true;
        return;
    }

    int32_t delta = db - value_;
    int32_t step = delta * num_ / den_; // truncates toward zero
    // Guarantee forward progress: with truncating integer division, a small
    // nonzero delta can round to a zero step, which would stall convergence
    // forever. Force a minimum 1-unit step toward the target so repeated
    // pushes of a constant value eventually reach it exactly.
    if (step == 0 && delta != 0)
        step = (delta > 0) ? 1 : -1;
    value_ += step;
}

int32_t SignalSmoother::value() const {
    return value_;
}

int32_t SignalSmoother::peak() const {
    return peak_;
}

bool SignalSmoother::has_value() const {
    return has_;
}

void SignalSmoother::reset() {
    value_ = 0;
    peak_ = INT32_MIN;
    has_ = false;
}

} /* namespace firefly */
