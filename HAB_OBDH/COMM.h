#pragma once
#include "Telemetry.h"
namespace COMM { void begin(); void transmit(const DATA& data,uint8_t power); void stopListening(); }
