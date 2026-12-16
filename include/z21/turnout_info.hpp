// Copyright (C) 2026 Vincent Hamp
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

/// Turnout info
///
/// \file   z21/turnout_info.hpp
/// \author Vincent Hamp
/// \date   08/01/2025

#pragma once

#include <cstdint>

namespace z21 {

/// \todo document
struct TurnoutInfo {
  friend constexpr bool operator==(TurnoutInfo const&,
                                   TurnoutInfo const&) = default;

  enum Mode : uint8_t {
    DCC = 0u,
    MM = 1u,
  } mode : 1 {DCC};

  enum Position : uint8_t {
    Unknown = 0b00u,
    P0 = 0b01u,
    P1 = 0b10u,
    Invalid = 0b11u,
  } position : 2 {Unknown};
};

} // namespace z21
