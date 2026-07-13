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

#include "doctest.h"
#include "firefly_log.hpp"

using namespace firefly;

TEST_SUITE_BEGIN("FireflyLog");

TEST_CASE("csv_header is the fixed column order") {
    CHECK(csv_header() == "timestamp,frequency_hz,power_dbm,band_role,mode,operator_tag");
}

TEST_CASE("format_csv_row emits plain numeric + string fields") {
    CHECK(format_csv_row("2026-07-13T05:00Z", 433'900'000ULL, -55, "ISM433", "NFM", "back office") ==
          "2026-07-13T05:00Z,433900000,-55,ISM433,NFM,back office");
}

TEST_CASE("csv_escape leaves simple fields unchanged") {
    CHECK(csv_escape("ISM433") == "ISM433");
    CHECK(csv_escape("back office") == "back office");
}

TEST_CASE("csv_escape quotes fields containing a comma") {
    CHECK(csv_escape("a,b") == "\"a,b\"");
}

TEST_CASE("csv_escape quotes and doubles internal double-quotes") {
    CHECK(csv_escape("he said \"hi\"") == "\"he said \"\"hi\"\"\"");
}

TEST_CASE("csv_escape quotes fields containing CR or LF") {
    CHECK(csv_escape("a\nb") == "\"a\nb\"");
    CHECK(csv_escape("a\r\nb") == "\"a\r\nb\"");
}

TEST_CASE("format_csv_row escapes an operator_tag with a comma") {
    CHECK(format_csv_row("t", 100ULL, -10, "Unknown", "AM", "desk, left drawer") ==
          "t,100,-10,Unknown,AM,\"desk, left drawer\"");
}

TEST_CASE("format_csv_row keeps negative power sign") {
    const std::string row = format_csv_row("t", 5'800'000'000ULL, -128, "AVID-H", "FPV", "");
    CHECK(row == "t,5800000000,-128,AVID-H,FPV,");
}

TEST_SUITE_END();
