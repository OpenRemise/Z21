#include "base_test.hpp"
#include "utility.hpp"

BaseTest::BaseTest() {}

BaseTest::~BaseTest() {}

void BaseTest::Receive(std::span<uint8_t const> payload) {
  Receive(_sock_fd, _ip, payload);
}

void BaseTest::Receive(uint16_t port, std::span<uint8_t const> payload) {
  Receive(_sock_fd, port, _ip, payload);
}

void BaseTest::Receive(std::string ip, std::span<uint8_t const> payload) {
  Receive(_sock_fd, _port, ip, payload);
}

void BaseTest::Receive(int sock_fd,
                       std::string ip,
                       std::span<uint8_t const> payload) {
  Receive(sock_fd, _port, ip, payload);
}

void BaseTest::Receive(int sock_fd,
                       uint16_t port,
                       std::string ip,
                       std::span<uint8_t const> payload) {
  _mock.receive(fd_ip2socket(sock_fd, port, ip), payload);
}

void BaseTest::Execute() { _mock.execute(); }
