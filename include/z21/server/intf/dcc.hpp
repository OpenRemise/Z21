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

/// DCC interface (combination of Driving, Switching, Programming and RailCom)
///
/// \file   z21/server/intf/dcc.hpp
/// \author Vincent Hamp
/// \date   04/11/2023

#pragma once

#include "driving.hpp"
#include "programming.hpp"
#include "railcom.hpp"
#include "switching.hpp"

namespace z21::server::intf {

/// \todo document
struct Dcc : Driving, Switching, Programming, RailCom {};

} // namespace z21::server::intf
