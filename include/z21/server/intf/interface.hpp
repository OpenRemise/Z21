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

#include <concepts>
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
concept Interface = std::derived_from<T, intf::Bootloader> ||  //
                    std::derived_from<T, intf::System> ||      // Required
                    std::derived_from<T, intf::Settings> ||    //
                    std::derived_from<T, intf::Driving> ||     //
                    std::derived_from<T, intf::Switching> ||   //
                    std::derived_from<T, intf::Programming> || //
                    std::derived_from<T, intf::RBus> ||        //
                    std::derived_from<T, intf::RailCom> ||     //
                    std::derived_from<T, intf::LocoNet> ||     //
                    std::derived_from<T, intf::Can> ||         //
                    std::derived_from<T, intf::ZLink> ||       //
                    std::derived_from<T, intf::FastClock> ||   //
                    std::derived_from<T, intf::Logging>;       //

} // namespace z21::server::intf
