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

// Open array of sockets
template<typename Ports = decltype(z21::ports)>
auto open_sockets(Ports const& ports = z21::ports) {
  return std::invoke(
    [&]<size_t... Is>(std::index_sequence<Is...>) {
      return std::array{open_socket(ports[Is])...};
    },
    std::make_index_sequence<std::tuple_size_v<Ports>>{});
}

// Select sockets
fd_set select_sockets(auto const& socks,
                      std::optional<timeval> timeout = std::nullopt) {
  fd_set readfds;
  FD_ZERO(&readfds);
  for (auto sock : socks) FD_SET(sock, &readfds);
  auto const nfds{*std::ranges::max_element(socks) + 1};
  if (select(nfds,
             &readfds,
             nullptr,
             nullptr,
             timeout ? std::addressof(timeout.value()) : nullptr) < 0) {
#if defined(_WIN32)
    fprintf(stderr, "select failed: %d\n", WSAGetLastError());
#else
    fprintf(stderr, "select failed: %s\n", strerror(errno));
#endif
    FD_ZERO(&readfds);
  }
  return readfds;
}
