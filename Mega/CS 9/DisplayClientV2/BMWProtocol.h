#ifndef BMW_PROTOCOL_H

#define BMW_PROTOCOL_H

#include <stdint.h>

#include <stdlib.h>

#include <string.h>

#include <errno.h>

#include "BMWConfig.h"

namespace BMW {

const uint8_t FIELD_COUNT=78;

const long PROFILE=1010;

inline long limit(long x,long a,long b){return x<a?a:(x>b?b:x);}

inline bool number(const char* p,long& v){

 if(!p||!*p||(*p!='-'&&(*p<'0'||*p>'9'))||(*p=='-'&&!p[1]))return false;

 for(const char* q=p+1;*q;q++)if(*q<'0'||*q>'9')return false;

 errno=0;char* end;v=strtol(p,&end,10);return errno!=ERANGE&&!*end;

}

inline uint8_t crc(const uint8_t* p,uint8_t n,uint8_t final,uint8_t initial=255){

 uint8_t c=initial;for(uint8_t i=0;i<n;i++){c^=p[i];for(uint8_t j=0;j<8;j++)c=(c&128)?uint8_t((c<<1)^0x1D):uint8_t(c<<1);}return c^final;

}

struct State {

 long v[FIELD_COUNT];char gear[5];

 State(){reset();}

 void reset(){memset(v,0,sizeof(v));v[15]=PROFILE;v[22]=-1000;v[23]=-1;v[33]=-1;v[34]=-32768;v[35]=-1;v[38]=-1000;v[40]=-1;v[41]=-10000;v[42]=-1;v[43]=-1;v[48]=-1;v[57]=7;v[58]=-1;v[65]=-1;v[66]=-1;v[68]=-1;v[69]=-1;v[71]=-1;v[72]=-1;v[74]=-1;v[77]=30;strcpy(gear,"N");}

 bool parse(char* text){

  char* p[FIELD_COUNT];p[0]=text;uint8_t count=1;

  for(char* c=text;*c;c++)if(*c==';'){if(count>=FIELD_COUNT)return false;*c=0;p[count++]=c+1;}

  if((count!=FIELD_COUNT&&count!=75&&count!=72&&count!=71&&count!=69&&count!=68&&count!=67&&count!=66&&count!=61&&count!=60)||strlen(p[2])>4)return false;

  State n;for(uint8_t i=0;i<count;i++)if(i!=2&&!number(p[i],n.v[i]))return false;
  if(n.v[75]<0||n.v[75]>1||n.v[76]<0||n.v[76]>1||n.v[77]<30||n.v[77]>300)return false;
  if(n.v[72]<-1||n.v[72]>100||n.v[73]<0||n.v[73]>1||n.v[74]<-1||n.v[74]>65535)return false;
  if(n.v[71]<-1||n.v[71]>100)return false;
  if(n.v[69]<-1||n.v[69]>2000000||n.v[70]<0||n.v[70]>1)return false;
  if(n.v[68]<-1||n.v[68]>1)return false;
  if(n.v[67]<0||n.v[67]>2)return false; // 0 BeamNG, 1 ETS2 metric, 2 ATS imperial; physical speed stays km/h.
  if(n.v[66]<-1||n.v[66]>1)return false;
  if(n.v[60]<0||n.v[60]>12)return false;
  if(n.v[61]<0||n.v[61]>1||n.v[62]<0||n.v[62]>1||n.v[63]<0||n.v[63]>4||n.v[64]<0||n.v[64]>2||n.v[65]<-1||n.v[65]>1)return false;

  if(n.v[15]!=PROFILE)return false;

  const uint8_t flags[]={5,6,7,8,9,10,12,16,18,20,21,24,25,27,28,29,37,39,44,45,46,47,49,51,52,53,54};

  for(uint8_t i=0;i<sizeof(flags);i++)if(n.v[flags[i]]<0||n.v[flags[i]]>1)return false;

  if(n.v[26]<0||n.v[26]>2)return false;

  if(n.v[0]<0||n.v[0]>10000||n.v[1]<0||n.v[1]>500||n.v[3]<-40||n.v[3]>150||n.v[4]<0||n.v[4]>3||n.v[11]<0||n.v[11]>2||n.v[13]<0||n.v[13]>3||n.v[17]<0||n.v[17]>3||n.v[14]<0||n.v[14]>999999||n.v[19]<0||n.v[19]>500||n.v[22]<-1000||n.v[22]>200||n.v[23]<-1||n.v[23]>5000||n.v[30]<0||n.v[30]>2||n.v[31]<0||n.v[31]>11||n.v[32]<0||n.v[32]>4||n.v[33]<-1||n.v[33]>500||n.v[34]<-32768||n.v[34]>7160||n.v[35]<-1||n.v[35]>255||n.v[36]<0||n.v[36]>4||n.v[38]<-1000||n.v[38]>2000||n.v[40]<-1||n.v[40]>359||(n.v[41]!=-10000&&(n.v[41]<-1000||n.v[41]>1500))||n.v[42]<-1||n.v[42]>40000||n.v[43]<-1||n.v[43]>86399||n.v[48]<-1||n.v[48]>100||n.v[50]<0||n.v[50]>11||n.v[50]==6||n.v[55]<0||n.v[55]>31||n.v[56]<0||n.v[56]>4095)return false;

  if((n.v[57]!=7&&n.v[57]!=30&&n.v[57]!=80&&n.v[57]!=130)||n.v[58]<-1||n.v[58]>2550||n.v[59]<0||n.v[59]>8)return false;

  strcpy(n.gear,p[2]);for(char* c=n.gear;*c;c++)if(*c>='a'&&*c<='z')*c-=32;

  bool valid=!strcmp(n.gear,"P")||!strcmp(n.gear,"N")||!strcmp(n.gear,"R")||!strcmp(n.gear,"D")||!strcmp(n.gear,"L")||!strcmp(n.gear,"0")||!strcmp(n.gear,"-1");

  const char* g=n.gear;if(*g=='M'||*g=='S'||*g=='D'||*g=='A')g++;

  if(g[0]>='1'&&g[0]<='9'&&!g[1])valid=true;

  if(!valid)return false;
  if(n.v[67]!=0){
   if(!strcmp(n.gear,"0"))strcpy(n.gear,"N");
   else if(!strcmp(n.gear,"-1"))strcpy(n.gear,"R");
   else if(strcmp(n.gear,"P")&&strcmp(n.gear,"N")&&strcmp(n.gear,"R"))strcpy(n.gear,"D");
  }
  *this=n;return true;

 }

};

// The host owns the latch because serialspeed is roundedtokm/h.
// Neverre-arm from roundedzeros or add anSgear/ESCenabled gate here.
inline bool launchForwardGear(const char* gear){
 if(!strcmp(gear,"D")||!strcmp(gear,"L"))return true;
 const char* p=gear;if(*p=='D'||*p=='S'||*p=='M'||*p=='A')++p;
 return p[0]>='1'&&p[0]<='9'&&!p[1];
}
struct LaunchLatch {
 bool active=false;
 void update(State& s){
  active=s.v[4]>=2&&s.v[37]!=0&&s.v[1]<33&&launchForwardGear(s.gear);
  s.v[37]=active?1:0;
 }
};

struct Frame {uint16_t id;uint8_t len;uint16_t period;bool enabled;uint8_t data[8];};

enum Index {WAKE,IGN,SPEED,RPM,TEMP,PARK,ABS_BASE,GEAR,LIGHTS,TURNS,MODE,TRACTION,MIL,TPMS_LOSS,DSC_OFF,TC_ACTIVE,BRAKE_WARN,DOOR_FL,DOOR_FR,DOOR_RL,DOOR_RR,HOOD,BOOT,SEATBELT,OVERHEAT,FUEL,STEERING,SAFETY,RESTRAINT,BELT,BC,CRUISE_TEST,AUTO_H,AUTO_H_ACTIVE,AIRBAG,GENERIC_BRAKE,COOLANT_GAUGE,CLOCK,LANE_TEST,LAUNCH_MESSAGE,ECO_NAV,GEAR_RING,FLA_BASELINE,TPMS_STATUS,EPS_STATUS,SEATBELT_G02,SPEED_WARNING,SOS_CLEAR_FIRST,ACC_BASE=SOS_CLEAR_FIRST+5,CC_PROBE_FIRST=ACC_BASE+1,AUTO_STOP=CC_PROBE_FIRST+BMWConfig::CC_PROBE_COUNT,SERVICE_CLEAR=AUTO_STOP+1,F10_TYRE_RAW,SOS_STATUS,PEDESTRIAN_CLEAR_FIRST,COMPASS=PEDESTRIAN_CLEAR_FIRST+3,UNITS,AMBIENT_BRIGHTNESS,FRAME_COUNT};

inline void raw(Frame& f,uint16_t id,uint8_t len,uint16_t period){f.id=id;f.len=len;f.period=period;f.enabled=true;memset(f.data,0,8);}

inline void protectedFrame(Frame& f,uint16_t id,const uint8_t* p,uint8_t n,uint8_t final,uint16_t period){raw(f,id,n+1,period);f.data[0]=crc(p,n,final);memcpy(f.data+1,p,n);}

inline void checkControl(Frame& f,uint16_t id,uint16_t code,bool on,uint8_t clear=0x28,uint8_t set=0x29){raw(f,id,8,100);f.data[0]=0x40;f.data[1]=code&255;f.data[2]=code>>8;f.data[3]=on?set:clear;for(uint8_t i=4;i<8;i++)f.data[i]=255;}

inline uint8_t gearNumber(const char* g){if(*g=='M'||*g=='S'||*g=='D'||*g=='A')g++;return g[0]>='1'&&g[0]<='9'&&!g[1]?g[0]-'0':0;}

inline uint8_t gearMode(const char* g){if(!strcmp(g,"P"))return 0x20;if(!strcmp(g,"R")||!strcmp(g,"-1"))return 0x40;if(!strcmp(g,"N")||!strcmp(g,"0"))return 0x60;if(g[0]=='M'&&gearNumber(g))return 2;if(g[0]=='S'&&gearNumber(g))return 0x81;return 0x80;}

inline void buildCCProbe(Frame* f,bool held,uint8_t choice,bool enabled,uint8_t clear,uint8_t set){

 for(uint8_t i=0;i<BMWConfig::CC_PROBE_COUNT;i++){

  checkControl(f[i],0x5C0,BMWConfig::CC_PROBE_CODES[i],held&&i==choice,clear,set);

  f[i].enabled=enabled;

 }

}

// Display-only filter: raw telemetry and launch decisions remain unchanged.

// Single instance in SHCustomProtocol. Q8 arithmetic avoids large AVR products.
struct EcoFilter {
 int32_t q1=25600,q2=25600;
 uint8_t update(long target,uint32_t dt){
  target=limit(target,8,200);if(dt>100)dt=100;if(!dt)return uint8_t((q2+128)/256);
  const int32_t tau=target<100?BMWConfig::F10_CHARGE_FILTER_MS:650;
  q1+=(target*256L-q1)*int32_t(dt)/(tau+int32_t(dt));
  int32_t step=(q1-q2)*int32_t(dt)/(tau+int32_t(dt));
  int32_t cap=(target<100?BMWConfig::F10_CHARGE_SLEW_PER_SECOND:20L)*256L*int32_t(dt)/1000;
  step=limit(step,-cap,cap);q2+=step;
  return uint8_t(limit((q2+128)/256,8,200));
 }
};
// F02-derived F0/F6 energy-recovery candidate; retain existing speed hysteresis.
inline uint8_t& injectedFuelCounter(){static uint8_t value=0;return value;}
inline void updateAcFuel(long millilitresPerHour,bool on,uint32_t dt){
 static uint32_t remainder=0;
 if(!on||millilitresPerHour<0){remainder=0;return;}
 if(dt>1000)dt=1000;
 // One counter tick is 256 microlitres; mL/hour * milliseconds / 921600.
 uint32_t amount=uint32_t(millilitresPerHour)*dt+remainder;
 injectedFuelCounter()=uint8_t(injectedFuelCounter()+amount/921600UL);remainder=amount%921600UL;
}
inline uint8_t& chargeByte(){static uint8_t value=0xF0;return value;}
inline void updateChargeBar(long speed,long filtered,bool on){
 if(!on||speed<=2||filtered>=99)chargeByte()=0xF0;
 else if(filtered<=92)chargeByte()=0xF6;
}
// Speed-only display model. No pedal, RPM or consumption inputs.
struct SpeedEco {
 bool initialized=false;float speed=0,accel=0,charge=0;EcoFilter output;
 uint8_t update(long kmh,bool on,uint32_t dt){
  if(!on){initialized=false;speed=accel=charge=0;chargeByte()=0xF0;return output.update(100,dt);}
  if(!initialized){speed=limit(kmh,0,500);accel=charge=0;initialized=true;}
  if(dt>100)dt=100;
  if(dt){
   float previous=speed;
   speed+=(float(limit(kmh,0,500))-speed)*float(dt)/(450.0f+dt);
   float derivative=(speed-previous)*1000.0f/float(dt);
   accel+=(derivative-accel)*float(dt)/(650.0f+dt);
   float desired=(speed>2&&accel<-.2f)?(-accel-.2f)/BMWConfig::F10_CHARGE_FULL_DECEL_KMH_S:0;
   if(desired>1)desired=1;
   charge+=(desired-charge)*float(dt)/((desired>charge?BMWConfig::F10_CHARGE_ATTACK_MS:500.0f)+dt);
  }
  // Idle neutral; speed alone sets power. Deceleration takes precedence.
  long target=100;
  if(speed>2){
   if(charge>.025f)target=100-long(charge*92.0f+.5f);
   else target=100+long((speed<130?speed/130.0f:1.0f)*100.0f+.5f);
  }
  // F02 energy-recovery endpoints; hysteresis avoids flicker near neutral.
  if(speed<=2||charge<.035f)chargeByte()=0xF0;
  else if(charge>.08f)chargeByte()=0xF6;
  return output.update(target,dt);
 }
};
inline uint8_t& ecoRequest(){static uint8_t value=100;return value;}
struct RpmFilter {

 int32_t q=0;bool initialized=false;

 long update(long rpm,bool on,uint32_t dt){

  if(!on){q=0;initialized=false;return 0;}

  int32_t target=limit(rpm,0,10000)*256L;

  if(!initialized){q=target;initialized=true;}

  else{if(dt>100)dt=100;q+=(target-q)*int32_t(dt)/int32_t(BMWConfig::F10_RPM_SMOOTHING_MS+dt);}

  return (q+128)/256;

 }

};

inline void f10Rpm(Frame& f,long rpm,const char* gear,uint8_t sequence=0){

 uint8_t num=gearNumber(gear),mode=gearMode(gear);

 uint8_t rpmGear=mode==0x40?2:(mode==0x60?1:(num?num+4:0));

 // Low nibble of wire byte 1 is the alive counter, NOT RPM or engine status.
 uint16_t rawRpm=uint16_t((limit(rpm,0,10000)/10)<<4)|uint8_t(sequence%15);

 uint8_t rp[]={uint8_t(rawRpm),uint8_t(rawRpm>>8),0xC0,chargeByte(),rpmGear,0xFF,0xFF};

 protectedFrame(f,0x0F3,rp,7,0x7A,10);

}

// Trace-derivedMSACRC83matches461/461G01samples;F10displaystatesremainuser-tested02/04/06.

inline void f10Msa(const State& s,Frame& frame,uint8_t sequence){

 const long* v=s.v;bool on=v[4]>=2;

 raw(frame,0x30B,8,BMWConfig::F10_MSA_INTERVAL_MS);

 uint8_t alive=sequence%15;

 bool stopGear=(s.gear[0]=='D'||s.gear[0]=='S'||s.gear[0]=='M')&&(s.gear[1]==0||(s.gear[1]>='1'&&s.gear[1]<='9'&&s.gear[2]==0));

 uint8_t display=(on&&v[1]>0)?0x02:BMWConfig::F10_MSA_HIDDEN_STATE;

 if(v[1]==0&&((on&&stopGear)||v[4]==0)){

  if(v[36]==2)display=(v[22]>45&&v[22]<=200)?4:2; // GuardfallbackaswellasJSrequest.

  else if(v[36]==1)display=2;

 }

 uint8_t body[]={uint8_t(0x50|alive),3,display,0x70,0,0xFF,0x1F};

 if(BMWConfig::F10_MSA_USE_STATIC_PATTERN){

  frame.data[0]=sequence;

#ifdef ARDUINO

  frame.data[1]=uint8_t(random(0x50,0x5F));

#else

  frame.data[1]=0x53;

#endif

  memcpy(frame.data+2,body+1,6);

 }else{

  frame.data[0]=crc(body,7,BMWConfig::F10_MSA_CRC_FINAL_XOR);

  memcpy(frame.data+1,body,7);

 }

}

// Restore the user's F10-tested side-line/arrow format; F02 0x94 removed.
inline bool displayMph(const State& s){return s.v[67]==2||(s.v[67]==0&&BMWConfig::F10_CRUISE_DISPLAY_MPH);}
// F02 ambient-brightness signal: bright keeps white/day design; dark follows lights.
// Drive the requested profile from actual parking/headlights, never DRL or AHB standby.
inline void f10AmbientBrightness(const State& s,Frame& f){
 raw(f,0x2A5,8,250);f.enabled=s.v[4]>=2;
 bool night=s.v[5]!=0||s.v[6]!=0||s.v[8]!=0;
 f.data[0]=night?0x00:0x30;
}
// Published r00li/CarCluster F-series 0x291 layout; bench acceptance still required.
inline void f10Units(const State& s,Frame& f){
 raw(f,0x291,8,1000);f.enabled=s.v[4]>=2; // Reassert mph when returning to BeamNG from ETS2.
 f.data[0]=2;f.data[1]=18;f.data[2]=uint8_t((s.v[67]==1?1:0)|(BMWConfig::F10_RANGE_MILES?0x80:0));
}
inline void f10Speed(const State& s,Frame& frame,uint8_t sequence){
 uint16_t speed=uint16_t(limit((s.v[1]*6401L)/100,0,65535));
 uint8_t body[]={uint8_t(0xC0|sequence%15),uint8_t(speed),uint8_t(speed>>8),uint8_t(s.v[1]?0x91:0x81)};
 protectedFrame(frame,0x1A1,body,4,0xA9,20);
}
inline void f10Lane(const State& s,Frame& frame,uint8_t sequence){
 raw(frame,0x327,8,100);frame.enabled=s.v[4]>=2&&BMWConfig::ENABLE_EXPERIMENTAL_LANE;
 if(!s.v[54]||(BMWConfig::F10_LANE_REQUIRES_CRUISE&&s.v[13]<=0))return; // Original enabled-state amber lines; arrows follow departure.
 uint8_t cycle=sequence%4;
 // Low bits: departure. Bit2: fresh lane model available (both boundaries).
 // Old formulas (0..3) retain departure warnings without invented availability.
 uint8_t state=s.v[35]<0?0:uint8_t(s.v[35]);
 uint8_t departure=state&3;
 if(s.v[9])departure&=~1;
 if(s.v[10])departure&=~2;
 uint8_t visible=(state&4)?3:departure;
 // 300ms on/off; the non-departing side stays steady when available.
 if((sequence/3)%2)visible&=uint8_t(~departure);
 frame.data[0]=cycle+1;
 if(visible==1)frame.data[0]=151+cycle;
 else if(visible==2)frame.data[0]=32+cycle;
 else if(visible==3)frame.data[0]=160+cycle;
 frame.data[1]=0x15;
 // Availability threshold is not the road sign or ACC set speed.
 // Keep it nonzero on roads without speed-limit telemetry as well.
 long target=50; // 50 km/h (31 mph) lane-departure availability display.
 if(displayMph(s))target=(target*100000L+80467)/160934;
 frame.data[2]=uint8_t(limit(target,0,255));frame.data[3]=displayMph(s)?6:5;
}
inline void f10Acc(const State& s,Frame& frame,uint8_t sequence){
 uint8_t body[]={uint8_t(sequence),0xF0,0xB8,0xE0,0xFF};
 if(BMWConfig::F10_F02_ACC_STATUS_TRIAL||s.v[64]>0){
  body[0]=uint8_t(0xF0|sequence%15);body[1]=s.v[64]==2?0x0A:(s.v[64]==1?0x08:0x5C);
  body[2]=0x70;body[3]=body[4]=0;
 }
 protectedFrame(frame,0x33B,body,5,0x6B,100);frame.enabled=s.v[4]>=2;
}
inline void f10Sli(const State& s,Frame& frame){
 raw(frame,0x287,8,100);frame.enabled=s.v[4]>=2&&BMWConfig::F10_SPEED_SIGN;
 long value=s.v[33]; // No telemetry units or speed-warning thresholds are changed.
 bool valid=value>0&&value<=500;
 const bool truckSign=s.v[67]!=0; // Keep physical telemetry in km/h; convert display only.
 bool mph=s.v[67]==2||(!truckSign&&(s.v[68]>=0?s.v[68]==0:(!BMWConfig::F10_SLI_USE_F02_LAYOUT&&BMWConfig::F10_SLI_DISPLAY_MPH)));
 if(valid&&mph)value=(value*100000L+80467)/160934;
 // Exact game units when supplied. Keep legacy 68-field behaviour only for old senders.
 if(valid&&!truckSign&&s.v[68]<0)value+=BMWConfig::F10_SLI_OFFSET_DISPLAY;
 if(valid){
  frame.data[0]=BMWConfig::F10_SLI_USE_F02_LAYOUT?1:5;
  frame.data[1]=uint8_t(limit((value+2)/5,1,255));
  frame.data[2]=BMWConfig::F10_SLI_USE_F02_LAYOUT?1:0x10;
  if(!BMWConfig::F10_SLI_USE_F02_LAYOUT){frame.data[3]=BMWConfig::F10_SLI_SHAPE;frame.data[5]=frame.data[6]=frame.data[7]=255;}
 }
 // Explicit end-of-limit sentinel from formula; F02 reference layout, F10 bench trial.
 if(value==0){memset(frame.data,0,8);frame.data[0]=2;frame.data[2]=1;}
 // Italy sign observer supplies field 65; CAN encoding remains a bench trial.
 if(BMWConfig::F10_SLI_NO_OVERTAKE_TRIAL&&s.v[65]==1&&value!=0){frame.data[0]|=4;frame.data[2]=1;}
 // Missinglimit/noovertake sendszeros toclear oldsign,ratherthanfreezingit.
}
// Captured G01 template B6 01 00 00 6A 03 F0 FF. Only heading word varies.
// User-supplied 0.1deg/LSB hypothesis, NOT independently decoded or F10 verified.
inline void f10Compass(const State& s,Frame& frame){
 raw(frame,0x34C,8,1000);
 frame.enabled=BMWConfig::F10_COMPASS_34C_TRIAL&&s.v[4]>=2&&s.v[40]>=0&&s.v[40]<360;
 const uint8_t captured[]={0xB6,0x01,0,0,0x6A,0x03,0xF0,0xFF};
 memcpy(frame.data,captured,8);
 if(frame.enabled){uint16_t word=uint16_t(s.v[40])*10;frame.data[4]=uint8_t(word);frame.data[5]=uint8_t(word>>8);}
}
inline void f10Cruise(const State& s,Frame& frame,uint8_t sequence){
 const long* v=s.v;const bool on=v[4]>=2;
 const bool warning=on&&v[64]>0;
 const bool accView=on&&(v[13]==2||v[66]==1||v[61]!=0||warning);
 const bool active=on&&(v[61]!=0||v[13]==2);
 uint8_t cruise[]={uint8_t(0xF0|sequence%15),0xE0,0xE0,0xE1,0,0xEC,1};
 if(on&&v[13]==2&&v[19]>=5){
  uint16_t target=uint16_t(limit(v[19],5,300))*16;
  cruise[1]=0x26;cruise[4]=0x96;
  cruise[5]=uint8_t(target);cruise[6]=uint8_t(target>>8);
 }
 // User-supplied F10 LIM: symbol88, green marker26, speed word mode2.
 if(on&&s.v[76]==1&&!active){
  uint16_t limTarget=uint16_t(limit(s.v[77],30,300))*16|2;
  cruise[1]=0x26;cruise[2]=0xE0;cruise[3]=0xE1;cruise[4]=0x88;
  cruise[5]=uint8_t(limTarget);cruise[6]=uint8_t(limTarget>>8);
  protectedFrame(frame,0x289,cruise,7,0x82,100);return;
 }
 if(accView){
  // ACC owns the centre display. A detected lead alone cannot imply tracking
  // while interrupted. At standstill an active ACC lead remains visible.
  const bool tracking=active&&v[62]!=0;
  const bool manualAdas=v[66]==1&&!v[61]&&v[13]==0; // Cruise OFF restores original car + selected bars.
  const bool realTarget=v[19]>=5;
  long displayTarget=realTarget?v[19]:(v[1]>=5?v[1]:5);
  uint16_t target=(uint16_t(limit(displayTarget,5,300))*16)|2;
  cruise[1]=active&&realTarget?0x26:0xE0; // No active marker for interrupted ACC.
  long bars=active?(v[62]?limit(v[63],1,4):4):v[63]; // Active cruise is independent of the manual ADAS switch.
  if(v[66]<0&&bars<=0)bars=2; // Preserve legacy automatic gap fallback.
  cruise[2]=bars>0?uint8_t(0x20|((limit(bars,1,4)-1)<<2)):0x00;
  cruise[3]=v[64]>=2?0x20:0xE1; // Advisory stays amber; imminent danger red.
  cruise[4]=tracking||warning||manualAdas?0x60:0x40; // Bars only / bars plus lead car.
  cruise[5]=uint8_t(target);cruise[6]=uint8_t(target>>8);
 }
 protectedFrame(frame,0x289,cruise,7,0x82,100);
 // 0x33B owns advisory/collision requests; cluster blink/chime acceptance
 // requires physical validation. Do not synthesize unrelated Check Control.
}
// Published F02 status body FC/FF; keep truck forward gears as steady D.
inline void f10TruckGear(const State& s,Frame& frame,uint8_t sequence){
 uint8_t mode=gearMode(s.gear);if(mode!=0x20&&mode!=0x40&&mode!=0x60)mode=0x80;
 uint8_t body[]={uint8_t(sequence%15),mode,0xFC,0xFF};
 protectedFrame(frame,0x3FD,body,4,0xD6,100);frame.enabled=s.v[4]>=2;
}
// Same valid status byte for BeamNG, retaining its Sport/manual gear number.
inline void f10Gear(const State& s,Frame& frame,uint8_t sequence){
 if(s.v[67]!=0){f10TruckGear(s,frame,sequence);return;}
 uint8_t num=gearNumber(s.gear),mode=gearMode(s.gear);
 if(mode==0x80&&s.v[75]!=1)num=0; // Only confirmed BeamNG DCT telemetry keeps D1..D9.
 uint8_t body[]={uint8_t((num<<4)|(sequence%15)),mode,0xFC,0xFF};
 protectedFrame(frame,0x3FD,body,4,0xD6,100);frame.enabled=s.v[4]>=2;
}
// Online status watchdogs. Same published payloads in loop and serial idle.
inline void f10ChassisStatus(const State& s,Frame& frame,uint8_t index,uint8_t sequence){
 if(index==SAFETY){raw(frame,0xD7,2,100);frame.data[0]=sequence;frame.data[1]=255;}
 else{uint8_t body[]={uint8_t(0xF0|sequence%15),0xFE,0xFF,0x14};
  protectedFrame(frame,index==ABS_BASE?0x36E:0x2A7,body,4,index==ABS_BASE?0xD8:0x9E,100);}
 frame.enabled=BMWConfig::ENABLE_SOURCE_KEEPALIVES&&s.v[4]>=2;
}
// Display keepalives share payload builders with their dedicated ARQ-idle sender.
inline void f10DriveMode(const State& s,Frame& frame,uint8_t sequence){
 const long* v=s.v;
 uint8_t dm=v[50]==11?1:(v[50]==1?4:(v[50]==2?5:(v[50]==7?7:2)));
 uint8_t drive[]={uint8_t(0xF0|sequence%15),0,0,v[50]==11?uint8_t(0x01):uint8_t(0x10|dm),0x11,0xC0};
 protectedFrame(frame,0x3A7,drive,6,0x4A,100);frame.enabled=v[4]>=2&&v[50]!=0;
}
inline void f10Consumption(const State& s,Frame& frame,uint8_t sequence){
 uint8_t mpg[]={s.v[70]==1?injectedFuelCounter():sequence,0xFF,0x64,0x64,ecoRequest(),1,0xF1};
 protectedFrame(frame,0x2C4,mpg,7,0xC6,100);frame.enabled=s.v[4]>=2;
}
inline void f10Frames(const State& s,Frame* f,const uint8_t* seq,bool bc){

 const long* v=s.v; bool on=v[4]>=2; uint8_t n=seq[IGN]%15;

 // Exact terminal bodies from the user-confirmed always-awake F30 header.

 // FB is preserved as supplied; this profile does not substitute a calculated CRC.

 raw(f[IGN],0x12F,8,20);f[IGN].data[0]=0xFB;f[IGN].data[1]=seq[IGN];

 const uint8_t run[]={0x8A,0xDD,0xF4,0x05,0x33,0x06};

 const uint8_t acc[]={0x38,0x6D,0x24,0x85,0x30,0x06};

 const uint8_t off[]={0x88,0x6D,0x24,0x85,0x30,0x06};

 memcpy(f[IGN].data+2,on?run:(v[4]==1?acc:off),6);

 raw(f[WAKE],0x510,8,100); // ALWAYS enabled, including no game / no serial data.

 f[WAKE].data[4]=f[WAKE].data[5]=0xFF;f[WAKE].data[7]=0x10;

 uint8_t num=gearNumber(s.gear),mode=gearMode(s.gear);

 uint8_t rpmGear=mode==0x40?2:(mode==0x60?1:(num?num+4:0));

 f10Rpm(f[RPM],v[0],s.gear,seq[RPM]);

 f10Gear(s,f[GEAR],seq[GEAR]);

 f10DriveMode(s,f[MODE],seq[MODE]);

 // Source F-series fuel is big endian, DLC5; G20 calibration is not used.

 long pct=limit(v[48],0,100);

 uint8_t fuel=pct<=50?uint8_t(37-pct*19/50):uint8_t(18-(pct-50)*14/50);

 raw(f[FUEL],0x349,5,200);f[FUEL].enabled=v[48]>=0;

 f[FUEL].data[1]=f[FUEL].data[3]=fuel;

 f[LIGHTS].data[1]=0xC0;
 // Reuse the established green main-light symbol for the parking-light stage.
 if(v[5]||v[6])f[LIGHTS].data[0]|=0x04;

 f[TURNS].data[0]=(v[9]||v[10])?uint8_t(0x81|(v[9]?16:0)|(v[10]?32:0)):0x80;

 // Preserve actual degree fields from supplied F30 code; no G20 needle curve.

 uint8_t temps[]={uint8_t(0x10|seq[TEMP]%15),0x82,0x4E,uint8_t(limit(v[3]+48,0,255)),uint8_t(limit((v[22]==-1000?v[3]:v[22])+48,0,255)),5,0x89};

 protectedFrame(f[TEMP],0x3F9,temps,7,0xF1,100);

 // One source consumption baseline on2C4; never alternate incompatible CRC variants.

 f10Consumption(s,f[COOLANT_GAUGE],seq[COOLANT_GAUGE]);

 f10Lane(s,f[LANE_TEST],seq[LANE_TEST]);

 f10Acc(s,f[ACC_BASE],seq[ACC_BASE]);

 f10Sli(s,f[ECO_NAV]);
 f10Compass(s,f[COMPASS]);
 f10Units(s,f[UNITS]);
 f10AmbientBrightness(s,f[AMBIENT_BRIGHTNESS]);

 f[TRACTION].enabled=false;

// User F10_M5 source: FLA two-byte request, distinct from G-series format.

raw(f[EPS_STATUS],0x36A,2,100);f[EPS_STATUS].enabled=on;

f[EPS_STATUS].data[0]=(v[53]&&!v[8])?0xF2:0xF1; // Assistant READY is hidden while actual high beam is ON.
f[EPS_STATUS].data[1]=0xFF;

 // Source F-series tyre ECU online status; real tyre faults remain CC142 below.

 uint8_t tyre[]={uint8_t(0xF0|seq[TPMS_STATUS]%15),0xA2,0xA0,0xA0};

 protectedFrame(f[TPMS_STATUS],0x369,tyre,4,0xC5,100);f[TPMS_STATUS].enabled=on;

 // Reuse unused ring slot for supplied F-series distance/MPG companion.

 uint8_t dist[]={uint8_t(0xF0|seq[GEAR_RING]%15),0,0,0xF2};

 protectedFrame(f[GEAR_RING],0x2BB,dist,4,0xDE,100);f[GEAR_RING].enabled=on;

 f[BC].data[0]=bc?0x4C:0;f[BC].data[1]=0xFF;

 checkControl(f[MIL],0x5C0,34,v[11]!=0);

 checkControl(f[TPMS_LOSS],0x5C0,142,v[20]!=0);

 // Bench monitor-failure messages50/51 differ from actual tyre-loss142.

 // Clear only these documented failure requests, never the real tyre-fault request.

 if(!BMWConfig::ENABLE_CC_PROBE){checkControl(f[CC_PROBE_FIRST],0x5C0,50,false);checkControl(f[CC_PROBE_FIRST+1],0x5C0,51,false);}

 checkControl(f[DSC_OFF],0x5C0,36,v[51]!=0||v[17]==3);

 checkControl(f[TC_ACTIVE],0x5C0,215,v[17]==1);



 checkControl(f[OVERHEAT],0x5C0,39,false);f[OVERHEAT].enabled=false; // Timed notice owner sends CC39.

 checkControl(f[SEATBELT],0x5C0,77,v[24]!=0);

 f10Cruise(s,f[CRUISE_TEST],seq[CRUISE_TEST]);

 f10Msa(s,f[AUTO_STOP],seq[AUTO_STOP]);

 // HBA02C0F7 is user-tested on G hardware only; opt-in on F10.

 f[FLA_BASELINE].enabled=false;

 if(BMWConfig::F10_AMBIENT_TEST){raw(f[FLA_BASELINE],0x2CA,2,1000);f[FLA_BASELINE].enabled=on;f[FLA_BASELINE].data[0]=128;f[FLA_BASELINE].data[1]=255;}

 // IndividualF02CheckControls,notcompositeG-seriescombinations.
 checkControl(f[DOOR_FL],0x5C0,15,on&&v[44]);
 checkControl(f[DOOR_FR],0x5C0,14,on&&v[45]);
 checkControl(f[DOOR_RL],0x5C0,16,on&&v[46]);
 checkControl(f[DOOR_RR],0x5C0,17,on&&v[47]);
 checkControl(f[HOOD],0x5C0,18,on&&v[29]);
 checkControl(f[BOOT],0x5C0,19,on&&v[28]);
 // Give tyre baseline itsownslot;neveroverwrite rear-rightdoor frame.
 raw(f[F10_TYRE_RAW],0x368,8,100);f[F10_TYRE_RAW].enabled=BMWConfig::F10_RAW_TYRE_STATUS&&on;
 f[F10_TYRE_RAW].data[1]=seq[F10_TYRE_RAW];
 if(BMWConfig::F10_RAW_TYRE_STATUS)f[TPMS_STATUS].enabled=false;
 checkControl(f[SERVICE_CLEAR],0x5C0,281,false);f[SERVICE_CLEAR].period=500;
 // F02 source: SOS status must have a live counter; clearing CC text alone
 // does not satisfy the missing-status watchdog. Dedicated sender also runs in ARQ idle.
 uint8_t sos[]={uint8_t(0xF0|seq[SOS_STATUS]%15),255,255,255,255,255,255};
 protectedFrame(f[SOS_STATUS],0x2C3,sos,7,0,200);
 f[SOS_STATUS].enabled=on&&BMWConfig::CLEAR_BENCH_EMERGENCY_CALL_WARNINGS;
 // Published BMW CC list: failure/restricted/field-of-view, not an actual person alert.
 for(uint8_t i=0;i<3;i++){
  checkControl(f[PEDESTRIAN_CLEAR_FIRST+i],0x5C0,849+i,false);
  f[PEDESTRIAN_CLEAR_FIRST+i].period=200;
  f[PEDESTRIAN_CLEAR_FIRST+i].enabled=on&&BMWConfig::F10_SUPPRESS_PEDESTRIAN_FAILURE;
 }


if(!BMWConfig::ENABLE_CC_PROBE&&BMWConfig::F10_MDM_DTC_CANDIDATE)

 checkControl(f[CC_PROBE_FIRST+2],0x5C0,184,on&&(v[51]!=0||v[17]==3));

}

inline void build(const State& s,Frame* f,const uint8_t* seq,bool bc,bool ccHeld=false,uint8_t ccChoice=0){

 buildCCProbe(f+CC_PROBE_FIRST,ccHeld&&s.v[4]>=2,ccChoice,BMWConfig::ENABLE_CC_PROBE,BMWConfig::CC_PROBE_CLEAR,BMWConfig::CC_PROBE_SET);

 const long* v=s.v;const uint8_t n=seq[SPEED]%15;

 const uint8_t wake[4][8]={{0x40,0x10,0x04,0,0,0,1,0},{0x40,0x10,0x10,0,0,0x12,0x11,0},{0x40,0x10,0x40,0,3,0x97,0x11,0},{0x40,0x10,0,2,2,0x12,0x11,0}};

 const uint8_t terminal[4][7]={{0x30,0,0x10,1,0,0xE3,0xFF},{0x50,0,0x12,0x11,0,0xE5,0xFF},{0x70,3,0x97,0x11,0,0xE7,0xFF},{0xA0,2,0x12,0x11,0,0x2A,0xFF}};

 uint8_t key=uint8_t(limit(v[4],0,3));raw(f[WAKE],0x510,8,100);

 if(BMWConfig::USE_V1_2_WAKE_PROFILE){f[WAKE].data[0]=0x40;f[WAKE].data[1]=1;f[WAKE].data[2]=0x10;}else memcpy(f[WAKE].data,wake[key],8);

 if(BMWConfig::USE_V1_2_TERMINAL_PROFILE){raw(f[IGN],0x03C,8,100);f[IGN].data[1]=0x6E;f[IGN].data[6]=key>=2?0x0A:1;}

 else{uint8_t ignition[7];memcpy(ignition,terminal[key],7);ignition[0]|=seq[IGN]%15;protectedFrame(f[IGN],0x03C,ignition,7,0x91,100);}

 f10Speed(s,f[SPEED],seq[SPEED]);

 raw(f[RPM],0x0F3,8,20);uint16_t rpm=limit(v[0]/10,0,4095);

 uint8_t rp[]={0xF3,uint8_t((rpm&15)*16+seq[RPM]%15),uint8_t(rpm>>4),0xC0,0xF0,0xC4,0xFF,0xFF};

 if(BMWConfig::LEGACY_GOOFY_RPM){rpm=limit((v[0]*1557L)/1000,0,65535);rp[1]=rpm;rp[2]=rpm>>8;rp[5]=255;}

 f[RPM].data[0]=crc(rp,8,0x2C);memcpy(f[RPM].data+1,rp+1,7);

 uint8_t tp[]={uint8_t(0x10|seq[TEMP]%15),0x82,0x4E,uint8_t(limit(v[3]+46,0,255)),uint8_t(limit((v[22]==-1000?v[3]:v[22])+48,0,255)),5,0x89};

 protectedFrame(f[TEMP],0x3F9,tp,7,0xF1,100);

 uint8_t park[]={uint8_t(0xF0|seq[PARK]%15),0x38,0,uint8_t(v[12]?0x15:0x14)};protectedFrame(f[PARK],0x36F,park,4,0x17,50);

 uint8_t abs[]={uint8_t(0xF0|seq[ABS_BASE]%15),0xFE,0xFF,0x14};protectedFrame(f[ABS_BASE],0x36E,abs,4,0xD8,100);

 uint8_t mode=gearMode(s.gear),num=gearNumber(s.gear);uint8_t tr[]={uint8_t(num*16+seq[GEAR]%15),mode,0,0xFF};protectedFrame(f[GEAR],0x3FD,tr,4,0xD6,50);

 if(BMWConfig::F30_GEAR_LAYOUT){raw(f[GEAR],0x3FD,8,50);uint8_t t[]={uint8_t(seq[GEAR]%15),mode,0,0};f[GEAR].data[0]=crc(t,4,0x70,0);f[GEAR].data[1]=t[0];f[GEAR].data[2]=mode;}

 raw(f[LIGHTS],0x21A,3,50);f[LIGHTS].data[0]=(v[6]?4:0)|(v[8]?2:0)|(v[7]?(BMWConfig::REAR_FOG_WITH_FRONT?0x60:0x20):0);f[LIGHTS].data[1]=v[7]&&BMWConfig::REAR_FOG_WITH_FRONT?0xC0:((v[5]||v[6])?0x12:0);f[LIGHTS].data[2]=0xF7;

 raw(f[TURNS],0x1F6,2,100);f[TURNS].data[0]=0x01|(v[9]?0x10:0)|(v[10]?0x20:0);f[TURNS].data[1]=0xF0; // G30 source; conflicts with older 0x80 baseline documented.

 raw(f[MODE],0x3D8,8,100);f[MODE].enabled=v[50]!=0;

 if(BMWConfig::SOURCE_MODE_LAYOUT){f[MODE].data[0]=0xCF;f[MODE].data[1]=uint8_t(0xC0|v[50]);for(uint8_t i=2;i<8;i++)f[MODE].data[i]=0xFF;}

 else f[MODE].data[1]=v[50];

 raw(f[TRACTION],0x31B,8,100);f[TRACTION].data[2]=v[51]?1:(v[17]==2?4:0);

 checkControl(f[MIL],0x5C0,34,v[11]!=0,0x30,0x31); // G30-specific public bench source.

 checkControl(f[TPMS_LOSS],0x5C3,147,v[20]!=0,0x30,0x31);

 checkControl(f[DSC_OFF],0x5C0,36,v[51]!=0);

 checkControl(f[TC_ACTIVE],0x5C0,215,v[17]==1);

 checkControl(f[BRAKE_WARN],0x5C0,353,v[39]!=0); // Published CC list: brakes overheated; G30 bench verification pending.

 checkControl(f[GENERIC_BRAKE],0x5C0,42,v[27]!=0||v[16]!=0); // Confirmed combined ABS/brake warning; not an isolated ABS lamp.

 // User-tested G30 graphic combinations: never request a panel that is closed.

 checkControl(f[DOOR_FR],0x5C0,0x0E,v[45]!=0); // right front

 checkControl(f[DOOR_FL],0x5C0,0x0F,v[44]!=0&&v[45]!=0); // both fronts

 checkControl(f[DOOR_RL],0x5C0,0x10,false);f[DOOR_RL].enabled=false; // no tested mapping

 checkControl(f[DOOR_RR],0x5C0,0x11,v[46]!=0&&v[47]!=0); // both rears

 checkControl(f[HOOD],0x5C0,0x12,v[47]!=0&&v[29]!=0); // right rear + hood

 checkControl(f[BOOT],0x5C0,0x13,v[29]!=0&&v[28]!=0); // hood + boot

 checkControl(f[SEATBELT_G02],0x581,77,v[24]!=0&&v[4]>=2); // G02 source on29/off28, separate from old CC91.

 f[SEATBELT_G02].enabled=BMWConfig::ENABLE_G02_SEATBELT_MESSAGE;

 checkControl(f[SEATBELT],0x5C0,91,v[24]);checkControl(f[OVERHEAT],0x5C2,39,v[49],0x30,0x31);

 raw(f[FUEL],0x349,8,200);f[FUEL].enabled=v[48]>=0;

 uint16_t fuel=0x2500-(limit(v[48],0,100)*(0x2500L-0x0200))/100;

 f[FUEL].data[0]=f[FUEL].data[2]=fuel&255;f[FUEL].data[1]=f[FUEL].data[3]=fuel>>8;for(uint8_t i=4;i<8;i++)f[FUEL].data[i]=4;

 // G02 source normal-status examples; preserve real tyre warning on separate5C3.

 uint8_t tpmsStatus[]={uint8_t(0xF0|seq[TPMS_STATUS]%15),0xA0,0xA0,0xA0};

 protectedFrame(f[TPMS_STATUS],0x369,tpmsStatus,4,0xC5,100);

 f[TPMS_STATUS].enabled=BMWConfig::ENABLE_SOURCE_KEEPALIVES&&v[4]>=2;

 // CRC finalF9 independently matches all three supplied294 samples C7/CA/CC.

 uint8_t epsStatus[]={uint8_t(0xC0|seq[EPS_STATUS]%15),0xFE,0xFF,0x14};

 protectedFrame(f[EPS_STATUS],0x294,epsStatus,4,0xF9,100);

 f[EPS_STATUS].enabled=BMWConfig::ENABLE_SOURCE_KEEPALIVES&&v[4]>=2;

 uint8_t steering[]={uint8_t(0xF0|seq[STEERING]%15),0xFE,0xFF,0x14};protectedFrame(f[STEERING],0x2A7,steering,4,0x9E,100);

 raw(f[SAFETY],0xD7,2,100);f[SAFETY].data[0]=seq[SAFETY];f[SAFETY].data[1]=255;

 uint8_t restraint[]={uint8_t(0x40|seq[RESTRAINT]%15),0x40,0x55,0xFD,0xFF,0xFF,0xFF};protectedFrame(f[RESTRAINT],BMWConfig::RESTRAINT_STATUS_ID,restraint,7,0xFF,100);

 uint8_t belt[]={uint8_t(0xE0|seq[BELT]%15),0xF1,0xF0,0xF2,0xF2,0xFE};protectedFrame(f[BELT],0x297,belt,6,0x28,100);

 if(!BMWConfig::ENABLE_SOURCE_KEEPALIVES){f[ABS_BASE].enabled=f[STEERING].enabled=f[SAFETY].enabled=f[RESTRAINT].enabled=f[BELT].enabled=false;}

 raw(f[BC],0x1EE,2,50);f[BC].data[0]=bc?(BMWConfig::BC_X4M_LAYOUT?0x40:0x4C):0;f[BC].data[1]=BMWConfig::BC_X4M_LAYOUT?0xFF:0xFC;

 uint8_t cruise[]={uint8_t(0xF0|seq[CRUISE_TEST]%15),0xE0,0xE0,0xE1,0,0xEC,1};protectedFrame(f[CRUISE_TEST],0x289,cruise,7,0x82,100);f[CRUISE_TEST].enabled=BMWConfig::SEND_CRUISE_TEST_BASELINE;

 if(BMWConfig::ENABLE_EXPERIMENTAL_CRUISE){

  cruise[3]=v[13]==0?BMWConfig::CRUISE_OFF_STATE:(v[13]==1?BMWConfig::CRUISE_READY_STATE:BMWConfig::CRUISE_ACTIVE_STATE);

  cruise[4]=v[13]?limit(v[19]*BMWConfig::CRUISE_COUNTS_PER_KMH,0,255):0;

  protectedFrame(f[CRUISE_TEST],0x289,cruise,7,0x82,100);

 }

 uint8_t laneCounter=seq[LANE_TEST]%15;

 uint8_t lane[]={uint8_t(0x20|laneCounter),0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};

 protectedFrame(f[LANE_TEST],0x327,lane,7,laneCounter,100);

 f[LANE_TEST].enabled=BMWConfig::ENABLE_EXPERIMENTAL_LANE&&v[54]!=0;

 checkControl(f[AUTO_H],0x5C0,0x39,v[4]>=2&&v[26]==1);

 f[AUTO_H].enabled=!(v[4]>=2&&v[26]==2); // Combined CC58 owns the display while holding; never clear CC57 concurrently.

 checkControl(f[AUTO_H_ACTIVE],0x5C0,0x3A,v[4]>=2&&v[26]==2);

 checkControl(f[AIRBAG],0x5C0,97,v[25]!=0,BMWConfig::SUPPRESS_BENCH_RESTRAINT_WARNING&&(seq[AIRBAG]&1)?0x30:0x28); // Simulation deployment overrides idle bench suppression.

 const uint16_t sosCodes[]={296,297,298,299,300};

 for(uint8_t i=0;i<5;i++){uint8_t idx=SOS_CLEAR_FIRST+i;checkControl(f[idx],0x5C0,sosCodes[i],false);f[idx].period=500;f[idx].enabled=BMWConfig::CLEAR_BENCH_EMERGENCY_CALL_WARNINGS;}

 // Restore the single source temperature variant; never send the conflicting MPG variant.

 // Linear calibration candidate: 50C->raw32,130C->confirmed rawC0; do not alter actual telemetry.

 long gaugeC=limit(v[3],BMWConfig::COOLANT_GAUGE_COLD_C,BMWConfig::COOLANT_GAUGE_HOT_C);

 uint8_t gaugeRaw=uint8_t(BMWConfig::COOLANT_GAUGE_COLD_RAW+(gaugeC-BMWConfig::COOLANT_GAUGE_COLD_C)*(BMWConfig::COOLANT_GAUGE_HOT_RAW-BMWConfig::COOLANT_GAUGE_COLD_RAW)/(BMWConfig::COOLANT_GAUGE_HOT_C-BMWConfig::COOLANT_GAUGE_COLD_C));

 uint8_t gauge[]={0x3E,gaugeRaw,0x64,0x64,0x64,1,0xF1};

 protectedFrame(f[COOLANT_GAUGE],0x2C4,gauge,7,0xB2,100);

 // Preserve supplied 2EC baseline and only its documented symbol/distance fields.

 // No checksum, approach-byte or left/right maneuver encoding is invented.

 raw(f[ECO_NAV],0x2EC,8,1000);f[ECO_NAV].enabled=BMWConfig::ENABLE_EXPERIMENTAL_ECO_NAV;

 uint8_t navCode=v[57];long navMeters=v[58];

 if(BMWConfig::ECO_NAV_TEST_CODE!=7){navCode=BMWConfig::ECO_NAV_TEST_CODE;navMeters=BMWConfig::ECO_NAV_TEST_DISTANCE_METERS;}

 bool eco=v[50]==7||v[50]==8||v[50]==9;

 bool navValid=v[4]>=2&&eco&&(navCode==30||navCode==80||navCode==130)&&navMeters>=0&&navMeters<=2550;

 f[ECO_NAV].data[0]=0xF0;f[ECO_NAV].data[1]=0x1C;

 f[ECO_NAV].data[3]=navValid?uint8_t((navMeters+5)/10):0;

 f[ECO_NAV].data[4]=0xFF;f[ECO_NAV].data[5]=0xFF;f[ECO_NAV].data[6]=navValid?navCode:7;

 raw(f[GEAR_RING],0x0DF,8,20);f[GEAR_RING].enabled=BMWConfig::ENABLE_GEAR_RING;

  uint8_t ringLevel=BMWConfig::GEAR_RING_TEST_LEVEL>=0?uint8_t(limit(BMWConfig::GEAR_RING_TEST_LEVEL,0,8)):uint8_t(v[59]);

 f[GEAR_RING].data[0]=v[4]>=2?uint8_t((BMWConfig::GEAR_RING_REQUEST_FLAG&0x10)|ringLevel):0;

 raw(f[FLA_BASELINE],0x36A,3,100);

 f[FLA_BASELINE].enabled=BMWConfig::ENABLE_EXPERIMENTAL_FLA_BASELINE&&v[4]>=2&&v[53]!=0;

 f[FLA_BASELINE].data[0]=0x02;f[FLA_BASELINE].data[1]=0xC0;f[FLA_BASELINE].data[2]=0xF7; // User supplied automatic high-beam payload.

 checkControl(f[LAUNCH_MESSAGE],0x5C0,446,v[4]>=2&&v[37]!=0&&launchForwardGear(s.gear),0x30,0x31); // Published Launch Control CC-ID; G30 display still a bench candidate.

 f[LAUNCH_MESSAGE].enabled=!BMWConfig::ENABLE_CC_PROBE; // Manual CC446 test must not compete with normal clear requests.

 bool overLimit=v[4]>=2&&v[33]>0&&v[1]>v[33]+BMWConfig::SPEED_WARNING_MARGIN_KMH;

 checkControl(f[SPEED_WARNING],0x5C0,BMWConfig::SPEED_WARNING_CC_ID,overLimit);

 f[SPEED_WARNING].enabled=BMWConfig::ENABLE_SPEED_WARNING&&!BMWConfig::ENABLE_CC_PROBE;

 raw(f[CLOCK],0x39E,8,1000);f[CLOCK].enabled=v[60]==0&&v[43]>=0&&v[55]>=1&&v[56]>=2000; // Legacy60field only; new61field uses BMW diagnostic clock.

 if(f[CLOCK].enabled){f[CLOCK].data[0]=v[43]/3600;f[CLOCK].data[1]=(v[43]/60)%60;f[CLOCK].data[2]=v[43]%60;f[CLOCK].data[3]=v[55];f[CLOCK].data[4]=v[56]>>8;f[CLOCK].data[5]=v[56]&255;f[CLOCK].data[7]=2;}

 f10Frames(s,f,seq,bc);

}

}

#endif

