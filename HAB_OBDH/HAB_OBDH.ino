// HAB OBDH - IFSP Boituva - v6.0.0-alpha.2
// Modular refactoring of v4.0 (Prof. Mario Pin), based on UPPAAL baseline 5.8.1.
// Prototype: not released for flight. External 3.3 V AREF requires modified board.
#include "System.h"
#include "MissionControl.h"
#include "Persistence.h"
#include "TaskControl.h"

void setup() {
    System::begin();
    MissionControl::Context context={};
    const Persistence::LoadResult result=Persistence::load(context);
    const bool fresh=result==Persistence::EMPTY && !System::abnormalReset();
    const bool fault=result==Persistence::CORRUPT || (result==Persistence::EMPTY && !fresh);
    MissionControl::begin(context,fresh,fault,System::now());
    TaskControl::begin();
}

void loop() {
    TaskControl::run();
}
