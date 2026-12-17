#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <thread>
#include "server.hpp"
#include "utility.hpp"

namespace {

void server_task(decltype(open_sockets()) const& socks) {
  // IPv4 Internet domain socket address
  sockaddr_in dest_addr_ip4;
  socklen_t socklen{sizeof(dest_addr_ip4)};

  // Receive buffer
  std::array<uint8_t, Z21_MAX_PAYLOAD_SIZE> rx;

  // Receive UDP datasets using recvfrom and execute them in an endless loop
  for (Server server;;) {
    for (auto const readfds{select_sockets(socks)}; auto sock : socks) {
      if (!FD_ISSET(sock, &readfds)) continue;

      if (auto const len{recvfrom(sock,
                                  reinterpret_cast<char*>(data(rx)),
                                  sizeof(rx) - 1,
                                  0,
                                  reinterpret_cast<sockaddr*>(&dest_addr_ip4),
                                  &socklen)};
          len < 0) {
        fprintf(stderr, "recvfrom failed %s\n", strerror(errno));
        std::exit(EXIT_FAILURE);
      } else if (len > 0) {
        server.receive(
          {sock, reinterpret_cast<sockaddr*>(&dest_addr_ip4), socklen},
          {data(rx), static_cast<size_t>(len)});
        server.execute();
      }
    }
  }
}

} // namespace

// ESP32 entry point
extern "C" void app_main() {
  if (auto const socks{open_sockets()};
      std::ranges::none_of(socks, [](auto sock) { return sock == -1; })) {
    printf("sockets bound on ports %d, %d, %d\n",
           z21::ports[0uz],
           z21::ports[1uz],
           z21::ports[2uz]);
    std::thread server_thread{server_task, socks};
    server_thread.join();
  } else {
    fprintf(stderr, "open_sockets failed %s\n", strerror(errno));
    std::exit(EXIT_FAILURE);
  }
}

// Entry point for all other platforms
#if !defined(ESP_PLATFORM)
int main() { app_main(); }
#endif
