#include "MissionControl.h"
#include "Config.h"
#include "Telemetry.h"
#include <cassert>
#include <cstdio>
using namespace MissionControl;
static uint32_t t;
static void tick(uint16_t battery,int32_t alt,bool valid=true,uint8_t hour=12,bool utc=true,uint16_t sats=4) {
    t+=5000;
    sampleEnergy(battery,t);
    sampleNavigation({valid,utc,sats,alt,hour,t,t},t);
    evaluate(t);
}
static void start() { t=0; begin(Context{},true,false,t); initialized(); sampleEnergy(410,t); evaluate(t); assert(mode()==PRELAUNCH); }
static void climb() { tick(410,60000); for(int i=1;i<=12;++i) tick(410,60000+i*2500); assert(mode()==CLIMB); }
static void descent() { for(int i=1;i<=10;++i) tick(410,90000-i*2500); assert(mode()==DESCENT); }
static void land() { for(int i=0;i<15;++i) tick(410,65000); assert(mode()==LANDED); }
int main() {
    start(); climb(); descent(); land();
    tick(410,65000,true,21); assert(mode()==NIGHT); assert(!transmit_now(NIGHT,t));
    tick(410,65000,true,11,false); assert(mode()==NIGHT);
    tick(410,65000,true,11); assert(mode()==SAFE);
    for(int i=0;i<8;++i) tick(410,65000,true,11);
    assert(mode()==LANDED); puts("PASS nominal, night, invalid UTC, morning recovery");
    start(); climb(); tick(390,90000); assert(mode()==SAFE);
    for(int i=0;i<10;++i) tick(401,90000+i*2500);
    assert(mode()==SAFE);
    for(int i=0;i<6;++i) tick(402,115000+i*2500);
    assert(mode()==SAFE);
    tick(402,130000); assert(mode()==RECOVERY); tick(410,132500); assert(mode()==CLIMB);
    puts("PASS energy thresholds and persistence");
    start(); climb(); descent();
    for(int i=0;i<20;++i) tick(410,65000,false);
    assert(mode()==DESCENT); for(int i=0;i<10;++i) tick(410,65000,true,12,true,3);
    assert(mode()==DESCENT); land(); puts("PASS invalid and insufficient GNSS cannot confirm landing");
    Context c=context(); begin(c,false,false,t); initialized(); sampleEnergy(410,t); evaluate(t); assert(mode()==SAFE);
    for(int i=0;i<9;++i) tick(410,65000,false,12,true);
    assert(mode()==LANDED); puts("PASS reset after landing with persisted context");
    begin(Context{},false,true,t); initialized(); sampleEnergy(410,t); evaluate(t);
    for(int i=0;i<20;++i) tick(410,65000);
    assert(mode()==SAFE && !transmit_now(SAFE,t)); puts("PASS invalid context quarantine");
    t=0; begin(Context{},true,false,t); initialized(); sampleEnergy(390,t); evaluate(t); assert(mode()==SAFE);
    for(int i=0;i<10;++i) tick(410,60000);
    assert(mode()==PRELAUNCH); puts("PASS low battery on first boot can recover to prelaunch");
    start(); climb(); uint32_t entered=t; // timing from entry, not from last observation
    while(!transmit_now(CLIMB,t)) tick(410,90000+(t-entered)/2);
    assert(choose_power(t)==20); transmissionAttempted(20,t);
    assert(!transmit_now(CLIMB,t));
    t=entered+700000; sampleEnergy(410,t); assert(transmit_now(CLIMB,t)); assert(choose_power(t)==30);
    puts("PASS climb transmission intervals and high power selection");
    assert(sizeof(DATA)==51); assert(legacyAltitude(-50)==0);
    puts("PASS legacy wire size and signed altitude handling");
}
