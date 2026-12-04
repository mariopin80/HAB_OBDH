#pragma once
#include <stdint.h>
// Legacy AVR wire format: little endian, 51 bytes, field order unchanged.
struct __attribute__((packed)) DATA {
    int32_t Latitude, Longitude;
    uint16_t Altitude, Speed, Heading;
    uint8_t Hour, Minute, Second, Day, Month;
    int16_t Year;
    uint32_t Age, HDOP;
    uint16_t Sats;
    int16_t Temp1, Temp2, Temp3, Temp_BMP180;
    int32_t Pressure;
    uint16_t Baro_Alt, Vbat, Vpv, CNT;
};
static_assert(sizeof(DATA)==51, "Legacy payload layout changed");
inline uint16_t legacyAltitude(int32_t metres) {
    return metres < 0 ? 0 : (metres > 65535L ? 65535 : static_cast<uint16_t>(metres));
}
