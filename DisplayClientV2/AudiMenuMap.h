#pragma once
#include <stdint.h>
namespace Audi {
// Five deterministic navigation payloads from Albert standalone and JetSki source.
// Order UP/DOWN/LEFT/RIGHT/OK/MENU; retain existing deterministic D8 command.
struct MenuMap {uint16_t id;uint8_t dlc,checksum,seed;uint8_t press[8],release[8];};
static const MenuMap MENU_MAP[6]={
 {0x5BF,5,0,0,{6,0,1,0,0},{0,0,0,0x40,0}},
 {0x5BF,5,0,0,{6,0,15,0,0},{0,0,0,0x40,0}},
 {0x5BF,5,0,0,{3,0,1,0,0},{0,0,0,0x40,0}},
 {0x5BF,5,0,0,{2,0,1,0,0},{0,0,0,0x40,0}},
 {0x5BF,5,0,0,{7,0,1,0,0},{0,0,0,0x40,0}},
 {0x5BF,4,0,0,{1,0,1,0x11},{0,0,0,0x11}}
};
}
