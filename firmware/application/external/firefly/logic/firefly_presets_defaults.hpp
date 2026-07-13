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

#ifndef FIREFLY_PRESETS_DEFAULTS_HPP
#define FIREFLY_PRESETS_DEFAULTS_HPP

/* Framework-free pure logic: C++ stdlib only. No PortaPack/firmware headers.
 *
 * Built-in sweep range presets, always available regardless of what (if
 * anything) is on the SD card. Phase 1 acceptance target is 433 MHz, covered
 * by the "Sub-GHz ISM" entry. Order matters: callers may index this table
 * directly (e.g. to seed a selection widget), so entries are only ever
 * appended to, never reordered or removed, to keep `kDefaultPresetIndex`
 * (and any other stored index) stable. */

#include <cstddef>
#include <cstdint>

namespace firefly {

struct BuiltinPreset {
    const char* label;
    uint64_t start_hz;
    uint64_t stop_hz;
};

inline constexpr BuiltinPreset kBuiltinPresets[] = {
    {"Sub-GHz ISM", 300'000'000ULL, 960'000'000ULL},
    {"2.4G WiFi/BT", 2'400'000'000ULL, 2'483'500'000ULL},
    {"5.x GHz", 5'150'000'000ULL, 5'925'000'000ULL},
    {"Full 70M-6G", 70'000'000ULL, 6'000'000'000ULL},
};

inline constexpr std::size_t kBuiltinPresetCount = sizeof(kBuiltinPresets) / sizeof(kBuiltinPresets[0]);

/* Default selection: "2.4G WiFi/BT" -- a fast, small-grid sweep, matching the
 * Phase-1 default prior to selectable presets. The operator switches to
 * "Sub-GHz ISM" to hunt 433 MHz. */
inline constexpr std::size_t kDefaultPresetIndex = 1;

} /* namespace firefly */

#endif /* FIREFLY_PRESETS_DEFAULTS_HPP */
