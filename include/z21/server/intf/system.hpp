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

/// System interface
///
/// \file   z21/server/intf/system.hpp
/// \author Vincent Hamp
/// \date   17/04/2024

#pragma once

#include <cstdint>
#include "../../hw_info.hpp"
#include "../../socket.hpp"
#include "../../system_state.hpp"
#include "../../x_version.hpp"

namespace z21::server::intf {

/// \todo document
///
/// Commands:
/// - LAN_GET_SERIAL_NUMBER
/// - LAN_GET_CODE
/// - LAN_GET_HWINFO
/// - LAN_LOGOFF
/// - LAN_X_GET_VERSION
/// - LAN_X_GET_STATUS
/// - LAN_X_SET_TRACK_POWER_OFF
/// - LAN_X_SET_TRACK_POWER_ON
/// - LAN_X_SET_STOP
/// - LAN_X_GET_FIRMWARE_VERSION
/// - LAN_SET_BROADCASTFLAGS
/// - LAN_GET_BROADCASTFLAGS
/// - LAN_SYSTEMSTATE_GETDATA
///
/// Replies:
/// - Reply_to_LAN_GET_SERIAL_NUMBER
/// - Reply_to_LAN_GET_CODE
/// - Reply_to_LAN_GET_HWINFO
/// - LAN_X_BC_TRACK_POWER_OFF
/// - LAN_X_BC_TRACK_POWER_ON
/// - LAN_X_BC_PROGRAMMING_MODE
/// - LAN_X_BC_TRACK_SHORT_CIRCUIT
/// - LAN_X_UNKNOWN_COMMAND
/// - LAN_X_STATUS_CHANGED
/// - Reply_to_LAN_X_GET_VERSION
/// - LAN_X_BC_STOPPED
/// - Reply_to_LAN_X_GET_FIRMWARE_VERSION
/// - Reply_to_LAN_GET_BROADCASTFLAGS
/// - LAN_SYSTEMSTATE_DATACHANGED
struct System {
  /// Ctor
  explicit constexpr System(SystemState initial_sys_state)
    : _sys_state{initial_sys_state} {}

  /// Dtor
  virtual ~System() = default;

  // Required

  /// \todo
  [[nodiscard]] virtual bool trackPower(bool on) = 0;

  /// \todo
  [[nodiscard]] virtual bool stop() = 0;

  // Optional

  /// \todo
  ///
  /// \note
  /// The serial number is signed because the Z21 app displays it that way.
  [[nodiscard]] virtual int32_t serialNumber() const { return 0; }

  /// \todo
  [[nodiscard]] virtual HwInfo hwInfo() const {
    return {.hw_type = {HwType::Z21_NEW}, .fw_version = {FwVersion::_1_43}};
  }

  /// \todo
  virtual void logoff(Socket const&) {}

  /// \todo
  [[nodiscard]] virtual XVersion xVersion() const { return XVersion::_40; }

  /// \todo
  [[nodiscard]] virtual SystemState& systemState() { return _sys_state; }

  // Implemented by Base

  /// \todo
  virtual void broadcastTrackPowerOff() = 0;

  /// \todo
  virtual void broadcastTrackPowerOn() = 0;

  /// \todo
  virtual void broadcastProgrammingMode() = 0;

  /// \todo
  virtual void broadcastTrackShortCircuit() = 0;

  /// \todo
  virtual void broadcastStopped() = 0;

  /// \todo
  virtual void broadcastSystemStateData() = 0;

protected:
  SystemState _sys_state{};
};

} // namespace z21::server::intf
