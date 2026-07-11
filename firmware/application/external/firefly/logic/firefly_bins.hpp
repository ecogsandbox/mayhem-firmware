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

#ifndef FIREFLY_BINS_HPP
#define FIREFLY_BINS_HPP

/* Framework-free pure logic: C++ stdlib only. No PortaPack/firmware headers. */

#include <cstdint>
#include <cstddef>

/* Maps a linear frequency sweep onto a fixed-size array of bins. */
class FireflyBins {
   public:
    static constexpr size_t kInvalidBin = SIZE_MAX;

    FireflyBins(uint64_t start_hz, uint64_t bin_size_hz, size_t count);

    size_t freq_to_bin(uint64_t freq_hz) const;
    uint64_t bin_to_freq_center(size_t bin) const;
    size_t count() const;

   private:
    uint64_t start_hz_;
    uint64_t bin_size_hz_;
    size_t count_;
};

#endif /* FIREFLY_BINS_HPP */
