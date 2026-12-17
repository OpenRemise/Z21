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

/// Socket
///
/// \file   z21/socket.hpp
/// \author Vincent Hamp
/// \date   12/11/2023

#pragma once

#include <cstring>
#include "platform.hpp"

namespace z21 {

/// \todo document
struct Socket {
  constexpr Socket() = default;
  constexpr Socket(int sock_fd, sockaddr* sock_addr, socklen_t sock_len)
    : fd{sock_fd}, len{sock_len} {
    memcpy(&addr, sock_addr, static_cast<size_t>(sock_len));
  }

  constexpr operator bool() const { return *this != Socket{}; }

  friend constexpr bool operator==(Socket const& lhs, Socket const& rhs) {
    return !memcmp(&lhs, &rhs, sizeof(Socket));
  }

  friend constexpr bool operator<(Socket const& lhs, Socket const& rhs) {
    return lhs.fd != rhs.fd ? lhs.fd < rhs.fd
                            : memcmp(&lhs, &rhs, sizeof(sockaddr_storage)) < 0;
  }

  int fd{};
  sockaddr_storage addr{};
  socklen_t len{};
};

} // namespace z21
