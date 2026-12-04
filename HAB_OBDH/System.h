#pragma once
#include <stdint.h>
namespace System { void begin(); void progress(); uint32_t now(); void sleep(bool landed); uint8_t resetCause(); bool abnormalReset(); }
