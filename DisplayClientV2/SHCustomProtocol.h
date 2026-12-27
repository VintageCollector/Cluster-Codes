#pragma once
#include "AudiController.h"
#include <stdio.h>
#ifdef __AVR__
#define AUDI_DEBUG_FORMAT(s) PSTR(s)
#define AUDI_DEBUG_SNPRINTF snprintf_P
#else
#define AUDI_DEBUG_FORMAT(s) s
#define AUDI_DEBUG_SNPRINTF snprintf
#endif
class SHCustomProtocol {
 AudiController cluster;uint32_t lastDebug=0;
public:
 void setup(){cluster.setup();}
 void read(){
  char text[192];uint8_t used=0;bool overflow=false,complete=false;
  for(;;){int c=FlowSerialTimedRead();if(c<0)break;if(c=='\n'||c=='\r'){complete=true;break;}
   if(used<sizeof(text)-1)text[used++]=(char)c;else overflow=true;
  }
  text[used]=0;if(!complete||overflow){++cluster.rejected;return;}cluster.accept(text);
 }
 void loop(){cluster.loop();debug();}
 void __attribute__((noinline)) debug(){uint32_t now=millis();if(AUDI_DEBUG_MS&&(uint32_t)(now-lastDebug)>=AUDI_DEBUG_MS){lastDebug=now;char text[192];
 AUDI_DEBUG_SNPRINTF(text,sizeof(text),AUDI_DEBUG_FORMAT("Audi rx=%lu bad=%lu ready=%u live=%u txErr=%lu menu=%u unmappedMenu=%lu cmd308=%04X/%02X/%02X cmd662=%02X/%02X temp640=%02X cel440=%02X dist324=%02X susp325=%02X"),
 (unsigned long)cluster.accepted,(unsigned long)cluster.rejected,(unsigned)cluster.canIsReady(),(unsigned)cluster.live,
 (unsigned long)cluster.txErrors,(unsigned)cluster.requestedMenu,(unsigned long)cluster.unsupportedMenu,(unsigned)cluster.cmdSpeed,(unsigned)cluster.cmdWarn0,(unsigned)cluster.cmdWarn1,(unsigned)cluster.cmdLow,(unsigned)cluster.cmdHigh,(unsigned)cluster.cmdTemp,(unsigned)cluster.cmdCEL,(unsigned)cluster.cmdDistance,(unsigned)cluster.cmdSuspension);FlowSerialDebugPrintLn(text);
 AUDI_DEBUG_SNPRINTF(text,sizeof(text),AUDI_DEBUG_FORMAT("Audi temperatures coolantC=%d oilC=%d temp640=%02X%02X%02X%02X%02X%02X%02X%02X outside66C=%02X"),
 (int)cluster.cmdCoolantC,(int)cluster.cmdOilC,(unsigned)cluster.cmdTemperature[0],(unsigned)cluster.cmdTemperature[1],(unsigned)cluster.cmdTemperature[2],(unsigned)cluster.cmdTemperature[3],(unsigned)cluster.cmdTemperature[4],(unsigned)cluster.cmdTemperature[5],(unsigned)cluster.cmdTemperature[6],(unsigned)cluster.cmdTemperature[7],(unsigned)cluster.cmdOutside);FlowSerialDebugPrintLn(text);}}
 void idle(){cluster.loop();}
};


