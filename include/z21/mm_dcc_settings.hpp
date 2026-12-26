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

/// MM/DCC settings
///
/// \file   z21/mm_dcc_settings.hpp
/// \author Vincent Hamp
/// \date   04/01/2025

#pragma once

#include <cstdint>
#include <ztl/enum.hpp>

namespace z21 {

/// \todo document
struct MmDccSettings {
  friend constexpr bool operator==(MmDccSettings const&,
                                   MmDccSettings const&) = default;

  ///
  uint8_t startup_reset_package_count{};

  ///
  uint8_t continue_reset_packet_count{};

  ///
  uint8_t program_package_count{};

  ///
  bool bit_verify_to_one{};

  ///
  uint8_t short_circuit_b_bus{};

  ///
  uint8_t short_circuit_main_track{};

  ///
  uint8_t programming_ack_current{};

  ///
  enum Flags : uint8_t {
    DccMmMixed = 0x00u,
    DccOnly = 0x02u,
    MmOnly = 0x03u,

    // Broadcast DCC system capabilities on the main track according to RCN-211
    DccCapabilitiesDisable = 0x20u,

    ///
    DccRepeatHfx = 0x40u,

    ///
    DccShort127 = 0x80u,
  } flags{};

  ///
  uint16_t main_track_voltage{};

  ///
  uint16_t programming_voltage{};
};

} // namespace z21
