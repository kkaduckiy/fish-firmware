#include "../../tasmota/tasmota_xsns_sensor/fish_hx_raw_snapshot.h"
#include <cassert>
#include <cstdio>
int main() {
 FishHxRawSnapshot r; FishHxCalibrationSession s;
 assert(!r.get(0,true).available);
 r.publish(0,-84400,1); r.publish(1000,-84400,1); r.publish(2000,-84400,1);
 assert(r.get(2000,true).stable); assert(s.start(2000,1,350,20,r.get(2000,true),true));
 assert(!s.capture(2000,r.get(2000,true),true));
 r.publish(3000,-84400,1); assert(s.capture(3000,r.get(3000,true),true));
 r.publish(4000,55600,1); assert(!s.capture(4000,r.get(4000,true),true));
 r.publish(5000,55600,1); r.publish(6000,55600,1); assert(s.capture(6000,r.get(6000,true),true));
 FishHxCalibration::Candidate c{}; assert(s.candidate(c)&&c.factor==400&&c.tare==-211);
 assert(s.cancel()); assert(!s.candidate(c)); assert(!r.get(8000,true).available);
 r.publish(8000,55600,1); assert(!r.get(8000,true).stable);
 r.invalidate(); assert(!r.get(8000,true).available);
 r.publish(UINT32_MAX-1000,1,1); r.publish(UINT32_MAX,1,1); r.publish(999,1,1); assert(r.get(999,true).stable);
 r.publish(1000,1,2); assert(!r.get(1000,true).stable);
 r.publish(1001,INT32_MAX,2); assert(!r.get(1001,true).available);
 std::printf("PASS raw stream + session; state bytes=%zu\n",sizeof(r));
}
