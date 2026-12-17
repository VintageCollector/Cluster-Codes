#ifndef BMW_PC_CLOCK_H
#define BMW_PC_CLOCK_H
#include "BMWProtocol.h"
namespace BMW {
// Source:veikkos/f02-can-cluster canSetClock/canSetClockRest.
// BMW extended-address diagnostic write2E D113 toKOMBI86,via6F1.
// This reproduces the source's30ms two-frame method;responses are not read.
// Queue success is NOT a positive diagnostic acknowledgement.
struct PCClock {
 bool pending=false,wasOn=false,haveWritten=false,retrying=false;
 uint32_t firstAt=0,lastWrite=0,lastTry=0;
 uint8_t rest[8]={};
 void cancel(){pending=false;wasOn=false;haveWritten=false;retrying=false;}
 static bool valid(const State& s){
  if(s.v[43]<0||s.v[43]>86399||s.v[55]<1||s.v[56]<2000||s.v[56]>4095||s.v[60]<1||s.v[60]>12)return false;
  const uint8_t days[]={31,28,31,30,31,30,31,31,30,31,30,31};
  long y=s.v[56];uint8_t max=days[s.v[60]-1];
  if(s.v[60]==2&&y%4==0&&(y%100!=0||y%400==0))max=29;
  return s.v[55]<=max;
 }
 template<class Bus> void service(Bus& bus,const State& s,uint32_t now,bool fresh){
  if(!fresh||s.v[4]<2){cancel();return;}
  if(!wasOn){wasOn=true;haveWritten=false;pending=false;retrying=false;}
  if(pending){
   if(uint32_t(now-firstAt)>1000){pending=false;retrying=true;lastTry=now;return;}
   if(uint32_t(now-firstAt)<30)return;
   if(bus.trySendMsgBuf(0x6F1,0,0,8,rest)==0){pending=false;haveWritten=true;lastWrite=now;retrying=false;}
   return;
  }
  if(!valid(s))return;
  if(retrying&&uint32_t(now-lastTry)<1000)return;
  if(haveWritten&&uint32_t(now-lastWrite)<60000)return;
  uint8_t first[]={0x86,0x10,0x0B,0x2E,0xD1,0x13,uint8_t(s.v[43]/3600),uint8_t(s.v[43]/60%60)};
  if(bus.trySendMsgBuf(0x6F1,0,0,8,first)!=0){retrying=true;lastTry=now;return;}
  rest[0]=0x86;rest[1]=0x21;rest[2]=s.v[43]%60;rest[3]=s.v[55];rest[4]=s.v[60];
  rest[5]=s.v[56]>>8;rest[6]=s.v[56]&255;rest[7]=0;
  pending=true;firstAt=now;retrying=false;
 }
};
}
#endif
