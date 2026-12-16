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

/// RailCom data
///
/// \file   z21/railcom_data.hpp
/// \author Vincent Hamp
/// \date   17/04/2025

#pragma once

#include <cstdint>

namespace z21 {

/// \todo document
struct RailComData {
  friend constexpr bool operator==(RailComData const&,
                                   RailComData const&) = default;

  ///
  uint16_t loco_address{};

  ///
  uint32_t receive_counter{};

  ///
  uint16_t error_counter{};

  ///
  enum Options : uint8_t {
    Speed1 = 0x01u, // Subindex 0
    Speed2 = 0x02u, // Subindex 1
    QoS = 0x04u,    // Subindex 7
  } options{};

  ///
  uint8_t speed{};

  ///
  uint8_t qos{};
};

} // namespace z21
