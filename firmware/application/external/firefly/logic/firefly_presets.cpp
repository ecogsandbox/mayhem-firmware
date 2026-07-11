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

#include "firefly_presets.hpp"

namespace {

bool is_blank_or_comment(const std::string& line) {
    for (char c : line) {
        if (c == ' ' || c == '\t' || c == '\r')
            continue;
        return c == '#';
    }
    return true; /* all whitespace (or empty) */
}

} /* namespace */

std::vector<FreqRange> parse_ranges(const std::string& text) {
    std::vector<FreqRange> ranges;

    size_t line_start = 0;
    while (line_start <= text.size()) {
        size_t line_end = text.find('\n', line_start);
        if (line_end == std::string::npos)
            line_end = text.size();

        std::string line = text.substr(line_start, line_end - line_start);

        if (!is_blank_or_comment(line)) {
            size_t comma1 = line.find(',');
            size_t comma2 = (comma1 == std::string::npos) ? std::string::npos
                                                            : line.find(',', comma1 + 1);
            if (comma1 != std::string::npos && comma2 != std::string::npos) {
                FreqRange range;
                range.start = std::stoull(line.substr(0, comma1));
                range.stop = std::stoull(line.substr(comma1 + 1, comma2 - comma1 - 1));
                range.label = line.substr(comma2 + 1);
                ranges.push_back(std::move(range));
            }
        }

        if (line_end == text.size())
            break;
        line_start = line_end + 1;
    }

    return ranges;
}

BandRole band_role(uint64_t freq_hz) {
    /* Provisional band classification table; to be reconciled with the
     * design-doc band table in Phase 1. */
    if (freq_hz >= 433'050'000ULL && freq_hz <= 434'790'000ULL)
        return BandRole::ISM433;
    if (freq_hz >= 902'000'000ULL && freq_hz <= 928'000'000ULL)
        return BandRole::ISM915;
    if (freq_hz >= 1'010'000'000ULL && freq_hz <= 1'300'000'000ULL)
        return BandRole::AnalogVideoLow;
    if (freq_hz >= 1'700'000'000ULL && freq_hz <= 2'200'000'000ULL)
        return BandRole::Cellular;
    if (freq_hz >= 2'400'000'000ULL && freq_hz <= 2'483'500'000ULL)
        return BandRole::WiFiBT_2G4;
    if (freq_hz >= 5'150'000'000ULL && freq_hz <= 5'725'000'000ULL)
        return BandRole::WiFi5;
    if (freq_hz >= 5'725'000'000ULL && freq_hz <= 5'925'000'000ULL)
        return BandRole::AnalogVideoHigh;
    return BandRole::Unknown;
}
