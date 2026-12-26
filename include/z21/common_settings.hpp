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

/// Common settings
///
/// \file   z21/common_settings.hpp
/// \author Vincent Hamp
/// \date   04/01/2025

#pragma once

#include <cstdint>
#include <ztl/enum.hpp>

namespace z21 {

/// \todo document
struct CommonSettings {
  friend constexpr bool operator==(CommonSettings const&,
                                   CommonSettings const&) = default;

  ///
  bool enable_railcom{};

  ///
  bool enable_bit_modify_on_long_address{};

  ///
  enum KeyStopModeFlags : uint8_t {
    TrackPowerOff = 0x00u,
    ToggleEmergencyStop = 0x01u,
    EnableStopOnStart = 0x02u,
  } key_stop_mode{};

  ///
  enum ProgrammingType : uint8_t {
    Nothing = 0x00u,
    BitOnly = 0x01u,
    ByteOnly = 0x02u,
    Both = 0x03u,
  } programming_type{};

  ///
  bool enable_loconet_current_source{};

  /// deprecated? Z21 Maintenance Tool never sets this anything but 0?
  uint8_t loconet_fast_clock_rate{};

  ///
  enum LocoNetMode : uint8_t {
    Disabled = 0x00u,
    GatewayOnly = 0x01u,
    Slave = 0x02u,
    Master = 0x03u,
  } loconet_mode{};

  ///
  enum ExtFlags : uint8_t {
    TurnoutTimeoutDisable = 0x01u,
    TurnoutAutoDeactDisable = 0x02u,
    AccessoryStartGroup1 = 0x04u,
    DccSnifferPassive = 0x08u,
    DccSnifferSpeedStep28 = 0x10u,
    RBusAsXBus2 = 0x20u,
    AccessoryInvRedGreen = 0x40u,
  } ext_settings{};

  ///
  enum PurgingTime : uint8_t {
    Off = 0x00u,
    _1min = 0x01u,
    _2min = 0x02u,
    _4min = 0x03u,
    _8min = 0x04u,
    _15min = 0x05u,
    _30min = 0x06u,
    _60min = 0x07u,
  } purging_time{};

  ///
  enum BusFlags : uint8_t {} bus_flags{};
};

} // namespace z21
