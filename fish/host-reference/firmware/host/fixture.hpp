#pragma once
#include "../supervisor/supervisor.hpp"
#include <limits>
#include <stdexcept>
#include <utility>
namespace fish::host {
struct FakeClock final : Clock {
  uint64_t ticks{};
  int64_t utcMs{1797724800000LL}; // 2026-12-20T00:00:00Z, fixture only
  bool trusted{true}, healthy{true};
  Time now() const override { return {static_cast<uint32_t>(ticks),utcMs,trusted,healthy}; }
  void advance(uint32_t ms){ticks+=ms;utcMs+=ms;}
};
struct FakeActuator final : Actuator {
  struct Output {bool armed{},on{},tripped{};uint64_t cut{},started{};std::optional<uint32_t> elapsed;};
  FakeClock& clock;
  std::array<Output,channels> out{};
  std::vector<std::string>* trace{};
  bool failArm{},failOn{};
  explicit FakeActuator(FakeClock& c):clock(c){}
  bool virtualOnly()const override{return true;}
  bool arm(std::size_t ch,uint32_t ms) override {
    if(trace)trace->push_back("arm");
    if(failArm||!ms||out[ch].on)return false;
    out[ch]={true,false,false,clock.ticks+ms,0,std::nullopt};return true;
  }
  bool on(std::size_t ch) override {
    if(trace)trace->push_back("on");
    auto& o=out[ch];if(failOn||!o.armed||o.on||clock.ticks>=o.cut)return false;
    o.on=true;o.started=clock.ticks;return true;
  }
  void off(std::size_t ch) noexcept override {
    auto& o=out[ch];
    if(o.on){o.elapsed=static_cast<uint32_t>(std::min(clock.ticks,o.cut)-o.started);o.on=false;}
    o.armed=false;
    // Never allocate/throw from the off path.
  }
  bool logicalOn(std::size_t ch)const override{return out[ch].on;}
  bool timerTripped(std::size_t ch)const override{return out[ch].tripped;}
  std::optional<uint32_t> logicalElapsed(std::size_t ch) const override{return out[ch].elapsed;}
  // Advances the independent *model* timer, even if the supervisor is suspended.
  void serviceTimer(){
    for(auto& o:out)if(o.armed&&clock.ticks>=o.cut){
      if(o.on){o.elapsed=static_cast<uint32_t>(o.cut-o.started);o.on=false;o.tripped=true;}
      o.armed=false;
    }
  }
  void advance(uint32_t ms){clock.advance(ms);serviceTimer();}
};
struct MemoryStore final : Store {
  Snapshot saved;
  bool exists{true}, loadFailure{}, commitFailure{};
  int failOnCommit{-1}, writes{};
  FakeClock* clock{};
  FakeActuator* driver{};
  uint32_t commitDelay{};
  std::vector<std::string>* trace{};
  explicit MemoryStore(Snapshot s):saved(std::move(s)){}
  bool load(Snapshot& s)override{if(!exists||loadFailure)return false;s=saved;return true;}
  bool commit(const Snapshot& s)override{
    if(trace)trace->push_back("commit");
    ++writes;if(commitDelay&&driver)driver->advance(commitDelay);
    if(commitFailure||writes==failOnCommit)return false;
    saved=s;return true;
  }
};
inline Profile testProfile(uint32_t concurrent=1){
  Profile p;p.deviceId="host-sim-03";p.revision=1;p.configRevision=1;p.maxConcurrent=concurrent;
  p.ttlMs=5000;p.maxTotalMs=40000;p.maxStarts=40;p.virtualApproved=true;
  for(std::size_t i=0;i<channels;++i)p.limits[i]={"fixture-feeder-"+std::to_string(i+1),1,1000,100,10,0,10000,true,false};
  return p;
}
inline Authority fullAuthority(){return {true,true,true,true,true,true,true,true,"fixture-operator"};}
} // namespace fish::host
