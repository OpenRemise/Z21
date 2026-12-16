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

/// Settings interface
///
/// \file   z21/server/intf/settings.hpp
/// \author Vincent Hamp
/// \date   12/06/2024

#pragma once

#include "../../common_settings.hpp"
#include "../../mm_dcc_settings.hpp"

namespace z21::server::intf {

/// \todo document
///
/// Commands:
/// - LAN_GET_COMMON_SETTINGS
/// - LAN_SET_COMMON_SETTINGS
/// - LAN_GET_MMDCC_SETTINGS
/// - LAN_SET_MMDCC_SETTINGS
///
/// Replies:
/// - Reply_to_LAN_GET_COMMON_SETTINGS
/// - Reply_to_LAN_GET_MMDCC_SETTINGS
struct Settings {
  /// Dtor
  virtual ~Settings() = default;

  // Required

  [[nodiscard]] virtual CommonSettings commonSettings() = 0;
  virtual void commonSettings(CommonSettings const& common_settings) = 0;

  [[nodiscard]] virtual MmDccSettings mmDccSettings() = 0;
  virtual void mmDccSettings(MmDccSettings const& mm_dcc_settings) = 0;
};

} // namespace z21::server::intf
