#pragma once
#include "Telemetry.h"
namespace Sensors { void begin(); void readTemperature(DATA& data); void readBarometer(DATA& data); bool temperatureValid(uint8_t index); bool barometerValid(); }
