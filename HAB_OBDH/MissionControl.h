#pragma once
#include <stdint.h>
namespace MissionControl {
// Values deliberately match the UPPAAL M_* and P_* declarations.
enum Mode : uint8_t { INITIALIZATION=0, PRELAUNCH=1, CLIMB=2, DESCENT=3, LANDED=4, SAFE=5, RECOVERY=6, NIGHT=7 };
enum Phase : uint8_t { UNKNOWN=0, P_PRELAUNCH=1, P_CLIMB=2, P_DESCENT=3, P_LANDED=4 };
struct Context { Phase phase; int32_t launchCm, maxCm; bool launchValid, maxValid; };
struct Navigation { bool positionValid, timeValid; uint16_t satellites; int32_t altitudeCm; uint8_t hour; uint32_t positionAt, timeAt; };
void begin(const Context& restored, bool newMission, bool contextFault, uint32_t now);
void initialized();
void sampleEnergy(uint16_t adc, uint32_t now);
void sampleNavigation(const Navigation& nav, uint32_t now);
void setCriticalFault();
void evaluate(uint32_t now);
Mode mode();
const Context& context();
bool critical();
bool energy_recovered();
bool gnss_available(uint32_t now);
bool time_valid(uint32_t now);
bool night_period(uint32_t now);
bool recovery_allowed(uint32_t now);
bool launch_ok(uint32_t now);
bool descent_ok(uint32_t now);
bool landing_ok(uint32_t now);
bool safe_beacon_allowed(uint32_t now);
bool transmit_now(Mode cycleMode, uint32_t now);
uint8_t choose_power(uint32_t now);
void transmissionAttempted(uint8_t power, uint32_t now);
bool safeBeaconDue(uint32_t now);
bool read_gnss_now(Mode cycleMode);
bool read_sensors_now(Mode cycleMode, bool beaconDue);
bool store_now(Mode cycleMode);
}
