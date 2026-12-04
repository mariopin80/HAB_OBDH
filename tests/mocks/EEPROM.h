#pragma once
#include <stdint.h>
#include <cstring>
struct FakeEEPROM {
    uint8_t data[1024]; int writes=0; int abortAt=-1;
    struct Interrupted {};
    FakeEEPROM(){erase();}
    void erase(){memset(data,0xFF,sizeof data); writes=0; abortAt=-1;}
    uint16_t length(){return sizeof data;}
    uint8_t read(int i){return data[i];}
    void update(int i,uint8_t v){if(data[i]!=v){if(abortAt>=0&&writes==abortAt)throw Interrupted{};data[i]=v;++writes;}}
};
extern FakeEEPROM EEPROM;
