#pragma once
#include <stdint.h>
// Keep the first direction while it remains pressed. Never emit a diagonal.
class DirectionPriority {
  uint8_t active=0;
public:
  constexpr uint8_t step(uint8_t input) {
    input&=3;
    if(!input) {active=0;return 0;}
    if(active && (input&active)) return active;
    active=(input&2) ? 2 : 1;
    return active;
  }
};
constexpr bool testDirectionPriority() {
  DirectionPriority gate;
  const uint8_t input[]={0,1,3,2,3,0,2,3,1,0,3,0};
  const uint8_t expected[]={0,1,1,2,2,0,2,2,1,0,2,0};
  for(unsigned i=0;i<sizeof(input);++i) if(gate.step(input[i])!=expected[i]) return false;
  for(unsigned sequence=0;sequence<4096;++sequence) {
    DirectionPriority test;unsigned bits=sequence;uint8_t previous=0;
    for(unsigned i=0;i<6;++i) {
      uint8_t raw=bits&3;bits>>=2;
      uint8_t accepted=test.step(raw);
      if(accepted==3 || (accepted&(~raw))!=0 || ((accepted==0)!=(raw==0))) return false;
      if(previous && (raw&previous) && accepted!=previous) return false;
      previous=accepted;
    }
  }
  return true;
}
static_assert(testDirectionPriority(),"Exclusive UP/RIGHT regression");
