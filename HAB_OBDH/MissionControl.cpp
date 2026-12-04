#include "MissionControl.h"
#include "Config.h"
namespace MissionControl {
namespace {
Mode current; Context ctx; Navigation nav;
Phase detected;
bool initDone, freshMission, fault, epsValid, ready, energyTracking, previousValid;
uint16_t battery;
uint32_t energySince, prevAt, launchGood, descentGood, landGood, txAt, highAt;
int32_t prevAlt;
uint32_t elapsed(uint32_t now, uint32_t then) { return now-then; }
uint32_t capAdd(uint32_t a,uint32_t b) { return a+b>Config::LAND_CONFIRM_MS ? Config::LAND_CONFIRM_MS : a+b; }
void clearEvidence() { launchGood=descentGood=landGood=0; detected=UNKNOWN; }
void enter_mode(Mode m,uint32_t now) {
    current=m; txAt=highAt=now;
    if(m==SAFE) { energyTracking=false; }
    if(m>=PRELAUNCH && m<=LANDED) { ctx.phase=static_cast<Phase>(m); freshMission=false; }
    if(m==RECOVERY) detected=UNKNOWN;
}
bool phase_allowed(Phase p,uint32_t now) {
    return !critical() && detected==p && p>=ctx.phase &&
        (p!=P_LANDED || ctx.phase==P_LANDED || gnss_available(now));
}
}
void begin(const Context& restored,bool newMission,bool contextFault,uint32_t now) {
    ctx=restored; current=INITIALIZATION; nav=Navigation{}; detected=UNKNOWN;
    initDone=false; freshMission=newMission; fault=contextFault; epsValid=false; ready=false;
    energyTracking=false; previousValid=false; battery=0; prevAt=energySince=now; prevAlt=0;
    clearEvidence(); txAt=highAt=now;
}
void initialized() { initDone=true; }
void sampleEnergy(uint16_t adc,uint32_t now) {
    battery=adc; epsValid=true;
    if(!energy_recovered() || fault) energyTracking=false;
    else if(!energyTracking) { energyTracking=true; energySince=now; }
}
void setCriticalFault() { fault=true; energyTracking=false; }
bool critical() { return !epsValid || battery<=Config::VBAT_MIN || fault; }
bool energy_recovered() { return epsValid && battery>Config::VBAT_RECOVERY; }
bool gnss_available(uint32_t now) { return nav.positionValid && nav.satellites>=Config::MIN_SATELLITES && elapsed(now,nav.positionAt)<Config::AGE_LIMIT_MS; }
bool time_valid(uint32_t now) { return nav.timeValid && elapsed(now,nav.timeAt)<Config::AGE_LIMIT_MS; }
bool night_period(uint32_t now) { return time_valid(now) && (nav.hour>=Config::NIGHT_START || nav.hour<Config::NIGHT_END); }
bool recovery_allowed(uint32_t now) {
    return energy_recovered() && !fault && ready && energyTracking && elapsed(now,energySince)>=Config::RECOVERY_CONFIRM_MS &&
        !(ctx.phase==P_LANDED && (!time_valid(now)||night_period(now)));
}
void sampleNavigation(const Navigation& n,uint32_t now) {
    nav=n; ready=true; detected=ctx.phase==P_LANDED ? P_LANDED : UNKNOWN;
    const bool valid=gnss_available(now);
    const uint32_t dt=elapsed(n.positionAt,prevAt);
    const bool pair=valid && previousValid && dt>0 && dt<=Config::SAMPLE_GAP_MS;
    // Exact integer equivalents of delta*1000 > 100*dt etc.
    // Altitudes are bounded to [-50000,4500000] cm; dt <= 15000 ms.
    const int32_t delta=pair ? n.altitudeCm-prevAlt : 0;
    const int32_t riseLimit=pair ? int32_t(dt/10) : 0;
    const int32_t fallLimit=pair ? int32_t((dt+9)/10) : 0;
    const int32_t stableLimit=pair ? int32_t(dt/20) : 0;
    const bool rising=pair && delta>riseLimit;
    const bool falling=pair && delta<=-fallLimit;
    const bool stable=pair && delta>=-stableLimit && delta<=stableLimit;
    if(valid) {
        if(!ctx.launchValid && (ctx.phase==P_PRELAUNCH || (freshMission && ctx.phase==UNKNOWN))) { ctx.launchCm=n.altitudeCm; ctx.launchValid=true; }
        if(!ctx.maxValid || n.altitudeCm>ctx.maxCm) { ctx.maxCm=n.altitudeCm; ctx.maxValid=true; }
        launchGood=rising && ctx.launchValid && n.altitudeCm>=ctx.launchCm+Config::LAUNCH_GAIN_CM ? capAdd(launchGood,dt):0;
        descentGood=falling && ctx.maxValid && n.altitudeCm+Config::DESCENT_LOSS_CM<=ctx.maxCm ? capAdd(descentGood,dt):0;
        landGood=stable && ctx.phase>=P_CLIMB && (ctx.phase>=P_DESCENT || (ctx.maxValid && n.altitudeCm+Config::DESCENT_LOSS_CM<=ctx.maxCm)) ? capAdd(landGood,dt):0;
        if(ctx.phase!=P_LANDED) {
            if(landGood>=Config::LAND_CONFIRM_MS) detected=P_LANDED;
            else if(descentGood>=Config::DESCENT_CONFIRM_MS || (ctx.phase==P_DESCENT && falling)) detected=P_DESCENT;
            else if(ctx.phase<=P_CLIMB && (launchGood>=Config::LAUNCH_CONFIRM_MS || (ctx.phase==P_CLIMB && rising))) detected=P_CLIMB;
            else if(ctx.phase<=P_PRELAUNCH && stable && ctx.launchValid && n.altitudeCm<=ctx.launchCm+1000) detected=P_PRELAUNCH;
        }
        prevAlt=n.altitudeCm; prevAt=n.positionAt;
    } else { launchGood=descentGood=landGood=0; }
    previousValid=valid;
}
bool launch_ok(uint32_t now) { return !critical() && gnss_available(now) && launchGood>=Config::LAUNCH_CONFIRM_MS; }
bool descent_ok(uint32_t now) { return !critical() && gnss_available(now) && descentGood>=Config::DESCENT_CONFIRM_MS; }
bool landing_ok(uint32_t now) { return !critical() && gnss_available(now) && landGood>=Config::LAND_CONFIRM_MS; }
void evaluate(uint32_t now) {
    if(previousValid && elapsed(now,prevAt)>Config::SAMPLE_GAP_MS) { previousValid=false; clearEvidence(); if(ctx.phase==P_LANDED) detected=P_LANDED; }
    // T01–T17: only one mission transition per evaluation; SAFE has priority.
    switch(current) {
    case INITIALIZATION: if(initDone) enter_mode(freshMission && ctx.phase==UNKNOWN && !critical() ? PRELAUNCH:SAFE,now); break;
    case PRELAUNCH: if(critical()) enter_mode(SAFE,now); else if(launch_ok(now)) enter_mode(CLIMB,now); break;
    case CLIMB: if(critical()) enter_mode(SAFE,now); else if(descent_ok(now)) enter_mode(DESCENT,now); break;
    case DESCENT: if(critical()) enter_mode(SAFE,now); else if(landing_ok(now)) enter_mode(LANDED,now); break;
    case LANDED: if(critical()) enter_mode(SAFE,now); else if(night_period(now)) enter_mode(NIGHT,now); break;
    case NIGHT: if(critical() || (time_valid(now)&&!night_period(now))) enter_mode(SAFE,now); break;
    case SAFE: if(recovery_allowed(now)) enter_mode(RECOVERY,now); break;
    case RECOVERY:
        if(critical()) enter_mode(SAFE,now);
        else if(phase_allowed(P_PRELAUNCH,now)) enter_mode(PRELAUNCH,now);
        else if(phase_allowed(P_CLIMB,now)) enter_mode(CLIMB,now);
        else if(phase_allowed(P_DESCENT,now)) enter_mode(DESCENT,now);
        else if(phase_allowed(P_LANDED,now)) enter_mode(LANDED,now);
        break;
    default: setCriticalFault(); enter_mode(SAFE,now); break;
    }
}
Mode mode() { return current; }
const Context& context() { return ctx; }
bool safe_beacon_allowed(uint32_t now) { return !critical() && (ctx.phase!=P_LANDED || (time_valid(now)&&!night_period(now))); }
bool safeBeaconDue(uint32_t now) { return current==SAFE && elapsed(now,txAt)>=Config::TX_SAFE_MS; }
bool transmit_now(Mode cycleMode,uint32_t now) {
    if(current!=cycleMode || critical()) return false;
    switch(current) {
    case PRELAUNCH: return true;
    case CLIMB: return elapsed(now,txAt)>=Config::TX_CLIMB_LOW_MS || elapsed(now,highAt)>=Config::TX_CLIMB_HIGH_MS;
    case DESCENT: return elapsed(now,txAt)>=Config::TX_DESCENT_MS;
    case LANDED: return elapsed(now,txAt)>=Config::TX_LANDED_MS && time_valid(now) && !night_period(now);
    case SAFE: return safeBeaconDue(now) && safe_beacon_allowed(now);
    default: return false;
    }
}
uint8_t choose_power(uint32_t now) { return current==DESCENT || current==LANDED || (current==CLIMB && elapsed(now,highAt)>=Config::TX_CLIMB_HIGH_MS) ? 30:20; }
void transmissionAttempted(uint8_t power,uint32_t now) { txAt=now; if(power==30) highAt=now; }
bool read_gnss_now(Mode m) { return m!=INITIALIZATION && (!critical() || (m==SAFE && battery>Config::VBAT_MIN)); }
bool read_sensors_now(Mode m,bool due) { return m==PRELAUNCH || m==CLIMB || m==DESCENT || m==LANDED || m==NIGHT || (m==SAFE && due); }
bool store_now(Mode m) { return m==CLIMB || m==DESCENT || m==NIGHT; }
}
