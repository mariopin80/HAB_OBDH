// Test the real sequencer with fake device interfaces; no hardware timing claim.
#include "MissionControl.h"
#include "TaskControl.h"
#include "System.h"
#include "EPS.h"
#include "GNSS.h"
#include "Sensors.h"
#include "COMM.h"
#include "SDCard.h"
#include "Persistence.h"
#include <cassert>
#include <cstdio>
#include <string>
using namespace MissionControl;
static uint32_t clockMs=0; static uint16_t battery=410; static int32_t altitude=60000;
static unsigned txCount=0; static uint8_t lastPower=0; static std::string trace;
namespace System { uint32_t now(){return clockMs;} void progress(){} void sleep(bool landed){trace+='Z';clockMs+=landed?8000:4000;} }
namespace EPS {void begin(){} void read(DATA& d){trace+='E';d.Vbat=battery;d.Vpv=512;} }
namespace GNSS {void begin(){} void stopListening(){} void updateAge(DATA&){} Navigation read(DATA&){trace+='G';clockMs+=2000;return {true,true,5,altitude,12,clockMs,clockMs};} }
namespace Sensors {void begin(){} void readTemperature(DATA&){trace+='T';clockMs+=750;} void readBarometer(DATA&){trace+='B';clockMs+=50;} }
namespace COMM {void begin(){} void stopListening(){} void transmit(const DATA&,uint8_t p){trace+='X';++txCount;lastPower=p;} }
namespace SDCard {bool begin(){trace+='I';return false;} bool write(const DATA&){trace+='D';return false;} }
namespace Persistence {bool checkpoint(const Context&,uint32_t){return true;} }
static void cycle(){do{TaskControl::run();}while(TaskControl::state()!=TaskControl::READ_EPS);}
int main(){
    MissionControl::begin(Context{},true,false,0); TaskControl::begin(); TaskControl::run();
    assert(TaskControl::state()==TaskControl::READ_EPS); trace.clear(); cycle(); assert(mode()==PRELAUNCH); assert(trace=="EZ");
    trace.clear(); cycle(); assert(trace=="EGTBEXZ"&&txCount==1&&lastPower==20); // second E is RF safety check
    for(int i=0;i<12;++i){altitude+=3000;cycle();} assert(mode()==CLIMB);
    unsigned before=txCount; for(int i=0;i<20;++i){altitude+=3000;cycle();} assert(txCount>before); assert(trace.find('D')!=std::string::npos);
    puts("PASS sequential acquisition and transmission despite SD initialization/write failure");
    battery=390; before=txCount; trace.clear(); cycle(); assert(mode()==SAFE&&txCount==before&&trace=="EZ");
    puts("PASS critical EPS bypasses acquisition/storage/transmission");
}
