#include "NMEA.h"
#include <cassert>
#include <cstdio>
#include <string>
static bool feed(const char* body,DATA& d,MissionControl::Navigation& n,uint32_t time) {
    unsigned char sum=0; for(const char* p=body;*p;++p) sum^=*p;
    char buf[140]; std::snprintf(buf,sizeof buf,"$%s*%02X",body,sum);
    return NMEA::process(buf,d,n,time);
}
int main() {
    DATA d={}; MissionControl::Navigation n={};
    assert(feed("GNGGA,123519,4807.038,N,01131.000,E,1,04,0.9,545.4,M,46.9,M,,",d,n,100));
    assert(n.positionValid&&n.timeValid&&n.positionAt==100&&n.satellites==4&&n.altitudeCm==54540);
    assert(d.Latitude==4811730&&d.Longitude==1151666&&d.HDOP==90&&d.Altitude==545);
    assert(feed("GPGGA,210000,2300.000,S,04700.000,W,1,05,1.00,-12.34,M,0,M,,",d,n,200));
    assert(d.Latitude==-2300000&&d.Longitude==-4700000&&n.altitudeCm==-1234&&d.Altitude==0&&n.hour==21);
    assert(!feed("GPGGA,210001,2300.000,S,04700.000,W,1,03,1.0,0,M,0,M,,",d,n,300));
    assert(!n.positionValid&&n.satellites==3&&n.timeValid);
    assert(!feed("GPGGA,210002,,,,,0,00,99.99,,,,,,",d,n,400));
    assert(!n.positionValid&&n.timeAt==400&&d.Sats==0);
    feed("GNRMC,110000,A,2300.000,S,04700.000,W,12.34,123.45,041226,,,A",d,n,500);
    assert(d.Day==4&&d.Month==12&&d.Year==2026&&d.Speed==12&&d.Heading==123&&n.hour==11);
    char bad[]="$GPGGA,120000,2300.000,S,04700.000,W,1,05,1,10,M*00";
    assert(!NMEA::process(bad,d,n,600)&&n.timeAt==500);
    assert(!feed("GPGGA,210003,9960.000,N,04700.000,W,1,05,1,10,M,0,M,,",d,n,700));
    assert(!n.positionValid);
    assert(!feed("GPGGA,210004,2300.000,S,04700.000,W,1,05,1,99999999999,M,0,M,,",d,n,800));
    assert(!n.positionValid);
    int32_t a; assert(NMEA::fixed("2147483647",0,a)&&a==2147483647); assert(!NMEA::fixed("2147483648",0,a));
    puts("PASS NMEA: GGA/RMC, GN talker, signed coordinates/altitude, boundary satellites, UTC without fix, checksum, invalid fields and overflow");
}
