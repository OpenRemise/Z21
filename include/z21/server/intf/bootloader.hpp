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

/// Bootloader interface
///
/// \file   z21/server/intf/bootloader.hpp
/// \author Vincent Hamp
/// \date   23/12/2026

#pragma once

#include <array>
#include <cstdint>
#include "../../control_block.hpp"
#include "../../info.hpp"
#include "../../ip_settings.hpp"

namespace z21::server::intf {

/// \todo document
///
/// Commands:
/// - BL_GET_INFO
/// - BL_DISCOVERY
/// - BL_READ_MAC
/// - BL_READ_IP_SETTINGS
/// - BL_READ_CONTROL_BLOCK
/// - BL_READ_DESCRIPTION
///
/// Replies:
/// - Reply_to_BL_GET_INFO
/// - Reply_to_BL_DISCOVERY
/// - Reply_to_BL_READ_MAC
/// - Reply_to_BL_READ_IP_SETTINGS
/// - Reply_to_BL_READ_CONTROL_BLOCK
/// - Reply_to_BL_READ_DESCRIPTION
struct Bootloader {
  /// Dtor
  virtual ~Bootloader() = default;

  // Required

  /// \todo
  [[nodiscard]] virtual std::array<uint8_t, 6uz> mac() const = 0;

  /// \todo
  [[nodiscard]] virtual IpSettings ipSettings() const = 0;

  // Optional

  /// \todo
  [[nodiscard]] virtual Info info() const { return {}; }

  /// \todo
  [[nodiscard]] virtual ControlBlock controlBlock() const {
    return {.hardware_id = 1u};
  }
};

} // namespace z21::server::intf
