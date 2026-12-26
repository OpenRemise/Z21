#include "utility.hpp"

std::array<uint8_t, 4uz> ipv4_bytes(QHostAddress const& address) {
  auto const parts{address.toString().split('.')};
  if (std::size(parts) != 4) return {};

  std::array<uint8_t, 4uz> bytes{};
  for (auto i{0uz}; i < size(bytes); ++i) {
    bool ok{};
    auto const value{parts.at(static_cast<qsizetype>(i)).toUInt(&ok)};
    if (!ok || value > 255u) return {};
    bytes[i] = static_cast<uint8_t>(value);
  }
  return bytes;
}

std::pair<QNetworkInterface, QNetworkAddressEntry> active_network_entry() {
  for (auto const& network_interface : QNetworkInterface::allInterfaces())
    if (network_interface.isValid() &&
        (network_interface.flags() & QNetworkInterface::IsUp) &&
        (network_interface.flags() & QNetworkInterface::IsRunning))
      for (auto const& entry : network_interface.addressEntries()) {
        auto const& address{entry.ip()};
        if (address.protocol() == QAbstractSocket::IPv4Protocol &&
            !address.isLoopback())
          return {network_interface, entry};
      }

  return {};
}
