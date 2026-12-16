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

/// Driving interface
///
/// \file   z21/server/intf/driving.hpp
/// \author Vincent Hamp
/// \date   04/11/2023

#pragma once

#include <string_view>
#include "../../loco_entry.hpp"
#include "../../loco_info.hpp"

namespace z21::server::intf {

/// \todo document
///
/// Commands:
/// - LAN_X_SET_LOCO_E_STOP
/// - LAN_X_PURGE_LOCO
/// - LAN_X_GET_LOCO_INFO
/// - LAN_X_SET_LOCO_ENTRY
/// - LAN_X_SET_LOCO_DRIVE
/// - LAN_X_SET_LOCO_FUNCTION
/// - LAN_X_SET_LOCO_FUNCTION_GROUP
/// - LAN_X_SET_LOCO_BINARY_STATE
/// - LAN_GET_LOCOMODE
/// - LAN_SET_LOCOMODE
///
/// Replies:
/// - LAN_X_LOCO_INFO
/// - LAN_X_LOCO_ENTRY
/// - Reply_to_LAN_GET_LOCOMODE
struct Driving {
  /// Dtor
  virtual ~Driving() = default;

  // Required

  /// \todo
  virtual void locoEStop(uint16_t loco_addr) = 0;

  /// \todo
  virtual void locoPurge(uint16_t loco_addr) = 0;

  /// \todo
  [[nodiscard]] virtual LocoInfo locoInfo(uint16_t loco_addr) = 0;

  /// \todo
  [[nodiscard]] virtual LocoEntry locoEntry(uint16_t loco_addr) = 0;

  /// \todo
  virtual void locoEntry(uint16_t loco_addr, LocoEntry loco_entry) = 0;

  /// \todo
  virtual void locoDrive(uint16_t loco_addr,
                         LocoInfo::SpeedSteps speed_steps,
                         uint8_t rvvvvvvv) = 0;

  /// \todo
  virtual void
  locoFunction(uint16_t loco_addr, uint32_t mask, uint32_t state) = 0;

  /// \todo
  [[nodiscard]] virtual LocoInfo::Mode locoMode(uint16_t loco_addr) = 0;

  /// \todo
  virtual void locoMode(uint16_t loco_addr, LocoInfo::Mode mode) = 0;

  // Implemented by Base

  /// \todo
  virtual void broadcastLocoInfo(uint16_t loco_addr) = 0;

  /// \todo
  virtual void broadcastLocoEntry(uint16_t loco_addr) = 0;
};

} // namespace z21::server::intf
