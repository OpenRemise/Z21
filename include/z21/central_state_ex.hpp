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

/// Extended central state
///
/// \file   z21/central_state_ex.hpp
/// \author Vincent Hamp
/// \date   05/04/2024

#pragma once

#include <cstdint>
#include <ztl/enum.hpp>

namespace z21 {

///
enum struct CentralStateEx : uint8_t {
  HighTemperature = 0x01,       ///< Temperature too high
  PowerLost = 0x02u,            ///< Input voltage too low
  ShortCircuitExternal = 0x04u, ///< S.C. at the external booster output
  ShortCircuitInternal = 0x08u, ///< S.C. at the main track or programming track
  RevPol = 0x10u,               ///< Supply voltage error
  RCN213 = 0x20u,               ///< Turnout addresses according to RCN-213
  NoDCCInput = 0x80u,           ///< No DCC input signal
  All = HighTemperature | PowerLost | ShortCircuitExternal |
    ShortCircuitInternal | RevPol | RCN213 | NoDCCInput,
};

ZTL_MAKE_ENUM_STRUCT_FLAGS(CentralStateEx)

} // namespace z21
