#include <Arduino.h>
#include "EPS.h"
namespace EPS {
void begin() { analogReference(EXTERNAL); }
void read(DATA& d) { d.Vbat=analogRead(A1); d.Vpv=analogRead(A0); }
}
