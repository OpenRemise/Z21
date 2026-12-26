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

/// Central state
///
/// \file   z21/central_state.hpp
/// \author Vincent Hamp
/// \date   05/04/2024

#pragma once

#include <cstdint>
#include <ztl/enum.hpp>

namespace z21 {

/// \todo document
enum struct CentralState : uint8_t {
  EmergencyStop = 0x01u,         ///< The emergency stop for decoder
  TrackVoltageOff = 0x02u,       ///< The track voltage is switched off
  ShortCircuit = 0x04u,          ///< Short-circuit
  ProgrammingModeActive = 0x20u, ///< The programming mode is active
  All = EmergencyStop | TrackVoltageOff | ShortCircuit | ProgrammingModeActive,
};

ZTL_MAKE_ENUM_STRUCT_FLAGS(CentralState)

} // namespace z21
