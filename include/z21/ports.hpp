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

/// UDP port
///
/// \file   z21/ports.hpp
/// \author Vincent Hamp
/// \date   04/11/2023

#pragma once

#include <array>
#include <cstdint>

namespace z21 {

/// Port used by Z21 App
inline constexpr uint16_t scan_port{21105u};

/// Port used by Z21 Maintenance Tool and Z21 Suite
inline constexpr uint16_t main_port{21106u};

/// Port used by Z21 Maintenance Tool Z21 Suite for discovery and updates
inline constexpr uint16_t bl_port{34472u};

/// Array of all Z21 ports
inline constexpr std::array ports{scan_port, main_port, bl_port};

} // namespace z21
