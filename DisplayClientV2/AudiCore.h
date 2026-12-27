#pragma once
// Bit definitions derived from comma.ai opendbc; V2 integrity from supplied A6 trace.
// Copyright (c) 2020, Comma.ai, Inc. MIT license: ../LICENSE.txt.
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#ifdef __AVR__
#include <avr/pgmspace.h>
#define AUDI_FRAME_STORAGE PROGMEM
#else
#define AUDI_FRAME_STORAGE
#endif
#include "AudiConfig.h"
namespace Audi {
// v11;heartbeat;run;rpm;kmh;coolantC;oilC;low;high;frontFog;rearFog;
// parkingBrake;brakeWarning;absLamp;escActivity;escOff;cel;cruise;setKmh;
// left;right;hazard;menuMask (UP1 DOWN2 LEFT4 RIGHT8 OK16 MENU32);gear;distanceWarning
enum Field { VER, HB, RUN, RPM, KMH, COOLANT, OIL, LOWBEAM, HIGHBEAM,
 FRONTFOG, REARFOG, PARKING, BRAKEWARN, ABS, ESC, ESCOFF, CEL, CRUISE,
 SETKMH, LEFT, RIGHT, HAZARD, MENU, GEAR, DISTWARN, BOOST, AUTOHIGH, LIMIT, SPORT, FUEL, ECONOMY, OUTSIDE, LANE, BOOST_B1, HOLD, STOP, LEAD, GAP, ACCACTIVE, AIRBAG, BELT, SELECTOR, GEARNUM, LEADINDEX, COUNT };
struct State { int32_t rpmQ=-1,speedQ=-1; uint16_t fuelCounter=0;bool fuelOverflow=false;bool overspeed=false;long v[COUNT]; State(){memset(v,0,sizeof(v));v[COOLANT]=v[OIL]=v[BOOST]=-1000;v[FUEL]=v[ECONOMY]=-1;v[OUTSIDE]=-1000;v[BOOST_B1]=-1;} };
inline bool parse(char* text,State& out) {
 State next;char* p=text;
 for(uint8_t i=0;i<COUNT;++i) {
  if(!*p || (*p!='-'&&(*p<'0'||*p>'9')))return false;
  char* end;errno=0;long n=strtol(p,&end,10);
  if(errno==ERANGE||end==p)return false;
  if(i+1<COUNT){if(*end!=';')return false;p=end+1;}else if(*end)return false;
  next.v[i]=n;
 }
 if(next.v[VER]!=12||next.v[HB]<0||next.v[HB]>999999||next.v[RPM]<0||next.v[RPM]>12000||
 next.v[KMH]<0||next.v[KMH]>400||next.v[SETKMH]<0||next.v[SETKMH]>326)return false;
 for(uint8_t i=COOLANT;i<=OIL;++i)if(next.v[i]!=-1000&&(next.v[i]<-48||next.v[i]>(i==OIL?190:141)))return false;
 if(next.v[RUN]<0||next.v[RUN]>1)return false;
 for(uint8_t i=LOWBEAM;i<COUNT;++i){if(i==SETKMH||i==GEAR||i==BOOST||i==LIMIT||i==FUEL||i==ECONOMY||i==OUTSIDE||i==LANE||i==BOOST_B1||i==HOLD||i==STOP||i==GAP||i==SELECTOR||i==GEARNUM||i==LEADINDEX)continue;long max=i==MENU?63:(i==CRUISE?2:1);if(next.v[i]<0||next.v[i]>max)return false;}
 if(!((next.v[GEAR]>=-2&&next.v[GEAR]<=18)||(next.v[GEAR]>=100&&next.v[GEAR]<=109)))return false;
 if(next.v[BOOST]!=-1000&&(next.v[BOOST]<0||next.v[BOOST]>510))return false;
 if(next.v[LIMIT]<0||next.v[LIMIT]>326)return false;
 if(next.v[FUEL]<-1||next.v[FUEL]>200000000L||next.v[ECONOMY]<-1||next.v[ECONOMY]>1000000L)return false;
 if(next.v[OUTSIDE]!=-1000&&(next.v[OUTSIDE]<-500||next.v[OUTSIDE]>760))return false;
 if(next.v[LANE]<0||next.v[LANE]>2||next.v[BOOST_B1]<-1||next.v[BOOST_B1]>255)return false;
 if(next.v[HOLD]<0||next.v[HOLD]>2||next.v[STOP]<0||next.v[STOP]>3)return false;
 if(next.v[GAP]<0||next.v[GAP]>4)return false;
 if(next.v[SELECTOR]<0||next.v[SELECTOR]>2||next.v[GEARNUM]<0||next.v[GEARNUM]>9)return false;
 if(next.v[LEADINDEX]<0||next.v[LEADINDEX]>1021)return false;
 // P12 gear 101..109 carries a complete manual selection in a single field.
 if(next.v[RUN] && next.v[GEAR]>=101 && next.v[GEAR]<=109){
  next.v[SELECTOR]=2;
  next.v[GEARNUM]=next.v[GEAR]-100;
 }
 out=next;return true;
}
inline void bits(uint8_t* d,uint8_t start,uint8_t len,uint32_t value) {
 for(uint8_t i=0;i<len;++i){uint8_t b=start+i,m=1U<<(b%8);if(value&(1UL<<i))d[b/8]|=m;else d[b/8]&=~m;}
}
// opendbc MLB fallback CRC8-H2F, init/xorout FF, poly2F.
// 0x3C0 adds sourced data ID C3; 0x040 adds40. No fabricated seeds for other IDs.
inline uint8_t crcStep(uint8_t c){for(uint8_t i=0;i<8;++i)c=(c&0x80)?(uint8_t)((c<<1)^0x2F):(uint8_t)(c<<1);return c;}
inline uint8_t h2f(const uint8_t* d,uint8_t dlc,bool addDataId=false,uint8_t dataId=0) {
 uint8_t c=0xFF;for(uint8_t i=1;i<dlc;++i)c=crcStep(c^d[i]);if(addDataId)c=crcStep(c^dataId);return c^0xFF;
}
struct Frame {uint16_t id,period;uint8_t dlc,checksum,seed;bool enabled;uint8_t data[8];};
// checksum 0 none, 1 H2F with optional ID-specific C3, 2 XOR with seed.
inline void integrity(Frame& f,uint8_t counter) {
 if(!f.checksum)return;
  f.data[1]=(f.data[1]&0xF0)|(counter&15);
 if(f.checksum==2){uint8_t c=f.seed;for(uint8_t i=1;i<f.dlc;++i)c^=f.data[i];f.data[0]=c;}
 else f.data[0]=h2f(f.data,f.dlc,f.id==0x3C0||f.id==0x040,f.id==0x040?0x40:0xC3);
}
enum { IGN_F,RPM_F,DISPLAY_RPM_F,SPEED_F,TEMP_F,CEL_F,WARN_F,PARK_F,LIGHT_F,HIGH_F,TURN_F,CRUISE_F,AIRBAG_F,ESP02_F,GEAR_F,WAKE_F,DIM_F,TPMS_F,DISTANCE_F,DISTANCE_WARN_F,SUSPENSION_F,SUSPENSION_LEVEL_F,OUTSIDE_F,LANE_F,ALBERT_TEMP_F,SLI_F,OIL_LIMIT_F,COOLANT647_F,FRAME_COUNT };
inline void baseFrame(uint8_t index,Frame& out) {
 static const Frame base[FRAME_COUNT] AUDI_FRAME_STORAGE={
  {0x3C0,100,4,2,0xC3,true,{0}},
  {0x105,10,8,2,0x04,AUDI_ENABLE_RPM,{0}},
  {0x107,20,8,0,0,AUDI_ENABLE_RPM,{0}},
  {0x100,20,8,2,0xAB,AUDI_ENABLE_SPEED,{0,0xE0,0xBF,0xFF,0,0,0,0}},
  {0x640,100,8,0,0,AUDI_ENABLE_TEMPERATURE,{0xC0,0x8A,0,0,0x7F,0x02,0,0}},
  {0x440,100,8,0,0,AUDI_ENABLE_CEL,{0,0x10,0x28,0,0,0,0,0x08}},
  {0x308,40,8,0,0,AUDI_ENABLE_WARNINGS||AUDI_ENABLE_SPEED,{0,0,0,0,0,0,0x7E,0x30}},
  {0x30D,50,4,0,0,AUDI_ENABLE_WARNINGS,{0}},
  {0x644,100,8,0,0,AUDI_ENABLE_LIGHTS&&AUDI_ENABLE_GATEWAY_LIGHTS,{0}},
  {0x662,100,8,0,0,AUDI_ENABLE_LIGHTS&&AUDI_ENABLE_SOURCE_HIGHBEAM,{0}},
  {0x363,50,8,0,0,AUDI_ENABLE_TURNS,{0}},
  {0x312,50,8,2,0x11,AUDI_ENABLE_CRUISE,{0}},
  {0x040,50,8,2,0x40,AUDI_ENABLE_AIRBAG_DISPLAY,{0}},
  {0x101,20,8,2,0xAA,AUDI_ENABLE_ESP02,{0,0,0x7F,0,0x02,0,0,0}},
  {0x393,80,8,2,0x90,AUDI_ENABLE_GEAR,{0,0,0x0C,0,0,0,0,0}},
  {0x6C0,1000,7,0,0,AUDI_ENABLE_WAKE,{0x04,0x02,0x05,0,0,0x1F,0}},
  {0x5F0,100,5,0,0,AUDI_ENABLE_DIMMING,{0xAD,0,0x64,0xAD,0}},
  {0x64A,100,8,0,0,AUDI_ENABLE_TPMS_SAMPLE,{0}},
  {0x30C,60,8,2,0x0F,AUDI_ENABLE_DISTANCE_DISPLAY,{0}},
  {0x324,100,8,2,0x27,AUDI_ENABLE_DISTANCE_DISPLAY,{0}},
  {0x396,100,8,0,0,AUDI_ENABLE_SUSPENSION_OFF_REQUESTS,{0}},
  {0x325,100,8,0,0,AUDI_ENABLE_SUSPENSION_OFF_REQUESTS,{0,0,0x10,0,0,0,0,0}},
  {0x66C,100,8,0,0,AUDI_ENABLE_OUTSIDE_TEMPERATURE,{0}},
  {0x397,100,8,0,0,AUDI_ENABLE_LANE_INDICATOR,{0}},
  {0x288,100,8,0,0,AUDI_ENABLE_TEMPERATURE&&AUDI_ALBERT_COOLANT,{0}},
  {0x181,100,8,0,0,AUDI_EXPERIMENTAL_SLI,{0}},
  {0x670,100,8,0,0,AUDI_ENABLE_OIL_RPM_LIMIT,{0}},
  {0x647,100,8,0,0,AUDI_ENABLE_TEMPERATURE&&AUDI_DUAL_COOLANT_IDS,{0}}
 };
 #ifdef __AVR__
 memcpy_P(&out,&base[index],sizeof(Frame));
#else
 out=base[index];
#endif
}
struct FrameSelection {
 uint8_t index;Frame selected={},discarded={};
 explicit FrameSelection(uint8_t i):index(i){}
 Frame& operator[](uint8_t i){return i==index?selected:discarded;}
};
// Configurable simulation policy; DBC defines the byte scaling, not this curve.
inline uint8_t oilRpmLimitRaw(long oilC){
 long rpm=AUDI_OIL_LIMIT_WARM_RPM;
 if(oilC!=-1000){
  if(oilC<=AUDI_OIL_LIMIT_COLD_C)rpm=AUDI_OIL_LIMIT_COLD_RPM;
  else if(oilC<AUDI_OIL_LIMIT_WARM_C)rpm=AUDI_OIL_LIMIT_COLD_RPM+
   (oilC-AUDI_OIL_LIMIT_COLD_C)*(AUDI_OIL_LIMIT_WARM_RPM-AUDI_OIL_LIMIT_COLD_RPM)/(AUDI_OIL_LIMIT_WARM_C-AUDI_OIL_LIMIT_COLD_C);
 }
 if(rpm<50)rpm=50;if(rpm>12750)rpm=12750;
 return (uint8_t)((rpm+25)/50);
}
template<class Frames> inline void build(const State& s,Frames& f,uint32_t now) {
 for(uint8_t i=0;i<FRAME_COUNT;++i)baseFrame(i,f[i]);
 bool run=s.v[RUN];
 // Motor_18 MO_obere_Drehzahlgrenze: bit56|8, 50rpm/bit.
 // Byte7 bit7 is MO_Drehzahl_Warnung: left clear, no warning/chime request.
 f[OIL_LIMIT_F].data[7]=oilRpmLimitRaw(run?s.v[OIL]:-1000);
 f[OIL_LIMIT_F].enabled=AUDI_ENABLE_OIL_RPM_LIMIT&&run;

 // Experimental D4 port of the USER-MAPPED Taycan 0x181 encoder.
 // Normal numeric sign: Byte1 style00; Bytes2/3 LE(raw=(nearest5kmh/5)<<3);
 // Byte6=01 hides three dots. No added counter/checksum/suppression flags.
 // Numeric5kmh is not established; outside10..250 use empty sign, not a false limit.
 uint16_t signRaw=0;
 if(run&&s.v[LIMIT]>=10&&s.v[LIMIT]<=250)
  signRaw=(uint16_t)(((s.v[LIMIT]+2)/5)<<3);
 f[SLI_F].data[1]=(uint8_t)signRaw;
 f[SLI_F].data[2]=(uint8_t)(signRaw>>8);
 f[SLI_F].data[5]=0x01;
 uint32_t rpmQ=s.rpmQ>=0?s.rpmQ:s.v[RPM]*256UL;
 uint32_t speedQ=s.speedQ>=0?s.speedQ:s.v[KMH]*256UL;
 // Supplied header: 66C Byte8 raw138=19C; other fields remain neutral.
 f[OUTSIDE_F].data[7]=s.v[OUTSIDE]!=-1000?(s.v[OUTSIDE]+502)/5:255;
 // RUN27 from supplied header and captured trace. Offline01 remains source ACC/OFF request.
 f[IGN_F].data[2]=run?0x27:0x01;
 bits(f[RPM_F].data,16,16,run?(rpmQ+32)/64:0);
 bits(f[RPM_F].data,39,1,run&&s.v[RPM]>0);
 // Explicit isolated Byte1 test only; -1 leaves sourced gameplay layout unchanged.
 f[DISPLAY_RPM_F].data[0]=run&&s.v[BOOST_B1]>=0?s.v[BOOST_B1]:0;
 bits(f[LANE_F].data,61,1,run&&s.v[LANE]==2);
 bits(f[LANE_F].data,62,1,run&&s.v[LANE]==1);
 // DBC display RPM=raw*3, 12 bits, Byte4 plus low nibble Byte5.
 bits(f[DISPLAY_RPM_F].data,24,12,run?(rpmQ+384)/768:0);
 // BOOST is absolute pressure in centibar; 511 is the DBC error value.
 bits(f[DISPLAY_RPM_F].data,39,9,run&&s.v[BOOST]!=-1000?s.v[BOOST]:511);
 bits(f[DISPLAY_RPM_F].data,48,15,s.fuelCounter);
 bits(f[DISPLAY_RPM_F].data,63,1,s.fuelOverflow);
 bits(f[SPEED_F].data,32,16,run?(speedQ*100+128)/256:0);
 bits(f[SPEED_F].data,48,1,run&&s.v[ESCOFF]);
 bits(f[SPEED_F].data,49,1,run&&s.v[ESCOFF]);
 bits(f[SPEED_F].data,56,1,run&&s.v[ABS]);
 bits(f[SPEED_F].data,57,1,run&&s.v[ESC]&&!s.v[ESCOFF]);
 bool coolant=run&&s.v[COOLANT]!=-1000,oil=run&&s.v[OIL]!=-1000;
 f[COOLANT647_F].enabled=AUDI_ENABLE_TEMPERATURE&&AUDI_DUAL_COOLANT_IDS&&coolant;
 f[COOLANT647_F].data[0]=coolant?(uint8_t)(((s.v[COOLANT]+48)*4+1)/3):0;

 // Source baseline intake8A is static, not a live game reading.
 bits(f[TEMP_F].data,1,1,!oil);bits(f[TEMP_F].data,2,1,!coolant);
 // Preserve source baseline intake8A when live; flags mark unknown oil/coolant.
 f[TEMP_F].data[2]=oil?(uint8_t)(s.v[OIL]+60):254;
 f[TEMP_F].data[3]=coolant?(uint8_t)(((s.v[COOLANT]+48)*4+1)/3):254;
 // Albert HEX recovered pair: 288 B1/B2=T+78, 640 B4=T+100.
 // Preserve the pair because the individual responsible frame is not isolated.
 // Original HEX timing is not recovered; use the existing 100ms temperature period.
 if(AUDI_ALBERT_COOLANT){
  bool known=run&&coolant;
  f[TEMP_F].enabled=AUDI_ENABLE_TEMPERATURE&&known;
  f[ALBERT_TEMP_F].enabled=AUDI_ENABLE_TEMPERATURE&&known;
  memset(f[TEMP_F].data,0,8);
  if(known){
   f[TEMP_F].data[3]=(uint8_t)(s.v[COOLANT]+100);
   f[ALBERT_TEMP_F].data[0]=f[ALBERT_TEMP_F].data[1]=(uint8_t)(s.v[COOLANT]+78);
  }
 }
 bits(f[CEL_F].data,49,1,run&&s.v[CEL]);
 // Ready has no verified dedicated icon code. Stopped=1; confirmed safety-disabled=2.
 bits(f[CEL_F].data,32,4,run?(s.v[STOP]==2?1:(s.v[STOP]==3?2:0)):0);
 // Explicit OFF defaults: no object, acoustic request, text or optical warning.
 // Only a real bound distance-warning input enables these display requests.
 bool marker=AUDI_ENABLE_ACC_MARKER&&run&&s.v[CRUISE]==2&&s.v[SETKMH]>0;
 bool acc=run&&s.v[ACCACTIVE]&&s.v[CRUISE]==2&&s.v[SETKMH]>0;
 bool lead=acc&&s.v[LEAD]; // upper target car only while ACC active AND a real lead exists
 bool distanceWarning=lead&&s.v[DISTWARN];
 bits(f[DISTANCE_F].data,12,10,marker?(s.v[SETKMH]*100+16)/32:1022);
 bits(f[DISTANCE_F].data,41,1,AUDI_ACC_RING_TYPE);
 bits(f[DISTANCE_F].data,43,1,marker); // target marker independent of road speed / lead presence
 bits(f[DISTANCE_F].data,48,7,marker&&!distanceWarning?AUDI_ACC_LCD_SET_TEXT:0);
 bits(f[DISTANCE_F].data,22,2,acc?2:(marker?1:0));
 bits(f[DISTANCE_F].data,40,1,distanceWarning);
 bits(f[DISTANCE_F].data,61,3,acc?2:(marker?1:0));
 bits(f[DISTANCE_F].data,24,10,lead?s.v[LEADINDEX]:0);
 bits(f[DISTANCE_F].data,46,2,lead?1:0);
 bits(f[DISTANCE_F].data,42,1,acc&&s.v[GAP]>0);
 bits(f[DISTANCE_F].data,37,3,acc?s.v[GAP]:0);
 bits(f[DISTANCE_WARN_F].data,35,1,distanceWarning);
 // Restraint display requests only. Never send physical crash/MKB commands.
 bits(f[AIRBAG_F].data,24,1,run&&s.v[AIRBAG]); // AB_Lampe
 bits(f[AIRBAG_F].data,27,1,run&&s.v[AIRBAG]); // relevant safety-system warning candidate
 bits(f[AIRBAG_F].data,32,1,run&&s.v[BELT]&&(s.v[GEAR]==-2||s.v[GEAR]==0));
 // Keep braking_guard text codes and all ACC actuator-command messages absent.
 bool blink=(now/250)%2==0;
 uint32_t speed308=run?(uint32_t)(speedQ*(AUDI_SPEED_308_RAW_PER_KMH/256.0f)+0.5f):0;
 if(speed308>32767)speed308=32767;
 bits(f[WARN_F].data,16,15,speed308);
 bits(f[WARN_F].data,4,1,run&&s.v[ESC]&&!s.v[ESCOFF]&&blink);
 bits(f[WARN_F].data,5,1,run&&s.v[ABS]);
 bits(f[WARN_F].data,6,1,run&&s.v[BRAKEWARN]); // BK_Lampe, NOT parking
 bits(f[WARN_F].data,15,1,run&&s.v[ESCOFF]);
 bits(f[WARN_F].data,31,1,run&&s.v[ESC]&&!s.v[ESCOFF]&&blink);
 bits(f[PARK_F].data,2,1,run&&s.v[PARKING]); // red EPB function lamp
 bits(f[PARK_F].data,8,1,run&&s.v[HOLD]==2&&!s.v[PARKING]); // active hold only; red parking has priority
 // No unexplained original Byte2=02: DBC identifies it as brake-pad warning.
 bits(f[LIGHT_F].data,27,1,run&&(s.v[LOWBEAM]||s.v[HIGHBEAM]));
 bits(f[LIGHT_F].data,30,1,run&&s.v[REARFOG]);
 bits(f[LIGHT_F].data,33,3,run&&(s.v[LOWBEAM]||s.v[HIGHBEAM])?4:1);
 if(AUDI_FRONT_FOG_AS_ALLWEATHER)bits(f[LIGHT_F].data,36,1,run&&s.v[FRONTFOG]);
 // User header explicitly identifies low=B1mask04 and high=B3mask04 on0x662.
 f[HIGH_F].data[0]=run&&(s.v[LOWBEAM]||s.v[HIGHBEAM])?4:0;
 f[HIGH_F].data[2]=run&&s.v[HIGHBEAM]?4:0;
 f[HIGH_F].data[4]=run&&s.v[AUTOHIGH]?0x10:0; // Audi auto symbol stays ON alongside blue high beam
 bits(f[ESP02_F].data,15,1,!run||s.v[KMH]==0); // standstill, neutral acceleration/yaw
 long gear=s.v[GEAR];
 uint8_t selector=gear==-2?2:(gear==-1?3:(gear==0?4:(s.v[SELECTOR]==2?5:(s.v[SELECTOR]==1?AUDI_GEAR_S_BYTE:5))));
 f[GEAR_F].data[3]=selector;
 // WBA_02 WBA_eing_Gang bits28..31: raw2=1st through raw10=9th.
 // Number is zero when unavailable; never infer first gear from D alone.
 if(run&&gear>0&&s.v[GEARNUM]>=1&&s.v[GEARNUM]<=9)
  bits(f[GEAR_F].data,28,4,s.v[GEARNUM]+1);
 f[GEAR_F].data[1]=gear==-2?0x20:0;
 // Exycal: b0 XOR and b1 rolling counter are filled by integrity().
 if(run && gear>0 && s.v[SELECTOR]==2){
  f[GEAR_F].data[2]=0x1E;
  if(s.v[GEARNUM]>=1 && s.v[GEARNUM]<=9){
   const uint8_t n=uint8_t(s.v[GEARNUM]+1);
   uint8_t layout=A8_MANUAL_LAYOUT;
#ifdef A8_ISOLATED_TEST
   layout=a8TestLayout;
#endif
   f[GEAR_F].data[3]=layout==1?(0x50|n):layout==2?((n<<4)|5):((n<<4)|n);
   if(layout==3)bits(f[DISPLAY_RPM_F].data,8,4,s.v[GEARNUM]);
  }
 }

 f[DIM_F].data[0]=f[DIM_F].data[3]=run&&(s.v[LOWBEAM]||s.v[HIGHBEAM])?0xFD:0xAD;
 f[WAKE_F].enabled=AUDI_ENABLE_WAKE&&run;
 f[DIM_F].enabled=AUDI_ENABLE_DIMMING&&run;
 f[TPMS_F].enabled=AUDI_ENABLE_TPMS_SAMPLE&&run;
 bool l=run&&(s.v[LEFT]||s.v[HAZARD]),r=run&&(s.v[RIGHT]||s.v[HAZARD]);
 bits(f[TURN_F].data,8,1,l);bits(f[TURN_F].data,9,1,r);bits(f[TURN_F].data,10,1,run&&s.v[HAZARD]);
 // DBC cluster phase bits, generated at2Hz from steady selected flags.
 bits(f[TURN_F].data,18,1,l&&blink);bits(f[TURN_F].data,19,1,r&&blink);
 uint8_t cruise=run?s.v[CRUISE]:0;
 bits(f[CRUISE_F].data,12,10,cruise==2?(uint32_t)(s.v[SETKMH]*100+16)/32:1022);
 bits(f[CRUISE_F].data,22,2,cruise?1:0); // documented typical green
 bits(f[CRUISE_F].data,48,7,cruise==2?52:0); // SET / GRA symbol
 bits(f[CRUISE_F].data,61,3,cruise==2?3:(cruise==1?2:0));
 // A6 source Byte7=B4 versus text52=34: additional source flag, A8 unverified.
 bits(f[CRUISE_F].data,55,1,AUDI_CRUISE_LCD_SOURCE_FLAG&&cruise==2&&s.v[SETKMH]>0);
 // Same cluster display area as cruise: exceed warning temporarily takes priority.
 // Keep 0x312 fully idle when cruise is off.
 if(AUDI_ENABLE_SPEED_LIMIT_DISPLAY&&run&&s.v[LIMIT]>0&&cruise&&s.overspeed){
  bits(f[CRUISE_F].data,12,10,(s.v[LIMIT]*100+16)/32);
  bits(f[CRUISE_F].data,22,2,s.overspeed?2:1);
  bits(f[CRUISE_F].data,48,7,s.overspeed?19:22);
  bits(f[CRUISE_F].data,55,1,0);
  bits(f[CRUISE_F].data,61,3,2);
 }
}
struct FuelCounter {
 uint16_t counter=0;bool overflow=false,clock=false;long previous=-1;uint32_t last=0;float fraction=0;
 void add(uint32_t ul){uint32_t sum=counter+ul;if(sum>=32768)overflow=true;counter=sum%32768;}
 void update(const State& s,uint32_t now){
  uint32_t dt=clock?(uint32_t)(now-last):0;last=now;clock=true;
  if(!s.v[RUN]){previous=-1;fraction=0;return;}
  if(s.v[FUEL]>=0){
   if(previous>=s.v[FUEL]){
    uint32_t units=(uint32_t)(previous-s.v[FUEL]);
    // Reject reset/vehicle-change jumps above max(10mL,1L/s).
    if(units<=((dt>10?dt:10)*100UL))add(units*10UL);
   }
   previous=s.v[FUEL];fraction=0;return;
  }
  previous=-1;
  // Missing fuel volume: explicitly labelled average-rate approximation only.
  if(s.v[ECONOMY]>=0&&dt>0&&dt<=2500&&s.v[KMH]>0){
   float ul=fraction+(float)s.v[ECONOMY]*s.v[KMH]*dt/360000.0f;
   uint32_t whole=(uint32_t)ul;fraction=ul-whole;add(whole);
  }else fraction=0;
 }
};
struct Filter {
 long previousLimit=0;uint32_t gaugeClock=0;bool gaugeStarted=false;
 static int32_t approach(int32_t value,int32_t target,uint32_t dt,uint16_t tau){
  if(!tau)return target;
  int32_t delta=target-value;
  int32_t step=delta*(int32_t)dt/(int32_t)(tau+dt);
  if(!step&&delta)step=delta>0?1:-1;
  return value+step;
 }
 State stable;int8_t candidate[COUNT];uint32_t since[COUNT];
 Filter(){memset(candidate,0,sizeof(candidate));memset(since,0,sizeof(since));}
 void reset(){
  previousLimit=0;gaugeClock=0;gaugeStarted=false;
  memset(candidate,0,sizeof(candidate));memset(since,0,sizeof(since));
  memset(stable.v,0,sizeof(stable.v));stable.rpmQ=stable.speedQ=-1;
  stable.fuelCounter=0;stable.fuelOverflow=false;stable.overspeed=false;
  stable.v[COOLANT]=stable.v[OIL]=stable.v[BOOST]=stable.v[OUTSIDE]=-1000;
  stable.v[FUEL]=stable.v[ECONOMY]=stable.v[BOOST_B1]=-1;
 }
 void update(const State& in,uint32_t now){
  for(uint8_t i=0;i<COUNT;++i){
   if(i==GEAR||i==SELECTOR||i==GEARNUM||i==CRUISE||i==ACCACTIVE||i==LEAD||i==DISTWARN||i<LOWBEAM||i==MENU||i==SETKMH||i==BOOST||i==LIMIT||i==FUEL||i==ECONOMY||i==OUTSIDE||i==BOOST_B1||i==GAP||i==LEADINDEX){stable.v[i]=in.v[i];continue;}
   if(i==ABS||i==ESC||i==BRAKEWARN ){if(in.v[i]){stable.v[i]=1;since[i]=now;}else if((uint32_t)(now-since[i])>=(i==BRAKEWARN?1000UL:300UL))stable.v[i]=0;continue;}
   if(in.v[i]!=candidate[i]){candidate[i]=in.v[i];since[i]=now;}
   if((uint32_t)(now-since[i])>=60)stable.v[i]=candidate[i];
  }
  // Fixed-point smoothing at 10ms or longer intervals, independent of loop rate.
  if(!gaugeStarted){stable.rpmQ=in.v[RPM]*256L;stable.speedQ=in.v[KMH]*256L;gaugeClock=now;gaugeStarted=true;}
  uint32_t dt=(uint32_t)(now-gaugeClock);
  if(dt>=10){if(dt>250)dt=250;gaugeClock=now;
   stable.rpmQ=approach(stable.rpmQ,in.v[RPM]*256L,dt,AUDI_RPM_SMOOTH_MS);
   stable.speedQ=approach(stable.speedQ,in.v[KMH]*256L,dt,AUDI_SPEED_SMOOTH_MS);
  }
  long limit=stable.v[LIMIT];
  if(limit!=previousLimit){stable.overspeed=false;previousLimit=limit;}
  if(!stable.v[RUN]||limit<=0)stable.overspeed=false;
  else if(stable.v[KMH]>limit+AUDI_OVERSPEED_MARGIN_KMH)stable.overspeed=true;
  else if(stable.v[KMH]<=limit-AUDI_OVERSPEED_CLEAR_KMH)stable.overspeed=false;
 }
};
}

