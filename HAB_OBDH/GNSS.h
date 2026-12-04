#pragma once
#include "Telemetry.h"
#include "MissionControl.h"
namespace GNSS {
void begin(); void stopListening();
MissionControl::Navigation read(DATA& data);
void updateAge(DATA& data);
}
