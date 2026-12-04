#include <Arduino.h>
#include <EEPROM.h>
#include <stddef.h>
#include <string.h>
#include "Config.h"
#include "Persistence.h"
namespace Persistence {
namespace {
constexpr uint16_t MAGIC=0x4842;
constexpr uint8_t VERSION=1, COMMITTED=0xA5;
struct __attribute__((packed)) Record {
    uint16_t magic; uint8_t version; uint32_t sequence; uint8_t phase, flags;
    int32_t launchCm,maxCm; uint16_t crc; uint8_t commit;
};
static_assert(sizeof(Record)==20,"Unexpected EEPROM record size");
int8_t active=-1; Record saved={}; uint32_t lastWriteAt=0; bool quarantined=false;
uint16_t crc16(const Record& r) {
    const uint8_t* p=reinterpret_cast<const uint8_t*>(&r); uint16_t c=0xFFFF;
    for(uint8_t i=0;i<offsetof(Record,crc);++i) { c^=uint16_t(p[i])<<8; for(uint8_t j=0;j<8;++j) c=(c&0x8000)?uint16_t((c<<1)^0x1021):uint16_t(c<<1); }
    return c;
}
int address(uint8_t slot) { return slot*sizeof(Record); }
void readRecord(uint8_t slot,Record& r) { uint8_t* p=reinterpret_cast<uint8_t*>(&r); for(uint8_t i=0;i<sizeof r;++i) p[i]=EEPROM.read(address(slot)+i); }
bool erased(const Record& r) { const uint8_t* p=reinterpret_cast<const uint8_t*>(&r); for(uint8_t i=0;i<sizeof r;++i) if(p[i]!=0xFF) return false; return true; }
bool altitudeOK(int32_t a) { return a>=Config::MIN_ALT_CM&&a<=Config::MAX_ALT_CM; }
bool valid(const Record& r) {
    return r.commit==COMMITTED && r.magic==MAGIC && r.version==VERSION && r.phase>=1 && r.phase<=4 && (r.flags&~3)==0 && r.crc==crc16(r) &&
        (!(r.flags&1)||altitudeOK(r.launchCm)) && (!(r.flags&2)||altitudeOK(r.maxCm)) &&
        ((r.flags&3)!=3 || r.maxCm>=r.launchCm);
}
}
LoadResult load(MissionControl::Context& out) {
    out={}; active=-1; quarantined=false; lastWriteAt=0;
    if(EEPROM.length()<2*sizeof(Record)) { quarantined=true; return CORRUPT; }
    Record a,b; readRecord(0,a); readRecord(1,b);
    bool va=valid(a),vb=valid(b);
    // A committed record with bad CRC is not silently replaced by possibly older mission state.
    if((a.commit==COMMITTED&&!va)||(b.commit==COMMITTED&&!vb)) { quarantined=true; return CORRUPT; }
    if(!va&&!vb) { if(erased(a)&&erased(b)) return EMPTY; quarantined=true; return CORRUPT; }
    if(va&&vb && (a.sequence==b.sequence || (uint32_t(a.sequence-b.sequence)==0x80000000UL))) { quarantined=true; return CORRUPT; }
    active=va&&(!vb||int32_t(a.sequence-b.sequence)>0)?0:1; saved=active==0?a:b;
    out.phase=static_cast<MissionControl::Phase>(saved.phase); out.launchCm=saved.launchCm; out.maxCm=saved.maxCm;
    out.launchValid=saved.flags&1; out.maxValid=saved.flags&2;
    return VALID;
}
bool checkpoint(const MissionControl::Context& ctx,uint32_t now) {
    if(quarantined) return false;
    if(ctx.phase==MissionControl::UNKNOWN) return true;
    uint8_t flags=(ctx.launchValid?1:0)|(ctx.maxValid?2:0);
    bool immediate=active<0 || saved.phase!=ctx.phase || (flags&1)!=(saved.flags&1) || (ctx.launchValid&&ctx.launchCm!=saved.launchCm) || ((flags&2)&&!(saved.flags&2));
    bool maxChanged=ctx.maxValid && ctx.maxCm>saved.maxCm && (ctx.maxCm-saved.maxCm>=Config::CHECKPOINT_GAIN_CM || uint32_t(now-lastWriteAt)>=Config::CHECKPOINT_MS);
    // Both a time and a gain threshold limit writes during ascent; the periodic fallback
    // persists smaller changes too. Never write on every sample.
    if(!immediate && !(maxChanged && uint32_t(now-lastWriteAt)>=Config::CHECKPOINT_MS)) return true;
    Record r={}; r.magic=MAGIC; r.version=VERSION; r.sequence=active<0?1:saved.sequence+1;
    r.phase=ctx.phase; r.flags=flags; r.launchCm=ctx.launchCm; r.maxCm=ctx.maxCm; r.crc=crc16(r); r.commit=COMMITTED;
    uint8_t slot=active==0?1:0; int base=address(slot);
    EEPROM.update(base+offsetof(Record,commit),0); // invalidate before changing body
    const uint8_t* bytes=reinterpret_cast<const uint8_t*>(&r);
    for(uint8_t i=0;i<offsetof(Record,commit);++i) EEPROM.update(base+i,bytes[i]);
    EEPROM.update(base+offsetof(Record,commit),COMMITTED); // commit last
    Record check; readRecord(slot,check);
    if(!valid(check)||memcmp(&r,&check,sizeof r)!=0) { quarantined=true; return false; }
    active=slot; saved=r; lastWriteAt=now; return true;
}
}
