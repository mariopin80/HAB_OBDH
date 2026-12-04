#include <Arduino.h>
#include <avr/io.h>
#include <avr/wdt.h>
#include <LowPower.h>
#include "System.h"
// Capture reset flags before C++ initialization (bootloader may already have cleared MCUSR).
uint8_t reset_flags __attribute__((section(".noinit")));
void capture_reset(void) __attribute__((naked,used,section(".init3")));
void capture_reset(void) { reset_flags=MCUSR; MCUSR=0; wdt_disable(); }
namespace System {
namespace { uint32_t sleepOffset=0; }
void begin() { wdt_enable(WDTO_8S); wdt_reset(); }
void progress() { wdt_reset(); }
uint8_t resetCause() { return reset_flags; }
bool abnormalReset() { return (reset_flags & _BV(WDRF)) || ((reset_flags & _BV(BORF)) && !(reset_flags & _BV(PORF))); }
uint32_t now() { return millis()+sleepOffset; }
void sleep(bool landed) {
    // LowPower takes ownership of the internal WDT for the timed wakeup.
    // No asynchronous wake source is configured; nominal WDT intervals are approximations.
    wdt_reset();
    if(landed) LowPower.powerDown(SLEEP_8S,ADC_OFF,BOD_OFF);
    else LowPower.powerDown(SLEEP_4S,ADC_OFF,BOD_OFF);
    sleepOffset+=landed ? 8000UL:4000UL;
    wdt_enable(WDTO_8S); wdt_reset();
}
}
