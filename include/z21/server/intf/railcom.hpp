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

/// RailCom interface
///
/// \file   z21/server/intf/railcom.hpp
/// \author Vincent Hamp
/// \date   04/11/2023

#pragma once

#include "../../railcom_data.hpp"

namespace z21::server::intf {

/// \todo document
///
/// Commands:
/// - LAN_RAILCOM_GETDATA
///
/// Replies:
/// - LAN_RAILCOM_DATACHANGED
struct RailCom {
  /// Dtor
  virtual ~RailCom() = default;

  /// \todo
  [[nodiscard]] virtual RailComData railComData(uint16_t loco_addr) = 0;

  // Implemented by Base

  /// \todo
  virtual void broadcastRailComData(uint16_t loco_addr) = 0;
};

} // namespace z21::server::intf
