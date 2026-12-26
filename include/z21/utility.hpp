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

/// Utilities
///
/// \file   z21/utility.hpp
/// \author Vincent Hamp
/// \date   05/04/2024

#pragma once

#include <cstdint>
#include <iterator>
#include <span>

namespace z21 {

/// Big endian data to uint16_t
///
/// \tparam RandomIt  std::random_access_iterator
/// \param  first     Beginning of the source range
/// \return uint16_t
template<std::random_access_iterator RandomIt>
requires(sizeof(std::iter_value_t<RandomIt>) == 1uz)
constexpr uint16_t big_endian_data2uint16(RandomIt first) {
  return static_cast<uint16_t>(static_cast<uint32_t>(first[0uz]) << 8u |
                               static_cast<uint32_t>(first[1uz]) << 0u);
}

/// Little endian data to uint16_t
///
/// \tparam RandomIt  std::random_access_iterator
/// \param  first     Beginning of the source range
/// \return uint16_t
template<std::random_access_iterator RandomIt>
requires(sizeof(std::iter_value_t<RandomIt>) == 1uz)
constexpr uint16_t little_endian_data2uint16(RandomIt first) {
  return static_cast<uint16_t>(static_cast<uint32_t>(first[1uz]) << 8u |
                               static_cast<uint32_t>(first[0uz]) << 0u);
}

/// Little endian data to uint32_t
///
/// \tparam RandomIt  std::random_access_iterator
/// \param  first     Beginning of the source range
/// \return uint32_t
template<std::random_access_iterator RandomIt>
requires(sizeof(std::iter_value_t<RandomIt>) == 1uz)
constexpr uint32_t little_endian_data2uint32(RandomIt first) {
  return static_cast<uint32_t>(first[3uz]) << 24u |
         static_cast<uint32_t>(first[2uz]) << 16u |
         static_cast<uint32_t>(first[1uz]) << 8u |
         static_cast<uint32_t>(first[0uz]) << 0u;
}

/// Big endian data to loco address
///
/// \tparam RandomIt  std::random_access_iterator
/// \param  first     Beginning of the source range
/// \return Loco address
template<std::random_access_iterator RandomIt>
requires(sizeof(std::iter_value_t<RandomIt>) == 1uz)
constexpr uint16_t big_endian_data2loco_address(RandomIt first) {
  return static_cast<uint16_t>(big_endian_data2uint16(first) & 0x3FFFu);
}

/// Little endian data to loco address
///
/// \tparam RandomIt  std::random_access_iterator
/// \param  first     Beginning of the source range
/// \return Loco address
template<std::random_access_iterator RandomIt>
requires(sizeof(std::iter_value_t<RandomIt>) == 1uz)
constexpr uint16_t little_endian_data2loco_address(RandomIt first) {
  return static_cast<uint16_t>(little_endian_data2uint16(first) & 0x3FFFu);
}

/// Big endian data to CV address
///
/// \tparam RandomIt  std::random_access_iterator
/// \param  first     Beginning of the source range
/// \return CV address
template<std::random_access_iterator RandomIt>
requires(sizeof(std::iter_value_t<RandomIt>) == 1uz)
constexpr uint16_t big_endian_data2cv_address(RandomIt first) {
  return static_cast<uint16_t>(big_endian_data2uint16(first) & 0x03FFu);
}

/// Big endian data to accessory address
///
/// \tparam RandomIt  std::random_access_iterator
/// \param  first     Beginning of the source range
/// \return Accessory address
template<std::random_access_iterator RandomIt>
requires(sizeof(std::iter_value_t<RandomIt>) == 1uz)
constexpr uint16_t big_endian_data2accessory_address(RandomIt first) {
  return static_cast<uint16_t>(big_endian_data2uint16(first) & 0x07FFu);
}

/// Stupid data to accessory address
///
/// \warning
/// This encoding is used by the LAN_X_CV_POM_ACCESSORY_* commands. I don't know
/// WHAT THE FUCK they where thinking.
///
/// \tparam RandomIt  std::random_access_iterator
/// \param  first     Beginning of the source range
/// \return Accessory address
template<std::random_access_iterator RandomIt>
requires(sizeof(std::iter_value_t<RandomIt>) == 1uz)
constexpr uint16_t stupid_data2accessory_address(RandomIt first) {
  return static_cast<uint16_t>(
    (static_cast<uint32_t>(first[0uz]) << 6u |
     (static_cast<uint32_t>(first[1uz]) & 0xF0u) >> 2u |
     (static_cast<uint32_t>(first[1uz]) & 0x03u)) &
    0x07FFu);
}

/// uint16_t to data
///
/// \tparam OutputIt  std::output_iterator
/// \param  word      Word to convert
/// \param  out       Beginning of the destination range
/// \return Output iterator one past the last element copied
template<std::output_iterator<uint8_t> OutputIt>
constexpr auto uint16_2little_endian_data(uint16_t word, OutputIt out) {
  *out++ = static_cast<uint8_t>(word >> 0u);
  *out++ = static_cast<uint8_t>(word >> 8u);
  return out;
}

/// uint32_t to data
///
/// \tparam OutputIt  std::output_iterator
/// \param  word      Word to convert
/// \param  out       Beginning of the destination range
/// \return Output iterator one past the last element copied
template<std::output_iterator<uint8_t> OutputIt>
constexpr auto uint32_2little_endian_data(uint32_t word, OutputIt out) {
  *out++ = static_cast<uint8_t>(word >> 0u);
  *out++ = static_cast<uint8_t>(word >> 8u);
  *out++ = static_cast<uint8_t>(word >> 16u);
  *out++ = static_cast<uint8_t>(word >> 24u);
  return out;
}

/// Decode port 34472 datasets
///
/// \param dataset  Dataset to decode
constexpr void decode(std::span<uint8_t> dataset) {
  auto const count{ssize(dataset)};
  if (count < 8) return;
  uint32_t const token{little_endian_data2uint16(begin(dataset) + 6uz)};
  uint32_t const seed{((token << 16u) | token) ^ 0xC57A731Bu};
  uint32_t previous{seed};
  for (auto offset{8}; count - offset >= 4; offset += 4) {
    uint32_t const cipher{little_endian_data2uint32(begin(dataset) + offset)};
    uint32_t const value{cipher ^ previous};
    uint32_t const decoded{((value << 13u) | (value >> 19u)) ^ seed};
    uint32_2little_endian_data(decoded, begin(dataset) + offset);
    previous = cipher;
  }
}

/// Encode port 34472 replies
///
/// \param dataset  Dataset to encode
constexpr void encode(std::span<uint8_t> dataset) {
  auto const count{ssize(dataset)};
  if (count < 8) return;
  uint32_t const token{little_endian_data2uint16(begin(dataset) + 6uz)};
  uint32_t const seed{((token << 16u) | token) ^ 0xC57A731Bu};
  uint32_t previous{seed};
  for (auto offset{8}; count - offset >= 4; offset += 4) {
    uint32_t const value{little_endian_data2uint32(begin(dataset) + offset) ^
                         seed};
    uint32_t const cipher{((value >> 13u) | (value << 19u)) ^ previous};
    uint32_2little_endian_data(cipher, begin(dataset) + offset);
    previous = cipher;
  }
}

} // namespace z21
