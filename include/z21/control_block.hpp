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

/// Control block
///
/// \file   z21/control_block.hpp
/// \author Vincent Hamp
/// \date   23/12/2026

#pragma once

#include <array>
#include <cstdint>

namespace z21 {

/// Bootloader control block
struct ControlBlock {
  std::array<uint8_t, 16uz> product{};
  int32_t serial_number{};
  uint16_t production_day{};
  uint16_t production_month{};
  uint16_t production_year{};
  uint16_t reserved1{};
  uint32_t hardware_id{};
  uint32_t hardware_version{};
  uint32_t producer_id{};
  uint32_t tester_id{};
  uint16_t service_day{};
  uint16_t service_month{};
  uint16_t service_year{};
  uint16_t service_count{};
  uint32_t service_tag{};
  std::array<uint8_t, 7uz> reserved2{};
};

} // namespace z21
