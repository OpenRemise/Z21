#pragma once

#include <fcntl.h>
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <functional>
#include <optional>
#include <z21/z21.hpp>

int open_socket(uint16_t port);
fd_set select_sockets(std::span<int const> sock_fds,
                      std::optional<timeval> timeout = std::nullopt);

// Open array of sockets
template<typename Ports = decltype(z21::ports)>
auto open_sockets(Ports const& ports = z21::ports) {
  return std::invoke(
    [&]<size_t... Is>(std::index_sequence<Is...>) {
      return std::array{open_socket(ports[Is])...};
    },
    std::make_index_sequence<std::tuple_size_v<Ports>>{});
}
