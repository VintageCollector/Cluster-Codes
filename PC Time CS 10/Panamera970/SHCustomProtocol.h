#ifndef SH_PANAMERA_CUSTOM_PROTOCOL_H
#define SH_PANAMERA_CUSTOM_PROTOCOL_H
#include <Arduino.h>
#include <SPI.h>
#include <stdio.h>
#include <mcp2515_can.h>
#include "PanameraProtocol.h"
#include "PanameraButtons.h"
class SHCustomProtocol {
private:
 mcp2515_can canBus{10};
 Panamera::State state;
 Panamera::Frame frames[Panamera::FRAME_COUNT];
 bool ready=false,haveData=false,keyWasOn=false,shutdownPending=false;
 uint32_t shutdownStarted=0;
 uint32_t lastData=0,lastBuild=0,lastInit=0,lastLog=0,menuPressed=0;
 uint32_t lastAttempt[Panamera::FRAME_COUNT]={};
 uint8_t next=0,previousMenu=0,clockCounter=0;
 bool menuPending=false,menuRelease=false;
 Panamera::Buttons buttons;
 uint8_t queuedMenu=0;
 const uint8_t menuPins[5]={3,4,5,6,7}; // OK, Down, Up, Left/Back, Right/Enter.
 uint16_t queueErrors=0,tempQueued=0,tempBusy=0;uint8_t lastTempRaw=0xFF;
 void initCan(){
  ready=canBus.begin(CAN_500KBPS,MCP_16MHz)==CAN_OK;
  if(ready)ready=canBus.setMode(MODE_NORMAL)==CAN_OK;
  lastInit=millis();FlowSerialDebugPrintLn(ready?"Panamera v1.9.3 CS9 ignition shutdown":"Panamera CAN init failed");
 }
 void updateFrames(){Panamera::build(state,frames);}
 bool sendFrame(uint8_t i,uint32_t now){
  if(i==Panamera::CLOCK_F)frames[i].data[4]=clockCounter;
  // Exact donor random byte, unknown purpose; never advertised as a valid CRC.
  if(i==Panamera::AUTO_STOP_F)frames[i].data[0]=uint8_t(random(0,250));
  if(canBus.trySendMsgBuf(frames[i].id,0,0,frames[i].len,frames[i].data)!=CAN_OK){++queueErrors;if(i==Panamera::SPORT_F&&tempBusy!=65535)++tempBusy;return false;}
  if(i==Panamera::SPORT_F){++tempQueued;lastTempRaw=frames[i].data[6];}
  lastAttempt[i]=now;if(i==Panamera::CLOCK_F)++clockCounter;return true;
 }
 // Nonblocking; safe in ARQ idle callbacks: no serial I/O or controller resets.
 void serviceCan(){
  if(!ready||!haveData)return;
  uint32_t now=millis();
  if(uint32_t(now-lastData)>1500){state.reset();previousMenu=0;lastData=now;updateFrames();}
  if(uint32_t(now-lastBuild)>=10){lastBuild=now;updateFrames();}
  const bool keyOn=state.v[4]>=2;
  if(keyOn!=keyWasOn){
   keyWasOn=keyOn;menuPending=menuRelease=false;previousMenu=0;
   if(keyOn){shutdownPending=false;memset(lastAttempt,0,sizeof(lastAttempt));}
   else{shutdownPending=true;shutdownStarted=now;}
  }
  if(!keyOn){
   if(!shutdownPending)return;
   if(uint32_t(now-shutdownStarted)>=300){shutdownPending=false;return;}
   // Clear only known display requests, then cease ALL traffic, including weather/time.
   const uint8_t clear[]={Panamera::RPM_F,Panamera::SPEED_F,Panamera::CRUISE_F,
    Panamera::LIGHT_F,Panamera::TURN_F,Panamera::PARK_F,Panamera::SAFETY_F,
    Panamera::ENGINE_F,Panamera::PSM_F,Panamera::TRUNK_F,Panamera::TPMS_F};
   for(uint8_t c=0;c<sizeof(clear);c++){
    uint8_t i=clear[c];if(uint32_t(now-lastAttempt[i])>=50){sendFrame(i,now);break;}
   }
   return;
  }
  if(frames[Panamera::GEAR_F].enabled&&uint32_t(now-lastAttempt[Panamera::GEAR_F])>=20)sendFrame(Panamera::GEAR_F,now);
  // Dedicated owner for Mikey's0x677 frame,including game ignition OFF.
  // Regular100ms transmission,not a random/CRC or byte-layout experiment.
  if(frames[Panamera::SPORT_F].enabled&&uint32_t(now-lastAttempt[Panamera::SPORT_F])>=100)sendFrame(Panamera::SPORT_F,now);
  // Separate100ms owner for the authorized0x520 ambient-temperature trial.
  if(frames[Panamera::AMBIENT_520_F].enabled&&uint32_t(now-lastAttempt[Panamera::AMBIENT_520_F])>=100)sendFrame(Panamera::AMBIENT_520_F,now);
  for(uint8_t checked=0;checked<Panamera::FRAME_COUNT;checked++){
   uint8_t i=next;next=(next+1)%Panamera::FRAME_COUNT;
   uint16_t period=i==Panamera::CLOCK_F?50:(i==Panamera::AUTO_STOP_F?100:10);
   if(i==Panamera::GEAR_F||i==Panamera::SPORT_F||i==Panamera::AMBIENT_520_F||!frames[i].enabled||uint32_t(now-lastAttempt[i])<period)continue;
   sendFrame(i,now);break;
  }
 }
public:
 void setup(){for(uint8_t i=0;i<5;i++)pinMode(menuPins[i],INPUT_PULLUP);pinMode(53,OUTPUT);digitalWrite(53,HIGH);initCan();updateFrames();}
 void read(){
  String message=FlowSerialReadStringUntil('\n');message.trim();
  if(!message.length()||message.length()>=256)return;
  char buffer[256];message.toCharArray(buffer,sizeof(buffer));
  Panamera::State candidate=state;if(!candidate.parse(buffer))return;
  if(candidate.v[32]!=previousMenu&&candidate.v[32]){menuPending=true;queuedMenu=candidate.v[32];}
  previousMenu=candidate.v[32];state=candidate;lastData=millis();haveData=true;updateFrames();
 }
 void loop(){
  const uint32_t now=millis();
  if(!ready){if((uint32_t)(now-lastInit)>=5000)initCan();return;}
  serviceCan();
  if(!haveData||state.v[4]<2){menuPending=menuRelease=false;return;}
  uint8_t pins=0;for(uint8_t i=0;i<5;i++)if(digitalRead(menuPins[i])==LOW)pins|=1<<i;
  uint8_t mask=Panamera::panelMask(pins);
  uint8_t pressed=buttons.update(mask,now);
  if(pressed){queuedMenu=pressed;menuPending=true;}
  if(menuPending||(menuRelease&&(uint32_t)(now-menuPressed)>=60)){
   // One press then tested release: OK retains byte 2=13; other releases are zero.
   uint8_t payload[8]={};
   if(menuPending)Panamera::menuPayload(queuedMenu,payload);
   else if(queuedMenu==3)payload[1]=0x13; // Tested OK release from user's sketch.
   if(canBus.trySendMsgBuf(0x5BF,0,0,8,payload)==CAN_OK){if(menuPending){menuPending=false;menuRelease=true;menuPressed=now;}else menuRelease=false;}
   return;
  }
  if(haveData&&uint32_t(now-lastLog)>=5000){
   lastLog=now;uint8_t flags=0;canBus.checkError(&flags);char diagnostic[128];
   snprintf(diagnostic,sizeof(diagnostic),"P970 v1.9.3 TEMP in=%ld 677=%02X 520=%02X queued=%u busy=%u EFLG=%02X",state.v[41],lastTempRaw,unsigned(frames[Panamera::AMBIENT_520_F].data[3]),unsigned(tempQueued),unsigned(tempBusy),unsigned(flags));
   FlowSerialDebugPrintLn(diagnostic);tempQueued=tempBusy=queueErrors=0;
  }
 }
 void idle(){serviceCan();}
};
#endif
