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

/// Info
///
/// \file   z21/info.hpp
/// \author Vincent Hamp
/// \date   23/12/2026

#pragma once

#include <array>
#include <cstdint>

namespace z21 {

/// Bootloader info record
struct Info {
  uint16_t mode{};
  uint16_t boot_code_version{};
  uint32_t part_id{};
  std::array<uint8_t, 16uz> device_serial_number{};
  uint32_t global_error{};
  std::array<uint8_t, 16uz> program_flash_signature{};
  std::array<uint8_t, 8uz> program_flash_settings{};
  std::array<uint8_t, 16uz> spi_flash_data_signature{};
  std::array<uint8_t, 8uz> spi_flash_data_settings{};
  uint32_t spi_flash_id{};
  uint32_t eeprom_size{};
  uint32_t internal_flash_size{};
  uint32_t internal_flash_block_size{};
  uint32_t internal_flash_start_address{};
};

} // namespace z21
