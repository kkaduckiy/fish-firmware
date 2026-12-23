#include "../../tasmota/tasmota_xsns_sensor/fish_hx_stats.h"
#include <cassert>
#include <cstdio>
int main(){ FishHxStats s; assert(s.start(0xfffffff0u,5000,15000)); assert(!s.start(0,1000,1));
 FishWeightSnapshot a={349,0,0xfffffff0u,1,0,true}; s.tick(0xfffffff0u,a,14900); s.tick(0,a,14800); assert(s.count==1);
 a.weightGrams=351; a.sequence=2; a.timestampMs=984; s.tick(984,a,14700); assert(s.count==2 && s.mean==350 && s.m2==2 && s.minInterval==1000 && s.maxInterval==1000);
 a.available=false; s.tick(1000,a,14600); assert(s.unavailable==1 && s.minHeap==14600); s.tick(4984,a,1); assert(s.phase==2); assert(s.start(0,1000,100)); s.stop(); assert(s.phase==3); printf("Stats PASS; state=%zu bytes\n",sizeof(s)); }
