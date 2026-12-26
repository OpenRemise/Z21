#pragma once

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QSlider>
#include <tuple>
#include <z21/z21.hpp>

// Adjustable Z21 settings
class Settings : public QWidget {
  Q_OBJECT

public:
  explicit Settings(QWidget* parent = nullptr);
  ~Settings();

public slots:
  z21::CommonSettings commonSettings();
  void commonSettings(z21::CommonSettings const& common_settings);
  z21::MmDccSettings mmDccSettings();
  void mmDccSettings(z21::MmDccSettings const& mm_dcc_settings);

private:
  void initCommonWidgets();
  void initMmDccWidgets();

  z21::CommonSettings::KeyStopModeFlags commonKeyStopModeFlags() const;
  void commonKeyStopModeFlags(z21::CommonSettings::KeyStopModeFlags flags);
  z21::CommonSettings::ExtFlags commonExtFlags() const;
  void commonExtFlags(z21::CommonSettings::ExtFlags flags);
  z21::CommonSettings::BusFlags commonBusFlags() const;
  void commonBusFlags(z21::CommonSettings::BusFlags flags);

  z21::MmDccSettings::Flags mmDccFlags() const;
  void mmDccFlags(z21::MmDccSettings::Flags flags);

  struct {
    QCheckBox* enable_railcom_checkbox{new QCheckBox};
    QCheckBox* enable_bit_modify_on_long_address_checkbox{new QCheckBox};
    QComboBox* key_stop_mode_combobox{new QComboBox};
    QCheckBox* key_stop_mode_checkbox{new QCheckBox};
    QComboBox* programming_type_combobox{new QComboBox};
    QCheckBox* enable_loconet_current_source_checkbox{new QCheckBox};
    QComboBox* loconet_fast_clock_rate_combobox{new QComboBox};
    uint8_t loconet_fast_clock_rate{};
    QComboBox* loconet_mode_combobox{new QComboBox};
    struct {
      QCheckBox* disable_turnout_timeout_checkbox{new QCheckBox};
      QCheckBox* disable_turnout_auto_deact_checkbox{new QCheckBox};
      QCheckBox* accessory_start_group1_checkbox{new QCheckBox};
      QCheckBox* dcc_sniffer_checkbox{new QCheckBox};
      QCheckBox* dcc_sniffer_speed_step28_checkbox{new QCheckBox};
      QCheckBox* rbus_as_xbus2_checkbox{new QCheckBox};
      QCheckBox* invert_accessory_red_green_checkbox{new QCheckBox};
    } ext_flags;
    QComboBox* purging_time_combobox{new QComboBox};
    struct {
      QCheckBox* disable_emulate_rm_checkbox{new QCheckBox};
      QCheckBox* disable_emulate_ln_checkbox{new QCheckBox};
      QCheckBox* enable_emulate_lissy_checkbox{new QCheckBox};
      QCheckBox* xbus_use_fallback_version_checkbox{new QCheckBox};
      QCheckBox* xbus_forwarding_rbus_checkbox{new QCheckBox};
      QCheckBox* bus_only_accessories_checkbox{new QCheckBox};
    } bus_flags;
  } _common;

  struct {
    QLabel* startup_reset_package_count_label{new QLabel};
    QSlider* startup_reset_package_count_slider{new QSlider{Qt::Horizontal}};
    QLabel* continue_reset_package_count_label{new QLabel};
    QSlider* continue_reset_package_count_slider{new QSlider{Qt::Horizontal}};
    QLabel* program_package_count_label{new QLabel};
    QSlider* program_package_count_slider{new QSlider{Qt::Horizontal}};
    QLabel* bit_verify_to_one_label{new QLabel};
    QSlider* bit_verify_to_one_slider{new QSlider{Qt::Horizontal}};
    QLabel* short_circuit_b_bus_label{new QLabel};
    QSlider* short_circuit_b_bus_slider{new QSlider{Qt::Horizontal}};
    QLabel* short_circuit_main_track_label{new QLabel};
    QSlider* short_circuit_main_track_slider{new QSlider{Qt::Horizontal}};
    QLabel* programming_ack_current_label{new QLabel};
    QSlider* programming_ack_current_slider{new QSlider{Qt::Horizontal}};
    struct {
      QComboBox* fmt_combobox{new QComboBox};
      QCheckBox* dcc_capabilities_checkbox{new QCheckBox};
      QCheckBox* dcc_repeat_hfx_checkbox{new QCheckBox};
      QComboBox* dcc_short_combobox{new QComboBox};
    } flags;
    QLabel* main_track_voltage_label{new QLabel};
    QSlider* main_track_voltage_slider{new QSlider{Qt::Horizontal}};
    QLabel* programming_voltage_label{new QLabel};
    QSlider* programming_voltage_slider{new QSlider{Qt::Horizontal}};
  } _mm_dcc;
};
