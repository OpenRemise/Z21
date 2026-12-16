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

/// System state
///
/// \file   z21/system_state.hpp
/// \author Vincent Hamp
/// \date   10/04/2024

#pragma once

#include "capabilities.hpp"
#include "central_state.hpp"
#include "central_state_ex.hpp"

namespace z21 {

/// \todo document
struct SystemState {
  friend constexpr bool operator==(SystemState const&,
                                   SystemState const&) = default;

  int16_t main_current{};
  int16_t prog_current{};
  int16_t filtered_main_current{};
  int16_t temperature{};
  uint16_t supply_voltage{};
  uint16_t vcc_voltage{};
  CentralState central_state{CentralState::TrackVoltageOff};
  CentralStateEx central_state_ex{};
  Capabilities capabilities{Capabilities::All};
};

} // namespace z21
