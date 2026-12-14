#ifndef GWS_HID_STATE_H
#define GWS_HID_STATE_H
#include "GwsLinkProtocol.h"
// Pure state machine shared by Leonardo firmware and native tests.
struct GwsHidState {
 static const uint16_t TIMEOUT=500,PULSE_MS=120,GAP_MS=40;
 bool connected=false,active=false,synced=false,pressing=false,gap=false;
 uint8_t counters[8]={},queue[32]={},head=0,count=0,buttons=0,requestGear=0,lastSequence=0;
 uint32_t lastRx=0,phaseAt=0,dropped=0;
 void release(){buttons=0;head=count=0;pressing=gap=false;}
 void disable(){release();active=synced=false;requestGear=0;}
 void accept(const GwsLink::Packet& p,uint32_t now){
  connected=true;lastRx=now;lastSequence=p.sequence;
  if(!p.active){disable();memcpy(counters,p.event,8);return;}
  if(!active||!synced){disable();active=synced=true;requestGear=p.requestGear;memcpy(counters,p.event,8);return;}
  requestGear=p.requestGear;
  const uint8_t order[8]={0,1,2,3,6,7,4,5};
  for(uint8_t index=0;index<8;index++){uint8_t i=order[index];uint8_t delta=uint8_t(p.event[i]-counters[i]);counters[i]=p.event[i];if(delta>4){dropped+=delta;continue;}while(delta--){if(count<32){queue[(head+count)%32]=i;++count;}else ++dropped;}}
 }
 uint8_t update(uint32_t now,bool latchGear=false){
  if(!connected||uint32_t(now-lastRx)>TIMEOUT){connected=false;disable();return 0;}
  if(!active)return 0;
  if(pressing&&uint32_t(now-phaseAt)>=PULSE_MS){pressing=false;buttons=0;gap=true;phaseAt=now;}
  if(gap&&uint32_t(now-phaseAt)>=GAP_MS)gap=false;
  while(!pressing&&!gap&&count){uint8_t e=queue[head];head=(head+1)%32;--count;if(latchGear&&e<4)continue;buttons=uint8_t(1u<<e);pressing=true;phaseAt=now;}
  return uint8_t(buttons|(latchGear&&requestGear>=1&&requestGear<=4?uint8_t(1u<<(requestGear-1)):0));
 }
};
#endif
