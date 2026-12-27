#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <mcp_can.h>
#include "AudiCore.h"
#include "AudiMenuMap.h"
class AudiController {
 Audi::FuelCounter fuelUsage;MCP_CAN bus{AUDI_CS};Audi::State latest;Audi::Filter filter;
 long lastOutside=-1000;
 bool have=false,ready=false;uint32_t lastData=0,retry=0,due[Audi::FRAME_COUNT]={};
 bool serviced=false;uint32_t serviceAt=0;
 uint8_t counter[Audi::FRAME_COUNT]={},cursor=0;
 uint8_t lastMenu=63,pending=0,menuIndex=0,menuPhase=0,menuCounter=0;
 uint32_t menuSince=0,menuSent=0,physicalChanged=0;
 uint8_t physicalCandidate=0,physicalStable=0;
 uint8_t physicalMenu(uint32_t now){
  if(!AUDI_ENABLE_PHYSICAL_MENU)return 0;
  const uint8_t pins[]={AUDI_BUTTON_UP,AUDI_BUTTON_DOWN,AUDI_BUTTON_LEFT,AUDI_BUTTON_RIGHT,AUDI_BUTTON_OK,AUDI_BUTTON_MENU};
  uint8_t mask=0;for(uint8_t i=0;i<6;i++)if(digitalRead(pins[i])==LOW)mask|=1<<i;
  if(mask!=physicalCandidate){physicalCandidate=mask;physicalChanged=now;}
  if((uint32_t)(now-physicalChanged)>=30)physicalStable=physicalCandidate;
  return physicalStable;
 }
 void initialize(){ready=bus.begin(MCP_ANY,AUDI_BITRATE,AUDI_CLOCK)==CAN_OK;if(ready)ready=bus.setMode(MCP_NORMAL)==CAN_OK;}
 bool transmit(Audi::Frame& f){if(bus.sendMsgBuf(f.id,0,f.dlc,f.data)!=CAN_OK){++txErrors;return false;}return true;}
 bool menu(bool fresh,uint32_t now){
  uint8_t mask=fresh?((uint8_t)latest.v[Audi::MENU]|physicalMenu(now)):0;
  uint8_t rising=mask&~lastMenu;lastMenu=fresh?mask:63;
  if(!AUDI_ENABLE_MENU){if(rising)++unsupportedMenu;pending=0;return false;}
  if(fresh)pending|=rising;else pending=0;
  if(menuPhase==0&&pending){
   for(menuIndex=0;menuIndex<6;++menuIndex)if(pending&(1<<menuIndex))break;
   pending&=~(1<<menuIndex);
   const Audi::MenuMap& m=Audi::MENU_MAP[menuIndex];
   if(!m.id||m.id>0x7FF||m.dlc<1||m.dlc>8||m.checksum>2||(m.checksum&&m.dlc<2)){++unsupportedMenu;return false;}
   menuPhase=1;menuSince=now;menuSent=now-20;
  }
  if(menuPhase==1&&(!fresh||(uint32_t)(now-menuSince)>=AUDI_MENU_PRESS_MS)){menuPhase=2;menuSince=now;}
  if(menuPhase==2&&(uint32_t)(now-menuSince)>=AUDI_MENU_RELEASE_MS){menuPhase=0;return false;}
  if(!menuPhase||(uint32_t)(now-menuSent)<20)return false;
  const Audi::MenuMap& m=Audi::MENU_MAP[menuIndex];
  Audi::Frame f={m.id,20,m.dlc,m.checksum,m.seed,true,{0}};
  memcpy(f.data,menuPhase==1?m.press:m.release,8);Audi::integrity(f,menuCounter);
  menuSent=now;if(transmit(f)){
   menuCounter=(menuCounter+1)&15;
   // One press frame per debounced edge. Further frames are release only.
   if(menuPhase==1){menuPhase=2;menuSince=now;}
  }
  return true;
 }
public:
 int16_t cmdCoolantC=-1000,cmdOilC=-1000;uint8_t cmdTemperature[8]={},cmdOutside=255;
 uint32_t accepted=0,rejected=0,txErrors=0,unsupportedMenu=0;
 uint8_t requestedMenu=0,cmdWarn0=0,cmdWarn1=0,cmdLow=0,cmdHigh=0,cmdTemp=254,cmdCEL=0,cmdDistance=0,cmdSuspension=0;uint16_t cmdSpeed=0;bool live=false;
 bool canIsReady()const{return ready;}
 void setup(){pinMode(SS,OUTPUT);digitalWrite(SS,HIGH);
 if(AUDI_ENABLE_PHYSICAL_MENU){const uint8_t pins[]={AUDI_BUTTON_UP,AUDI_BUTTON_DOWN,AUDI_BUTTON_LEFT,AUDI_BUTTON_RIGHT,AUDI_BUTTON_OK,AUDI_BUTTON_MENU};for(uint8_t i=0;i<6;i++)pinMode(pins[i],INPUT_PULLUP);}
 initialize();}
 bool accept(char* text){if(!Audi::parse(text,latest)){++rejected;return false;}if(latest.v[Audi::OUTSIDE]!=-1000)lastOutside=latest.v[Audi::OUTSIDE];fuelUsage.update(latest,millis());lastData=millis();have=true;++accepted;return true;}
 void loop(){
  uint32_t now=millis();if(serviced&&now==serviceAt)return;serviced=true;serviceAt=now;
  live=have&&(uint32_t)(now-lastData)<=AUDI_TIMEOUT_MS&&latest.v[Audi::RUN];
  if(live)filter.update(latest,now);else {filter.reset();fuelUsage.previous=-1;fuelUsage.clock=false;}

  filter.stable.v[Audi::OUTSIDE]=lastOutside;
  filter.stable.fuelCounter=fuelUsage.counter;filter.stable.fuelOverflow=fuelUsage.overflow;
  requestedMenu=live?latest.v[Audi::MENU]:0;
  if(!ready){if((uint32_t)(now-retry)>=2000){retry=now;initialize();}return;}
  if(!have&&!AUDI_BENCH_KEEP_AWAKE)return;
  if(menu(live,now))return;
  // Build only the due frame: preserve periods/payloads without a full frame array.
  for(uint8_t n=0;n<Audi::FRAME_COUNT;++n){uint8_t i=cursor;cursor=(cursor+1)%Audi::FRAME_COUNT;
   if(!have&&i!=Audi::IGN_F&&i!=Audi::WAKE_F)continue;
   Audi::Frame meta;Audi::baseFrame(i,meta);
   if(!meta.enabled||(uint32_t)(now-due[i])<meta.period)continue;
   Audi::FrameSelection selection(i);Audi::build(filter.stable,selection,now);
   Audi::Frame& frame=selection.selected;
   // Bench power policy is separate from telemetry liveness. Never seed false game data.
   if(AUDI_BENCH_KEEP_AWAKE&&i==Audi::IGN_F)frame.data[2]=0x27;
   if(AUDI_BENCH_KEEP_AWAKE&&i==Audi::WAKE_F)frame.enabled=AUDI_ENABLE_WAKE;
   if(!frame.enabled)continue;
   if(i==Audi::TEMP_F){memcpy(cmdTemperature,frame.data,8);cmdCoolantC=filter.stable.v[Audi::COOLANT];cmdOilC=filter.stable.v[Audi::OIL];cmdTemp=frame.data[3];}
   if(i==Audi::OUTSIDE_F)cmdOutside=frame.data[7];
   due[i]=now;Audi::integrity(frame,counter[i]);if(transmit(frame))counter[i]=(counter[i]+1)&15;break;
  }
 }
};
