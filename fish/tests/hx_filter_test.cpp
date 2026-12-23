#include "../../tasmota/tasmota_xsns_sensor/fish_hx_filter.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <random>
#include <climits>
static void check(long (&a)[10]) {
  long b[10]; std::copy(a,a+10,b); std::sort(b,b+10);
  int64_t sum=0; for(int i=2;i<8;++i) sum+=b[i];
  assert(FishHxTrimmedMean10(a)==sum/6);
  assert(std::is_sorted(a,a+10,[](long x,long y){return x>y;}));
}
int main() {
  long a[10]={-8388608,-8388608,-8388608,-8388608,-8388608,-8388608,-8388608,-8388608,-8388608,-8388608}; check(a);
  std::fill(a,a+10,8388607); check(a);
  long b[10]={-8388608,-100,348,349,349,350,350,351,900,8388607}; assert(FishHxTrimmedMean10(b)==349);
  long c[10]={-10,-9,-8,-7,-6,-5,-4,-3,-2,-1}; assert(FishHxTrimmedMean10(c)==-5);
  std::fill(a,a+10,0); check(a);
  std::mt19937 rng(711); std::uniform_int_distribution<long> dist(-8388608,8388607);
  for(int n=0;n<100000;++n){for(auto &v:a)v=dist(rng);check(a);}
  std::puts("PASS: 100000 randomized windows and 5 boundary/rounding cases");
}
