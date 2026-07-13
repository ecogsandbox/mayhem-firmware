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

#include "firefly_log.hpp"

namespace firefly {

std::string csv_header() {
    return "timestamp,frequency_hz,power_dbm,band_role,mode,operator_tag";
}

std::string csv_escape(const std::string& field) {
    bool needs_quotes = false;
    for (char c : field) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') {
            needs_quotes = true;
            break;
        }
    }
    if (!needs_quotes)
        return field;

    std::string out;
    out.reserve(field.size() + 2);
    out.push_back('"');
    for (char c : field) {
        if (c == '"')
            out.push_back('"');  // double an internal quote
        out.push_back(c);
    }
    out.push_back('"');
    return out;
}

std::string format_csv_row(const std::string& timestamp,
                           uint64_t freq_hz,
                           int power_dbm,
                           const std::string& band_role,
                           const std::string& mode,
                           const std::string& operator_tag) {
    return csv_escape(timestamp) + "," +
           std::to_string(freq_hz) + "," +
           std::to_string(power_dbm) + "," +
           csv_escape(band_role) + "," +
           csv_escape(mode) + "," +
           csv_escape(operator_tag);
}

} /* namespace firefly */
