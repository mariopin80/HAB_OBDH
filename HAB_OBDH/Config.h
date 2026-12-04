#pragma once
#include <stdint.h>
// Original v4.0 pinout. A0/A1 and external 3.3 V AREF are configured in EPS.cpp.
namespace Config {
constexpr uint8_t LORA_M0=4, LORA_M1=5, COMM_TX=6, COMM_RX=7;
constexpr int8_t LORA_AUX=-1;
constexpr uint8_t GNSS_TX=9, GNSS_RX=8, CS_SD=10, ONE_WIRE_BUS=3;
constexpr uint32_t BAUD=9600;
constexpr uint16_t VBAT_MIN=390, VBAT_RECOVERY=401;
constexpr uint8_t MIN_SATELLITES=4, NIGHT_START=21, NIGHT_END=11;
constexpr uint32_t GNSS_WINDOW_MS=2000, AGE_LIMIT_MS=60000, SAMPLE_GAP_MS=15000;
constexpr uint32_t LAUNCH_CONFIRM_MS=10000, DESCENT_CONFIRM_MS=15000, LAND_CONFIRM_MS=60000, RECOVERY_CONFIRM_MS=30000;
constexpr int32_t LAUNCH_GAIN_CM=5000, DESCENT_LOSS_CM=10000;
constexpr int32_t MIN_ALT_CM=-50000, MAX_ALT_CM=4500000;
constexpr uint32_t TX_CLIMB_LOW_MS=60000, TX_CLIMB_HIGH_MS=600000, TX_DESCENT_MS=30000, TX_LANDED_MS=300000, TX_SAFE_MS=600000;
constexpr uint32_t CHECKPOINT_MS=60000;
constexpr int32_t CHECKPOINT_GAIN_CM=10000;
constexpr float SEA_LEVEL_HPA=1013.0f;
constexpr int16_t INVALID_TEMP=-1270;
}
