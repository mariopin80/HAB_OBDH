#pragma once
#include "MissionControl.h"
namespace Persistence {
enum LoadResult : uint8_t { EMPTY, VALID, CORRUPT };
LoadResult load(MissionControl::Context& out);
// Save only phase changes, new altitude reference, and spaced maximum-altitude checkpoints.
bool checkpoint(const MissionControl::Context& ctx,uint32_t now);
}
