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

#include "firefly_baseline_io.hpp"

#include <cstddef>

namespace {

constexpr uint8_t kMagic[4] = {'F', 'R', 'F', 'L'};
constexpr uint8_t kVersion = 1;

/* header = magic(4) + version(1) + bin_size_hz(8) + start_hz(8) + count(4) + unix_time(4) */
constexpr size_t kHeaderSize = 4 + 1 + 8 + 8 + 4 + 4;

void put_u8(std::vector<uint8_t>& out, uint8_t v) {
    out.push_back(v);
}

void put_u32(std::vector<uint8_t>& out, uint32_t v) {
    for (int i = 0; i < 4; ++i)
        out.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
}

void put_u64(std::vector<uint8_t>& out, uint64_t v) {
    for (int i = 0; i < 8; ++i)
        out.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
}

uint32_t get_u32(const std::vector<uint8_t>& in, size_t offset) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i)
        v |= static_cast<uint32_t>(in[offset + i]) << (8 * i);
    return v;
}

uint64_t get_u64(const std::vector<uint8_t>& in, size_t offset) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i)
        v |= static_cast<uint64_t>(in[offset + i]) << (8 * i);
    return v;
}

} /* namespace */

std::vector<uint8_t> serialize(const Baseline& b) {
    std::vector<uint8_t> out;
    out.reserve(kHeaderSize + b.samples.size());

    out.push_back(kMagic[0]);
    out.push_back(kMagic[1]);
    out.push_back(kMagic[2]);
    out.push_back(kMagic[3]);
    put_u8(out, kVersion);
    put_u64(out, b.bin_size_hz);
    put_u64(out, b.start_hz);
    put_u32(out, static_cast<uint32_t>(b.samples.size()));
    put_u32(out, b.unix_time);

    for (int8_t sample : b.samples)
        out.push_back(static_cast<uint8_t>(sample));

    return out;
}

std::optional<Baseline> parse(const std::vector<uint8_t>& blob) {
    if (blob.size() < kHeaderSize)
        return std::nullopt;

    if (blob[0] != kMagic[0] || blob[1] != kMagic[1] || blob[2] != kMagic[2] || blob[3] != kMagic[3])
        return std::nullopt;

    /* version at offset 4 is not validated beyond presence for now. */
    uint64_t bin_size_hz = get_u64(blob, 5);
    uint64_t start_hz = get_u64(blob, 13);
    uint32_t count = get_u32(blob, 21);
    uint32_t unix_time = get_u32(blob, 25);

    if (blob.size() != kHeaderSize + count)
        return std::nullopt;

    Baseline b;
    b.start_hz = start_hz;
    b.bin_size_hz = bin_size_hz;
    b.unix_time = unix_time;
    b.samples.resize(count);
    for (uint32_t i = 0; i < count; ++i)
        b.samples[i] = static_cast<int8_t>(blob[kHeaderSize + i]);

    return b;
}

bool baseline_matches_grid(const Baseline& b, uint64_t start_hz, uint64_t bin_size_hz, std::size_t count) {
    return b.start_hz == start_hz && b.bin_size_hz == bin_size_hz && b.samples.size() == count;
}
