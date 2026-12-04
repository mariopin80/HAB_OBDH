#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_BMP085.h>
#include <math.h>
#include "Config.h"
#include "Sensors.h"
namespace Sensors {
namespace { OneWire wire(Config::ONE_WIRE_BUS); DallasTemperature temp(&wire); Adafruit_BMP085 baro; bool bmpPresent=false,bmpValid=false,valid[3]={}; uint8_t count=0;
int16_t readTemp(uint8_t i) { float t=i<count?temp.getTempCByIndex(i):DEVICE_DISCONNECTED_C; valid[i]=isfinite(t)&&t>=-55&&t<=125&&t!=DEVICE_DISCONNECTED_C; return valid[i]?int16_t(t*10):Config::INVALID_TEMP; }
}
void begin() { temp.begin(); count=temp.getDeviceCount(); bmpPresent=baro.begin(); }
void readTemperature(DATA& d) { if(count) temp.requestTemperatures(); d.Temp1=readTemp(0); d.Temp2=readTemp(1); d.Temp3=readTemp(2); }
void readBarometer(DATA& d) {
    if(bmpPresent) { int32_t p=baro.readPressure(); float t=baro.readTemperature(); float h=baro.readAltitude(Config::SEA_LEVEL_HPA*100);
        bmpValid=p>0&&p<=120000&&isfinite(t)&&isfinite(h)&&h>=-500&&h<=45000;
        if(bmpValid) { d.Pressure=p; d.Temp_BMP180=int16_t(t*10); d.Baro_Alt=legacyAltitude(int32_t(h)); return; }
    }
    bmpValid=false; d.Pressure=0; d.Temp_BMP180=Config::INVALID_TEMP; d.Baro_Alt=0;
}
bool temperatureValid(uint8_t i) { return i<3&&valid[i]; }
bool barometerValid() { return bmpValid; }
}
