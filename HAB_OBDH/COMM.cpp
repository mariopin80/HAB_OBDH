#include <Arduino.h>
#include <SoftwareSerial.h>
#include "Config.h"
#include "COMM.h"
namespace COMM {
namespace {
SoftwareSerial uart(Config::COMM_RX,Config::COMM_TX);
const uint8_t Lo_P[]={0xC2,0x00,0x00,0x18,0x0A,0x47};
const uint8_t Hi_P[]={0xC2,0x00,0x00,0x18,0x0A,0x44};
void configMode() { digitalWrite(Config::LORA_M0,HIGH); digitalWrite(Config::LORA_M1,HIGH); delay(100); }
}
void begin() {
    pinMode(Config::LORA_M0,OUTPUT); pinMode(Config::LORA_M1,OUTPUT);
    uart.begin(Config::BAUD); configMode(); uart.write(Lo_P,sizeof Lo_P); delay(100); uart.stopListening();
}
void transmit(const DATA& data,uint8_t power) {
    configMode(); uart.write(power==30?Hi_P:Lo_P,sizeof Lo_P); delay(100);
    digitalWrite(Config::LORA_M0,LOW); digitalWrite(Config::LORA_M1,LOW); delay(100);
    uart.write(reinterpret_cast<const uint8_t*>(&data),sizeof data);
    // Preserve EBYTE SendStruct's 1 s wait when AUX is not connected.
    delay(1000); configMode(); uart.stopListening();
}
void stopListening() { uart.stopListening(); }
}
