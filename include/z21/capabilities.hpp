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

/// Capabilities
///
/// \file   z21/capabilities.hpp
/// \author Vincent Hamp
/// \date   05/04/2024

#pragma once

#include <cstdint>
#include <ztl/enum.hpp>

namespace z21 {

/// Capabilities supported by the server
enum struct Capabilities : uint8_t {
  DCC = 0x01u,             ///< Capable of DCC
  MM = 0x02u,              ///< Capable of MM
  Reserved = 0x04u,        ///< Reserved for future development
  RailCom = 0x08u,         ///< RailCom is activated
  LocoCmds = 0x10u,        ///< Accepts LAN commands for locomotive decoders
  AccessoryCmds = 0x20u,   ///< Accepts LAN commands for accessory decoders
  DetectorCmds = 0x40u,    ///< Accepts LAN commands for detectors
  NeedsUnlockCode = 0x80u, ///< Device needs activate code (z21start)
  All = DCC | MM | Reserved | RailCom | LocoCmds | AccessoryCmds | DetectorCmds,
};

ZTL_MAKE_ENUM_STRUCT_FLAGS(Capabilities)

} // namespace z21
