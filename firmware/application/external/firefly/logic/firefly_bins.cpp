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

#include "firefly_bins.hpp"

FireflyBins::FireflyBins(uint64_t start_hz, uint64_t bin_size_hz, size_t count)
    : start_hz_{start_hz}, bin_size_hz_{bin_size_hz}, count_{count} {
}

size_t FireflyBins::freq_to_bin(uint64_t freq_hz) const {
    if (bin_size_hz_ == 0 || freq_hz < start_hz_)
        return kInvalidBin;

    size_t bin = static_cast<size_t>((freq_hz - start_hz_) / bin_size_hz_);
    if (bin >= count_)
        return kInvalidBin;

    return bin;
}

uint64_t FireflyBins::bin_to_freq_center(size_t bin) const {
    return start_hz_ + bin * bin_size_hz_ + bin_size_hz_ / 2;
}

size_t FireflyBins::count() const {
    return count_;
}
