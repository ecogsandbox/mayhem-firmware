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

#include "ui_firefly_baseline_sd.hpp"

#include <cstdint>
#include <vector>

namespace ui::external_app::firefly {

bool write_baseline_sd(const std::filesystem::path& path, const Baseline& b) {
    ensure_directory(path.parent_path());

    File file{};
    auto error = file.create(path);
    if (error)
        return false;

    const auto blob = serialize(b);
    const auto result = file.write(blob.data(), blob.size());
    if (result.is_error())
        return false;

    return true;
}

std::optional<Baseline> read_baseline_sd(const std::filesystem::path& path) {
    auto file_result = File::read_file(path);
    if (file_result.is_error())
        return std::nullopt;

    const auto& content = *file_result;
    const std::vector<uint8_t> blob(content.begin(), content.end());
    return parse(blob);
}

}  // namespace ui::external_app::firefly
