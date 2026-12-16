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

/// Ex-or
///
/// \file   z21/exor.hpp
/// \author Vincent Hamp
/// \date   08/11/2023

#pragma once

#include <cstdint>
#include <numeric>
#include <span>

namespace z21 {

/// Exclusive disjunction (ex-or)
///
/// \param  chunk Chunk to calculate ex-or for
/// \return Ex-or
constexpr uint8_t exor(std::span<uint8_t const> chunk) {
  return accumulate(cbegin(chunk),
                    cend(chunk),
                    static_cast<uint8_t>(0u),
                    [](uint8_t a, uint8_t b) { return a ^ b; });
}

} // namespace z21
