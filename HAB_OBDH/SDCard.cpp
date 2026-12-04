#include <Arduino.h>
#include <SdFat.h>
#include "Config.h"
#include "SDCard.h"
namespace SDCard {
namespace { SdFat SDcard; SdFile LogFILE; bool ready=false; }
bool begin() {
    if(LogFILE.isOpen()) LogFILE.close();
    ready=SDcard.begin(Config::CS_SD,SPI_HALF_SPEED) && LogFILE.open("teste3.txt",O_RDWR|O_CREAT|O_AT_END);
    return ready;
}
bool available() { return ready; }
bool write(const DATA& d) {
    if(!ready) return false;
    LogFILE.clearWriteError();


  // Preserve legacy text format and field ordering.
  LogFILE.print(d.CNT);
  LogFILE.print(';');

  LogFILE.print(d.Day);
  LogFILE.print('/');
  LogFILE.print(d.Month);
  LogFILE.print('/');
  LogFILE.print(d.Year);
  LogFILE.print(';');

  LogFILE.print(d.Hour);
  LogFILE.print(':');
  LogFILE.print(d.Minute);
  LogFILE.print(':');
  LogFILE.print(d.Second);
  LogFILE.print(';');

  LogFILE.print(d.Age);
  LogFILE.print(';');

  LogFILE.print(d.Latitude);
  LogFILE.print(';');

  LogFILE.print(d.Longitude);
  LogFILE.print(';');

  LogFILE.print(d.Altitude);
  LogFILE.print(';');

  LogFILE.print(d.Speed);
  LogFILE.print(';');

  LogFILE.print(d.Heading);
  LogFILE.print(';');

  LogFILE.print(d.HDOP);
  LogFILE.print(';');

  LogFILE.print(d.Sats);
  LogFILE.print(';');

  LogFILE.print(d.Temp1);
  LogFILE.print(';');

  LogFILE.print(d.Temp2);
  LogFILE.print(';');

  LogFILE.print(d.Temp3);
  LogFILE.print(';');

  LogFILE.print(d.Temp_BMP180);
  LogFILE.print(';');

  LogFILE.print(d.Pressure);
  LogFILE.print(';');

  LogFILE.print(d.Baro_Alt);
  LogFILE.print(';');

  LogFILE.print(d.Vbat);
  LogFILE.print(';');

  LogFILE.print(d.Vpv);
  LogFILE.println(';');


    bool synced=LogFILE.sync();
    bool ok=synced && !LogFILE.getWriteError();
    if(!ok) { ready=false; LogFILE.close(); }
    return ok;
}
}
