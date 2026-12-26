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

/// X-Bus version
///
/// \file   z21/x_version.hpp
/// \author Vincent Hamp
/// \date   21/12/2026

#pragma once

#include <cstdint>

namespace z21 {

/// X-Bus protocol version (0x30 = V3.0, 0x36 = V3.6, 0x40 = V4.0, ... )
enum struct XVersion : uint8_t {
  _00 = 0x0'0u,
  _01 = 0x0'1u,
  _02 = 0x0'2u,
  _03 = 0x0'3u,
  _04 = 0x0'4u,
  _05 = 0x0'5u,
  _06 = 0x0'6u,
  _07 = 0x0'7u,
  _08 = 0x0'8u,
  _09 = 0x0'9u,
  _10 = 0x1'0u,
  _11 = 0x1'1u,
  _12 = 0x1'2u,
  _13 = 0x1'3u,
  _14 = 0x1'4u,
  _15 = 0x1'5u,
  _16 = 0x1'6u,
  _17 = 0x1'7u,
  _18 = 0x1'8u,
  _19 = 0x1'9u,
  _20 = 0x2'0u,
  _21 = 0x2'1u,
  _22 = 0x2'2u,
  _23 = 0x2'3u,
  _24 = 0x2'4u,
  _25 = 0x2'5u,
  _26 = 0x2'6u,
  _27 = 0x2'7u,
  _28 = 0x2'8u,
  _29 = 0x2'9u,
  _30 = 0x3'0u,
  _31 = 0x3'1u,
  _32 = 0x3'2u,
  _33 = 0x3'3u,
  _34 = 0x3'4u,
  _35 = 0x3'5u,
  _36 = 0x3'6u,
  _37 = 0x3'7u,
  _38 = 0x3'8u,
  _39 = 0x3'9u,
  _40 = 0x4'0u,
  _41 = 0x4'1u,
  _42 = 0x4'2u,
  _43 = 0x4'3u,
  _44 = 0x4'4u,
  _45 = 0x4'5u,
  _46 = 0x4'6u,
  _47 = 0x4'7u,
  _48 = 0x4'8u,
  _49 = 0x4'9u,
  _50 = 0x5'0u,
  _51 = 0x5'1u,
  _52 = 0x5'2u,
  _53 = 0x5'3u,
  _54 = 0x5'4u,
  _55 = 0x5'5u,
  _56 = 0x5'6u,
  _57 = 0x5'7u,
  _58 = 0x5'8u,
  _59 = 0x5'9u,
  _60 = 0x6'0u,
  _61 = 0x6'1u,
  _62 = 0x6'2u,
  _63 = 0x6'3u,
  _64 = 0x6'4u,
  _65 = 0x6'5u,
  _66 = 0x6'6u,
  _67 = 0x6'7u,
  _68 = 0x6'8u,
  _69 = 0x6'9u,
  _70 = 0x7'0u,
  _71 = 0x7'1u,
  _72 = 0x7'2u,
  _73 = 0x7'3u,
  _74 = 0x7'4u,
  _75 = 0x7'5u,
  _76 = 0x7'6u,
  _77 = 0x7'7u,
  _78 = 0x7'8u,
  _79 = 0x7'9u,
  _80 = 0x8'0u,
  _81 = 0x8'1u,
  _82 = 0x8'2u,
  _83 = 0x8'3u,
  _84 = 0x8'4u,
  _85 = 0x8'5u,
  _86 = 0x8'6u,
  _87 = 0x8'7u,
  _88 = 0x8'8u,
  _89 = 0x8'9u,
  _90 = 0x9'0u,
  _91 = 0x9'1u,
  _92 = 0x9'2u,
  _93 = 0x9'3u,
  _94 = 0x9'4u,
  _95 = 0x9'5u,
  _96 = 0x9'6u,
  _97 = 0x9'7u,
  _98 = 0x9'8u,
  _99 = 0x9'9u,
};

} // namespace z21
