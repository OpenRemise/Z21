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

#include <cstdint>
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

  uint16_t port() const {
    switch (addr.ss_family) {
      case AF_INET:
        return ntohs(reinterpret_cast<sockaddr_in const*>(&addr)->sin_port);
      case AF_INET6:
        return ntohs(reinterpret_cast<sockaddr_in6 const*>(&addr)->sin6_port);
      default: return 0;
    }
  }

  uint16_t localPort() const {
    sockaddr_storage local_addr{};
    socklen_t local_len{sizeof(local_addr)};
    if (getsockname(fd, reinterpret_cast<sockaddr*>(&local_addr), &local_len) !=
        0)
      return 0;
    else switch (addr.ss_family) {
        case AF_INET:
          return ntohs(
            reinterpret_cast<sockaddr_in const*>(&local_addr)->sin_port);
        case AF_INET6:
          return ntohs(
            reinterpret_cast<sockaddr_in6 const*>(&local_addr)->sin6_port);
        default: return 0;
      }
  }

  int fd{};
  sockaddr_storage addr{};
  socklen_t len{};
};

} // namespace z21
