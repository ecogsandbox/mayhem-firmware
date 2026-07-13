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

#ifndef FIREFLY_LOG_HPP
#define FIREFLY_LOG_HPP

/* Framework-free pure logic: C++ stdlib only. No PortaPack/firmware headers.
 * CSV formatting for the Firefly session log. */

#include <cstdint>
#include <string>

namespace firefly {

/* Column header for the session-log CSV. */
std::string csv_header();

/* RFC4180 field escaping: if `field` contains a comma, double-quote, CR or LF,
 * it is wrapped in double-quotes with any internal quote doubled; otherwise it
 * is returned unchanged. */
std::string csv_escape(const std::string& field);

/* One session-log row. Numeric fields are emitted plainly; string fields are
 * escaped. Column order matches csv_header():
 *   timestamp,frequency_hz,power_dbm,band_role,mode,operator_tag */
std::string format_csv_row(const std::string& timestamp,
                           uint64_t freq_hz,
                           int power_dbm,
                           const std::string& band_role,
                           const std::string& mode,
                           const std::string& operator_tag);

} /* namespace firefly */

#endif /* FIREFLY_LOG_HPP */
