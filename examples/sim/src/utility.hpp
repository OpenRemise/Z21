#pragma once

#include <array>
#include <cstdint>
#include <utility>
#include <QHostAddress>
#include <QNetworkInterface>
#include <z21/z21.hpp>
#include "../../posix/main/utility.hpp"

std::array<uint8_t, 4uz> ipv4_bytes(QHostAddress const& address);
std::pair<QNetworkInterface, QNetworkAddressEntry> active_network_entry();
