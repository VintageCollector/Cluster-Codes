// Science Trove v1.1: standalone eight-pin BMW GWS -> USB HID; no cluster/SimHub link.
#include <Arduino.h>
#include <SPI.h>
#include <HID.h>
#include <EEPROM.h>
#include <mcp2515_can.h>
#include "BMWGwsDecoder.h"
#include "GwsHidState.h"
#if !defined(__AVR_ATmega32U4__)
#error Select Arduino Leonardo.
#endif
const uint8_t CAN_CS=10; // CS10 package changes only this value.
const uint8_t REPORT_ID=3;
const uint8_t descriptor[]={0x05,0x01,0x09,0x05,0xA1,0x01,0x85,REPORT_ID,0x05,0x09,0x19,0x01,0x29,0x08,0x15,0x00,0x25,0x01,0x95,0x08,0x75,0x01,0x81,0x02,0xC0};
HIDSubDescriptor node(descriptor,sizeof(descriptor));
mcp2515_can bus(CAN_CS);
BMW::GwsDecoder decoder;GwsHidState hid;
GwsLink::Packet packet;
bool ready=false,manual=false,parkRequested=false;
uint8_t profile=0,led=0x60,sequence=0,brightness=255;
uint32_t retryAt=0,gearAt=0,lightAt=0,hidAt=0;
char inputLine[64];uint8_t used=0;bool overflow=false;
uint8_t checksum(const uint8_t* p,uint8_t n,uint8_t final,uint8_t initial=255){uint8_t c=initial;while(n--){c^=*p++;for(uint8_t i=0;i<8;i++)c=c&128?uint8_t((c<<1)^0x1D):uint8_t(c<<1);}return c^final;}
void enqueue(uint8_t e){++packet.event[e];}
void route(uint8_t e){
 if(e==GwsLink::PARK){parkRequested=true;led=0x20;enqueue(e);return;}
 if(e<=GwsLink::DRIVE){parkRequested=false;led=e==GwsLink::REVERSE?0x40:e==GwsLink::NEUTRAL?0x60:0x80;enqueue(e);return;}
 if(e==GwsLink::MANUAL){led=0x81;if(profile==0)enqueue(e);return;}
 if(e==GwsLink::AUTO){led=0x80;if(profile==0||(profile==1&&manual))enqueue(e);manual=false;return;}
 if(e==GwsLink::UPSHIFT||e==GwsLink::DOWNSHIFT){
  if(profile==1&&!manual)enqueue(GwsLink::MANUAL); // Bind button7 and8 to native auto/sequential switch.
  manual=true;led=0x82;enqueue(e);
 }
}
void serialCommand(){
 inputLine[used]=0;
 if(!strcmp(inputLine,"STATUS")){Serial.print(F("Standalone GWS CS="));Serial.print(CAN_CS);Serial.print(F(" ready="));Serial.print(ready);Serial.print(F(" profile="));Serial.print(profile);Serial.print(F(" RX="));Serial.print(decoder.validFrames);Serial.print(F(" bad="));Serial.print(decoder.badFrames);Serial.print(F(" HID active="));Serial.println(decoder.fresh(millis()));}
 else if(!strcmp(inputLine,"BEAMNG")||!strcmp(inputLine,"UNIVERSAL")){profile=0;EEPROM.update(0,profile);}
 else if(!strcmp(inputLine,"TRUCK")){profile=1;EEPROM.update(0,profile);}
 else if(!strcmp(inputLine,"AC")){profile=2;EEPROM.update(0,profile);}

 used=0;
}
void setup(){
 pinMode(SS,OUTPUT);digitalWrite(SS,HIGH);Serial.begin(115200);HID().AppendDescriptor(&node);
 profile=EEPROM.read(0);if(profile>2)profile=0;
 packet.active=true;hid.accept(packet,millis());
}
void loop(){
 uint32_t now=millis();
 if(!ready&&uint32_t(now-retryAt)>=1000){retryAt=now;ready=bus.begin(CAN_500KBPS,MCP_16MHz)==CAN_OK;if(ready)ready=bus.setMode(MODE_NORMAL)==CAN_OK;}
 for(uint8_t n=0;n<32&&Serial.available();n++){char c=Serial.read();if(c=='\r')continue;if(c=='\n'){if(!overflow)serialCommand();used=0;overflow=false;}else if(used<sizeof(inputLine)-1)inputLine[used++]=c;else overflow=true;}
 decoder.setEnabled(decoder.fresh(now));
 if(ready)for(uint8_t n=0;n<8&&bus.checkReceive()==CAN_MSGAVAIL;n++){
  uint8_t len=0,d[8];if(bus.readMsgBuf(&len,d)!=CAN_OK)break;
  if(bus.getCanId()!=0x197||len!=4||bus.isExtendedFrame()||bus.isRemoteRequest())continue;
  if(checksum(d+1,3,0x53,0)!=d[0]){++decoder.badFrames;continue;}
  uint8_t previous[8];memcpy(previous,decoder.output.event,8);decoder.observe(d[1],d[2],d[3],now);
  for(uint8_t e=0;e<8;e++)if(previous[e]!=decoder.output.event[e])route(e);
 }
 decoder.setEnabled(decoder.fresh(now));
 packet.active=decoder.fresh(now);packet.requestGear=decoder.output.requestGear;
 hid.accept(packet,now);uint8_t buttons=hid.update(now,false);
 // LEDs show LOCAL REQUESTS only; no game feedback is required or inferred.
 if(!packet.active){manual=false;parkRequested=false;led=0x60;}
 if(USBDevice.configured()&&uint32_t(now-hidAt)>=10){HID().SendReport(REPORT_ID,&buttons,1);hidAt=now;}
 if(ready&&uint32_t(now-gearAt)>=100){uint8_t d[]={0,uint8_t(sequence%15),led,0xFC,0xFF};d[0]=checksum(d+1,4,0xD6);if(bus.trySendMsgBuf(0x3FD,0,0,5,d)==CAN_OK){gearAt=now;sequence=uint8_t((sequence+1)%15);}}
 if(ready&&uint32_t(now-lightAt)>=100){uint8_t d[]={brightness,0};if(bus.trySendMsgBuf(0x202,0,0,2,d)==CAN_OK)lightAt=now;}
}
