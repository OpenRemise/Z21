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

/// Accessory info
///
/// \file   z21/accessory_info.hpp
/// \author Vincent Hamp
/// \date   09/01/2025

#pragma once

#include <cstdint>
#include "turnout_info.hpp"

namespace z21 {

/// \todo document
struct AccessoryInfo {
  friend constexpr bool operator==(AccessoryInfo const&,
                                   AccessoryInfo const&) = default;

  uint8_t dddddddd{};

  enum Status : uint8_t {
    Valid = 0x00u,
    Unknown = 0xFFu,
  } status{Unknown};
};

} // namespace z21
