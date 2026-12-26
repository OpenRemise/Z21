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

/// IP settings
///
/// \file   z21/ip_settings.hpp
/// \author Vincent Hamp
/// \date   23/12/2026

#pragma once

#include <array>
#include <cstdint>

namespace z21 {

/// Bootloader IP settings
struct IpSettings {
  std::array<uint8_t, 4uz> address{};
  std::array<uint8_t, 4uz> netmask{};
  std::array<uint8_t, 4uz> gateway{};
};

} // namespace z21
