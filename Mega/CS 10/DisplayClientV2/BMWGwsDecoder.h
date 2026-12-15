#ifndef BMW_GWS_DECODER_H
#define BMW_GWS_DECODER_H
#include <stdint.h>
#include "GwsLinkProtocol.h"
namespace BMW {
// Inputs confirmed on user's selector: 0F centre, 1F/2F forward, 3F/4F back,
// 7F M/S centre, 5F minus, 6F plus. Low nibble E accepted for reference units too.
struct GwsDecoder {
 GwsLink::Packet output;
 bool enabled=false,armed=false,side=false,fullGesture=false,pendingNeutral=false,parkArmed=false,parkRelease=false,haveCounter=false,fault=false;
 uint8_t lastCounter=0,lastPosition=0xFF;uint32_t lastRx=0,parkReleaseAt=0,lastEvent[8]={};bool eventSeen[8]={};
 uint32_t validFrames=0,badFrames=0;
 void resetGesture(){armed=false;side=false;fullGesture=pendingNeutral=parkArmed=parkRelease=false;lastPosition=0xFF;output.requestGear=0;}
 void setEnabled(bool on){if(on!=enabled){enabled=on;resetGesture();}output.active=on;}
 bool fresh(uint32_t now)const{return haveCounter&&!fault&&uint32_t(now-lastRx)<300;}
 void event(uint8_t which,uint32_t now){if(eventSeen[which]&&uint32_t(now-lastEvent[which])<100)return;eventSeen[which]=true;lastEvent[which]=now;++output.event[which];if(which<=GwsLink::DRIVE)output.requestGear=which+1;}
 void observe(uint8_t counter,uint8_t lever,uint8_t park,uint32_t now){
  if((counter&15)==15){++badFrames;return;}
  if(haveCounter&&counter==lastCounter)return;
  uint8_t low=lever&15,pos=lever>>4;if((low!=14&&low!=15)||pos>7){fault=true;++badFrames;resetGesture();return;}
  fault=false;haveCounter=true;lastCounter=counter;lastRx=now;++validFrames;
  if(!enabled)return;
  if(park==0xC0){if(!parkRelease){parkRelease=true;parkReleaseAt=now;}if(uint32_t(now-parkReleaseAt)>=100)parkArmed=true;}
  else{parkRelease=false;if(park==0xD5&&parkArmed){event(GwsLink::PARK,now);parkArmed=false;}}
  if(!armed){if(pos==0||pos==7){armed=true;side=pos==7;lastPosition=pos;}return;}
  if(pos==lastPosition)return;lastPosition=pos;
  if(pos==7){if(!side)event(GwsLink::MANUAL,now);side=true;fullGesture=false;pendingNeutral=false;return;}
  if(side&&(pos==5||pos==6)){event(pos==5?GwsLink::DOWNSHIFT:GwsLink::UPSHIFT,now);return;}
  if(pos==0){if(side)event(GwsLink::AUTO,now);else if(pendingNeutral&&!fullGesture)event(GwsLink::NEUTRAL,now);side=false;fullGesture=false;pendingNeutral=false;return;}
  if(side)return;
  if(pos==2){if(!fullGesture)event(GwsLink::REVERSE,now);fullGesture=true;pendingNeutral=false;}
  else if(pos==4){if(!fullGesture)event(GwsLink::DRIVE,now);fullGesture=true;pendingNeutral=false;}
  else if((pos==1||pos==3)&&!fullGesture)pendingNeutral=true;
 }
};
}
#endif
