/* Science Trove F10 Shifter USB controller v1.0.1.
   Leonardo Serial1 RX0 <- Mega TX18; TX1 -> Mega RX19; common GND.
   USB Serial is diagnostic only. No SimHub registration needed for this board.
*/
#include <Arduino.h>
#include <HID.h>
#include "GwsHidState.h"
#if !defined(__AVR_ATmega32U4__)
#error Select Arduino Leonardo (ATmega32u4), not Mega or Uno.
#endif
const bool LATCH_GEAR_BUTTONS=false; // false: P/R/N/D pulses; true: held selector buttons.
const uint8_t REPORT_ID=3;
static const uint8_t descriptor[] PROGMEM={0x05,0x01,0x09,0x05,0xA1,0x01,0x85,REPORT_ID,0x05,0x09,0x19,0x01,0x29,0x08,0x15,0x00,0x25,0x01,0x75,0x01,0x95,0x08,0x81,0x02,0xC0};
struct ShifterGamepad {ShifterGamepad(){static HIDSubDescriptor node(descriptor,sizeof(descriptor));HID().AppendDescriptor(&node);}} gamepad;
GwsLink::Parser parser;GwsHidState controller;uint8_t lastButtons=0xFF;uint32_t goodPackets=0,rxBytes=0,lastByteAt=0,lastReport=0;bool usbWasReady=false;uint8_t rxSample[30]={},rxSamplePos=0;
void setup(){Serial.begin(115200);Serial1.begin(115200);pinMode(LED_BUILTIN,OUTPUT);}
void loop(){
 uint32_t now=millis();bool usb=USBDevice.configured();
 if(!usb){controller.disable();usbWasReady=false;lastButtons=0xFF;}
 else if(!usbWasReady){controller.disable();usbWasReady=true;}
 for(uint8_t i=0;i<48&&Serial1.available();i++){GwsLink::Packet packet;uint8_t incoming=Serial1.read();++rxBytes;lastByteAt=now;rxSample[rxSamplePos++]=incoming;if(rxSamplePos==30)rxSamplePos=0;if(parser.push(incoming,packet)){
  ++goodPackets;if(usb)controller.accept(packet,now);
  uint8_t ack[]={0xC3,0x3C,packet.sequence,0};ack[3]=GwsLink::crc(ack,3);if(Serial1.availableForWrite()>=4)Serial1.write(ack,4);
 }}
 uint8_t buttons=usb?controller.update(now,LATCH_GEAR_BUTTONS):0;
 if(usb&&(buttons!=lastButtons||uint32_t(now-lastReport)>=100)){if(HID().SendReport(REPORT_ID,&buttons,1)>=0){lastButtons=buttons;lastReport=now;}}
 digitalWrite(LED_BUILTIN,usb&&controller.active&&controller.connected?HIGH:LOW);
 if(Serial&&Serial.available()){while(Serial.available())Serial.read();Serial.print(F("F10 shifter v1.0.1 packets="));Serial.print(goodPackets);Serial.print(F(" rxBytes="));Serial.print(rxBytes);Serial.print(F(" lastByteAgeMs="));if(rxBytes)Serial.print(uint32_t(now-lastByteAt));else Serial.print(F("never"));Serial.print(F(" active="));Serial.print(controller.active);Serial.print(F(" buttons=0x"));Serial.print(buttons,HEX);Serial.print(F(" queued="));Serial.print(controller.count);Serial.print(F(" dropped="));Serial.println(controller.dropped);Serial.print(F("RX HEX: "));for(uint8_t i=0;i<30;i++){uint8_t b=rxSample[(rxSamplePos+i)%30];if(b<16)Serial.print('0');Serial.print(b,HEX);Serial.print(' ');}Serial.println();}
}
