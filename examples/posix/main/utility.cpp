#include "utility.hpp"
#include <fcntl.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <z21/z21.hpp>

int open_socket(uint16_t port) {
#if defined(_WIN32)
  // Apparently there is some WSA stuff one needs to do prior to anything:
  // https://stackoverflow.com/a/4642169/5840652
  static bool const winsock_initialized{std::invoke([] {
    WSADATA data{};
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
  })};

  if (!winsock_initialized) {
    fprintf(stderr, "WSAStartup failed: %d\n", WSAGetLastError());
    return -1;
  }
#endif

  int const sock_fd{socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)};

#if defined(_WIN32)
  if (sock_fd == INVALID_SOCKET) {
    fprintf(stderr, "socket failed: %d\n", WSAGetLastError());
    return -1;
  }
#else
  if (sock_fd < 0) {
    fprintf(stderr, "socket failed: %s\n", strerror(errno));
    return -1;
  }
#endif

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons(port);

  if (bind(sock_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr))) {
#if defined(_WIN32)
    fprintf(stderr, "bind failed: %d\n", WSAGetLastError());
    closesocket(sock_fd);
#else
    fprintf(stderr, "bind failed: %s\n", strerror(errno));
    close(sock_fd);
#endif
    return -1;
  }

  return sock_fd;
}

fd_set select_sockets(std::span<int const> sock_fds,
                      std::optional<timeval> timeout) {
  fd_set readfds{};
  for (auto sock_fd : sock_fds) FD_SET(sock_fd, &readfds);
  if (auto const nfds{*std::ranges::max_element(sock_fds) + 1};
      select(nfds,
             &readfds,
             nullptr,
             nullptr,
             timeout ? std::addressof(timeout.value()) : nullptr) < 0) {
#if defined(_WIN32)
    fprintf(stderr, "select failed: %d\n", WSAGetLastError());
#else
    fprintf(stderr, "select failed: %s\n", strerror(errno));
#endif
    readfds = {};
  }
  return readfds;
}
