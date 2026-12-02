#include <cassert>
#include "blastmesh/TrafficPolicy.h"
int main(){
 AirBudget b;b.begin(0);assert(!b.allow(0,0));assert(!b.allow(0,3001));assert(b.allow(0,3000));b.charge(0,3000);
 assert(!b.allow(9999,100));assert(b.allow(10000,500));b.charge(10000,500);assert(!b.allow(10001,1));
 assert(b.allow(70000,3000));b.charge(70000,3000);assert(!b.allow(70001,1));
 AirBudget wrap;wrap.begin(0xfffffff0);assert(wrap.allow(0xfffffff0,1000));wrap.charge(0xfffffff0,1000);
 assert(!wrap.allow(20,1));assert(wrap.allow(20000,1000));
}
