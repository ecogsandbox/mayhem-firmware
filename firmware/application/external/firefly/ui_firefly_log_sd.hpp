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

#ifndef _UI_FIREFLY_LOG_SD
#define _UI_FIREFLY_LOG_SD

/* Device-only SD I/O glue for the Firefly session log. All CSV formatting/
 * escaping lives in the pure, host-tested ::firefly::csv_header()/
 * format_csv_row() (see logic/firefly_log.hpp) -- this wrapper only appends
 * rows to /FIREFLY/LOG/session.csv via the firmware's File API and reads the
 * RTC for a timestamp, so it is intentionally NOT host-tested. */

#include "file.hpp"

#include <cstdint>
#include <string>

namespace ui::external_app::firefly {

struct LogFinding {
    uint64_t freq_hz;
    int power_dbm;
    std::string band_role;   // e.g. "ISM433"
    std::string mode;        // e.g. "SWEEP" / "NFM" / "FPV"
    std::string operator_tag;
};

/* Appends one finding row to log_file_path(), creating the file (with
 * ::firefly::csv_header() as the first line) and its parent directory on
 * first use. The row's timestamp comes from rtc_timestamp(). Returns false
 * on any I/O failure (directory creation, open/create, or write). */
bool log_finding_sd(const LogFinding& f);

/* Returns the session-log file path (for display/export affordance). */
std::filesystem::path log_file_path();

/* Returns the current RTC time formatted as "YYYY-MM-DD HH:MM:SS", or ""
 * if a timestamp could not be produced. */
std::string rtc_timestamp();

}  // namespace ui::external_app::firefly

#endif /* _UI_FIREFLY_LOG_SD */
