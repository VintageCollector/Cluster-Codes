#ifndef GWS_LINK_PROTOCOL_H
#define GWS_LINK_PROTOCOL_H
#include <stdint.h>
#include <string.h>
namespace GwsLink {
const uint8_t PROTOCOL_VERSION=1,EVENTS=8,SIZE=15;
enum Event {PARK=0,REVERSE,NEUTRAL,DRIVE,UPSHIFT,DOWNSHIFT,MANUAL,AUTO};
inline uint8_t crc(const uint8_t* p,uint8_t n){uint8_t c=0xFF;while(n--){c^=*p++;for(uint8_t i=0;i<8;i++)c=(c&0x80)?uint8_t((c<<1)^0x1D):uint8_t(c<<1);}return c;}
struct Packet {bool active=false;uint8_t sequence=0,requestGear=0,event[EVENTS]={};};
inline void encode(const Packet& p,uint8_t* b){b[0]=0xA5;b[1]=0x5A;b[2]=PROTOCOL_VERSION;b[3]=p.sequence;b[4]=p.active?1:0;b[5]=p.requestGear;memcpy(b+6,p.event,EVENTS);b[14]=crc(b+2,12);}
inline bool decode(const uint8_t* b,Packet& p){if(b[0]!=0xA5||b[1]!=0x5A||b[2]!=PROTOCOL_VERSION||b[4]>1||b[5]>4||b[14]!=crc(b+2,12))return false;p.sequence=b[3];p.active=b[4]!=0;p.requestGear=b[5];memcpy(p.event,b+6,EVENTS);return true;}
struct Parser {
 uint8_t bytes[SIZE]={},used=0;
 bool push(uint8_t c,Packet& p){if(used==0){if(c==0xA5)bytes[used++]=c;return false;}if(used==1){if(c==0x5A)bytes[used++]=c;else used=c==0xA5?1:0;return false;}bytes[used++]=c;if(used<SIZE)return false;bool valid=decode(bytes,p);used=c==0xA5?1:0;if(used)bytes[0]=0xA5;return valid;}
};
}
#endif
