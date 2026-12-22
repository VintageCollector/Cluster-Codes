#ifndef SH_BMW_G30_CUSTOM_PROTOCOL_H

#define SH_BMW_G30_CUSTOM_PROTOCOL_H

#include <Arduino.h>

#include <SPI.h>

#include "BMWCanTx.h"

#include "BMWProtocol.h"
#include "BMWPCClock.h"
#include "BMWCheckControlNotices.h"

#include "BMWButtons.h"
#include "BMWGwsDecoder.h"

class SHCustomProtocol {

 BMWCanTx canBus{BMWConfig::CS_PIN};

 BMW::GwsDecoder gws;
 bool gwsReturningGate=false;uint32_t gwsReturnAt=0;
 uint32_t gwsLinkAt=0,gwsAckAt=0;uint8_t ackBytes[4]={},ackUsed=0;
 uint32_t dimmerAt=0;bool dimmerOwned=false;
 BMW::PCClock pcClock;
 BMW::CheckControlNotices notices;
 BMW::SpeedEco speedEco;uint32_t lastEcoUpdate=0;
 BMW::State state;BMW::LaunchLatch launchLatch;BMW::RpmFilter rpmFilter;BMW::Frame frames[BMW::FRAME_COUNT];

 uint8_t seq[BMW::FRAME_COUNT]={};uint8_t next=0;

 uint32_t sent[BMW::FRAME_COUNT]={},lastData=0,lastInit=0,lastBuild=0,lastLog=0,bcChanged=0;

 BMW::ButtonInput menuInputs[BMWConfig::MENU_BUTTON_COUNT];

 bool ready=false,haveData=false,bcRaw=false,bcStable=false;
 bool bcRequestedBefore=false,bcPendingPress=false,bcWirePressed=false;uint32_t bcPressedAt=0;

 uint8_t ccProbeChoice=0;

 uint16_t errors=0,distanceCounter=0;bool acDistanceMode=false;
 uint32_t rpmQueueFails=0,lastRpmLog=0;bool rpmWasPositive=false;

 uint32_t lastRpmUpdate=0;

 uint32_t lastMotion=0,distanceRemainder=0,wakeUntil=0;

 bool keyWasOn=false;uint32_t busySince=0,lastRecovery=0;
 bool transmissionOn=false,shuttingDown=false;uint8_t shutdownNext=0;
 uint32_t shutdownStart=0,shutdownLast=0;
 uint32_t standbyNm=0,standbyTerminal=0;bool standbyPrimed=false;

 void oil(bool warning){if(BMWConfig::ENABLE_OIL_LOGIC_OUTPUT)digitalWrite(BMWConfig::OIL_LOGIC_PIN,warning==BMWConfig::OIL_ACTIVE_HIGH?HIGH:LOW);}

 void beginCan(){ready=canBus.begin(CAN_500KBPS,MCP_16MHz)==CAN_OK;if(ready)ready=canBus.setMode(MODE_NORMAL)==CAN_OK;lastInit=millis();FlowSerialDebugPrintLn(ready?"BMW F10 CAN ready":"BMW F10 CAN init failed");}

 // Keep network management alive in display-off standby. The F02 source
 // explicitly warns that deep sleep cannot be woken by CAN alone.
 void serviceStandby(){
  if(!ready)return;
  uint32_t now=millis();
  if(!standbyPrimed){standbyNm=now-500;standbyTerminal=now-100;standbyPrimed=true;}
  if(uint32_t(now-standbyNm)>=500){
   uint8_t data[]={0,0,0,0,0xFF,0xFF,0,0x10};
   if(canBus.trySendMsgBuf(0x510,0,0,8,data)==CAN_OK)standbyNm=now;
  }
  if(uint32_t(now-standbyTerminal)>=100){
   const uint8_t body[]={uint8_t(0x80|seq[BMW::IGN]%15),0x06,0xDD,0xF1,0x01,0x30,0x06};
   BMW::Frame f;BMW::protectedFrame(f,0x12F,body,7,0x44,100);
   if(canBus.trySendMsgBuf(f.id,0,0,f.len,f.data)==CAN_OK){standbyTerminal=now;seq[BMW::IGN]=(seq[BMW::IGN]+1)%15;}
  }
 }
 // Shared gate used by BOTH loop and ARQ idle. Only terminal/NM continue OFF.
 bool serviceKeyState(){
  uint32_t now=millis();
  bool on=haveData&&state.v[4]>=2&&uint32_t(now-lastData)<=BMWConfig::TIMEOUT_MS;
  if(on){if(!transmissionOn){standbyPrimed=false;memset(sent,0,sizeof(sent));lastBuild=now-10;lastRpmUpdate=lastEcoUpdate=0;pcClock.cancel();
    // Queue the established ON terminal and NM before high-rate gauges.
    BMW::build(state,frames,seq,false);
    const uint8_t first[]={BMW::WAKE,BMW::IGN};
    for(uint8_t j=0;j<2;j++){uint8_t i=first[j];BMW::Frame& f=frames[i];
     if(ready&&canBus.trySendMsgBuf(f.id,0,0,f.len,f.data)==CAN_OK){sent[i]=now;seq[i]++;}
    }
   }transmissionOn=true;shuttingDown=false;return ready;}
  if(transmissionOn){
   transmissionOn=false;shuttingDown=true;shutdownStart=now;shutdownLast=now-10;shutdownNext=0;
   bcRaw=bcStable=bcRequestedBefore=bcPendingPress=bcWirePressed=false;bcChanged=now;
   keyWasOn=false;busySince=0;pcClock.cancel();oil(false);
   speedEco.update(0,false,10);BMW::ecoRequest()=100;
  }
  serviceStandby();
  if(!ready||!shuttingDown)return false;
  if(uint32_t(now-shutdownStart)>=300){shuttingDown=false;return false;}
  if(uint32_t(now-shutdownLast)<10)return false;
  const uint16_t codes[]={14,15,16,17,18,19,57,58,78,97,215,36,184,446,34,39,77};
  BMW::State off;BMW::Frame f;
  if(shutdownNext<sizeof(codes)/sizeof(codes[0]))BMW::checkControl(f,0x5C0,codes[shutdownNext],false);
  else switch(shutdownNext-sizeof(codes)/sizeof(codes[0])){
   case 0:BMW::f10Lane(off,f,seq[BMW::LANE_TEST]);break;
   case 1:BMW::f10Acc(off,f,seq[BMW::ACC_BASE]);break;
   case 2:BMW::f10Cruise(off,f,seq[BMW::CRUISE_TEST]);break;
   case 3:BMW::f10Rpm(f,0,"N");break;
   default:shuttingDown=false;return false;
  }
  // Separate standby service owns terminal/NM; this burst clears displays only.
  if(canBus.trySendMsgBuf(f.id,0,0,f.len,f.data)==CAN_OK){++shutdownNext;shutdownLast=now;}
  return false;
 }

 // Sample D3 during serial waits too. Latch a debounced press until queued;
 // guarantee a 50ms wire press so a short tap is not lost before release.
 // Sole ON terminal/NM sender, including ARQ idle callbacks.
 void serviceIgnition(){
  if(!ready||!haveData||!transmissionOn)return;uint32_t now=millis();
  if(uint32_t(now-sent[BMW::IGN])>=20){const uint8_t d[]={0xFB,seq[BMW::IGN],0x8A,0xDD,0xF4,0x05,0x33,0x06};if(canBus.trySendMsgBuf(0x12F,0,0,8,d)==CAN_OK){sent[BMW::IGN]=now;++seq[BMW::IGN];}}
  if(uint32_t(now-sent[BMW::WAKE])>=100){const uint8_t d[]={0,0,0,0,255,255,0,0x10};if(canBus.trySendMsgBuf(0x510,0,0,8,d)==CAN_OK)sent[BMW::WAKE]=now;}
 }
 void serviceAuxKeepalives(){
  if(!ready||!haveData||!transmissionOn||!BMWConfig::ENABLE_SOURCE_KEEPALIVES)return;
  const uint8_t ids[]={BMW::TPMS_STATUS,BMW::RESTRAINT,BMW::BELT,BMW::F10_TYRE_RAW};
  uint32_t now=millis();for(uint8_t j=0;j<4;j++){uint8_t i=ids[j];if(uint32_t(now-sent[i])<100||!frames[i].enabled)continue;
   BMW::Frame f=frames[i];uint8_t n=seq[i]%15;
   if(i==BMW::F10_TYRE_RAW)f.data[1]=seq[i];
   else{f.data[1]=uint8_t((f.data[1]&0xF0)|n);uint8_t final=i==BMW::EPS_STATUS?0xF9:(i==BMW::TPMS_STATUS?0xC5:(i==BMW::RESTRAINT?0xFF:0x28));f.data[0]=BMW::crc(f.data+1,f.len-1,final);}
   if(canBus.trySendMsgBuf(f.id,0,0,f.len,f.data)==CAN_OK){sent[i]=now;seq[i]=i==BMW::F10_TYRE_RAW?uint8_t(seq[i]+1):uint8_t((n+1)%15);}
  }
 }
 // Sole lighting owners; use fresh telemetry even inside serial waits.
 void serviceLights(){
  if(!ready||!haveData||!transmissionOn)return;
  uint32_t now=millis();const long* v=state.v;
  if(uint32_t(now-sent[BMW::LIGHTS])>=50){
   uint8_t d[]={uint8_t(((v[5]||v[6])?4:0)|(v[8]?2:0)|(v[7]?(BMWConfig::REAR_FOG_WITH_FRONT?0x60:0x20):0)),0xC0,0xF7};
   if(canBus.trySendMsgBuf(0x21A,0,0,3,d)==CAN_OK)sent[BMW::LIGHTS]=now;
  }
  if(uint32_t(now-sent[BMW::EPS_STATUS])>=100){
   const uint8_t d[]={uint8_t(v[53]&&!v[8]?0xF2:0xF1),0xFF};
   if(canBus.trySendMsgBuf(0x36A,0,0,2,d)==CAN_OK)sent[BMW::EPS_STATUS]=now;
  }
 }
 void serviceNotices(){
  if(!ready)return;uint32_t now=millis();
  bool on=haveData&&state.v[4]>=2&&uint32_t(now-lastData)<=BMWConfig::TIMEOUT_MS;
  notices.update(state,now,on);BMW::Frame f;
  if(notices.frame(now,f)&&canBus.trySendMsgBuf(f.id,0,0,f.len,f.data)==CAN_OK)notices.sent(now);
 }
 void serviceBc(){
  if(!ready||!haveData||!transmissionOn)return;
  uint32_t now=millis();bool down=digitalRead(BMWConfig::BC_BUTTON_PIN)==LOW;
  if(down!=bcRaw){bcRaw=down;bcChanged=now;}
  if(uint32_t(now-bcChanged)>=30)bcStable=bcRaw;
  bool requested=bcStable||state.v[32]!=0;
  if(requested&&!bcRequestedBefore)bcPendingPress=true;
  bcRequestedBefore=requested;
  bool pressed=bcPendingPress||requested;
  if(!pressed&&bcWirePressed&&uint32_t(now-bcPressedAt)<50)pressed=true;
  bool edge=pressed!=bcWirePressed;
  if(!edge&&uint32_t(now-sent[BMW::BC])<50)return;
  uint8_t data[]={uint8_t(pressed?(BMWConfig::BC_X4M_LAYOUT?0x40:0x4C):0),uint8_t(BMWConfig::BC_X4M_LAYOUT?0xFF:0xFC)}; // Match the scheduled BC frame and Mikey F10 4C FC / 00 FC.
  if(canBus.trySendMsgBuf(0x1EE,0,0,2,data)==CAN_OK){
   if(edge&&pressed)bcPressedAt=now;
   bcWirePressed=pressed;bcPendingPress=false;sent[BMW::BC]=now;
  }
 }
 // Target only documented pedestrian failure/restriction CCs; no alert-ID sweep.
 void servicePedestrianClear(){
  if(!ready||!haveData||!transmissionOn||!BMWConfig::F10_SUPPRESS_PEDESTRIAN_FAILURE)return;
  uint32_t now=millis();
  for(uint8_t j=0;j<3;j++){
   uint8_t i=BMW::PEDESTRIAN_CLEAR_FIRST+j;
   if(uint32_t(now-sent[i])<200)continue;
   BMW::Frame f;BMW::checkControl(f,0x5C0,849+j,false);
   if(canBus.trySendMsgBuf(f.id,0,0,f.len,f.data)==CAN_OK)sent[i]=now;
  }
 }
 void servicePCClock(){
  if(!ready){pcClock.cancel();return;}
  uint32_t now=millis();
  pcClock.service(canBus,state,now,haveData&&uint32_t(now-lastData)<=BMWConfig::TIMEOUT_MS);
 }

 // Dedicated nonblocking keepalive, safe duringARQserialwaits: no serialI/O here.

 void serviceMsa(){

  if(!ready||!haveData||!transmissionOn)return;

  uint32_t now=millis();
  if(uint32_t(now-lastEcoUpdate)>=10){uint32_t dt=lastEcoUpdate?now-lastEcoUpdate:10;lastEcoUpdate=now;BMW::ecoRequest()=speedEco.update(state.v[1],state.v[4]>=2,dt);BMW::updateAcFuel(state.v[70]==1?state.v[69]:-1,state.v[4]>=2,dt);}

  if(uint32_t(now-sent[BMW::AUTO_STOP])<BMWConfig::F10_MSA_INTERVAL_MS)return;

  BMW::Frame msa;BMW::f10Msa(state,msa,seq[BMW::AUTO_STOP]);

  if(canBus.trySendMsgBuf(msa.id,0,0,msa.len,msa.data)==CAN_OK){

   sent[BMW::AUTO_STOP]=now;seq[BMW::AUTO_STOP]=BMWConfig::F10_MSA_USE_STATIC_PATTERN?uint8_t(seq[BMW::AUTO_STOP]+1):uint8_t((seq[BMW::AUTO_STOP]+1)%15);

  }

 }

 // Keepneedleupdatesrunningduringserialwaits;filterdisplayRPMwithoutchangingstateRPM.

 void serviceRpm(){

  if(!ready||!haveData||!transmissionOn)return;

  uint32_t now=millis();if(uint32_t(now-sent[BMW::RPM])<10)return;

  uint32_t dt=lastRpmUpdate?uint32_t(now-lastRpmUpdate):10;lastRpmUpdate=now;

  BMW::Frame rpmFrame;BMW::f10Rpm(rpmFrame,rpmFilter.update(state.v[0],state.v[4]>=2,dt),state.gear,seq[BMW::RPM]);

  if(canBus.trySendMsgBuf(rpmFrame.id,0,0,rpmFrame.len,rpmFrame.data)==CAN_OK){

   sent[BMW::RPM]=now;seq[BMW::RPM]=(seq[BMW::RPM]+1)%15;

  }else if(rpmQueueFails<0xFFFFFFFFUL)++rpmQueueFails;

 }

 // Same live road-speed frame in loop and serial idle; never wait for cruise traffic.
 void serviceSpeed(){
  if(!ready||!haveData||!transmissionOn)return;
  uint32_t now=millis();if(uint32_t(now-sent[BMW::SPEED])<20)return;
  BMW::Frame frame;BMW::f10Speed(state,frame,seq[BMW::SPEED]);
  if(canBus.trySendMsgBuf(frame.id,0,0,frame.len,frame.data)==CAN_OK){sent[BMW::SPEED]=now;seq[BMW::SPEED]=(seq[BMW::SPEED]+1)%15;}
 }
 // One transmission owner for every game, including serial idle callbacks.
 // One RX poller and one existing 3FD sender. No second selector transmitter.
 void serviceGws(){
  if(!BMWConfig::ENABLE_GWS)return;
  // USB selector inputs remain available in pause menus and control binding.
  // Only selector freshness gates HID; game telemetry still gates cluster output.
  uint32_t now=millis();
  gws.setEnabled(gws.fresh(now));
  if(ready)for(uint8_t i=0;i<8&&canBus.checkReceive()==CAN_MSGAVAIL;i++){
   uint8_t length=0,data[8];if(canBus.readMsgBuf(&length,data)!=CAN_OK)break;
   if(canBus.getCanId()!=0x197||length!=4||canBus.isExtendedFrame()||canBus.isRemoteRequest())continue;
   if(BMW::crc(data+1,3,0x53,0)!=data[0]){++gws.badFrames;continue;}
   gws.observe(data[1],data[2],data[3],now);
  }
  gws.setEnabled(gws.fresh(now));
  for(uint8_t i=0;i<16&&Serial1.available();i++){
   uint8_t c=Serial1.read();if(ackUsed==0){if(c==0xC3)ackBytes[ackUsed++]=c;continue;}
   if(ackUsed==1){if(c==0x3C)ackBytes[ackUsed++]=c;else ackUsed=c==0xC3?1:0;continue;}
   ackBytes[ackUsed++]=c;if(ackUsed==4){if(ackBytes[3]==GwsLink::crc(ackBytes,3))gwsAckAt=now;ackUsed=0;}
  }
  if(uint32_t(now-gwsLinkAt)>=BMWConfig::GWS_LINK_PERIOD_MS&&Serial1.availableForWrite()>=GwsLink::SIZE){
   uint8_t bytes[GwsLink::SIZE];GwsLink::encode(gws.output,bytes);Serial1.write(bytes,GwsLink::SIZE);++gws.output.sequence;gwsLinkAt=now;
  }
 }
 // Keep Eco layout and consumption alive during SimHub serial waits too.
 void serviceEcoDisplay(){
  if(!ready||!haveData||!transmissionOn)return;
  uint32_t now=millis();const uint8_t indices[]={BMW::MODE,BMW::COOLANT_GAUGE};
  for(uint8_t j=0;j<2;j++){
   uint8_t i=indices[j];if(uint32_t(now-sent[i])<100)continue;
   BMW::Frame frame;if(i==BMW::MODE)BMW::f10DriveMode(state,frame,seq[i]);else BMW::f10Consumption(state,frame,seq[i]);
   if(frame.enabled&&canBus.trySendMsgBuf(frame.id,0,0,frame.len,frame.data)==CAN_OK){sent[i]=now;seq[i]=i==BMW::MODE?uint8_t((seq[i]+1)%15):uint8_t(seq[i]+1);}
  }
 }
 void serviceDimmer(){
  if(!BMWConfig::ENABLE_HUD_DIMMER||!ready||!haveData||!transmissionOn||state.v[4]<2)return;
  uint32_t now=millis();if(uint32_t(now-dimmerAt)<100)return;
  bool manual=state.v[71]>=0;if(!manual&&!dimmerOwned)return;
  uint8_t bytes[]={manual?uint8_t((state.v[71]*255+50)/100):uint8_t(255),0};
  if(canBus.trySendMsgBuf(0x202,0,0,2,bytes)==CAN_OK){dimmerAt=now;dimmerOwned=manual;}
 }
 void serviceGear(){
  if(!ready||!haveData||!transmissionOn)return;
  uint32_t now=millis();if(uint32_t(now-sent[BMW::GEAR])<100)return;
  BMW::Frame frame;BMW::f10Gear(state,frame,seq[BMW::GEAR]);
  // Side-gate S/M only; Comfort/Sport/Traction drive modes do not change gear mode.
  // Test: 0x82 combines the manual selector state with the forward range.
  // Ordinary automatic forward gears stay D; explicit manual gears retain M.
  // Preserve actual S/M selector requests; drive mode must not invent Sport gears.
  // Retain the original alive/gear-number byte, CRC format and sole sender.
  if(gwsReturningGate&&!gws.side&&uint32_t(now-gwsReturnAt)>=600)gwsReturningGate=false;
  if(gwsReturningGate&&BMW::launchForwardGear(state.gear)){frame.data[2]=0x80;frame.data[0]=BMW::crc(frame.data+1,4,0xD6);}
  if(BMWConfig::ENABLE_GWS&&BMWConfig::GWS_ENABLE_MS_GATE&&state.gear[0]!='M'&&(state.gear[0]=='S'||gws.side)&&!gwsReturningGate&&gws.fresh(now)&&BMW::launchForwardGear(state.gear)){
   frame.data[2]=0x81;frame.data[0]=BMW::crc(frame.data+1,4,0xD6);
  }
  if(BMWConfig::ENABLE_GWS&&state.gear[0]=='M'&&!gwsReturningGate&&BMW::launchForwardGear(state.gear)){frame.data[2]=0x82;frame.data[0]=BMW::crc(frame.data+1,4,0xD6);}
  if(frame.enabled&&canBus.trySendMsgBuf(frame.id,0,0,frame.len,frame.data)==CAN_OK){sent[BMW::GEAR]=now;seq[BMW::GEAR]=(seq[BMW::GEAR]+1)%15;}
 }
 // Keep ABS/DSC, steering and safety online even while waiting for serial data.
 void serviceChassis(){
  if(!ready||!haveData||!transmissionOn||!BMWConfig::ENABLE_SOURCE_KEEPALIVES)return;
  const uint8_t indices[]={BMW::ABS_BASE,BMW::STEERING,BMW::SAFETY};
  uint32_t now=millis();
  for(uint8_t j=0;j<3;j++){
   uint8_t i=indices[j];if(uint32_t(now-sent[i])<100)continue;
   BMW::Frame frame;BMW::f10ChassisStatus(state,frame,i,seq[i]);
   if(frame.enabled&&canBus.trySendMsgBuf(frame.id,0,0,frame.len,frame.data)==CAN_OK){sent[i]=now;seq[i]=i==BMW::SAFETY?uint8_t((uint16_t(seq[i])+1)%254):uint8_t((seq[i]+1)%15);}
  }
 }
 // Keepestablishedlane/ACCrequestscontinuousduringserialwaits, independentofcruise.

 void serviceAssistance(){

  if(!ready||!haveData||!transmissionOn)return;

  uint32_t now=millis();

  const uint8_t ids[]={BMW::LANE_TEST,BMW::ACC_BASE};

  for(uint8_t which=0;which<2;which++){

   uint8_t i=ids[which];if(uint32_t(now-sent[i])<100)continue;

   BMW::Frame frame;

   if(which==0)BMW::f10Lane(state,frame,seq[i]);else BMW::f10Acc(state,frame,seq[i]);

   if(frame.enabled&&canBus.trySendMsgBuf(frame.id,0,0,frame.len,frame.data)==CAN_OK){

    sent[i]=now;seq[i]=which==0?uint8_t((seq[i]+1)%12):uint8_t((seq[i]+((BMWConfig::F10_F02_ACC_STATUS_TRIAL||state.v[64]>0)?4:1))%15);

   }

  }

 }

 // Dedicated fuel sender, including serial idle. No other owner sends349.
 void serviceFuel(){
  if(!ready||!haveData||!transmissionOn||state.v[48]<0)return;
  uint32_t now=millis();if(uint32_t(now-sent[BMW::FUEL])<200)return;
  long pct=BMW::limit(state.v[48],0,100);uint8_t data[8]={};
  uint8_t fuel=pct<=50?uint8_t(37-pct*19/50):uint8_t(18-(pct-50)*14/50);
  data[1]=data[3]=fuel;
  if(canBus.trySendMsgBuf(0x349,0,0,5,data)==CAN_OK)sent[BMW::FUEL]=now;
 }
 // Keep the telematics status watchdog satisfied during serial waits too.
 void serviceSos(){
  if(!ready||!transmissionOn||!BMWConfig::CLEAR_BENCH_EMERGENCY_CALL_WARNINGS)return;
  uint32_t now=millis();if(uint32_t(now-sent[BMW::SOS_STATUS])<200)return;
  uint8_t body[]={uint8_t(0xF0|seq[BMW::SOS_STATUS]%15),255,255,255,255,255,255};
  BMW::Frame f;BMW::protectedFrame(f,0x2C3,body,7,0,200);
  if(canBus.trySendMsgBuf(f.id,0,0,f.len,f.data)==CAN_OK){sent[BMW::SOS_STATUS]=now;seq[BMW::SOS_STATUS]=(seq[BMW::SOS_STATUS]+1)%15;}
 }
 void serviceCompass(){
  if(!ready||!transmissionOn)return;
  uint32_t now=millis();if(uint32_t(now-sent[BMW::COMPASS])<1000)return;
  BMW::Frame frame;BMW::f10Compass(state,frame);
  if(frame.enabled&&canBus.trySendMsgBuf(frame.id,0,0,frame.len,frame.data)==CAN_OK)sent[BMW::COMPASS]=now;
 }
 void serviceCruise(){
  if(!ready||!haveData||!transmissionOn)return;
  uint32_t now=millis();if(uint32_t(now-sent[BMW::CRUISE_TEST])<100)return;
  BMW::Frame frame;BMW::f10Cruise(state,frame,seq[BMW::CRUISE_TEST]);
  if(frame.enabled&&canBus.trySendMsgBuf(frame.id,0,0,frame.len,frame.data)==CAN_OK){
   sent[BMW::CRUISE_TEST]=now;seq[BMW::CRUISE_TEST]=(seq[BMW::CRUISE_TEST]+1)%15;
  }
 }
public:

 void setup(){if(BMWConfig::ENABLE_GWS)Serial1.begin(BMWConfig::GWS_SERIAL_BAUD);for(uint8_t i=0;i<BMWConfig::MENU_BUTTON_COUNT;i++)pinMode(BMWConfig::MENU_BUTTON_PINS[i],INPUT_PULLUP);pinMode(53,OUTPUT);digitalWrite(53,HIGH);pinMode(BMWConfig::BC_BUTTON_PIN,INPUT_PULLUP);if(BMWConfig::ENABLE_OIL_LOGIC_OUTPUT){pinMode(BMWConfig::OIL_LOGIC_PIN,OUTPUT);oil(false);}beginCan();BMW::build(state,frames,seq,false);}

 void read(){

  String message=FlowSerialReadStringUntil('\n');message.trim();

  if(!message.length()||message.length()>=384)return;

  char text[384];message.toCharArray(text,sizeof(text));BMW::State incoming;

  if(!incoming.parse(text))return;

  if(BMWConfig::ENABLE_GWS&&state.v[4]>=2&&incoming.v[4]>=2&&(state.gear[0]=='M'||state.gear[0]=='S')&&BMW::gearMode(incoming.gear)==0x80){gwsReturningGate=true;gwsReturnAt=millis();}
  launchLatch.update(incoming);state=incoming;lastData=millis();haveData=true;oil(state.v[4]>=2&&state.v[21]!=0);

 }

 void loop(){
  serviceNotices();

  uint32_t now=millis();

  if(haveData&&(uint32_t)(now-lastData)>BMWConfig::TIMEOUT_MS){state.reset();launchLatch.active=false;oil(false);lastData=now;}

  if(!ready){if(uint32_t(now-lastInit)>=2000)beginCan();return;}
  serviceGws();
  if(!serviceKeyState())return;

  // Read every assigned switch independently. Unmapped controls emit diagnostics only.

  for(uint8_t i=0;i<BMWConfig::MENU_BUTTON_COUNT;i++)if(menuInputs[i].update(digitalRead(BMWConfig::MENU_BUTTON_PINS[i])==LOW,now)){

   const char* names[]={"BMW UP D5 (CAN unmapped)","BMW DOWN D4 (CAN unmapped)","BMW LEFT D6 (CAN unmapped)","BMW RIGHT D7 (CAN unmapped)"};

   if(BMWConfig::ENABLE_CC_PROBE && menuInputs[i].pressed && !menuInputs[0].pressed && (i==1||i==2)){

    ccProbeChoice=(ccProbeChoice+(i==1?1:BMWConfig::CC_PROBE_COUNT-1))%BMWConfig::CC_PROBE_COUNT;

    const char* choices[]={"CC446: Launch Control","CC1: ACC disabled poor conditions","CC2: ACC disabled poor signal","CC3: ACC failure","CC26: Cruise defective","CC85: ACC disabled hill descent","CC176: ACC disabled sensor error","CC177: ACC malfunction","CC199: Cruise failed","CC337: Dynamic cruise failure","CC441: Cruise deactivated","CC435: Lane departure warning fault","CC78: Speed warning"};

    FlowSerialDebugPrintLn(choices[ccProbeChoice]);

   }else if(menuInputs[i].pressed&&BMWConfig::LOG_UNMAPPED_BUTTONS)FlowSerialDebugPrintLn(names[i]);

  }

  bool requestOn=haveData&&state.v[4]>=2;

  if(requestOn&&!keyWasOn){

   // Shared key gate has already cleared stale TX buffers and queued ON frames.

   lastRecovery=now;busySince=0;next=BMW::WAKE;

   wakeUntil=now+3000;lastBuild=now-10;

  }

  keyWasOn=requestOn;

  if(!ready){if((uint32_t)(now-lastInit)>=2000)beginCan();return;}

  if(busySince&&(uint32_t)(now-busySince)>=1000&&(uint32_t)(now-lastRecovery)>=2000&&(canBus.errorFlags()&0x20)){

   beginCan();lastRecovery=now;busySince=0;memset(sent,0,sizeof(sent));next=BMW::WAKE;wakeUntil=now+3000;lastBuild=now-10;

   FlowSerialDebugPrintLn("F10 CAN TX recovery; wake sequence restarted");if(!ready)return;

  }

  serviceIgnition();serviceLights();serviceAuxKeepalives();serviceRpm();serviceSpeed();serviceBc();serviceChassis();serviceDimmer();serviceGear();servicePedestrianClear();
  serviceSos();
  serviceCompass();
  servicePCClock();
  serviceMsa();serviceEcoDisplay();
  serviceFuel();
  serviceCruise();

  serviceAssistance();

  bool bc=bcStable||(haveData&&state.v[32]!=0);

  if((uint32_t)(now-lastBuild)>=10){

   uint32_t dt=lastMotion?now-lastMotion:0;lastMotion=now;

   if(dt>100)dt=100; // Never integrate a long stall or time without telemetry.

   bool on=haveData&&state.v[4]>=2;

   // Wake transition is handled before transmission, including controller reset.

   if(acDistanceMode!=(state.v[70]==1)){acDistanceMode=state.v[70]==1;distanceRemainder=0;}
   if(on){
    if(state.v[70]==1){if(state.v[69]>=0){distanceRemainder+=uint32_t(state.v[1])*dt;distanceCounter+=distanceRemainder/36;distanceRemainder%=36;}} // km/h * ms /36 = centimetres, matching 0x2BB.
    else{distanceRemainder+=uint32_t(state.v[1])*BMWConfig::F10_DISTANCE_COUNTS_PER_KMH_SECOND*dt;distanceCounter+=distanceRemainder/1000;distanceRemainder%=1000;}
   }

   lastBuild=now;BMW::build(state,frames,seq,bc,menuInputs[0].pressed,ccProbeChoice);

   // RPMhandledbydedicatedservice,includingidlecallbacks.

   // Keep the confirmed slow510 payload in every key state; no alternate burst.

   frames[BMW::GEAR_RING].data[2]=distanceCounter&255;frames[BMW::GEAR_RING].data[3]=distanceCounter>>8;

   frames[BMW::GEAR_RING].data[0]=BMW::crc(frames[BMW::GEAR_RING].data+1,4,0xDE);

  }

  for(uint8_t checked=0;checked<BMW::FRAME_COUNT;checked++){

   uint8_t i=next;next=(next+1)%BMW::FRAME_COUNT;

   if(i==BMW::IGN||i==BMW::WAKE||i==BMW::COMPASS||i==BMW::SOS_STATUS||i==BMW::CRUISE_TEST||i==BMW::FUEL||i==BMW::AUTO_STOP||i==BMW::RPM||i==BMW::SPEED||i==BMW::LANE_TEST||i==BMW::ACC_BASE)continue; // Dedicatedserviceowns30B; no duplicates.

   if(i==BMW::MODE||i==BMW::COOLANT_GAUGE)continue; // Sole Eco display sender also runs during ARQ waits.
   if(i==BMW::LIGHTS||i==BMW::GEAR)continue; // Dedicated gear owner; no duplicate transmitter.
   if(i==BMW::BC||(i>=BMW::PEDESTRIAN_CLEAR_FIRST&&i<BMW::PEDESTRIAN_CLEAR_FIRST+3))continue; // Dedicated BC/clear owners.
   if(i==BMW::ABS_BASE||i==BMW::STEERING||i==BMW::SAFETY||i==BMW::EPS_STATUS||i==BMW::TPMS_STATUS||i==BMW::RESTRAINT||i==BMW::BELT||i==BMW::F10_TYRE_RAW)continue; // Dedicated chassis owners.
   if(!transmissionOn)continue;

   if(state.v[4]<1&&i!=BMW::IGN&&i!=BMW::WAKE&&i!=BMW::AUTO_STOP&&!(i==BMW::BC&&bc))continue;

   if(!frames[i].enabled||(uint32_t)(now-sent[i])<frames[i].period)continue;

   if(canBus.trySendMsgBuf(frames[i].id,0,0,frames[i].len,frames[i].data)==CAN_OK){busySince=0;sent[i]=now;seq[i]=(i==BMW::SAFETY||i==BMW::COOLANT_GAUGE||i==BMW::IGN||i==BMW::F10_TYRE_RAW||i==BMW::ACC_BASE||i==BMW::AUTO_STOP)?uint8_t(seq[i]+1):uint8_t((seq[i]+1)%(i==BMW::LANE_TEST?12:15));}else {++errors;if(!busySince)busySince=now?now:1;}

   break;

  }

  if(transmissionOn&&rpmWasPositive&&state.v[0]==0){
   FlowSerialDebugPrintLn("F10 RPM INPUT ZERO: SimHub sent0; no needle hold applied");
  }
  rpmWasPositive=transmissionOn&&state.v[0]>0;
  if(rpmQueueFails&&uint32_t(now-lastRpmLog)>=5000){
   lastRpmLog=now;rpmQueueFails=0;
   FlowSerialDebugPrintLn("F10 RPM TXB0 busy: queued frame pending; check CAN ACK/wiring");
  }
  if(errors&&(uint32_t)(now-lastLog)>=5000){lastLog=now;errors=0;FlowSerialDebugPrintLn("BMW CAN queue busy: check ACK/wiring/bitrate");}

 }

 void idle(){serviceNotices();serviceGws();if(!serviceKeyState())return;serviceIgnition();serviceLights();serviceAuxKeepalives();serviceRpm();serviceSpeed();serviceBc();serviceChassis();serviceDimmer();serviceGear();servicePedestrianClear();serviceSos();serviceCompass();servicePCClock();serviceCruise();serviceFuel();serviceMsa();serviceEcoDisplay();serviceAssistance();}

};

#endif

