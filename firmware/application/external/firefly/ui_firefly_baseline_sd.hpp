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

#ifndef _UI_FIREFLY_BASELINE_SD
#define _UI_FIREFLY_BASELINE_SD

/* Device-only SD I/O glue for Firefly baselines. All on-disk format
 * validation lives in the pure, host-tested serialize()/parse() (see
 * logic/firefly_baseline_io.hpp) -- this wrapper only moves bytes to/from
 * SD via the firmware's File API, so it is intentionally NOT host-tested. */

#include "file.hpp"
#include "logic/firefly_baseline_io.hpp"

#include <optional>

namespace ui::external_app::firefly {

/* Serializes `b` and writes it to `path`, creating the parent directory
 * (e.g. /FIREFLY/BASELINE) if it doesn't already exist. Returns false on
 * any I/O failure (directory creation, file creation, or write). */
bool write_baseline_sd(const std::filesystem::path& path, const Baseline& b);

/* Reads `path` in full and parse()s it. Returns std::nullopt if the file is
 * missing/unreadable, or if parse() rejects the contents (bad magic/version/
 * length -- see firefly_baseline_io.hpp). */
std::optional<Baseline> read_baseline_sd(const std::filesystem::path& path);

}  // namespace ui::external_app::firefly

#endif /* _UI_FIREFLY_BASELINE_SD */
