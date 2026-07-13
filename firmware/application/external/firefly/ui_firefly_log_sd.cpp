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

#include "ui_firefly_log_sd.hpp"

#include "logic/firefly_log.hpp"
#include "rtc_time.hpp"
#include "string_format.hpp"

namespace ui::external_app::firefly {

std::filesystem::path log_file_path() {
    return std::filesystem::path{u"/FIREFLY/LOG/session.csv"};
}

std::string rtc_timestamp() {
    // rtc_time::now() always returns a value on this hardware (the LPC43xx
    // RTC is always present); there is no "RTC unavailable" signal exposed
    // by the current firmware API. Kept as a std::string return (rather
    // than assuming success) so a future unavailable-RTC signal can be
    // wired in here without changing the interface.
    return to_string_datetime(rtc_time::now());
}

bool log_finding_sd(const LogFinding& f) {
    const auto path = log_file_path();
    ensure_directory(path.parent_path());

    File file{};
    auto error = file.append(path);
    if (error)
        return false;

    // File::append() creates the file if it didn't exist (FA_OPEN_ALWAYS)
    // and seeks to its current end. A freshly-created file is empty, so
    // size() == 0 tells us this is the first write and the header is due.
    if (file.size() == 0) {
        auto header_error = file.write_line(::firefly::csv_header());
        if (header_error)
            return false;
    }

    const auto row = ::firefly::format_csv_row(
        rtc_timestamp(), f.freq_hz, f.power_dbm, f.band_role, f.mode, f.operator_tag);
    auto row_error = file.write_line(row);
    if (row_error)
        return false;

    file.sync();
    return true;
}

}  // namespace ui::external_app::firefly
