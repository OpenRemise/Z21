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

/// Switching interface
///
/// \file   z21/server/intf/switching.hpp
/// \author Vincent Hamp
/// \date   04/11/2023

#pragma once

#include "../../accessory_info.hpp"
#include "../../turnout_info.hpp"

namespace z21::server::intf {

/// \todo document
///
/// Commands:
/// - LAN_X_GET_TURNOUT_INFO
/// - LAN_X_GET_EXT_ACCESSORY_INFO
/// - LAN_X_SET_TURNOUT
/// - LAN_X_SET_EXT_ACCESSORY
/// - LAN_X_GET_TURNOUTMODE
/// - LAN_X_SET_TURNOUTMODE
///
/// Replies:
/// - LAN_X_TURNOUT_INFO
/// - LAN_X_EXT_ACCESSORY_INFO
/// - Reply_to_LAN_GET_TURNOUTMODE
struct Switching {
  /// Dtor
  virtual ~Switching() = default;

  // Required

  /// \todo
  [[nodiscard]] virtual TurnoutInfo turnoutInfo(uint16_t accy_addr) = 0;

  /// \todo
  [[nodiscard]] virtual AccessoryInfo accessoryInfo(uint16_t accy_addr) = 0;

  /// \todo
  virtual void turnout(uint16_t accy_addr, bool p, bool a, bool q) = 0;

  /// \todo
  virtual void accessory(uint16_t accy_addr, uint8_t dddddddd) = 0;

  /// \todo
  [[nodiscard]] virtual TurnoutInfo::Mode turnoutMode(uint16_t accy_addr) = 0;

  /// \todo
  virtual void turnoutMode(uint16_t accy_addr, TurnoutInfo::Mode mode) = 0;

  // Implemented by Base

  /// \todo
  virtual void broadcastTurnoutInfo(uint16_t accy_addr) = 0;

  /// \todo
  virtual void broadcastExtAccessoryInfo(uint16_t accy_addr) = 0;
};

} // namespace z21::server::intf
