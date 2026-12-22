#ifndef BMW_CAN_TX_H
#define BMW_CAN_TX_H
#include <mcp2515_can.h>
// Dedicated hardware queues: RPM TXB0, road speed TXB1, auxiliary traffic TXB2.
// CAN_OK means queued, not an acknowledgement from the physical cluster.
class BMWCanTx {
 mcp2515_can bus;
public:
 explicit BMWCanTx(uint8_t pin):bus(pin){}
 uint8_t begin(uint32_t speed,uint8_t clock){return bus.begin(speed,clock);}
 uint8_t setMode(uint8_t mode){return bus.setMode(mode);}
 uint8_t errorFlags(){uint8_t flags=0;bus.checkError(&flags);return flags;}
 uint8_t checkReceive(){return bus.checkReceive();}
 uint8_t readMsgBuf(uint8_t* len,uint8_t* data){return bus.readMsgBuf(len,data);}
 uint32_t getCanId(){return bus.getCanId();}
 bool isExtendedFrame(){return bus.isExtendedFrame();}
 bool isRemoteRequest(){return bus.isRemoteRequest();}

 uint8_t trySendMsgBuf(uint32_t id,uint8_t ext,uint8_t rtr,uint8_t len,const uint8_t* data){
  return bus.trySendMsgBuf(id,ext,rtr,len,data,id==0x0F3?0:(id==0x1A1?1:2));
 }
};
#endif
