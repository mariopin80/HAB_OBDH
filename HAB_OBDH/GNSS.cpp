#include <Arduino.h>
#include <SoftwareSerial.h>
#include "Config.h"
#include "System.h"
#include "GNSS.h"
#include "NMEA.h"
namespace GNSS {
namespace {
SoftwareSerial uart(Config::GNSS_RX,Config::GNSS_TX);
bool havePosition=false; uint32_t lastPositionAt=0;
}
void begin() { uart.begin(Config::BAUD); uart.stopListening(); }
void stopListening() { uart.stopListening(); }
void updateAge(DATA& d) { d.Age=havePosition?System::now()-lastPositionAt:UINT32_MAX; }
MissionControl::Navigation read(DATA& d) {
    MissionControl::Navigation nav={};
    uart.listen(); while(uart.available()) uart.read();
    char sentence[100]; uint8_t n=0; bool collecting=false;
    uint32_t start=millis();
    while(uint32_t(millis()-start)<Config::GNSS_WINDOW_MS) {
        if(!uart.available()) continue;
        char c=char(uart.read());
        if(c=='$') { n=0; collecting=true; }
        if(!collecting) continue;
        if(c=='\r'||c=='\n') {
            sentence[n]='\0'; uint32_t now=System::now();
            if(NMEA::process(sentence,d,nav,now)) { havePosition=true; lastPositionAt=now; }
            collecting=false;
        } else if(n<sizeof(sentence)-1) sentence[n++]=c;
        else collecting=false;
    }
    uart.stopListening();
    if(!nav.positionValid) d.Sats=nav.satellites;
    updateAge(d); return nav;
}
}
