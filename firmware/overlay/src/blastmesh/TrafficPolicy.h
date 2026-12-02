#pragma once
#include <stdint.h>
// Additional USB-origin traffic only; native MeshCore repetition has its own policy.
class AirBudget {
 uint32_t last=0, credit=0, lastTx=0;
 bool used=false;
public:
 void begin(uint32_t now) { last=now; credit=3000; used=false; }
 bool allow(uint32_t now, uint32_t cost) {
   uint32_t elapsed=now-last;
   // Integer replenishment: one millisecond credit per 20 ms, capped at 3 s.
   uint32_t add=elapsed/20;
   if(add) { credit=add>=3000 || credit>=3000-add?3000:credit+add; last=now-elapsed%20; }
   return cost>0 && cost<=credit && (!used || uint32_t(now-lastTx)>=10000);
 }
 void charge(uint32_t now,uint32_t cost) { credit-=cost; lastTx=now; used=true; }
};
