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

  int const sock{socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)};

#if defined(_WIN32)
  if (sock == INVALID_SOCKET) {
    fprintf(stderr, "socket failed: %d\n", WSAGetLastError());
    return -1;
  }
#else
  if (sock < 0) {
    fprintf(stderr, "socket failed: %s\n", strerror(errno));
    return -1;
  }
#endif

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons(port);

  if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr))) {
#if defined(_WIN32)
    fprintf(stderr, "bind failed: %d\n", WSAGetLastError());
    closesocket(sock);
#else
    fprintf(stderr, "bind failed: %s\n", strerror(errno));
    close(sock);
#endif
    return -1;
  }

  return sock;
}
