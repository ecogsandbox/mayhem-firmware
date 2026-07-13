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

#include <cstdint>

#include "doctest.h"
#include "firefly_locate.hpp"

using namespace firefly;

TEST_SUITE_BEGIN("FireflyLocate");

TEST_CASE("power_to_tone_hz returns hz_lo at db_lo") {
    CHECK(power_to_tone_hz(-100) == 400);
}

TEST_CASE("power_to_tone_hz returns hz_hi at db_hi") {
    CHECK(power_to_tone_hz(20) == 2600);
}

TEST_CASE("power_to_tone_hz computes correct midpoint") {
    // db=-40 with default map -> 400 + (60/120)*2200 = 1500
    CHECK(power_to_tone_hz(-40) == 1500);
}

TEST_CASE("power_to_tone_hz clamps below db_lo to hz_lo") {
    CHECK(power_to_tone_hz(-150) == 400);
}

TEST_CASE("power_to_tone_hz clamps above db_hi to hz_hi") {
    CHECK(power_to_tone_hz(50) == 2600);
}

TEST_CASE("power_to_tone_hz is monotonic non-decreasing across sampled range") {
    int32_t prev = power_to_tone_hz(-120);
    for (int32_t db = -120; db <= 40; db += 1) {
        int32_t cur = power_to_tone_hz(db);
        CHECK(cur >= prev);
        prev = cur;
    }
}

TEST_CASE("power_to_tone_hz guards against db_hi == db_lo divide by zero") {
    ToneMap degenerate{-50, -50, 400, 2600};
    CHECK(power_to_tone_hz(-50, degenerate) == 400);
    CHECK(power_to_tone_hz(0, degenerate) == 400);
}

TEST_CASE("SignalSmoother has_value is false before first push, true after") {
    SignalSmoother s;
    CHECK(s.has_value() == false);
    CHECK(s.value() == 0);  // value() is 0 before the first push
    s.push(-70);
    CHECK(s.has_value() == true);
}

TEST_CASE("SignalSmoother first push seeds value exactly") {
    SignalSmoother s;
    s.push(-42);
    CHECK(s.value() == -42);
}

TEST_CASE("SignalSmoother converges toward a constant input") {
    SignalSmoother s(1, 4);
    s.push(0);
    int32_t prev = s.value();
    s.push(100);
    CHECK(s.value() > prev);
    CHECK(s.value() < 100);
    // Feed many times; should eventually equal the constant input.
    for (int i = 0; i < 200; ++i) {
        s.push(100);
    }
    CHECK(s.value() == 100);
}

TEST_CASE("SignalSmoother converges downward without overshoot") {
    SignalSmoother s(1, 4);
    s.push(100);  // seed high
    for (int i = 0; i < 300; ++i) {
        s.push(-50);
        CHECK(s.value() >= -50);  // never steps past the target (no overshoot)
    }
    CHECK(s.value() == -50);  // lands exactly on the target
}

TEST_CASE("SignalSmoother sanitizes a bad smoothing fraction (no overshoot/div-by-zero)") {
    // num >= den and den == 0 are misuse; ctor must clamp to 0 < num < den so
    // the unforced step never overshoots and never divides by zero.
    SignalSmoother bad(9, 1);  // would overshoot if unclamped
    bad.push(0);
    for (int i = 0; i < 300; ++i) {
        bad.push(80);
        CHECK(bad.value() <= 80);  // monotonic approach, never past target
    }
    CHECK(bad.value() == 80);

    SignalSmoother zero(1, 0);  // would divide by zero if unclamped
    zero.push(0);
    zero.push(40);  // must not crash
    CHECK(zero.value() > 0);
}

TEST_CASE("SignalSmoother peak tracks max raw sample regardless of smoothing") {
    SignalSmoother s;
    s.push(-80);
    s.push(-20);
    s.push(-90);
    CHECK(s.peak() == -20);
}

TEST_CASE("SignalSmoother reset clears value, peak, and has_value") {
    SignalSmoother s;
    s.push(10);
    s.push(20);
    s.reset();
    CHECK(s.has_value() == false);
    CHECK(s.value() == 0);
    CHECK(s.peak() == INT32_MIN);
}

TEST_SUITE_END();
