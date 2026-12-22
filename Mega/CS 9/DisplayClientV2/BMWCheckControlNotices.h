#ifndef BMW_CHECK_CONTROL_NOTICES_H
#define BMW_CHECK_CONTROL_NOTICES_H
#include "BMWProtocol.h"
namespace BMW {
// Single owner for requested transient texts. No delay(), no CAN-ID sweeps.
struct CheckControlNotices {
 uint16_t previous=0,pending=0;int8_t current=-1;
 uint8_t clears=0;bool started=false,accKnown=false,wasAcc=false,rejectKnown=false;
 long previousReject=-1;uint32_t began=0,lastTx=0;
 static uint16_t code(uint8_t i){const uint16_t codes[]={3,85,176,39,40,41,48,55,91,430};return codes[i];}
 void update(const State& s,uint32_t now,bool on){
  if(!on){pending=previous=0;accKnown=false;rejectKnown=false;if(current>=0&&!clears)clears=3;return;}
  const bool acc=s.v[61]>0,cruise=acc||s.v[13]==2;
  const bool parking=s.v[12]!=0&&s.v[26]!=2;
  uint16_t flags=0;
  if(BMWConfig::MIKEY_CRUISE_TEXT_TRIAL&&s.v[64]>0)flags|=1<<0;
  if(BMWConfig::MIKEY_CRUISE_TEXT_TRIAL&&cruise)flags|=1<<2;
  if(s.v[49])flags|=1<<3;
  if(s.v[0]<100&&s.v[36]!=2)flags|=1<<4;
  if(s.v[73]>0)flags|=1<<5;
  if(parking)flags|=1<<6;
  if(parking&&s.v[72]>0)flags|=1<<7;
  if(!strcmp(s.gear,"P")&&s.v[24])flags|=1<<8;
  pending|=flags&~previous;previous=flags;
  if(BMWConfig::MIKEY_CRUISE_TEXT_TRIAL&&accKnown&&wasAcc&&!acc)pending|=1<<1;
  wasAcc=acc;accKnown=true;
  if(s.v[74]>=0){if(rejectKnown&&s.v[74]!=previousReject&&s.v[74]>0)pending|=1<<9;previousReject=s.v[74];rejectKnown=true;}
 }
 bool frame(uint32_t now,Frame& f){
  if(current<0){if(!pending)return false;for(uint8_t i=0;i<10;i++)if(pending&(1<<i)){current=i;pending&=~(1<<i);break;}started=false;clears=0;lastTx=now-100;}
  if(started&&!clears&&uint32_t(now-began)>=2000)clears=3;
  if(uint32_t(now-lastTx)<100)return false;
  checkControl(f,0x5C0,code(current),clears==0);return true;
 }
 void sent(uint32_t now){lastTx=now;if(clears){if(!--clears){current=-1;started=false;}}else if(!started){started=true;began=now;}}
};
}
#endif
