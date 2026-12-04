#include "EEPROM.h"
#include "Persistence.h"
#include <cassert>
#include <cstdio>
FakeEEPROM EEPROM;
using namespace MissionControl;
using namespace Persistence;
int main(){
    Context x={}; assert(load(x)==EMPTY);
    Context c={P_PRELAUNCH,60000,60000,true,true}; assert(checkpoint(c,0)); assert(load(x)==VALID&&x.phase==P_PRELAUNCH);
    c.phase=P_CLIMB; c.maxCm=120000; assert(checkpoint(c,1000)); assert(load(x)==VALID&&x.phase==P_CLIMB&&x.maxCm==120000);
    int before=EEPROM.writes; assert(checkpoint(c,2000)); assert(EEPROM.writes==before);
    c.maxCm=130000; assert(checkpoint(c,10000)); assert(EEPROM.writes==before);
    assert(checkpoint(c,70000)); assert(EEPROM.writes>before); assert(load(x)==VALID&&x.maxCm==130000);
    puts("PASS blank EEPROM, restore phase, no redundant writes, spaced checkpoints");
    // Interrupt the next record at every changed-byte boundary. The old record remains valid
    // until the commit completes; no torn record may be accepted as a new context.
    FakeEEPROM snapshot=EEPROM; c.phase=P_DESCENT;
    assert(checkpoint(c,80000)); int changes=EEPROM.writes-snapshot.writes;
    for(int i=0;i<changes;++i){ EEPROM=snapshot; assert(load(x)==VALID); EEPROM.abortAt=EEPROM.writes+i;
        try{checkpoint(c,80000);assert(false);}catch(const FakeEEPROM::Interrupted&){}
        EEPROM.abortAt=-1; assert(load(x)==VALID&&x.phase==P_CLIMB);
    }
    puts("PASS interrupted EEPROM write at every changed-byte boundary");
    EEPROM=snapshot; assert(load(x)==VALID); assert(checkpoint(c,80000)); assert(load(x)==VALID&&x.phase==P_DESCENT);
    // Both slots are committed. Damage a CRC-covered byte in either slot.
    EEPROM.data[10]^=1; assert(load(x)==CORRUPT); assert(!checkpoint(c,90000));
    puts("PASS CRC corruption quarantine");
}
