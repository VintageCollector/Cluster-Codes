#ifndef BMW_CAN_TX_H
#define BMW_CAN_TX_H
#include <mcp2515_can.h>
// Explicit valid hardware buffers: RPM owns TXB0, all other traffic TXB1/2.
// This does not claim a frame is acknowledged: CAN_OK means queued by driver.
class BMWCanTx {
 mcp2515_can bus;uint8_t next=1;
public:
 explicit BMWCanTx(uint8_t pin):bus(pin){}
 uint8_t begin(uint32_t speed,uint8_t clock){next=1;return bus.begin(speed,clock);}
 uint8_t setMode(uint8_t mode){return bus.setMode(mode);}
 uint8_t trySendMsgBuf(uint32_t id,uint8_t ext,uint8_t rtr,uint8_t len,const uint8_t* data){
  if(id==0x0F3)return bus.trySendMsgBuf(id,ext,rtr,len,data,0);
  uint8_t first=next;next=first==1?2:1;
  uint8_t result=bus.trySendMsgBuf(id,ext,rtr,len,data,first);
  if(result==CAN_OK)return result;
  return bus.trySendMsgBuf(id,ext,rtr,len,data,first==1?2:1);
 }
};
#endif
