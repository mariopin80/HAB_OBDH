#pragma once
#include <stdint.h>
#include <string.h>
#include "Telemetry.h"
#include "MissionControl.h"
#include "Config.h"
// Minimal GGA/RMC parser; no heap, no float, no duplicate TinyGPS object.
namespace NMEA {
inline bool digit(char c) { return c>='0' && c<='9'; }
inline int8_t hex(char c) { return digit(c)?c-'0':c>='A'&&c<='F'?c-'A'+10:c>='a'&&c<='f'?c-'a'+10:-1; }
inline uint8_t pair(const char* p) { return (p[0]-'0')*10+p[1]-'0'; }
// Decimal fixed point, truncate surplus fractional digits, reject overflow and malformed input.
inline bool fixed(const char* p,uint8_t decimals,int32_t& out) {
    bool neg=*p=='-'; if(neg||*p=='+') ++p;
    if(!digit(*p)) return false;
    uint32_t n=0; while(digit(*p)) { if(n>214748364UL || (n==214748364UL && *p>'7')) return false; n=n*10+(*p++-'0'); }
    if(*p=='.') { ++p; while(digit(*p)) { if(decimals) { if(n>214748364UL || (n==214748364UL && *p>'7')) return false; n=n*10+(*p-'0'); --decimals; } ++p; } }
    if(*p) return false;
    while(decimals--) { if(n>214748364UL) return false; n*=10; }
    out=neg?-int32_t(n):int32_t(n); return true;
}
inline bool coordinate(const char* s,const char* hemi,bool latitude,int32_t& out) {
    const uint8_t nd=latitude?2:3;
    if(strlen(s)<size_t(nd+2) || strlen(hemi)!=1) return false;
    int32_t degrees=0; for(uint8_t i=0;i<nd;++i) { if(!digit(s[i])) return false; degrees=degrees*10+s[i]-'0'; }
    if(!digit(s[nd])||!digit(s[nd+1])||(s[nd+2]&&s[nd+2]!='.')) return false;
    int32_t minutes; if(!fixed(s+nd,5,minutes)||minutes<0||minutes>=6000000L) return false;
    int32_t limit=latitude?90:180; if(degrees>limit||(degrees==limit&&minutes)) return false;
    char h=*hemi; if(latitude?(h!='N'&&h!='S'):(h!='E'&&h!='W')) return false;
    out=degrees*100000L+minutes/60; if(h=='S'||h=='W') out=-out; return true;
}
inline bool process(char* line, DATA& d,MissionControl::Navigation& nav,uint32_t now) {
    char* star=strchr(line,'*'); if(!star||strlen(star)!=3||strlen(line)<10||line[0]!='$') return false;
    int8_t a=hex(star[1]),b=hex(star[2]); if(a<0||b<0) return false;
    uint8_t sum=0; for(char* q=line+1;q<star;++q) sum^=uint8_t(*q); if(sum!=uint8_t(a*16+b)) return false;
    bool gga=strncmp(line+3,"GGA,",4)==0,rmc=strncmp(line+3,"RMC,",4)==0; if(!gga&&!rmc) return false;
    *star=0; char* f[11]={}; uint8_t count=0; char* p=line+7;
    while(count<11) { f[count++]=p; char* comma=strchr(p,','); if(!comma) break; *comma=0; p=comma+1; }
    const char* u=f[0]; bool utc=strlen(u)>=6; for(uint8_t i=0;utc&&i<6;++i) utc=digit(u[i]);
    if(utc && (!u[6]||u[6]=='.')) { uint8_t h=pair(u),m=pair(u+2),s=pair(u+4); if(h<24&&m<60&&s<60) { nav.timeValid=true; nav.timeAt=now; nav.hour=h; d.Hour=h; d.Minute=m; d.Second=s; } }
    int32_t v;
    if(rmc) {
        if(count<9) return false;
        const char* date=f[8]; bool validDate=strlen(date)==6; for(uint8_t i=0;validDate&&i<6;++i) validDate=digit(date[i]);
        if(validDate) { uint8_t day=pair(date),month=pair(date+2),year=pair(date+4); if(day>=1&&day<=31&&month>=1&&month<=12) { d.Day=day; d.Month=month; d.Year=year>80?1900+year:2000+year; } }
        if(*f[1]=='A' && !f[1][1]) {
            d.Speed=fixed(f[6],2,v)&&v>=0&&v<=6553500L?uint16_t(v/100):0;
            d.Heading=fixed(f[7],2,v)&&v>=0&&v<=36000?uint16_t(v/100):0;
        }
        return false;
    }
    nav.positionValid=false; nav.satellites=0; d.Sats=0;
    if(count<10||!fixed(f[5],0,v)||v<=0) return false;
    if(!fixed(f[6],0,v)||v<0||v>255) return false;
    nav.satellites=uint16_t(v); d.Sats=nav.satellites;
    d.HDOP=fixed(f[7],2,v)&&v>=0&&v<=9999?uint32_t(v):9999;
    int32_t lat,lon,alt;
    if(nav.satellites<Config::MIN_SATELLITES||!coordinate(f[1],f[2],true,lat)||!coordinate(f[3],f[4],false,lon)||!fixed(f[8],2,alt)||alt<Config::MIN_ALT_CM||alt>Config::MAX_ALT_CM||strcmp(f[9],"M")) return false;
    nav.positionValid=true; nav.positionAt=now; nav.altitudeCm=alt;
    d.Latitude=lat; d.Longitude=lon; d.Altitude=legacyAltitude(alt/100); return true;
}
}
