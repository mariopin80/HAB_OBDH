#include "TaskControl.h"
#include "Config.h"
#include "System.h"
#include "MissionControl.h"
#include "EPS.h"
#include "GNSS.h"
#include "COMM.h"
#include "Sensors.h"
#include "SDCard.h"
#include "Persistence.h"
#include "Telemetry.h"
namespace TaskControl {
namespace {
State task=INIT_SD;
MissionControl::Mode cycleMode=MissionControl::INITIALIZATION;
DATA data={}; bool beaconDue=false;
void checkpoint() { if(!Persistence::checkpoint(MissionControl::context(),System::now())) MissionControl::setCriticalFault(); }
void sampleEPS() { EPS::read(data); MissionControl::sampleEnergy(data.Vbat,System::now()); }
}
void begin() {
    data=DATA{}; data.Age=UINT32_MAX; data.Temp1=data.Temp2=data.Temp3=data.Temp_BMP180=Config::INVALID_TEMP;
    EPS::begin(); COMM::begin(); System::progress(); GNSS::begin(); Sensors::begin(); System::progress();
    task=INIT_SD; cycleMode=MissionControl::INITIALIZATION;
}
State state() { return task; }
void run() {
    // One completed task per invocation. Never refresh WDT inside a blocked driver.
    switch(task) {
    case INIT_SD: SDCard::begin(); task=READ_EPS; break;
    case READ_EPS:
        cycleMode=MissionControl::mode(); sampleEPS(); beaconDue=MissionControl::safeBeaconDue(System::now());
        if(MissionControl::read_gnss_now(cycleMode)) task=READ_GNSS;
        else { if(cycleMode==MissionControl::INITIALIZATION) MissionControl::initialized(); task=EVALUATE; }
        break;
    case READ_GNSS: {
        MissionControl::Navigation n=GNSS::read(data);
        MissionControl::sampleNavigation(n,System::now()); checkpoint();
        task=MissionControl::read_sensors_now(cycleMode,beaconDue)?READ_TEMP:EVALUATE;
        break;
    }
    case READ_TEMP: Sensors::readTemperature(data); task=READ_BARO; break;
    case READ_BARO: Sensors::readBarometer(data); task=MissionControl::store_now(cycleMode)?STORE_DATA:EVALUATE; break;
    case STORE_DATA: GNSS::updateAge(data); SDCard::write(data); ++data.CNT; task=EVALUATE; break;
    case EVALUATE:
        MissionControl::evaluate(System::now()); checkpoint();
        // A failed durable write is a safety fault, not a reason to send a nominal packet.
        if(MissionControl::critical() && MissionControl::mode()!=MissionControl::SAFE) MissionControl::evaluate(System::now());
        task=TRANSMIT; break;
    case TRANSMIT:
        // Recheck energy immediately before RF: additional protection beyond abstract model.
        if(MissionControl::transmit_now(cycleMode,System::now())) {
            sampleEPS();
            if(MissionControl::transmit_now(cycleMode,System::now())) {
                uint8_t power=MissionControl::choose_power(System::now()); GNSS::updateAge(data);
                MissionControl::transmissionAttempted(power,System::now()); COMM::transmit(data,power);
            } else if(MissionControl::critical()) MissionControl::evaluate(System::now());
        }
        task=SLEEP; break;
    case SLEEP:
        GNSS::stopListening(); COMM::stopListening(); System::sleep(MissionControl::mode()==MissionControl::LANDED);
        task=READ_EPS; break;
    default: MissionControl::setCriticalFault(); MissionControl::evaluate(System::now()); task=SLEEP; break;
    }
    System::progress();
}
}
