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

/// Interface concept
///
/// \file   z21/server/intf/interface.hpp
/// \author Vincent Hamp
/// \date   17/04/2024

#pragma once

#include <ztl/type_traits.hpp>
#include "bootloader.hpp"
#include "can.hpp"
#include "dcc.hpp"
#include "driving.hpp"
#include "fast_clock.hpp"
#include "loconet.hpp"
#include "logging.hpp"
#include "programming.hpp"
#include "railcom.hpp"
#include "rbus.hpp"
#include "settings.hpp"
#include "switching.hpp"
#include "system.hpp"
#include "zlink.hpp"

namespace z21::server::intf {

/// \todo document
template<typename T>
concept Interface = ztl::contains_type_v<T,
                                         std::tuple<intf::Bootloader,
                                                    intf::Can,
                                                    intf::Dcc,
                                                    intf::Driving,
                                                    intf::FastClock,
                                                    intf::LocoNet,
                                                    intf::Logging,
                                                    intf::Programming,
                                                    intf::RailCom,
                                                    intf::RBus,
                                                    intf::Settings,
                                                    intf::Switching,
                                                    intf::System, // Required
                                                    intf::ZLink>>;

} // namespace z21::server::intf
