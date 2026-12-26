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

/// Hardware info
///
/// \file   z21/hw_info.hpp
/// \author Vincent Hamp
/// \date   21/12/2026

#pragma once

#include "fw_version.hpp"
#include "hw_type.hpp"

namespace z21 {

struct HwInfo {
  HwType hw_type{};
  FwVersion fw_version{};
};

} // namespace z21
