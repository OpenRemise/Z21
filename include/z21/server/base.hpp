// Copyright (C) 2026 Vincent Hamp
// Copyright (C) 2026 Eric Städler
// Copyright (C) 2026 Sofie Brink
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

/// Server base
///
/// \file   z21/server/base.hpp
/// \author Vincent Hamp
/// \date   04/11/2023

#pragma once

#include <algorithm>
#include <bit>
#include <map>
#include <span>
#include <ztl/string.hpp>
#include "../broadcast_flags.hpp"
#include "../datasets.hpp"
#include "../db0.hpp"
#include "../exor.hpp"
#include "../header.hpp"
#include "../hw_type.hpp"
#include "../ports.hpp"
#include "../railcom_data.hpp"
#include "../socket.hpp"
#include "../system_state.hpp"
#include "../utility.hpp"
#include "../x_header.hpp"
#include "intf/interface.hpp"

namespace z21::server {

template<intf::Interface... Ts>
requires ztl::contains_type_v<intf::System, std::tuple<Ts...>>
class Base : public Ts... {
  struct Client {
    Datasets datasets{};
    BroadcastFlags bc_flags{BroadcastFlags::Default};
    ztl::inplace_deque<uint16_t, Z21_SERVER_MAX_LOCO_ADDRESSES_PER_CLIENT>
      sub_loco_addrs{};
  };

  using Clients = std::map<Socket, Client>;

public:
  /// Ctor
  explicit constexpr Base(SystemState initial_sys_state = {})
    : intf::System{initial_sys_state} {}

  /// Dtor
  virtual constexpr ~Base() = default;

  /// \todo document
  void receive(Socket const& sock, std::span<uint8_t const> payload) {
    auto& datasets{_clients[sock].datasets};

    auto first{cbegin(payload)};
    auto const last{cend(payload)};
    while (last - first >= 4 && !full(datasets)) {
      auto const len{little_endian_data2uint16(first) & 0x7FFFu};

      // Payload might be zero padded
      // (e.g. entering the "steering" mode of the app does trigger padding)
      if (len < 4u || len > Z21_MAX_DATASET_SIZE ||
          len > static_cast<size_t>(last - first))
        return logf('C', sock, "Length out of range");

      datasets.push_back({first, first + len});
      first += len;
    }
  }

  /// \todo document
  void execute() {
    auto const sys_state{intf::System::_sys_state};
    for (auto it{begin(_clients)}; it != end(_clients);)
      if (auto const port{it->first.port()};
          port == scan_port || port == main_port)
        it = executeLan(it);
      else if (port == bl_port) it = executeBootloader(it);
      else {
        it->second.datasets.clear();
        ++it;
      }
    if (sys_state != this->systemState()) broadcastSystemStateData();
  }

  /// \todo document
  Clients const& clients() { return _clients; }

  /// \todo document
  void broadcastTurnoutInfo(uint16_t accy_addr) // final
    requires(std::derived_from<Base, intf::Driving>)
  {
    lanXTurnoutInfo(accy_addr);
  }

  /// \todo document
  void broadcastExtAccessoryInfo(uint16_t accy_addr) // final
    requires(std::derived_from<Base, intf::Driving>)
  {
    lanXExtAccessoryInfo(accy_addr);
  }

  /// Implicitly sets the following CentralState flags
  /// - TrackVoltageOff
  void broadcastTrackPowerOff() final { lanXBcTrackPowerOff(); }

  /// Implicitly clears the following CentralState flags
  /// - EmergencyStop
  /// - TrackVoltageOff
  /// - ShortCircuit
  /// - ProgrammingModeActive
  void broadcastTrackPowerOn() final { lanXBcTrackPowerOn(); }

  /// Implicitly sets the following CentralState flags
  /// - ProgrammingModeActive
  void broadcastProgrammingMode() final { lanXBcProgrammingMode(); }

  /// Implicitly sets the following CentralState flags
  /// - ShortCircuit
  void broadcastTrackShortCircuit() final { lanXBcTrackShortCircuit(); }

  /// Implicitly sets the following CentralState flags
  /// - EmergencyStop
  void broadcastStopped() final { lanXBcStopped(); }

  /// \todo document
  void broadcastLocoInfo(uint16_t loco_addr)
    requires(std::derived_from<Base, intf::Driving>)
  {
    lanXLocoInfo(loco_addr);
  }

  /// \todo document
  ///
  /// \warning
  /// ᴡʟᴀɴMAUS devices require a 100ms pause between each entry.
  void broadcastLocoEntry(uint16_t loco_addr) // final
    requires(std::derived_from<Base, intf::Driving>)
  {
    lanXLocoEntry(loco_addr);
  }

  /// \todo document
  void broadcastSystemStateData() final { lanSystemStateDataChanged(); }

  /// \todo document
  void broadcastRailComData(uint16_t loco_addr) // final
    requires(std::derived_from<Base, intf::RailCom>)
  {
    lanRailComDataChanged(loco_addr);
  }

  /// \todo document
  void cvNackShortCircuit() // final
    requires(std::derived_from<Base, intf::Programming>)
  {
    if (empty(_cv_request_deque)) return;
    lanXCvNackSc(*_cv_request_deque.front());
    _cv_request_deque.pop_front();
  }

  /// \todo document
  void cvNack() // final
    requires(std::derived_from<Base, intf::Programming>)
  {
    if (empty(_cv_request_deque)) return;
    lanXCvNack(*_cv_request_deque.front());
    _cv_request_deque.pop_front();
  }

  /// \todo document
  void cvAck(uint16_t cv_addr, uint8_t byte) // final
    requires(std::derived_from<Base, intf::Programming>)
  {
    if (empty(_cv_request_deque)) return;
    lanXCvResult(*_cv_request_deque.front(), cv_addr, byte);
    _cv_request_deque.pop_front();
  }

private:
  /// Mandatory
  virtual void transmit(Socket const& sock,
                        std::span<uint8_t const> payload) = 0;

  /// \todo document
  void lanGetSerialNumber(Socket const& sock) {
    replyToLanGetSerialNumber(sock);
  }

  /// \todo document
  void lanGetCommonSettings(Socket const& sock)
    requires(std::derived_from<Base, intf::Settings>)
  {
    replyToLanGetCommonSettings(sock);
  }

  /// \todo document
  void lanSetCommonSettings(Socket const&,
                            CommonSettings const& common_settings)
    requires(std::derived_from<Base, intf::Settings>)
  {
    this->commonSettings(common_settings);
  }

  /// \todo document
  void lanGetMmDccSettings(Socket const& sock)
    requires(std::derived_from<Base, intf::Settings>)
  {
    replyToLanGetMmDccSettings(sock);
  }

  /// \todo document
  void lanSetMmDccSettings(Socket const&, MmDccSettings const& mm_dcc_settings)
    requires(std::derived_from<Base, intf::Settings>)
  {
    this->mmDccSettings(mm_dcc_settings);
  }

  /// \todo document
  void lanGetCode(Socket const& sock) { replyToLanGetCode(sock); }

  /// \todo document
  void lanGetHwInfo(Socket const& sock) { replyToLanGetHwInfo(sock); }

  /// \todo document
  ///
  /// \param  sock  Socket (copy!)
  Clients::iterator lanLogoff(Socket sock, Clients::iterator it) {
    it = _clients.erase(it);
    this->logoff(sock);
    return it;
  }

  /// \todo document
  void lanXGetVersion(Socket const& sock) { replyToLanXGetVersion(sock); }

  /// \todo document
  void lanXGetStatus(Socket const& sock) { lanXStatusChanged(sock); }

  /// \todo document
  void lanXSetTrackPowerOff(Socket const& sock) {
    if (this->trackPower(false)) lanXBcTrackPowerOff(sock);
  }

  /// \todo document
  void lanXSetTrackPowerOn(Socket const& sock) {
    if (this->trackPower(true)) lanXBcTrackPowerOn(sock);
  }

  /// \todo document
  void lanXDccReadRegister(Socket const&)
    requires(std::derived_from<Base, intf::Programming>)
  {
    /// \todo
  }

  /// \todo document
  void lanXCvRead(Socket const& sock, uint16_t cv_addr)
    requires(std::derived_from<Base, intf::Programming>)
  {
    if (full(_cv_request_deque)) return;
    else if (_cv_request_deque.push_back(&sock); this->cvRead(cv_addr))
      lanXBcProgrammingMode();
    else _cv_request_deque.pop_back();
  }

  /// \todo document
  void lanXDccWriteRegister(Socket const&)
    requires(std::derived_from<Base, intf::Programming>)
  {
    /// \todo
  }

  /// \todo document
  void lanXCvWrite(Socket const& sock, uint16_t cv_addr, uint8_t byte)
    requires(std::derived_from<Base, intf::Programming>)
  {
    if (full(_cv_request_deque)) return;
    else if (_cv_request_deque.push_back(&sock); this->cvWrite(cv_addr, byte))
      lanXBcProgrammingMode();
    else _cv_request_deque.pop_back();
  }

  /// \todo document
  void lanXMmWriteByte(Socket const&)
    requires(std::derived_from<Base, intf::Programming>)
  {
    /// \todo
  }

  /// \todo document
  void lanXGetTurnoutInfo(Socket const& sock, uint16_t accy_addr)
    requires(std::derived_from<Base, intf::Switching>)
  {
    lanXTurnoutInfo(accy_addr, sock);
  }

  /// \todo document
  void lanXGetExtAccessoryInfo(Socket const& sock, uint16_t accy_addr)
    requires(std::derived_from<Base, intf::Switching>)
  {
    lanXExtAccessoryInfo(accy_addr, sock);
  }

  /// \todo document
  void lanXSetTurnout(Socket const&, uint16_t accy_addr, bool p, bool a, bool q)
    requires(std::derived_from<Base, intf::Switching>)
  {
    this->turnout(accy_addr, p, a, q);
  }

  /// \todo document
  void lanXSetExtAccessory(Socket const&, uint16_t accy_addr, uint8_t dddddddd)
    requires(std::derived_from<Base, intf::Switching>)
  {
    this->accessory(accy_addr, dddddddd);
  }

  /// \todo document
  void lanXSetStop(Socket const& sock) {
    if (this->stop()) lanXBcStopped(sock);
  }

  /// \todo document
  void lanXSetLocoEStop(Socket const&, uint16_t loco_addr)
    requires(std::derived_from<Base, intf::Driving>)
  {
    this->locoEStop(loco_addr);
  }

  /// \todo document
  void lanXPurgeLoco(Socket const&, uint16_t loco_addr)
    requires(std::derived_from<Base, intf::Driving>)
  {
    this->locoPurge(loco_addr);
  }

  /// \todo document
  void lanXGetLocoInfo(Socket const& sock, uint16_t loco_addr)
    requires(std::derived_from<Base, intf::Driving>)
  {
    // Subscribe if broadcast flag is set and not already done so
    if (auto& loco_addrs{_clients[sock].sub_loco_addrs};
        std::to_underlying(_clients[sock].bc_flags &
                           BroadcastFlags::DrivingSwitching) &&
        !std::ranges::contains(loco_addrs, loco_addr)) {
      if (full(loco_addrs)) loco_addrs.pop_front(); // FIFO full, replace first
      loco_addrs.push_back(loco_addr);
    }

    lanXLocoInfo(loco_addr, sock);
  }

  /// \todo document
  void lanXSetLocoDrive(Socket const&,
                        uint16_t loco_addr,
                        LocoInfo::SpeedSteps speed_steps,
                        uint8_t rvvvvvvv)
    requires(std::derived_from<Base, intf::Driving>)
  {
    this->locoDrive(loco_addr, speed_steps, rvvvvvvv);
  }

  /// \todo document
  void lanXSetLocoFunction(Socket const&,
                           uint16_t loco_addr,
                           uint8_t state,
                           uint8_t index)
    requires(std::derived_from<Base, intf::Driving>)
  {
    assert(state < 0b11u);
    switch (state) {
      // Off
      case 0b00u: [[fallthrough]];
      // On
      case 0b01u:
        return this->locoFunction(
          loco_addr, 1u << index, static_cast<uint32_t>(state << index));
      // Toggle
      case 0b10u: {
        auto const loco_info{this->locoInfo(loco_addr)};
        return this->locoFunction(
          loco_addr,
          1u << index,
          static_cast<uint32_t>(
            !(static_cast<bool>(loco_info.f31_0 & (1u << index))) << index));
        break;
      }
    }
  }

  /// \todo document
  void lanXSetLocoFunctionGroup(Socket const&,
                                uint16_t loco_addr,
                                uint8_t group,
                                uint8_t state)
    requires(std::derived_from<Base, intf::Driving>)
  {
    switch (static_cast<DB0>(group)) {
      case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_1:
        return this->locoFunction(
          loco_addr, 0b1'1111u, (state & 0b0'1111u) << 1u | state >> 4u);
      case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_2:
        return this->locoFunction(
          loco_addr, 0b1111u << 5u, static_cast<uint32_t>(state << 5u));
      case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_3:
        return this->locoFunction(
          loco_addr, 0b1111u << 9u, static_cast<uint32_t>(state << 9u));
      case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_4:
        return this->locoFunction(
          loco_addr, 0b1111'1111u << 13u, static_cast<uint32_t>(state << 13u));
      case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_5:
        return this->locoFunction(
          loco_addr, 0b1111'1111u << 21u, static_cast<uint32_t>(state << 21u));
      case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_6:
        return this->locoFunction(
          loco_addr, 0b0111u << 29u, static_cast<uint32_t>(state << 29u));
      case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_7: break;
      case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_8: break;
      case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_9: break;
      case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_10: break;
      default: break;
    }
  }

  /// \todo document
  void lanXSetLocoBinaryState(Socket const&)
    requires(std::derived_from<Base, intf::Driving>)
  {
    /// \todo
  }

  /// \todo document
  void lanXCvPomWriteByte(Socket const&,
                          uint16_t loco_addr,
                          uint16_t cv_addr,
                          uint8_t byte)
    requires(std::derived_from<Base, intf::Programming>)
  {
    this->cvPomWrite(loco_addr, cv_addr, byte);
  }

  /// \todo document
  void lanXCvPomWriteBit(Socket const&)
    requires(std::derived_from<Base, intf::Programming>)
  {
    assert(false); // Only implement this if really necessary
  }

  /// \todo document
  void
  lanXCvPomReadByte(Socket const& sock, uint16_t loco_addr, uint16_t cv_addr)
    requires(std::derived_from<Base, intf::Programming>)
  {
    if (full(_cv_request_deque)) return;
    _cv_request_deque.push_back(&sock);
    this->cvPomRead(loco_addr, cv_addr);
  }

  /// \todo document
  void lanXCvPomAccessoryWriteByte(
    Socket const&, uint16_t accy_addr, uint16_t cv_addr, uint8_t byte, bool c)
    requires(std::derived_from<Base, intf::Programming>)
  {
    this->cvPomAccessoryWrite(accy_addr, cv_addr, byte, c);
  }

  /// \todo document
  void lanXCvPomAccessoryWriteBit(Socket const&)
    requires(std::derived_from<Base, intf::Programming>)
  {
    assert(false); // Only implement this if really necessary
  }

  /// \todo document
  void lanXCvPomAccessoryReadByte(Socket const& sock,
                                  uint16_t accy_addr,
                                  uint16_t cv_addr,
                                  bool c)
    requires(std::derived_from<Base, intf::Programming>)
  {
    if (full(_cv_request_deque)) return;
    _cv_request_deque.push_back(&sock);
    this->cvPomAccessoryRead(accy_addr, cv_addr, c);
  }

  /// \todo document
  void lanXSetLocoEntry(Socket const&, uint16_t loco_addr, LocoEntry loco_entry)
    requires(std::derived_from<Base, intf::Driving>)
  {
    this->locoEntry(loco_addr, std::move(loco_entry));
    lanXLocoEntry(loco_addr);
  }

  /// \todo document
  /// https://www.z21.eu/en/products/z21-maintenance-tool
  void lanXGetFirmwareVersion(Socket const& sock) {
    replyToLanXGetFirmwareVersion(sock);
  }

  /// \todo document
  void lanSetBroadcastFlags(Socket const& sock, BroadcastFlags flags) {
    // print_broadcast_flags(flags);
    _clients[sock].bc_flags = flags;
  }

  /// \todo document
  void lanGetBroadcastFlags(Socket const& sock) {
    replyToLanGetBroadcastFlags(sock);
  }

  /// \todo document
  void lanGetLocoMode(Socket const& sock, uint16_t loco_addr)
    requires(std::derived_from<Base, intf::Driving>)
  {
    replyToLanGetLocoMode(sock, loco_addr);
  }

  /// \todo document
  void lanSetLocoMode(Socket const&, uint16_t loco_addr, LocoInfo::Mode mode)
    requires(std::derived_from<Base, intf::Driving>)
  {
    this->locoMode(loco_addr, mode);
  }

  /// \todo document
  void lanGetTurnoutMode(Socket const& sock, uint16_t accy_addr)
    requires(std::derived_from<Base, intf::Switching>)
  {
    replyToLanGetTurnoutMode(sock, accy_addr);
  }

  /// \todo document
  void
  lanSetTurnoutMode(Socket const&, uint16_t accy_addr, TurnoutInfo::Mode mode)
    requires(std::derived_from<Base, intf::Switching>)
  {
    this->turnoutMode(accy_addr, mode);
  }

  /// \todo document
  void lanRmBusGetData(Socket const&)
    requires(std::derived_from<Base, intf::RBus>)
  {
    /// \todo
  }

  /// \todo document
  void lanRmBusProgramModule(Socket const&)
    requires(std::derived_from<Base, intf::RBus>)
  {
    /// \todo
  }

  /// \todo document
  void lanSystemStateGetData(Socket const& sock) {
    lanSystemStateDataChanged(sock);
  }

  /// \todo document
  void lanRailComGetData(Socket const& sock, uint16_t loco_addr)
    requires(std::derived_from<Base, intf::RailCom>)
  {
    lanRailComDataChanged(loco_addr, sock);
  }

  /// \todo document
  void lanLocoNetFromLan(Socket const&)
    requires(std::derived_from<Base, intf::LocoNet>)
  {
    /// \todo
  }

  /// \todo document
  void lanLocoNetDispatchAddr(Socket const&)
    requires(std::derived_from<Base, intf::LocoNet>)
  {
    /// \todo
  }

  /// \todo document
  void lanLocoNetDetector(Socket const&)
    requires(std::derived_from<Base, intf::LocoNet>)
  {
    /// \todo
  }

  /// \todo document
  void lanCanDetector(Socket const&)
    requires(std::derived_from<Base, intf::Can>)
  {
    /// \todo
  }

  /// \todo document
  void lanCanDeviceGetDescription(Socket const&)
    requires(std::derived_from<Base, intf::Can>)
  {
    /// \todo
  }

  /// \todo document
  void lanCanDeviceSetDescription(Socket const&)
    requires(std::derived_from<Base, intf::Can>)
  {
    /// \todo
  }

  /// \todo document
  void lanCanBoosterSetTrackPower(Socket const&)
    requires(std::derived_from<Base, intf::Can>)
  {
    /// \todo
  }

  /// \todo document
  void lanFastClockControl(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanFastClockSettingsGet(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanFastClockSettingsSet(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanBoosterSetPower(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanBoosterGetDescription(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanBoosterSetDescription(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanBoosterSystemStateGetData(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanDecoderGetDescription(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanDecoderSetDescription(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanDecoderSystemStateGetData(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanZLinkGetHwInfo(Socket const&)
    requires(std::derived_from<Base, intf::ZLink>)
  {
    /// \todo
  }

  /// <<< REPLIES START HERE >>>

  /// \todo document
  void replyToLanGetSerialNumber(Socket const& sock) {
    auto const sn{this->serialNumber()};
    std::array<uint8_t, 0x08uz> const reply{
      0x08u,                                                      // Length
      0x00u,                                                      //
      std::to_underlying(Header::Reply_to_LAN_GET_SERIAL_NUMBER), // Header
      0x00u,                                                      //
      static_cast<uint8_t>(sn >> 0u),   // Serial number
      static_cast<uint8_t>(sn >> 8u),   //
      static_cast<uint8_t>(sn >> 16u),  //
      static_cast<uint8_t>(sn >> 24u)}; //
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_LAN_GET_SERIAL_NUMBER", reply);
  }

  /// \todo document
  void replyToLanGetCommonSettings(Socket const& sock)
    requires(std::derived_from<Base, intf::Settings>)
  {
    auto const common_settings{this->commonSettings()};
    std::array<uint8_t, 0x0Euz> const reply{
      0x0Eu,                                                        // Length
      0x00u,                                                        //
      std::to_underlying(Header::Reply_to_LAN_GET_COMMON_SETTINGS), // Header
      0x00u,                                                        //
      common_settings.enable_railcom,                               //
      common_settings.enable_bit_modify_on_long_address,            //
      common_settings.key_stop_mode,                                //
      common_settings.programming_type,                             //
      common_settings.enable_loconet_current_source,                //
      common_settings.loconet_fast_clock_rate,                      //
      common_settings.loconet_mode,                                 //
      common_settings.ext_settings,                                 //
      common_settings.purging_time,                                 //
      common_settings.bus_flags};                                   //
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_LAN_GET_COMMON_SETTINGS", reply);
  }

  /// \todo document
  void replyToLanGetMmDccSettings(Socket const& sock)
    requires(std::derived_from<Base, intf::Settings>)
  {
    auto const mm_dcc_settings{this->mmDccSettings()};
    std::array<uint8_t, 0x14uz> const reply{
      0x14u,                                                           // Length
      0x00u,                                                           //
      std::to_underlying(Header::Reply_to_LAN_GET_MMDCC_SETTINGS),     // Header
      0x00u,                                                           //
      mm_dcc_settings.startup_reset_package_count,                     //
      mm_dcc_settings.continue_reset_packet_count,                     //
      mm_dcc_settings.program_package_count,                           //
      mm_dcc_settings.bit_verify_to_one,                               //
      mm_dcc_settings.short_circuit_b_bus,                             //
      mm_dcc_settings.short_circuit_main_track,                        //
      0x00u,                                                           //
      0x00u,                                                           //
      0x00u,                                                           //
      0x00u,                                                           //
      mm_dcc_settings.programming_ack_current,                         //
      mm_dcc_settings.flags,                                           //
      static_cast<uint8_t>(mm_dcc_settings.main_track_voltage >> 0u),  //
      static_cast<uint8_t>(mm_dcc_settings.main_track_voltage >> 8u),  //
      static_cast<uint8_t>(mm_dcc_settings.programming_voltage >> 0u), //
      static_cast<uint8_t>(mm_dcc_settings.programming_voltage >> 8u)}; //
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_LAN_GET_MMDCC_SETTINGS", reply);
  }

  /// \todo document
  void replyToLanGetCode(Socket const& sock) {
    static constexpr std::array<uint8_t, 0x05uz> reply{
      0x08u,                                             // Length
      0x00u,                                             //
      std::to_underlying(Header::Reply_to_LAN_GET_CODE), // Header
      0x00u,                                             //
      0x00u};                                            // Code
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_LAN_GET_CODE", reply);
  }

  /// \todo document
  void replyToLanGetHwInfo(Socket const& sock) {
    auto const hw_info{this->hwInfo()};
    auto const hw_type{std::to_underlying(hw_info.hw_type)};
    auto const fw_version{std::to_underlying(hw_info.fw_version)};
    std::array<uint8_t, 0x0Cuz> const reply{
      0x0Cu,                                               // Length
      0x00u,                                               //
      std::to_underlying(Header::Reply_to_LAN_GET_HWINFO), // Header
      0x00u,                                               //
      static_cast<uint8_t>(hw_type >> 0u),                 // HW type
      static_cast<uint8_t>(hw_type >> 8u),                 //
      static_cast<uint8_t>(hw_type >> 16u),                //
      static_cast<uint8_t>(hw_type >> 24u),                //
      static_cast<uint8_t>(fw_version >> 0u),              // FW version
      static_cast<uint8_t>(fw_version >> 8u),              //
      static_cast<uint8_t>(fw_version >> 16u),             //
      static_cast<uint8_t>(fw_version >> 24u)};            //
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_LAN_GET_HWINFO", reply);
  }

  /// document \todo
  ///
  /// This message is sent from the Z21 to the clients in response to the
  /// command LAN_X_GET_TURNOUT_INFO. However, it is also sent to an associated
  /// client unsolicitedly if
  /// - the function status has been changed by one of the (other) clients or a
  ///   handset controller
  /// - and the associated client has activated the corresponding broadcast
  void lanXTurnoutInfo(uint16_t accy_addr, Socket const& sock = {})
    requires(std::derived_from<Base, intf::Switching>)
  {
    auto const turnout_info{this->turnoutInfo(accy_addr)};

    std::array<uint8_t, 0x09uz> reply{
      0x09u,                                           // Length
      0x00u,                                           //
      std::to_underlying(Header::LAN_X_TURNOUT_INFO),  // Header
      0x00u,                                           //
      std::to_underlying(XHeader::LAN_X_TURNOUT_INFO), // X-Header
      static_cast<uint8_t>((accy_addr >> 8u) & 0x07u), // DB0
      static_cast<uint8_t>(accy_addr),                 // DB1
      static_cast<uint8_t>(turnout_info.position),     // DB2
      0x00u};                                          // XOR
    reply.back() = exor({cbegin(reply) + 4, cend(reply) - 1});

    //
    if (sock) {
      this->transmit(sock, reply);
      logf('S', sock, "LAN_X_TURNOUT_INFO", reply);
    }
    //
    else
      for (auto const& [s, c] : _clients)
        if (std::to_underlying(c.bc_flags & BroadcastFlags::DrivingSwitching)) {
          this->transmit(s, reply);
          logf('S', s, "LAN_X_TURNOUT_INFO", reply);
        }
  }

  /// \todo document
  ///
  /// This message is sent from the Z21 to the clients in response to command
  /// LAN_X_GET_EXT_ACCESSORY_INFO. However, it is also sent to an associated
  /// client unsolicitedly if
  /// - the accessory status has been changed by one of the (other) clients or a
  ///   handset controller
  /// - and the associated client has activated the corresponding broadcast
  void lanXExtAccessoryInfo(uint16_t accy_addr, Socket const& sock = {})
    requires(std::derived_from<Base, intf::Switching>)
  {
    auto const accessory_info{this->accessoryInfo(accy_addr)};

    std::array<uint8_t, 0x0Auz> reply{
      0x0Auz,                                                // Length
      0x00u,                                                 //
      std::to_underlying(Header::LAN_X_EXT_ACCESSORY_INFO),  // Header
      0x00u,                                                 //
      std::to_underlying(XHeader::LAN_X_EXT_ACCESSORY_INFO), // X-Header
      static_cast<uint8_t>((accy_addr >> 8u) & 0x07u),       // DB0
      static_cast<uint8_t>(accy_addr),                       // DB1
      static_cast<uint8_t>(accessory_info.dddddddd),         // DB2
      static_cast<uint8_t>(accessory_info.status),           // DB3
      0x00u};                                                // XOR
    reply.back() = exor({cbegin(reply) + 4, cend(reply) - 1});

    //
    if (sock) {
      this->transmit(sock, reply);
      logf('S', sock, "LAN_X_EXT_ACCESSORY_INFO", reply);
    }
    //
    else
      for (auto const& [s, c] : _clients)
        if (std::to_underlying(c.bc_flags & BroadcastFlags::DrivingSwitching)) {
          this->transmit(s, reply);
          logf('S', s, "LAN_X_EXT_ACCESSORY_INFO", reply);
        }
  }

  /// \todo document
  ///
  /// The following packet is sent from the Z21 to the registered clients when
  /// - a client has sent command LAN_X_SET_TRACK_POWER_OFF
  /// - or the track voltage has been switched off by some input device
  /// - and the relevant client has activated the corresponding broadcast
  void lanXBcTrackPowerOff(Socket const& sock = {}) {
    //
    intf::System::systemState().central_state |= CentralState::TrackVoltageOff;

    //
    _cv_request_deque.clear();

    static constexpr std::array<uint8_t, 0x07uz> reply{
      0x07u,                                                 // Length
      0x00u,                                                 //
      std::to_underlying(Header::LAN_X_BC_TRACK_POWER_OFF),  // Header
      0x00u,                                                 //
      std::to_underlying(XHeader::LAN_X_BC_TRACK_POWER_OFF), // X-Header
      std::to_underlying(DB0::LAN_X_BC_TRACK_POWER_OFF),     // DB0
      0x61u};                                                // XOR

    for (auto const& [s, c] : _clients)
      if (s == sock ||
          std::to_underlying(c.bc_flags & BroadcastFlags::DrivingSwitching)) {
        this->transmit(s, reply);
        logf('S', s, "LAN_X_BC_TRACK_POWER_OFF", reply);
      }
  }

  /// \todo document
  ///
  /// The following packet is sent from the Z21 to the registered clients when
  /// - a client has sent command LAN_X_SET_TRACK_POWER_ON
  /// - or the track voltage has been switched on by some input device
  /// - and the relevant client has activated the corresponding broadcast
  void lanXBcTrackPowerOn(Socket const& sock = {}) {
    //
    intf::System::systemState().central_state &=
      ~(CentralState::EmergencyStop |         //
        CentralState::TrackVoltageOff |       //
        CentralState::ShortCircuit |          //
        CentralState::ProgrammingModeActive); //

    //
    _cv_request_deque.clear();

    static constexpr std::array<uint8_t, 0x07uz> reply{
      0x07u,                                                // Length
      0x00u,                                                //
      std::to_underlying(Header::LAN_X_BC_TRACK_POWER_ON),  // Header
      0x00u,                                                //
      std::to_underlying(XHeader::LAN_X_BC_TRACK_POWER_ON), // X-Header
      std::to_underlying(DB0::LAN_X_BC_TRACK_POWER_ON),     // DB0
      0x60u};                                               // XOR

    for (auto const& [s, c] : _clients)
      if (s == sock ||
          std::to_underlying(c.bc_flags & BroadcastFlags::DrivingSwitching)) {
        this->transmit(s, reply);
        logf('S', s, "LAN_X_BC_TRACK_POWER_ON", reply);
      }
  }

  /// \todo document
  ///
  /// The following packet is sent from the Z21 to the registered clients if the
  /// Z21 has been put into CV programming mode by LAN_X_CV_READ or
  /// LAN_X_CV_WRITE and the respective client has activated the corresponding
  /// broadcast.
  void lanXBcProgrammingMode(Socket const& sock = {}) {
    intf::System::systemState().central_state |=
      CentralState::ProgrammingModeActive;

    static constexpr std::array<uint8_t, 0x07uz> reply{
      0x07u,                                                  // Length
      0x00u,                                                  //
      std::to_underlying(Header::LAN_X_BC_PROGRAMMING_MODE),  // Header
      0x00u,                                                  //
      std::to_underlying(XHeader::LAN_X_BC_PROGRAMMING_MODE), // X-Header
      std::to_underlying(DB0::LAN_X_BC_PROGRAMMING_MODE),     // DB0
      0x63u};                                                 // XOR

    for (auto const& [s, c] : _clients)
      if (s == sock ||
          std::to_underlying(c.bc_flags & BroadcastFlags::DrivingSwitching)) {
        this->transmit(s, reply);
        logf('S', s, "LAN_X_BC_PROGRAMMING_MODE", reply);
      }
  }

  /// \todo document
  ///
  /// The following packet is sent from the Z21 to the registered clients if a
  /// short circuit has occurred and the relevant client has activated the
  /// corresponding broadcast.
  void lanXBcTrackShortCircuit() {
    intf::System::systemState().central_state |= CentralState::ShortCircuit;

    static constexpr std::array<uint8_t, 0x07uz> reply{
      0x07u,                                                     // Length
      0x00u,                                                     //
      std::to_underlying(Header::LAN_X_BC_TRACK_SHORT_CIRCUIT),  // Header
      0x00u,                                                     //
      std::to_underlying(XHeader::LAN_X_BC_TRACK_SHORT_CIRCUIT), // X-Header
      std::to_underlying(DB0::LAN_X_BC_TRACK_SHORT_CIRCUIT),     // DB0
      0x69u};                                                    // XOR

    for (auto const& [s, c] : _clients)
      if (std::to_underlying(c.bc_flags & BroadcastFlags::DrivingSwitching)) {
        this->transmit(s, reply);
        logf('S', s, "LAN_X_BC_TRACK_SHORT_CIRCUIT", reply);
      }
  }

  /// \todo document
  void lanXCvNackSc(Socket const& sock)
    requires(std::derived_from<Base, intf::Programming>)
  {
    static constexpr std::array<uint8_t, 0x07uz> reply{
      0x07u,                                         // Length
      0x00u,                                         //
      std::to_underlying(Header::LAN_X_CV_NACK_SC),  // Header
      0x00u,                                         //
      std::to_underlying(XHeader::LAN_X_CV_NACK_SC), // X-Header
      std::to_underlying(DB0::LAN_X_CV_NACK_SC),     // DB0
      0x73u};                                        // XOR
    this->transmit(sock, reply);
    logf('S', sock, "LAN_X_CV_NACK_SC", reply);
  }

  /// \todo document
  void lanXCvNack(Socket const& sock)
    requires(std::derived_from<Base, intf::Programming>)
  {
    static constexpr std::array<uint8_t, 0x07uz> reply{
      0x07u,                                      // Length
      0x00u,                                      //
      std::to_underlying(Header::LAN_X_CV_NACK),  // Header
      0x00u,                                      //
      std::to_underlying(XHeader::LAN_X_CV_NACK), // X-Header
      std::to_underlying(DB0::LAN_X_CV_NACK),     // DB0
      0x72u};                                     // XOR
    this->transmit(sock, reply);
    logf('S', sock, "LAN_X_CV_NACK", reply);
  }

  /// \todo document
  ///
  /// The following packet is sent from the Z21 to the client in response to an
  /// invalid request.
  void lanXUnknownCommand(Socket const& sock) {
    static constexpr std::array<uint8_t, 0x07uz> reply{
      0x07u,                                              // Length
      0x00u,                                              //
      std::to_underlying(Header::LAN_X_UNKNOWN_COMMAND),  // Header
      0x00u,                                              //
      std::to_underlying(XHeader::LAN_X_UNKNOWN_COMMAND), // X-Header
      std::to_underlying(DB0::LAN_X_UNKNOWN_COMMAND),     // DB0
      0xE3u};                                             // XOR
    this->transmit(sock, reply);
    logf('S', sock, "LAN_X_UNKNOWN_COMMAND", reply);
  }

  /// \todo document
  void lanXStatusChanged(Socket const& sock) {
    std::array<uint8_t, 0x08uz> reply{
      0x08u,                                                 // Length
      0x00u,                                                 //
      std::to_underlying(Header::LAN_X_STATUS_CHANGED),      // Header
      0x00u,                                                 //
      std::to_underlying(XHeader::LAN_X_STATUS_CHANGED),     // X-Header
      std::to_underlying(DB0::LAN_X_STATUS_CHANGED),         // DB0
      std::to_underlying(this->systemState().central_state), // DB1
      0x00u};                                                // XOR
    reply.back() = exor({cbegin(reply) + 4, cend(reply) - 1});
    this->transmit(sock, reply);
    logf('S', sock, "LAN_X_STATUS_CHANGED", reply);
  }

  /// \todo document
  void replyToLanXGetVersion(Socket const& sock) {
    auto const x_version{this->xVersion()};
    std::array<uint8_t, 0x09uz> reply{
      0x09u,                                                   // Length
      0x00u,                                                   //
      std::to_underlying(Header::Reply_to_LAN_X_GET_VERSION),  // Header
      0x00u,                                                   //
      std::to_underlying(XHeader::Reply_to_LAN_X_GET_VERSION), // X-Header
      std::to_underlying(DB0::Reply_to_LAN_X_GET_VERSION),     // DB0
      std::to_underlying(x_version), // X-Bus protocol version
      Z21_COMMAND_STATION_ID,        // Command station ID
      0x00u};                        // XOR
    reply.back() = exor({cbegin(reply) + 4, cend(reply) - 1});
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_LAN_X_GET_VERSION", reply);
  }

  /// \todo document
  void lanXCvResult(Socket const& sock, uint16_t cv_addr, uint8_t byte)
    requires(std::derived_from<Base, intf::Programming>)
  {
    std::array<uint8_t, 0x0Auz> reply{
      0x0Au,                                        // Length
      0x00u,                                        //
      std::to_underlying(Header::LAN_X_CV_RESULT),  // Header
      0x00u,                                        //
      std::to_underlying(XHeader::LAN_X_CV_RESULT), // X-Header
      std::to_underlying(DB0::LAN_X_CV_RESULT),     // DB0
      static_cast<uint8_t>(cv_addr >> 8u),          // CV address
      static_cast<uint8_t>(cv_addr >> 0u),          //
      byte,                                         // Value
      0x00u};                                       //
    reply.back() = exor({cbegin(reply) + 4, cend(reply) - 1});
    this->transmit(sock, reply);
    logf('S', sock, "LAN_X_CV_RESULT", reply);
  }

  /// \todo document
  ///
  /// The following packet is sent from the Z21 to the registered clients when
  /// - a client has sent command LAN_X_SET_STOP
  /// - or the emergency stop was triggered by some input device
  /// - and the relevant client has activated the corresponding broadcast
  void lanXBcStopped(Socket const& sock = {}) {
    intf::System::systemState().central_state |= CentralState::EmergencyStop;

    static constexpr std::array<uint8_t, 0x07uz> reply{
      0x07u,                                         // Length
      0x00u,                                         //
      std::to_underlying(Header::LAN_X_BC_STOPPED),  // Header
      0x00u,                                         //
      std::to_underlying(XHeader::LAN_X_BC_STOPPED), // X-Header
      0x00u,                                         // DB0
      0x81u};                                        // XOR

    for (auto const& [s, c] : _clients)
      if (s == sock ||
          std::to_underlying(c.bc_flags & BroadcastFlags::DrivingSwitching)) {
        this->transmit(s, reply);
        logf('S', s, "LAN_X_BC_STOPPED", reply);
      }
  }

  /// \todo document
  ///
  /// This message is sent from the Z21 to the clients in response to the
  /// command LAN_X_GET_LOCO_INFO. However, it is also unsolicitedly sent to an
  /// associated client if
  /// - the locomotive status has been changed by one of the (other) clients or
  ///   handset controls
  /// - and the associated client has activated the corresponding broadcast
  /// - and the associated client has subscribed to the locomotive address with
  ///   LAN_X_GET_LOCO_INFO
  void lanXLocoInfo(uint16_t loco_addr, Socket const& sock = {}) {
    auto const loco_info{this->locoInfo(loco_addr)};

    auto const db0{static_cast<uint8_t>((loco_addr >= 128u ? 0xC0u : 0x00u) |
                                        loco_addr >> 8u)};
    auto const db1{static_cast<uint8_t>(loco_addr >> 0u)};
    auto const db2{
      static_cast<uint8_t>(loco_info.mode << 4u | loco_info.busy << 3u |
                           std::to_underlying(loco_info.speed_steps))};
    auto const db3{loco_info.rvvvvvvv};
    auto const db4{
      static_cast<uint8_t>(loco_info.double_traction << 6u |      //
                           loco_info.smart_search << 5u |         //
                           (loco_info.f31_0 & 0b1'1110u) >> 1u |  // F4-F1
                           (loco_info.f31_0 & 0b0'0001u) << 4u)}; // F0

    std::array<uint8_t, 0x0Fuz> reply{
      0x0Fu,                                        // Length
      0x00u,                                        //
      std::to_underlying(Header::LAN_X_LOCO_INFO),  // Header
      0x00u,                                        //
      std::to_underlying(XHeader::LAN_X_LOCO_INFO), // X-Header
      db0,                                          // DB0
      db1,                                          // DB1
      db2,                                          // DB2
      db3,                                          // DB3
      db4,                                          // DB4
      static_cast<uint8_t>(loco_info.f31_0 >> 5u),  // DB5
      static_cast<uint8_t>(loco_info.f31_0 >> 13u), // DB6
      static_cast<uint8_t>(loco_info.f31_0 >> 21u), // DB7
      static_cast<uint8_t>(loco_info.f31_0 >> 29u), // DB8
      0x00u};                                       // XOR
    reply.back() = exor({cbegin(reply) + 4, cend(reply) - 1});

    //
    if (sock) {
      this->transmit(sock, reply);
      logf('S', sock, "LAN_X_LOCO_INFO", reply);
    }
    //
    else
      for (auto const& [s, c] : _clients)
        if (std::to_underlying(c.bc_flags & BroadcastFlags::DrivingSwitching) &&
            std::ranges::contains(c.sub_loco_addrs, loco_addr)) {
          this->transmit(s, reply);
          logf('S', s, "LAN_X_LOCO_INFO", reply);
        }
  }

  /// \todo document
  void lanXLocoEntry(uint16_t loco_addr, Socket const& sock = {}) {
    static constexpr auto max_strlen{
      std::to_underlying(XHeader::LAN_X_SET_LOCO_ENTRY_LEN_10) -
      std::to_underlying(XHeader::LAN_X_SET_LOCO_ENTRY_LEN_1) + 1uz};
    auto const loco_entry{this->locoEntry(loco_addr)};
    auto const strlen{std::min(size(loco_entry.name), max_strlen)};

    std::array<uint8_t, 0x15uz> tmp{
      static_cast<uint8_t>(0x0Cu + strlen - 1uz),   // Length
      0x00u,                                        //
      std::to_underlying(Header::LAN_X_LOCO_ENTRY), // Header
      0x00u,                                        //
      static_cast<uint8_t>(
        std::to_underlying(XHeader::LAN_X_SET_LOCO_ENTRY_LEN_1) + strlen -
        1uz),                                    // X-Header
      std::to_underlying(DB0::LAN_X_LOCO_ENTRY), // DB0
      static_cast<uint8_t>(loco_addr >> 8u),     // Address
      static_cast<uint8_t>(loco_addr >> 0u),     //
      loco_entry.index,                          // Loco index
      loco_entry.size,                           // Locos size
    };
    auto it{std::copy_n(
      cbegin(loco_entry.name), strlen, begin(tmp) + 10)}; // Loco name
    *it = exor({cbegin(tmp) + 4, it});
    std::span const reply{cbegin(tmp),
                          static_cast<size_t>(it - cbegin(tmp) + 1)};

    //
    if (sock) {
      this->transmit(sock, reply);
      logf('S', sock, "LAN_X_LOCO_ENTRY", reply);
    }
    //
    else
      for (auto const& [s, c] : _clients)
        if (std::to_underlying(c.bc_flags & BroadcastFlags::DrivingSwitching)) {
          this->transmit(s, reply);
          logf('S', s, "LAN_X_LOCO_ENTRY", reply);
        }
  }

  /// \todo document
  void replyToLanXGetFirmwareVersion(Socket const& sock) {
    auto const fw_version{std::to_underlying(this->hwInfo().fw_version)};
    std::array<uint8_t, 0x09uz> reply{
      0x09uz,                                                          // Length
      0x00u,                                                           //
      std::to_underlying(Header::Reply_to_LAN_X_GET_FIRMWARE_VERSION), // Header
      0x00u,                                                           //
      std::to_underlying(
        XHeader::Reply_to_LAN_X_GET_FIRMWARE_VERSION),              // X-Header
      std::to_underlying(DB0::Reply_to_LAN_X_GET_FIRMWARE_VERSION), // DB0
      static_cast<uint8_t>(fw_version >> 8u), // FW version
      static_cast<uint8_t>(fw_version >> 0u), //
      0x00u};                                 // XOR
    reply.back() = exor({cbegin(reply), size(reply) - 1uz});
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_LAN_X_GET_FIRMWARE_VERSION", reply);
  }

  /// \todo document
  void replyToLanGetBroadcastFlags(Socket const& sock) {
    auto const bc_flags{std::to_underlying(_clients[sock].bc_flags)};
    std::array<uint8_t, 0x08uz> const reply{
      0x08u,                                                       // Length
      0x00u,                                                       //
      std::to_underlying(Header::Reply_to_LAN_GET_BROADCASTFLAGS), // Header
      0x00u,                                                       //
      static_cast<uint8_t>(bc_flags >> 0u),   // Broadcast flags
      static_cast<uint8_t>(bc_flags >> 8u),   //
      static_cast<uint8_t>(bc_flags >> 16u),  //
      static_cast<uint8_t>(bc_flags >> 24u)}; //
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_LAN_GET_BROADCASTFLAGS", reply);
  }

  /// \todo document
  void replyToLanGetLocoMode(Socket const& sock, uint16_t loco_addr)
    requires(std::derived_from<Base, intf::Driving>)
  {
    auto const mode{this->locoMode(loco_addr)};
    std::array<uint8_t, 0x07uz> const reply{
      0x07u,                                                 // Length
      0x00u,                                                 //
      std::to_underlying(Header::Reply_to_LAN_GET_LOCOMODE), // Header
      0x00u,                                                 //
      static_cast<uint8_t>(loco_addr >> 8u),                 // Address
      static_cast<uint8_t>(loco_addr >> 0u),                 //
      std::to_underlying(mode)};                             // Mode
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_LAN_GET_LOCOMODE", reply);
  }

  /// \todo document
  void replyToLanGetTurnoutMode(Socket const& sock, uint16_t accy_addr)
    requires(std::derived_from<Base, intf::Switching>)
  {
    auto const mode{this->turnoutMode(accy_addr)};
    std::array<uint8_t, 0x07uz> const reply{
      0x07u,                                                    // Length
      0x00u,                                                    //
      std::to_underlying(Header::Reply_to_LAN_GET_TURNOUTMODE), // Header
      0x00u,                                                    //
      static_cast<uint8_t>(accy_addr >> 8u),                    // Address
      static_cast<uint8_t>(accy_addr >> 0u),                    //
      std::to_underlying(mode)};                                // Mode
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_LAN_GET_TURNOUTMODE", reply);
  }

  /// \todo document
  void lanRmbusDataChanged(Socket const&) {
    /// \todo
  }

  /// \todo document
  ///
  /// This message is asynchronously reported to the client by the Z21 when the
  /// client
  /// - activated the corresponding broadcast
  /// - explicitly requested the system status
  void lanSystemStateDataChanged(Socket const& sock = {}) {
    SystemState const& sys_state{this->systemState()};

    std::array<uint8_t, 0x14uz> const reply{
      0x14u,                                                       // Length
      0x00u,                                                       //
      std::to_underlying(Header::LAN_SYSTEMSTATE_DATACHANGED),     // Header
      0x00u,                                                       //
      static_cast<uint8_t>(sys_state.main_current >> 0u),          //
      static_cast<uint8_t>(sys_state.main_current >> 8u),          //
      static_cast<uint8_t>(sys_state.prog_current >> 0u),          //
      static_cast<uint8_t>(sys_state.prog_current >> 8u),          //
      static_cast<uint8_t>(sys_state.filtered_main_current >> 0u), //
      static_cast<uint8_t>(sys_state.filtered_main_current >> 8u), //
      static_cast<uint8_t>(sys_state.temperature >> 0u),           //
      static_cast<uint8_t>(sys_state.temperature >> 8u),           //
      static_cast<uint8_t>(sys_state.supply_voltage >> 0u),        //
      static_cast<uint8_t>(sys_state.supply_voltage >> 8u),        //
      static_cast<uint8_t>(sys_state.vcc_voltage >> 0u),           //
      static_cast<uint8_t>(sys_state.vcc_voltage >> 8u),           //
      std::to_underlying(sys_state.central_state),    // CentralState
      std::to_underlying(sys_state.central_state_ex), // CentralStateEx
      0x00u,                                          // Reserved
      std::to_underlying(sys_state.capabilities)};    // Capabilities

    // Transmit to every client with broadcast flag
    for (auto const& [s, c] : _clients)
      if (s == sock ||
          std::to_underlying(c.bc_flags & BroadcastFlags::SystemStatus)) {
        this->transmit(s, reply);
        logf('S', s, "LAN_SYSTEMSTATE_DATACHANGED", reply);
      }
  }

  /// \todo document
  ///
  /// This message is sent to the clients by the Z21 from FW version 1.29 on as
  /// a response to the command LAN_RAILCOM_GETDATA. However, it is also sent to
  /// clients unsolicitedly, if
  /// - the corresponding RailCom data have actually changed
  /// - and the associated client has activated the corresponding broadcast and
  ///   the associated client has subscribed to the locomotive address with
  ///   LAN_X_GET_LOCO_INFO.
  /// - or the associated client has subscribed to broadcast 0x00040000 (i.e.
  ///   RailCom data of all locomotives, for PC control SW only).
  void lanRailComDataChanged(uint16_t loco_addr, Socket const& sock = {})
    requires(std::derived_from<Base, intf::RailCom>)
  {
    auto const railcom_data{this->railComData(loco_addr)};

    // Don't attach entry to reply if we got address 0
    auto const length{railcom_data.loco_address ? 0x11uz : 0x04uz};

    std::array<uint8_t, 0x11uz> const dataset{
      static_cast<uint8_t>(length),                              // Length
      0x00u,                                                     //
      std::to_underlying(Header::LAN_RAILCOM_DATACHANGED),       // Header
      0x00u,                                                     //
      static_cast<uint8_t>(railcom_data.loco_address >> 0u),     //
      static_cast<uint8_t>(railcom_data.loco_address >> 8u),     //
      static_cast<uint8_t>(railcom_data.receive_counter >> 0u),  //
      static_cast<uint8_t>(railcom_data.receive_counter >> 8u),  //
      static_cast<uint8_t>(railcom_data.receive_counter >> 16u), //
      static_cast<uint8_t>(railcom_data.receive_counter >> 24u), //
      static_cast<uint8_t>(railcom_data.error_counter >> 0u),    //
      static_cast<uint8_t>(railcom_data.error_counter >> 8u),    //
      0x00u,                                                     // Reserved
      railcom_data.options,                                      //
      railcom_data.speed,                                        //
      railcom_data.qos,                                          //
      0x00u                                                      // Reserved
    };
    std::span<uint8_t const> reply{cbegin(dataset), length};

    //
    if (sock) {
      this->transmit(sock, reply);
      logf('S', sock, "LAN_RAILCOM_DATACHANGED", reply);
    }
    //
    else
      for (auto const& [s, c] : _clients)
        if ((std::to_underlying(c.bc_flags &
                                BroadcastFlags::RailComSubscribed) &&
             std::ranges::contains(c.sub_loco_addrs, loco_addr)) ||
            std::to_underlying(c.bc_flags & BroadcastFlags::RailCom)) {
          this->transmit(s, reply);
          logf('S', s, "LAN_RAILCOM_DATACHANGED", reply);
        }
  }

  /// \todo document
  void lanLocoNetZ21Rx(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanLocoNetZ21Tx(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanLocoNetFromLan(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanLocoNetDispatchAddr(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanLocoNetDetector(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanCanDetector(Socket const&) {
    /// \todo
  }

  /// \todo document
  void replyToLanCanDeviceGetDescription(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanCanBoosterSystemStateDataChanged(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanFastClockData(Socket const&) {
    /// \todo
  }

  /// \todo document
  void replyTolanFastClockSettingsGet(Socket const&) {
    /// \todo
  }

  /// \todo document
  void replyToLanBoosterGetDescription(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanBoosterSystemStateDataChanged(Socket const&) {
    /// \todo
  }

  /// \todo document
  void replyToLanDecoderGetDescription(Socket const&) {
    /// \todo
  }

  /// \todo document
  void lanDecoderSystemStateDataChanged(Socket const&) {
    /// \todo
  }

  /// \todo document
  void replyToLanZLinkGetHwInfo(Socket const&) {
    /// \todo
  }

  /// \todo document
  void blGetInfo(Socket const& sock, std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    replyToBlGetInfo(sock, request);
  }

  /// \todo document
  void blDiscovery(Socket const& sock, std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    replyToBlDiscovery(sock, request);
  }

  /// \todo document
  void blReadMac(Socket const& sock, std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    replyToBlReadMac(sock, request);
  }

  /// \todo document
  void blReadIpSettings(Socket const& sock, std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    replyToBlReadIpSettings(sock, request);
  }

  /// \todo document
  void blReadControlBlock(Socket const& sock, std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    replyToBlReadControlBlock(sock, request);
  }

  /// \todo document
  void blReadDescription(Socket const& sock, std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    replyToBlReadDescription(sock, request);
  }

  /// \todo document
  void replyToBlGetInfo(Socket const& sock, std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    std::array<uint8_t, 112uz> reply{};
    reply[0uz] = static_cast<uint8_t>(size(reply));
    reply[1uz] = 0x80u;
    std::copy_n(begin(request) + 2, 2uz, begin(reply) + 2);
    std::copy_n(begin(request) + 6, 2uz, begin(reply) + 6);
    fillBlInfo(std::span{reply}.subspan<8uz, 104uz>());
    encode(reply);
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_BL_GET_INFO", reply);
  }

  /// \todo document
  void replyToBlDiscovery(Socket const& sock, std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    std::array<uint8_t, 168uz> reply{};
    reply[0uz] = static_cast<uint8_t>(size(reply));
    reply[1uz] = 0x80u;
    std::copy_n(begin(request) + 2, 2uz, begin(reply) + 2);
    std::copy_n(begin(request) + 6, 2uz, begin(reply) + 6);
    uint32_2little_endian_data(5u, begin(reply) + 0x3C);
    fillBlInfo(std::span{reply}.subspan<0x40uz, 104uz>());
    encode(reply);
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_BL_DISCOVERY", reply);
  }

  /// \todo document
  void replyToBlReadMac(Socket const& sock, std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    std::array<uint8_t, 22uz> reply{};
    reply[0uz] = static_cast<uint8_t>(size(reply));
    reply[1uz] = 0x80u;
    std::copy_n(begin(request) + 2, 2uz, begin(reply) + 2);
    std::copy_n(begin(request) + 6, 2uz, begin(reply) + 6);
    uint32_2little_endian_data(0x40u, begin(reply) + 8);
    uint32_2little_endian_data(6u, begin(reply) + 12);
    std::ranges::copy(this->mac(), begin(reply) + 0x10);
    encode(reply);
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_BL_READ_MAC", reply);
  }

  /// \todo document
  void replyToBlReadIpSettings(Socket const& sock,
                               std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    std::array<uint8_t, 28uz> reply{};
    reply[0uz] = static_cast<uint8_t>(size(reply));
    reply[1uz] = 0x80u;
    std::copy_n(begin(request) + 2, 2uz, begin(reply) + 2);
    std::copy_n(begin(request) + 6, 2uz, begin(reply) + 6);
    uint32_2little_endian_data(0x47u, begin(reply) + 8);
    uint32_2little_endian_data(12u, begin(reply) + 12);
    auto const settings{this->ipSettings()};
    std::ranges::copy(settings.address, begin(reply) + 0x10);
    std::ranges::copy(settings.netmask, begin(reply) + 0x14);
    std::ranges::copy(settings.gateway, begin(reply) + 0x18);
    encode(reply);
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_BL_READ_IP_SETTINGS", reply);
  }

  /// \todo document
  void replyToBlReadControlBlock(Socket const& sock,
                                 std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    std::array<uint8_t, 79uz> reply{};
    reply[0uz] = static_cast<uint8_t>(size(reply));
    reply[1uz] = 0x80u;
    std::copy_n(begin(request) + 2, 2uz, begin(reply) + 2);
    std::copy_n(begin(request) + 6, 2uz, begin(reply) + 6);
    uint32_2little_endian_data(63u, begin(reply) + 12);
    auto const control_block{this->controlBlock()};
    std::ranges::copy(control_block.product, begin(reply) + 0x10);
    auto const sn{this->serialNumber()};
    uint32_2little_endian_data(static_cast<uint32_t>(sn), begin(reply) + 0x20);
    uint16_2little_endian_data(control_block.production_day,
                               begin(reply) + 0x24);
    uint16_2little_endian_data(control_block.production_month,
                               begin(reply) + 0x26);
    uint16_2little_endian_data(control_block.production_year,
                               begin(reply) + 0x28);
    uint16_2little_endian_data(control_block.reserved1, begin(reply) + 0x2A);
    uint32_2little_endian_data(control_block.hardware_id, begin(reply) + 0x2C);
    uint32_2little_endian_data(control_block.hardware_version,
                               begin(reply) + 0x30);
    uint32_2little_endian_data(control_block.producer_id, begin(reply) + 0x34);
    uint32_2little_endian_data(control_block.tester_id, begin(reply) + 0x38);
    uint16_2little_endian_data(control_block.service_day, begin(reply) + 0x3C);
    uint16_2little_endian_data(control_block.service_month,
                               begin(reply) + 0x3E);
    uint16_2little_endian_data(control_block.service_year, begin(reply) + 0x40);
    uint16_2little_endian_data(control_block.service_count,
                               begin(reply) + 0x42);
    uint32_2little_endian_data(control_block.service_tag, begin(reply) + 0x44);
    std::ranges::copy(control_block.reserved2, begin(reply) + 0x48);
    encode(reply);
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_BL_READ_CONTROL_BLOCK", reply);
  }

  /// \todo document
  void replyToBlReadDescription(Socket const& sock,
                                std::span<uint8_t const> request)
    requires(std::derived_from<Base, intf::Bootloader>)
  {
    std::array<uint8_t, 48uz> reply{};
    reply[0uz] = static_cast<uint8_t>(size(reply));
    reply[1uz] = 0x80u;
    std::copy_n(begin(request) + 2, 2uz, begin(reply) + 2);
    std::copy_n(begin(request) + 6, 2uz, begin(reply) + 6);
    reply[4uz] = 0x0Fu;
    reply[5uz] = 0x10u;
    uint32_2little_endian_data(0x54u, begin(reply) + 8);
    uint32_2little_endian_data(32u, begin(reply) + 12);
    std::fill_n(begin(reply) + 16, 32uz, 0xFFu);
    encode(reply);
    this->transmit(sock, reply);
    logf('S', sock, "Reply_to_BL_READ_DESCRIPTION", reply);
  }

private:
  /// \todo document 21105 21106
  Clients::iterator executeLan(Clients::iterator it) {
    auto& [sock, client]{*it};

    while (!empty(client.datasets)) {
      switch (auto const& dataset{client.datasets.front()};
              static_cast<Header>(dataset[2uz])) {
        case Header::LAN_GET_SERIAL_NUMBER:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_GET_SERIAL_NUMBER", dataset);
            lanGetSerialNumber(sock);
          }
          break;

        case Header::LAN_GET_COMMON_SETTINGS:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_GET_COMMON_SETTINGS", dataset);
            if constexpr (std::derived_from<Base, intf::Settings>)
              lanGetCommonSettings(sock);
          }
          break;

        case Header::LAN_SET_COMMON_SETTINGS:
          if (size(dataset) == 0x0Euz) {
            logf('C', sock, "LAN_SET_COMMON_SETTINGS", dataset);
            if constexpr (std::derived_from<Base, intf::Settings>)
              lanSetCommonSettings(
                sock,
                CommonSettings{
                  .enable_railcom = static_cast<bool>(dataset[4uz]),
                  .enable_bit_modify_on_long_address =
                    static_cast<bool>(dataset[5uz]),
                  .key_stop_mode =
                    static_cast<CommonSettings::KeyStopModeFlags>(dataset[6uz]),
                  .programming_type =
                    static_cast<CommonSettings::ProgrammingType>(dataset[7uz]),
                  .enable_loconet_current_source =
                    static_cast<bool>(dataset[8uz]),
                  .loconet_fast_clock_rate = dataset[9uz],
                  .loconet_mode =
                    static_cast<CommonSettings::LocoNetMode>(dataset[10uz]),
                  .ext_settings =
                    static_cast<CommonSettings::ExtFlags>(dataset[11uz]),
                  .purging_time =
                    static_cast<CommonSettings::PurgingTime>(dataset[12uz]),
                  .bus_flags =
                    static_cast<CommonSettings::BusFlags>(dataset[13uz])});
          }
          break;

        case Header::LAN_GET_MMDCC_SETTINGS:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_GET_MMDCC_SETTINGS", dataset);
            if constexpr (std::derived_from<Base, intf::Settings>)
              lanGetMmDccSettings(sock);
          }
          break;

        case Header::LAN_SET_MMDCC_SETTINGS:
          if (size(dataset) == 0x14uz) {
            logf('C', sock, "LAN_SET_MMDCC_SETTINGS", dataset);
            if constexpr (std::derived_from<Base, intf::Settings>)
              lanSetMmDccSettings(
                sock,
                MmDccSettings{
                  .startup_reset_package_count = dataset[4uz],
                  .continue_reset_packet_count = dataset[5uz],
                  .program_package_count = dataset[6uz],
                  .bit_verify_to_one = static_cast<bool>(dataset[7uz]),
                  .short_circuit_b_bus = dataset[8uz],
                  .short_circuit_main_track = dataset[9uz],
                  .programming_ack_current = dataset[14uz],
                  .flags = static_cast<MmDccSettings::Flags>(dataset[15uz]),
                  .main_track_voltage = static_cast<uint16_t>(
                    static_cast<uint32_t>(dataset[17uz]) << 8u |
                    static_cast<uint32_t>(dataset[16uz]) << 0u),
                  .programming_voltage = static_cast<uint16_t>(
                    static_cast<uint32_t>(dataset[19uz]) << 8u |
                    static_cast<uint32_t>(dataset[18uz]) << 0u)});
          }
          break;

        case Header::LAN_GET_CODE:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_GET_CODE", dataset);
            lanGetCode(sock);
          }
          break;

        case Header::LAN_GET_HWINFO:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_GET_HWINFO", dataset);
            lanGetHwInfo(sock);
          }
          break;

        // LAN_LOGOFF erases the client, it is crucial to return here!
        case Header::LAN_LOGOFF:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_LOGOFF", dataset);
            return lanLogoff(sock, it);
          }
          break;

        case Header::LAN_X:
          if (size(dataset) >= 0x06uz) {
#if Z21_XBUS_ENABLE_CHECKSUM
            if (exor({data(dataset) + 4uz, size(dataset) - 4uz})) {
              logf('C', sock, "Wrong checksum", dataset);
              break;
            }
#endif
            switch (static_cast<XHeader>(dataset[4uz])) {
              case XHeader::LAN_X_21:
                switch (static_cast<DB0>(dataset[5uz])) {
                  case DB0::LAN_X_GET_VERSION:
                    if (size(dataset) == 0x07uz) {
                      logf('C', sock, "LAN_X_GET_VERSION", dataset);
                      lanXGetVersion(sock);
                    }
                    break;
                  case DB0::LAN_X_GET_STATUS:
                    if (size(dataset) == 0x07uz) {
                      logf('C', sock, "LAN_X_GET_STATUS", dataset);
                      lanXGetStatus(sock);
                    }
                    break;
                  case DB0::LAN_X_SET_TRACK_POWER_OFF:
                    if (size(dataset) == 0x07uz) {
                      logf('C', sock, "LAN_X_SET_TRACK_POWER_OFF", dataset);
                      lanXSetTrackPowerOff(sock);
                    }
                    break;
                  case DB0::LAN_X_SET_TRACK_POWER_ON:
                    if (size(dataset) == 0x07uz) {
                      logf('C', sock, "LAN_X_SET_TRACK_POWER_ON", dataset);
                      lanXSetTrackPowerOn(sock);
                    }
                    break;
                  default:
                    logf('C', sock, "LAN_X_UNKNOWN_COMMAND", dataset);
                    lanXUnknownCommand(sock);
                    break;
                }
                break;

              case XHeader::LAN_X_22:
                switch (static_cast<DB0>(dataset[5uz])) {
                  case DB0::LAN_X_DCC_READ_REGISTER:
                    if (size(dataset) == 0x08uz) {
                      logf('C', sock, "LAN_X_DCC_READ_REGISTER", dataset);
                      if constexpr (std::derived_from<Base, intf::Programming>)
                        lanXDccReadRegister(sock);
                    }
                    break;
                  case DB0::LAN_X_CV_READ_ALT:
                    if (size(dataset) == 0x08uz) {
                      logf('C', sock, "LAN_X_CV_READ_ALT", dataset);
                      if constexpr (std::derived_from<Base, intf::Programming>)
                        lanXCvRead(sock,
                                   static_cast<uint8_t>(dataset[6uz] - 1u));
                    }
                    break;
                  default:
                    logf('C', sock, "LAN_X_UNKNOWN_COMMAND", dataset);
                    lanXUnknownCommand(sock);
                    break;
                }
                break;

              case XHeader::LAN_X_23:
                switch (static_cast<DB0>(dataset[5uz])) {
                  case DB0::LAN_X_DCC_WRITE_REGISTER:
                    if (size(dataset) == 0x09uz) {
                      logf('C', sock, "LAN_X_DCC_WRITE_REGISTER", dataset);
                      if constexpr (std::derived_from<Base, intf::Programming>)
                        lanXDccWriteRegister(sock);
                    }
                    break;
                  case DB0::LAN_X_CV_READ:
                    if (size(dataset) == 0x09uz) {
                      logf('C', sock, "LAN_X_CV_READ", dataset);
                      if constexpr (std::derived_from<Base, intf::Programming>)
                        lanXCvRead(
                          sock, big_endian_data2cv_address(data(dataset) + 6));
                    }
                    break;
                  case DB0::LAN_X_CV_READ_ALT:
                    if (size(dataset) == 0x09uz) {
                      logf('C', sock, "LAN_X_CV_READ_ALT", dataset);
                      if constexpr (std::derived_from<Base, intf::Programming>)
                        lanXCvRead(
                          sock, big_endian_data2cv_address(data(dataset) + 6));
                    }
                    break;
                  case DB0::LAN_X_CV_WRITE_ALT:
                    if (size(dataset) == 0x09uz) {
                      logf('C', sock, "LAN_X_CV_WRITE_ALT", dataset);
                      if constexpr (std::derived_from<Base, intf::Programming>)
                        lanXCvWrite(sock,
                                    static_cast<uint8_t>(dataset[6uz] - 1u),
                                    dataset[7uz]);
                    }
                    break;
                  default:
                    logf('C', sock, "LAN_X_UNKNOWN_COMMAND", dataset);
                    lanXUnknownCommand(sock);
                    break;
                }
                break;

              case XHeader::LAN_X_24:
                switch (static_cast<DB0>(dataset[5uz])) {
                  case DB0::LAN_X_CV_WRITE:
                    if (size(dataset) == 0x0Auz) {
                      logf('C', sock, "LAN_X_CV_WRITE", dataset);
                      if constexpr (std::derived_from<Base, intf::Programming>)
                        lanXCvWrite(
                          sock,
                          big_endian_data2cv_address(data(dataset) + 6),
                          dataset[8uz]);
                    }
                    break;
                  case DB0::LAN_X_CV_WRITE_ALT:
                    if (size(dataset) == 0x0Auz) {
                      logf('C', sock, "LAN_X_CV_WRITE_ALT", dataset);
                      if constexpr (std::derived_from<Base, intf::Programming>)
                        lanXCvWrite(
                          sock,
                          big_endian_data2cv_address(data(dataset) + 6),
                          dataset[8uz]);
                    }
                    break;
                  case DB0::LAN_X_MM_WRITE_BYTE:
                    if (size(dataset) == 0x0Auz) {
                      logf('C', sock, "LAN_X_MM_WRITE_BYTE", dataset);
                      if constexpr (std::derived_from<Base, intf::Programming>)
                        lanXMmWriteByte(sock);
                    }
                    break;
                  default:
                    logf('C', sock, "LAN_X_UNKNOWN_COMMAND", dataset);
                    lanXUnknownCommand(sock);
                    break;
                }
                break;

              case XHeader::LAN_X_GET_TURNOUT_INFO:
                if (size(dataset) == 0x08uz || size(dataset) == 0x09uz) {
                  logf('C', sock, "LAN_X_GET_TURNOUT_INFO", dataset);
                  if constexpr (std::derived_from<Base, intf::Switching>)
                    lanXGetTurnoutInfo(
                      sock,
                      big_endian_data2accessory_address(data(dataset) + 5));
                }
                break;

              case XHeader::LAN_X_GET_EXT_ACCESSORY_INFO:
                if (size(dataset) == 0x09uz) {
                  logf('C', sock, "LAN_X_GET_EXT_ACCESSORY_INFO", dataset);
                  if constexpr (std::derived_from<Base, intf::Switching>)
                    lanXGetExtAccessoryInfo(
                      sock,
                      big_endian_data2accessory_address(data(dataset) + 5));
                }
                break;

              case XHeader::LAN_X_SET_TURNOUT:
                if (size(dataset) == 0x09uz) {
                  logf('C', sock, "LAN_X_SET_TURNOUT", dataset);
                  if constexpr (std::derived_from<Base, intf::Switching>)
                    lanXSetTurnout(
                      sock,
                      big_endian_data2accessory_address(data(dataset) + 5),
                      dataset[7uz] & 0b0000'0001u,  // P
                      dataset[7uz] & 0b0000'1000u,  // A
                      dataset[7uz] & 0b0010'0000u); // Q
                }
                break;

              case XHeader::LAN_X_SET_EXT_ACCESSORY:
                if (size(dataset) == 0x0Auz) {
                  logf('C', sock, "LAN_X_SET_EXT_ACCESSORY", dataset);
                  if constexpr (std::derived_from<Base, intf::Switching>)
                    lanXSetExtAccessory(
                      sock,
                      big_endian_data2accessory_address(data(dataset) + 5),
                      dataset[7uz]);
                }
                break;

              case XHeader::LAN_X_SET_STOP:
                if (size(dataset) == 0x06uz) {
                  logf('C', sock, "LAN_X_SET_STOP", dataset);
                  lanXSetStop(sock);
                }
                break;

              case XHeader::LAN_X_SET_LOCO_E_STOP:
                if (size(dataset) == 0x08uz) {
                  logf('C', sock, "LAN_X_SET_LOCO_E_STOP", dataset);
                  if constexpr (std::derived_from<Base, intf::Driving>)
                    lanXSetLocoEStop(
                      sock, big_endian_data2loco_address(data(dataset) + 6));
                }
                break;

              case XHeader::LAN_X_E3:
                switch (static_cast<DB0>(dataset[5uz])) {
                  case DB0::LAN_X_PURGE_LOCO:
                    if (size(dataset) == 0x09uz) {
                      logf('C', sock, "LAN_X_PURGE_LOCO", dataset);
                      if constexpr (std::derived_from<Base, intf::Driving>)
                        lanXPurgeLoco(
                          sock,
                          big_endian_data2loco_address(data(dataset) + 6));
                    }
                    break;
                  case DB0::LAN_X_GET_LOCO_INFO:
                    if (size(dataset) == 0x09uz) {
                      logf('C', sock, "LAN_X_GET_LOCO_INFO", dataset);
                      if constexpr (std::derived_from<Base, intf::Driving>)
                        lanXGetLocoInfo(
                          sock,
                          big_endian_data2loco_address(data(dataset) + 6));
                    }
                    break;
                  default:
                    logf('C', sock, "LAN_X_UNKNOWN_COMMAND", dataset);
                    lanXUnknownCommand(sock);
                    break;
                }
                break;

              case XHeader::LAN_X_E4:
                switch (static_cast<DB0>(dataset[5uz])) {
                  case DB0::LAN_X_SET_LOCO_DRIVE_14:
                    if (size(dataset) == 0x0Auz) {
                      logf('C', sock, "LAN_X_SET_LOCO_DRIVE", dataset);
                      if constexpr (std::derived_from<Base, intf::Driving>)
                        lanXSetLocoDrive(
                          sock,
                          big_endian_data2loco_address(data(dataset) + 6),
                          LocoInfo::DCC14,
                          dataset[8uz]);
                    }
                    break;
                  case DB0::LAN_X_SET_LOCO_DRIVE_28:
                    if (size(dataset) == 0x0Auz) {
                      logf('C', sock, "LAN_X_SET_LOCO_DRIVE", dataset);
                      if constexpr (std::derived_from<Base, intf::Driving>)
                        lanXSetLocoDrive(
                          sock,
                          big_endian_data2loco_address(data(dataset) + 6),
                          LocoInfo::DCC28,
                          dataset[8uz]);
                    }
                    break;
                  case DB0::LAN_X_SET_LOCO_DRIVE_128:
                    if (size(dataset) == 0x0Auz) {
                      logf('C', sock, "LAN_X_SET_LOCO_DRIVE", dataset);
                      if constexpr (std::derived_from<Base, intf::Driving>)
                        lanXSetLocoDrive(
                          sock,
                          big_endian_data2loco_address(data(dataset) + 6),
                          LocoInfo::DCC128,
                          dataset[8uz]);
                    }
                    break;

                  case DB0::LAN_X_SET_LOCO_FUNCTION:
                    if (size(dataset) == 0x0Auz) {
                      logf('C', sock, "LAN_X_SET_LOCO_FUNCTION", dataset);
                      if constexpr (std::derived_from<Base, intf::Driving>)
                        lanXSetLocoFunction(
                          sock,
                          big_endian_data2loco_address(data(dataset) + 6),
                          dataset[8uz] >> 6uz,
                          dataset[8uz] & 0x3Fu);
                    }
                    break;

                  case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_1: [[fallthrough]];
                  case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_2: [[fallthrough]];
                  case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_3: [[fallthrough]];
                  case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_4: [[fallthrough]];
                  case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_5: [[fallthrough]];
                  case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_6: [[fallthrough]];
                  case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_7: [[fallthrough]];
                  case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_8: [[fallthrough]];
                  case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_9: [[fallthrough]];
                  case DB0::LAN_X_SET_LOCO_FUNCTION_GROUP_10:
                    if (size(dataset) == 0x0Auz) {
                      logf('C', sock, "LAN_X_SET_LOCO_FUNCTION_GROUP", dataset);
                      if constexpr (std::derived_from<Base, intf::Driving>)
                        lanXSetLocoFunctionGroup(
                          sock,
                          big_endian_data2loco_address(data(dataset) + 6),
                          dataset[5uz],
                          dataset[8uz]);
                    }
                    break;

                  case DB0::LAN_X_SET_LOCO_BINARY_STATE:
                    if (size(dataset) == 0x0Auz) {
                      logf('C', sock, "LAN_X_SET_LOCO_BINARY_STATE", dataset);
                      if constexpr (std::derived_from<Base, intf::Driving>)
                        lanXSetLocoBinaryState(sock);
                    }
                    break;

                  default:
                    logf('C', sock, "LAN_X_UNKNOWN_COMMAND", dataset);
                    lanXUnknownCommand(sock);
                    break;
                }
                break;

              case XHeader::LAN_X_E6:
                switch (static_cast<DB0>(dataset[5uz])) {
                  case DB0::LAN_X_CV_POM:
                    switch (dataset[8uz] & 0xFCu) {
                      case 0xECu:
                        if (size(dataset) == 0x0Cuz) {
                          logf('C', sock, "LAN_X_CV_POM_WRITE_BYTE", dataset);
                          if constexpr (std::derived_from<Base,
                                                          intf::Programming>)
                            lanXCvPomWriteByte(
                              sock,
                              big_endian_data2loco_address(data(dataset) + 6),
                              big_endian_data2cv_address(data(dataset) + 8),
                              dataset[10uz]);
                        }
                        break;
                      case 0xE8u:
                        if (size(dataset) == 0x0Cuz) {
                          logf('C', sock, "LAN_X_CV_POM_WRITE_BIT", dataset);
                          if constexpr (std::derived_from<Base,
                                                          intf::Programming>)
                            lanXCvPomWriteBit(sock);
                        }
                        break;
                      case 0xE4u:
                        if (size(dataset) == 0x0Cuz) {
                          logf('C', sock, "LAN_X_CV_POM_READ_BYTE", dataset);
                          if constexpr (std::derived_from<Base,
                                                          intf::Programming>)
                            lanXCvPomReadByte(
                              sock,
                              big_endian_data2loco_address(data(dataset) + 6),
                              big_endian_data2cv_address(data(dataset) + 8));
                        }
                        break;
                    }
                    break;
                  case DB0::LAN_X_CV_POM_ACCESSORY:
                    switch (dataset[8uz] & 0xFCu) {
                      case 0xECu:
                        if (size(dataset) == 0x0Cuz) {
                          logf('C',
                               sock,
                               "LAN_X_CV_POM_ACCESSORY_WRITE_BYTE",
                               dataset);
                          if constexpr (std::derived_from<Base,
                                                          intf::Programming>)
                            lanXCvPomAccessoryWriteByte(
                              sock,
                              stupid_data2accessory_address(data(dataset) + 6),
                              big_endian_data2cv_address(data(dataset) + 8),
                              dataset[10uz],
                              dataset[7uz] & 0x08u);
                        }
                        break;
                      case 0xE8u:
                        if (size(dataset) == 0x0Cuz) {
                          logf('C',
                               sock,
                               "LAN_X_CV_POM_ACCESSORY_WRITE_BIT",
                               dataset);
                          if constexpr (std::derived_from<Base,
                                                          intf::Programming>)
                            lanXCvPomAccessoryWriteBit(sock);
                        }
                        break;
                      case 0xE4u:
                        if (size(dataset) == 0x0Cuz) {
                          logf('C',
                               sock,
                               "LAN_X_CV_POM_ACCESSORY_READ_BYTE",
                               dataset);
                          if constexpr (std::derived_from<Base,
                                                          intf::Programming>)
                            lanXCvPomAccessoryReadByte(
                              sock,
                              stupid_data2accessory_address(data(dataset) + 6),
                              big_endian_data2cv_address(data(dataset) + 8),
                              dataset[7uz] & 0x08u);
                        }
                        break;
                    }
                    break;
                  case DB0::LAN_X_SET_LOCO_ENTRY: goto lan_x_set_loco_entry;
                  default:
                    logf('C', sock, "LAN_X_UNKNOWN_COMMAND", dataset);
                    lanXUnknownCommand(sock);
                    break;
                }
                break;

              lan_x_set_loco_entry:
              case XHeader::LAN_X_SET_LOCO_ENTRY_LEN_2: [[fallthrough]];
              case XHeader::LAN_X_SET_LOCO_ENTRY_LEN_3: [[fallthrough]];
              case XHeader::LAN_X_SET_LOCO_ENTRY_LEN_4: [[fallthrough]];
              case XHeader::LAN_X_SET_LOCO_ENTRY_LEN_5: [[fallthrough]];
              case XHeader::LAN_X_SET_LOCO_ENTRY_LEN_6: [[fallthrough]];
              case XHeader::LAN_X_SET_LOCO_ENTRY_LEN_7: [[fallthrough]];
              case XHeader::LAN_X_SET_LOCO_ENTRY_LEN_8: [[fallthrough]];
              case XHeader::LAN_X_SET_LOCO_ENTRY_LEN_9: [[fallthrough]];
              case XHeader::LAN_X_SET_LOCO_ENTRY_LEN_10:
                if (auto const strlen{
                      dataset[4uz] -
                      std::to_underlying(XHeader::LAN_X_SET_LOCO_ENTRY_LEN_1) +
                      sizeof(char)};
                    size(dataset) == 11uz + strlen) {
                  logf('C', sock, "LAN_X_SET_LOCO_ENTRY", dataset);
                  if constexpr (std::derived_from<Base, intf::Driving>)
                    lanXSetLocoEntry(
                      sock,
                      big_endian_data2loco_address(data(dataset) + 6),
                      {.index = dataset[8uz],
                       .size = dataset[9uz],
                       .name = {
                         reinterpret_cast<char const*>(data(dataset) + 10),
                         strlen}});
                }
                break;

              case XHeader::LAN_X_GET_FIRMWARE_VERSION:
                switch (static_cast<DB0>(dataset[5uz])) {
                  case DB0::LAN_X_GET_FIRMWARE_VERSION:
                    if (size(dataset) == 0x07uz) {
                      logf('C', sock, "LAN_X_GET_FIRMWARE_VERSION", dataset);
                      lanXGetFirmwareVersion(sock);
                    }
                    break;
                  default:
                    logf('C', sock, "LAN_X_UNKNOWN_COMMAND", dataset);
                    lanXUnknownCommand(sock);
                    break;
                }
                break;

              default:
                logf('C', sock, "LAN_X_UNKNOWN_COMMAND", dataset);
                lanXUnknownCommand(sock);
                break;
            }
          }
          break;

        case Header::LAN_SET_BROADCASTFLAGS:
          if (size(dataset) == 0x08uz) {
            logf('C', sock, "LAN_SET_BROADCASTFLAGS", dataset);
            lanSetBroadcastFlags(
              sock,
              static_cast<BroadcastFlags>(
                little_endian_data2uint32(data(dataset) + 4)));
          }
          break;

        case Header::LAN_GET_BROADCASTFLAGS:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_GET_BROADCASTFLAGS", dataset);
            lanGetBroadcastFlags(sock);
          }
          break;

        case Header::LAN_GET_LOCOMODE:
          if (size(dataset) == 0x06uz) {
            logf('C', sock, "LAN_GET_LOCOMODE", dataset);
            if constexpr (std::derived_from<Base, intf::Driving>)
              lanGetLocoMode(sock,
                             big_endian_data2loco_address(data(dataset) + 4));
          }
          break;

        case Header::LAN_SET_LOCOMODE:
          if (size(dataset) == 0x07uz) {
            logf('C', sock, "LAN_SET_LOCOMODE", dataset);
            if constexpr (std::derived_from<Base, intf::Driving>)
              lanSetLocoMode(sock,
                             big_endian_data2loco_address(data(dataset) + 4),
                             static_cast<LocoInfo::Mode>(dataset[6uz]));
          }
          break;

        case Header::LAN_GET_TURNOUTMODE:
          if (size(dataset) == 0x06uz) {
            logf('C', sock, "LAN_GET_TURNOUTMODE", dataset);
            if constexpr (std::derived_from<Base, intf::Switching>)
              lanGetTurnoutMode(
                sock, big_endian_data2accessory_address(data(dataset) + 4));
          }
          break;

        case Header::LAN_SET_TURNOUTMODE:
          if (size(dataset) == 0x07uz) {
            logf('C', sock, "LAN_SET_TURNOUTMODE", dataset);
            if constexpr (std::derived_from<Base, intf::Switching>)
              lanSetTurnoutMode(
                sock,
                big_endian_data2accessory_address(data(dataset) + 4),
                static_cast<TurnoutInfo::Mode>(dataset[6uz]));
          }
          break;

        case Header::LAN_RMBUS_GETDATA:
          if (size(dataset) == 0x05uz) {
            logf('C', sock, "LAN_RMBUS_GETDATA", dataset);
            if constexpr (std::derived_from<Base, intf::RBus>)
              lanRmBusGetData(sock);
          }
          break;

        case Header::LAN_RMBUS_PROGRAMMODULE:
          if (size(dataset) == 0x05uz) {
            logf('C', sock, "LAN_RMBUS_PROGRAMMODULE", dataset);
            if constexpr (std::derived_from<Base, intf::RBus>)
              lanRmBusProgramModule(sock);
          }
          break;

        case Header::LAN_SYSTEMSTATE_GETDATA:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_SYSTEMSTATE_GETDATA", dataset);
            lanSystemStateGetData(sock);
          }
          break;

        case Header::LAN_RAILCOM_GETDATA:
          // Deprecated version of polling RailCom data of next loco
          // https://github.com/OpenRemise/Z21/issues/1
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_RAILCOM_GETDATA", dataset);
            if constexpr (std::derived_from<Base, intf::RailCom>)
              lanRailComGetData(sock, 0u);
          } else if (size(dataset) == 0x07uz) {
            logf('C', sock, "LAN_RAILCOM_GETDATA", dataset);
            if constexpr (std::derived_from<Base, intf::RailCom>) {
              auto const type{dataset[4uz]};
              lanRailComGetData(
                sock,
                type ? little_endian_data2loco_address(data(dataset) + 5) : 0u);
            }
          }
          break;

        case Header::LAN_LOCONET_FROM_LAN:
          if (size(dataset) > 0x04uz) {
            logf('C', sock, "LAN_LOCONET_FROM_LAN", dataset);
            if constexpr (std::derived_from<Base, intf::LocoNet>)
              lanLocoNetFromLan(sock);
          }
          break;

        case Header::LAN_LOCONET_DISPATCH_ADDR:
          if (size(dataset) == 0x06uz) {
            logf('C', sock, "LAN_LOCONET_DISPATCH_ADDR", dataset);
            if constexpr (std::derived_from<Base, intf::LocoNet>)
              lanLocoNetDispatchAddr(sock);
          }
          break;

        case Header::LAN_LOCONET_DETECTOR:
          if (size(dataset) == 0x07uz) {
            logf('C', sock, "LAN_LOCONET_DETECTOR", dataset);
            if constexpr (std::derived_from<Base, intf::LocoNet>)
              lanLocoNetDetector(sock);
          }
          break;

        case Header::LAN_CAN_DETECTOR:
          if (size(dataset) == 0x07uz) {
            logf('C', sock, "LAN_CAN_DETECTOR", dataset);
            if constexpr (std::derived_from<Base, intf::Can>)
              lanCanDetector(sock);
          }
          break;

        case Header::LAN_CAN_DEVICE_GET_DESCRIPTION:
          if (size(dataset) == 0x06uz) {
            logf('C', sock, "LAN_CAN_DEVICE_GET_DESCRIPTION", dataset);
            if constexpr (std::derived_from<Base, intf::Can>)
              lanCanDeviceGetDescription(sock);
          }
          break;

        case Header::LAN_CAN_DEVICE_SET_DESCRIPTION:
          if (size(dataset) == 0x16uz) {
            logf('C', sock, "LAN_CAN_DEVICE_SET_DESCRIPTION", dataset);
            if constexpr (std::derived_from<Base, intf::Can>)
              lanCanDeviceSetDescription(sock);
          }
          break;

        case Header::LAN_CAN_BOOSTER_SET_TRACKPOWER:
          if (size(dataset) == 0x07uz) {
            logf('C', sock, "LAN_CAN_BOOSTER_SET_TRACKPOWER", dataset);
            if constexpr (std::derived_from<Base, intf::Can>)
              lanCanBoosterSetTrackPower(sock);
          }
          break;

        case Header::LAN_FAST_CLOCK_CONTROL:
          logf('C', sock, "LAN_FAST_CLOCK_CONTROL", dataset);
          lanFastClockControl(sock);
          break;

        case Header::LAN_FAST_CLOCK_SETTINGS_GET:
          if (size(dataset) == 0x05uz) {
            logf('C', sock, "LAN_FAST_CLOCK_SETTINGS_GET", dataset);
            lanFastClockSettingsGet(sock);
          }
          break;

        case Header::LAN_FAST_CLOCK_SETTINGS_SET:
          logf('C', sock, "LAN_FAST_CLOCK_SETTINGS_SET", dataset);
          lanFastClockSettingsSet(sock);
          break;

        case Header::LAN_BOOSTER_SET_POWER:
          if (size(dataset) == 0x06uz) {
            logf('C', sock, "LAN_BOOSTER_SET_POWER", dataset);
            lanBoosterSetPower(sock);
          }
          break;

        case Header::LAN_BOOSTER_GET_DESCRIPTION:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_BOOSTER_GET_DESCRIPTION", dataset);
            lanBoosterGetDescription(sock);
          }
          break;

        case Header::LAN_BOOSTER_SET_DESCRIPTION:
          if (size(dataset) == 0x24uz) {
            logf('C', sock, "LAN_BOOSTER_SET_DESCRIPTION", dataset);
            lanBoosterSetDescription(sock);
          }
          break;

        case Header::LAN_BOOSTER_SYSTEMSTATE_GETDATA:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_BOOSTER_SYSTEMSTATE_GETDATA", dataset);
            lanBoosterSystemStateGetData(sock);
          }
          break;

        case Header::LAN_DECODER_GET_DESCRIPTION:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_DECODER_GET_DESCRIPTION", dataset);
            lanDecoderGetDescription(sock);
          }
          break;

        case Header::LAN_DECODER_SET_DESCRIPTION:
          if (size(dataset) == 0x24uz) {
            logf('C', sock, "LAN_DECODER_SET_DESCRIPTION", dataset);
            lanDecoderSetDescription(sock);
          }
          break;

        case Header::LAN_DECODER_SYSTEMSTATE_GETDATA:
          if (size(dataset) == 0x04uz) {
            logf('C', sock, "LAN_DECODER_SYSTEMSTATE_GETDATA", dataset);
            lanDecoderSystemStateGetData(sock);
          }
          break;

        case Header::LAN_ZLINK_GET_HWINFO:
          if (size(dataset) == 0x05uz) {
            logf('C', sock, "LAN_ZLINK_GET_HWINFO", dataset);
            if constexpr (std::derived_from<Base, intf::ZLink>)
              lanZLinkGetHwInfo(sock);
          }
          break;

        default:
          logf('C', sock, "LAN_X_UNKNOWN_COMMAND", dataset);
          lanXUnknownCommand(sock);
          break;
      }

      client.datasets.pop_front();
    }

    return ++it;
  }

  /// \todo document 34472
  Clients::iterator executeBootloader(Clients::iterator it) {
    auto& [sock, client]{*it};

    while (!empty(client.datasets)) {
      auto& dataset{client.datasets.front()};
      decode(dataset);

      switch (dataset[2uz]) {
        case 0x01u:
          switch (dataset[3uz]) {
            case 0x00u:
              if (size(dataset) == 8uz) {
                logf('C', sock, "BL_GET_INFO", dataset);
                if constexpr (std::derived_from<Base, intf::Bootloader>)
                  blGetInfo(sock, dataset);
              }
              break;
            case 0x02u:
              if (size(dataset) == 48uz) {
                logf('C', sock, "BL_DISCOVERY", dataset);
                if constexpr (std::derived_from<Base, intf::Bootloader>)
                  blDiscovery(sock, dataset);
              }
              break;
          }
          break;
        case 0x81u:
          if (dataset[3uz] == 0x01u && size(dataset) == 16uz &&
              little_endian_data2uint32(begin(dataset) + 8) == 0u &&
              little_endian_data2uint32(begin(dataset) + 12) == 6u) {
            logf('C', sock, "BL_READ_MAC", dataset);
            if constexpr (std::derived_from<Base, intf::Bootloader>)
              blReadMac(sock, dataset);
          }
          break;
        case 0x82u:
          if (dataset[3uz] == 0x01u && size(dataset) == 16uz &&
              little_endian_data2uint32(begin(dataset) + 8) == 0u &&
              little_endian_data2uint32(begin(dataset) + 12) == 12u) {
            logf('C', sock, "BL_READ_IP_SETTINGS", dataset);
            if constexpr (std::derived_from<Base, intf::Bootloader>)
              blReadIpSettings(sock, dataset);
          }
          break;
        case 0x83u:
          if (dataset[3uz] == 0x01u && size(dataset) == 16uz &&
              little_endian_data2uint32(begin(dataset) + 8) == 0u &&
              little_endian_data2uint32(begin(dataset) + 12) == 63u) {
            logf('C', sock, "BL_READ_CONTROL_BLOCK", dataset);
            if constexpr (std::derived_from<Base, intf::Bootloader>)
              blReadControlBlock(sock, dataset);
          }
          break;
        case 0x84u:
          if (dataset[3uz] == 0x01u && size(dataset) == 16uz &&
              little_endian_data2uint32(begin(dataset) + 8) == 0u &&
              little_endian_data2uint32(begin(dataset) + 12) == 32u) {
            logf('C', sock, "BL_READ_DESCRIPTION", dataset);
            if constexpr (std::derived_from<Base, intf::Bootloader>)
              blReadDescription(sock, dataset);
          }
          break;
      }

      client.datasets.pop_front();
    }

    return ++it;
  }

  /// \todo document
  void fillBlInfo(std::span<uint8_t, 104uz> info) {
    auto const bl_info{this->info()};
    auto const hw_info{this->hwInfo()};
    uint32_2little_endian_data(std::to_underlying(hw_info.fw_version),
                               begin(info));
    uint32_2little_endian_data(std::to_underlying(hw_info.hw_type),
                               begin(info) + 0x04);
    uint16_2little_endian_data(bl_info.mode, begin(info) + 0x08);
    uint16_2little_endian_data(bl_info.boot_code_version, begin(info) + 0x0A);
    uint32_2little_endian_data(bl_info.part_id, begin(info) + 0x0C);
    std::ranges::copy(bl_info.device_serial_number, begin(info) + 0x10);
    uint32_2little_endian_data(bl_info.global_error, begin(info) + 0x20);
    std::ranges::copy(bl_info.program_flash_signature, begin(info) + 0x24);
    std::ranges::copy(bl_info.program_flash_settings, begin(info) + 0x34);
    std::ranges::copy(bl_info.spi_flash_data_signature, begin(info) + 0x3C);
    std::ranges::copy(bl_info.spi_flash_data_settings, begin(info) + 0x4C);
    uint32_2little_endian_data(bl_info.spi_flash_id, begin(info) + 0x54);
    uint32_2little_endian_data(bl_info.eeprom_size, begin(info) + 0x58);
    uint32_2little_endian_data(bl_info.internal_flash_size, begin(info) + 0x5C);
    uint32_2little_endian_data(bl_info.internal_flash_block_size,
                               begin(info) + 0x60);
    uint32_2little_endian_data(bl_info.internal_flash_start_address,
                               begin(info) + 0x64);
  }

  /// \todo document
  void logf(auto&&...) requires(!std::derived_from<Base, intf::Logging>)
  {}

  /// \todo document
  void logf(char c,
            Socket const& sock,
            char const* str,
            std::span<uint8_t const> dataset = {},
            auto&&... ts) requires(std::derived_from<Base, intf::Logging>)
  {
    static constexpr auto max_ip4_strlen{16uz};
    // static constexpr auto max_ip6_strlen{46uz};
    static constexpr auto len_post_prefix{sizeof(c) + sizeof(' ')};
    static constexpr auto len_post_ip{len_post_prefix + max_ip4_strlen +
                                      sizeof(' ')};
    static constexpr auto len_post_cmd{len_post_ip + 37uz + sizeof(' ')};

    // Single character identifying 'C'lient or 'S'erver message
    static std::array<char, 1024uz> buffer;
    buffer[0uz] = c;
    buffer[1uz] = ' ';

    // IP
    sockaddr_in const* sin{reinterpret_cast<sockaddr_in const*>(&sock.addr)};
    inet_ntop(sock.addr.ss_family,
              &sin->sin_addr.s_addr,
              data(buffer) + len_post_prefix,
              size(buffer) - len_post_prefix);
    size_t len{strlen(data(buffer))};
    while (len < len_post_ip) buffer[len++] = ' ';

    // Command
    len += static_cast<size_t>(
      snprintf(data(buffer) + len, size(buffer) - len, "%s ", str));
    while (len < len_post_cmd) buffer[len++] = ' ';

    // Data
    for (auto const byte : dataset)
      len += static_cast<size_t>(
        snprintf(data(buffer) + len, size(buffer) - len, "%02X ", byte));

    // Additional arguments
    if constexpr (sizeof...(ts) > 0uz)
      snprintf(data(buffer) + len,
               size(buffer) - len,
               std::forward<decltype(ts)>(ts)...);

    // Terminate
    buffer[len] = '\0';

    this->log(data(buffer));
  }

  Clients _clients;
  ztl::inplace_deque<Socket const*, Z21_SERVER_MAX_LOCO_ADDRESSES_PER_CLIENT>
    _cv_request_deque{};
};

} // namespace z21::server
