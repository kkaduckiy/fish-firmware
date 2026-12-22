#include "../../firmware/host/fixture.hpp"
#include "../../firmware/host/store.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <unistd.h>
using namespace fish;
using namespace fish::host;
#define CHECK(x) do { if(!(x))throw std::runtime_error(std::string(__FILE__)+":"+std::to_string(__LINE__)+" " #x); }while(false)
struct World {
  Profile profile;
  FakeClock clock;
  FakeActuator driver{clock};
  MemoryStore store;
  Authority auth=fullAuthority();
  std::unique_ptr<Supervisor> s;
  unsigned index{};
  explicit World(Profile p=testProfile()):profile(std::move(p)),store(initialSnapshot(profile)){boot("boot-1");}
  void boot(const std::string& id){
    s.reset();s=std::make_unique<Supervisor>(profile,clock,store,driver,id);CHECK(s->boot());s->network(true);
  }
  std::string head(const std::string& kind,uint32_t ch,const std::string& id,std::string boot="") {
    return "{\"schemaVersion\":1,\"kind\":\""+kind+"\",\"deviceId\":\"host-sim-03\",\"bootId\":\""+(boot.empty()?s->bootId():boot)+"\",\"commandId\":\""+id+"\",\"correlationId\":\"corr-"+id+"\",\"channel\":"+std::to_string(ch)+",\"bindingEpoch\":"+std::to_string(ch?1:0)+",\"profileRevision\":1,\"configRevision\":1,\"source\":\""+(kind=="SCHEDULED_DURATION"?"SCHEDULE":"MANUAL")+"\"";
  }
  std::string on(uint32_t ch,const std::string& id,std::string args="\"relayMode\":\"FOR_DURATION\",\"durationMs\":500",std::string op="",std::string ttl="\"issuedAt\":\"2026-12-20T00:00:00Z\",\"expiresAt\":\"2026-12-20T00:00:05Z\""){
    return head("RELAY_FORCE_ON",ch,id)+",\"operationId\":\""+(op.empty()?"op-"+id:op)+"\",\"feederId\":\"fixture-feeder-"+std::to_string(ch)+"\","+ttl+","+args+"}";
  }
  std::string resume(uint32_t ch,uint32_t gen,const std::string& id){
    return head("RESUME",ch,id)+",\"lockGeneration\":"+std::to_string(gen)+"}";
  }
  Reply send(const std::string& wire){return s->ingest(wire,auth);}
  void unlock(uint32_t ch){
    CHECK(send(resume(ch,s->view(ch-1).lockGeneration,"resume-"+std::to_string(++index))).accepted);
    advance(100);
  }
  void advance(uint32_t ms,bool tick=true){driver.advance(ms);if(tick)s->tick();}
  void verifyOff(uint32_t ch){CHECK(!s->view(ch-1).logicalOn);CHECK(s->view(ch-1).physicalState=="UNKNOWN");}
  std::size_t events(const std::string& kind,uint32_t ch=0){
    return std::count_if(s->snapshot().events.begin(),s->snapshot().events.end(),[&](auto& e){return e.kind==kind&&(!ch||e.channel==ch);});
  }
};
void run(const char* name,const std::function<void()>& test,int& pass,int& fail){
  try{test();++pass;std::cout<<"PASS "<<name<<'\n';}catch(const std::exception& e){++fail;std::cerr<<"FAIL "<<name<<": "<<e.what()<<'\n';}
}
int main(){
  int pass=0,fail=0;
  run("local deadline without network; durable order; no physical feedback",[&]{
    World w;w.unlock(2);std::vector<std::string> trace;w.store.trace=&trace;w.driver.trace=&trace;
    auto r=w.send(w.on(2,"a"));CHECK(r.accepted&&r.committed&&r.acceptedMs==500);CHECK(w.s->view(1).logicalOn);CHECK(!w.s->view(0).logicalOn);
    CHECK(trace.size()>=4&&trace[0]=="commit"&&trace[1]=="arm"&&trace[2]=="on"&&trace[3]=="commit");
    w.s->network(false);w.advance(499);CHECK(w.s->view(1).logicalOn);w.advance(1);w.verifyOff(2);
    CHECK(w.s->snapshot().operations[0].actualMs==500);CHECK(w.s->snapshot().operations[0].outcome==Outcome::Completed);
    CHECK(w.events("LOGICAL_ON")==1&&w.events("LOGICAL_OFF")==1);
  },pass,fail);
  run("strict wire, mode union, invalid dates and duplicate keys",[&]{
    World w;w.unlock(1);
    auto malformed=w.on(1,"a","\"relayMode\":\"UNTIL_OFF\",\"durationMs\":100");CHECK(w.send(malformed).reason=="INVALID_SCHEMA");
    CHECK(w.send(w.on(1,"b","\"relayMode\":\"FOR_DURATION\"")).reason=="INVALID_SCHEMA");
    CHECK(w.send(w.on(1,"c","\"relayMode\":\"FOR_DURATION\",\"durationMs\":0")).reason=="INVALID_SCHEMA");
    CHECK(w.send(w.on(1,"d","\"relayMode\":\"FOR_DURATION\",\"durationMs\":1.5")).reason=="INVALID_SCHEMA");
    CHECK(w.send(w.on(1,"e","\"relayMode\":\"FOR_DURATION\",\"durationMs\":-1")).reason=="INVALID_SCHEMA");
    CHECK(w.send(w.on(1,"f","\"relayMode\":\"UNTIL_TIME\",\"stopAtUtc\":\"2026-02-29T00:00:00Z\"")).reason=="TIME_INVALID");
    CHECK(w.send(w.on(1,"g","\"relayMode\":\"UNTIL_TIME\",\"stopAtUtc\":\"2026-12-20T00:00:01\"")).reason=="TIME_INVALID");
    CHECK(w.send(w.on(1,"h","\"relayMode\":\"FOR_DURATION\",\"durationMs\":100,\"durationMs\":200")).reason=="INVALID_SCHEMA");
    CHECK(w.send(w.on(1,"i","\"relayMode\":\"FOR_DURATION\",\"durationMs\":100,\"forceOn\":1")).reason=="INVALID_SCHEMA");
    CHECK(w.s->ingest(w.on(1,"j"),w.auth,true).reason=="RETAINED_COMMAND");
    CHECK(w.send("{\"POWER\":\"ON\"}").reason=="INVALID_SCHEMA");CHECK(w.events("LOGICAL_ON")==0);
  },pass,fail);
  run("authorization, freshness, TTL, scope, profile and weight denied",[&]{
    World w;w.unlock(1);auto wire=w.on(1,"a");
    w.auth.forceOn=false;CHECK(w.send(wire).reason=="UNAUTHORIZED");w.auth.forceOn=true;
    w.auth.authenticated=false;CHECK(w.send(wire).reason=="UNAUTHORIZED");w.auth.authenticated=true;
    w.auth.freshHandshake=false;CHECK(w.send(w.on(1,"b")).reason=="OFFLINE");w.auth.freshHandshake=true;
    auto stale=w.on(1,"c");auto p=stale.find("\"bindingEpoch\":1");stale.replace(p,16,"\"bindingEpoch\":2");CHECK(w.send(stale).reason=="TOPOLOGY_MISMATCH");
    CHECK(w.send(w.on(1,"d","\"relayMode\":\"FOR_DURATION\",\"durationMs\":1001")).reason=="SAFETY_LIMIT");
    CHECK(w.send(w.on(1,"e","\"relayMode\":\"FOR_DURATION\",\"durationMs\":1","","\"issuedAt\":\"2026-12-19T23:59:59Z\",\"expiresAt\":\"2026-12-20T00:00:00Z\"")).reason=="EXPIRED");
    w.clock.trusted=false;CHECK(w.send(w.on(1,"f")).reason=="TIME_INVALID");w.clock.trusted=true;
    const auto normal=w.clock.utcMs;w.clock.utcMs=std::numeric_limits<int64_t>::min();CHECK(w.send(w.on(1,"bad-clock")).reason=="TIME_INVALID");w.clock.utcMs=normal;
    w.s->network(false);CHECK(w.send(w.on(1,"g")).reason=="OFFLINE");w.s->network(true);
    w.s->maintenance(true);CHECK(w.send(w.on(1,"h")).reason=="BLOCKED");w.verifyOff(1);
    auto p2=testProfile();p2.limits[0].durationProfile=false;World weight(p2);weight.unlock(1);CHECK(weight.send(weight.on(1,"w")).reason=="UNSUPPORTED");
    auto p3=testProfile();MemoryStore noLimits(initialSnapshot(p3));p3.limits[0].hardMs=0;FakeClock clock;FakeActuator driver(clock);
    Supervisor invalid(p3,clock,noLimits,driver,"invalid-profile");CHECK(!invalid.boot());CHECK(!invalid.view(0).logicalOn);
    p3=testProfile();p3.virtualApproved=false;Supervisor notApproved(p3,clock,noLimits,driver,"unapproved-profile");CHECK(!notApproved.boot());CHECK(!notApproved.view(0).logicalOn);
  },pass,fail);
  run("three modes: until time UTC leap forward/back, until off finite hard limit",[&]{
    World w;w.unlock(1);auto wire=w.on(1,"a","\"relayMode\":\"UNTIL_TIME\",\"stopAtUtc\":\"2026-12-20T00:00:00.800Z\"");
    CHECK(w.send(w.on(1,"past","\"relayMode\":\"UNTIL_TIME\",\"stopAtUtc\":\"2026-12-20T00:00:00.001Z\"")).reason=="TIME_INVALID");
    auto r=w.send(wire);CHECK(r.accepted&&r.acceptedMs==700);
    w.advance(100);w.clock.utcMs-=1000;auto dupe=w.send(wire);CHECK(dupe.duplicate&&dupe.deadline==r.deadline);
    w.advance(600);w.verifyOff(1);
    w.clock.utcMs=1797724801000LL;w.advance(100);
    CHECK(w.send(w.on(1,"b","\"relayMode\":\"UNTIL_TIME\",\"stopAtUtc\":\"2026-12-20T00:00:01.900Z\"")).accepted);
    w.advance(50);w.clock.utcMs+=2000;w.s->tick();w.verifyOff(1);CHECK(w.s->snapshot().events.back().reason=="STOP_AT_REACHED");
    w.clock.utcMs=1797724802000LL;w.advance(100);w.auth.untilOff=false;
    CHECK(w.send(w.on(1,"c","\"relayMode\":\"UNTIL_OFF\"")).reason=="UNTIL_OFF_FORBIDDEN");
    w.auth.untilOff=true;CHECK(w.send(w.on(1,"d","\"relayMode\":\"UNTIL_OFF\"")).accepted);
    w.s->network(false);w.advance(999);CHECK(w.s->view(0).logicalOn);w.advance(1);w.verifyOff(1);CHECK(w.s->snapshot().events.back().reason=="SAFETY_DEADLINE");
  },pass,fail);
  run("no deadline extension, dedup operation id, busy and min-off",[&]{
    World w;w.unlock(1);auto wire=w.on(1,"a");auto r=w.send(wire);CHECK(r.accepted);
    w.advance(250);auto repeat=w.send(wire);CHECK(repeat.duplicate&&repeat.deadline==r.deadline);
    CHECK(w.send(w.on(1,"a","\"relayMode\":\"FOR_DURATION\",\"durationMs\":800")).reason=="REVISION_CONFLICT");
    CHECK(w.send(w.on(1,"b")).reason=="BUSY");w.advance(250);w.verifyOff(1);CHECK(w.events("LOGICAL_ON")==1);
    CHECK(w.send(w.on(1,"c","","op-a")).reason=="INVALID_SCHEMA"); // malformed test is safe
    auto another=w.on(1,"d","\"relayMode\":\"FOR_DURATION\",\"durationMs\":100","op-a");CHECK(w.send(another).reason=="ALREADY_RESERVED");
    CHECK(w.send(w.on(1,"e")).reason=="MIN_OFF");
    w.advance(100);CHECK(w.send(w.on(1,"f")).accepted);w.advance(500);
  },pass,fail);
  run("four independent channels, default concurrency and scope STOP",[&]{
    World one;one.unlock(1);one.unlock(2);CHECK(one.send(one.on(1,"a")).accepted);CHECK(one.send(one.on(2,"b")).reason=="CONCURRENCY_LIMIT");
    World w(testProfile(4));for(uint32_t ch=1;ch<=4;++ch)w.unlock(ch);
    for(uint32_t ch=1;ch<=4;++ch)CHECK(w.send(w.on(ch,"start-"+std::to_string(ch))).accepted);
    w.advance(100);auto old=w.s->view(1).lockGeneration;
    auto stop=w.head("STOP",2,"stop1")+"}";CHECK(w.send(stop).accepted);
    CHECK(w.s->view(0).logicalOn&&!w.s->view(1).logicalOn&&w.s->view(2).logicalOn&&w.s->view(3).logicalOn);
    auto g=w.s->view(1).lockGeneration;CHECK(g>old);
    CHECK(w.send(stop).duplicate);CHECK(w.s->view(1).lockGeneration==g);
    CHECK(w.send(w.head("STOP",2,"stop2")+"}").accepted);CHECK(w.s->view(1).lockGeneration>g);
    CHECK(!w.send(w.resume(2,g,"old-resume")).accepted);
    w.advance(400);for(uint32_t ch=1;ch<=4;++ch)w.verifyOff(ch);
    CHECK(w.s->snapshot().operations[1].outcome==Outcome::Interrupted);
  },pass,fail);
  run("shared resource, scoped interlock and global stop",[&]{
    auto p=testProfile(4);p.limits[0].resourceMask=1;p.limits[1].resourceMask=1;p.limits[0].interlockRequired=true;
    World w(p);w.s->interlock(0,true,true);for(uint32_t ch=1;ch<=3;++ch)w.unlock(ch);
    CHECK(w.send(w.on(1,"a")).accepted);CHECK(w.send(w.on(2,"b")).reason=="RESOURCE_BUSY");CHECK(w.send(w.on(3,"c")).accepted);
    w.s->interlock(0,false,false);w.verifyOff(1);CHECK(w.s->view(1).latched);CHECK(w.s->view(2).logicalOn);
    CHECK(!w.send(w.resume(2,w.s->view(1).lockGeneration,"blocked")).accepted);
    w.s->localStop(0);w.verifyOff(3);CHECK(w.s->view(2).latched);
  },pass,fail);
  run("ordinary OFF matches operation, no stale OFF or catch-up",[&]{
    World w;w.unlock(1);CHECK(w.send(w.on(1,"a")).accepted);
    CHECK(w.send(w.head("RELAY_FORCE_OFF",1,"off1")+",\"expectedOperationId\":\"other\"}").reason=="OPERATION_MISMATCH");
    CHECK(w.s->view(0).logicalOn);auto off=w.head("RELAY_FORCE_OFF",1,"off2")+",\"expectedOperationId\":\"op-a\"}";
    CHECK(w.send(off).accepted);w.verifyOff(1);CHECK(!w.s->view(0).latched);CHECK(w.send(off).duplicate);
    w.advance(100);CHECK(w.send(w.on(1,"b")).accepted);CHECK(w.send(off).duplicate);CHECK(w.s->view(0).logicalOn);
  },pass,fail);
  run("durable boot recovery, no repeated operation, conservative budget",[&]{
    World w;w.unlock(1);CHECK(w.send(w.on(1,"a")).accepted);w.advance(50);w.boot("boot-2");
    w.verifyOff(1);CHECK(w.s->view(0).latched);CHECK(w.s->snapshot().operations[0].outcome==Outcome::Unknown);CHECK(!w.s->snapshot().operations[0].actualKnown);
    CHECK(w.s->view(0).reservedMs==500);
    w.unlock(1);CHECK(w.send(w.on(1,"b","\"relayMode\":\"FOR_DURATION\",\"durationMs\":500","op-a")).reason=="ALREADY_RESERVED");
    CHECK(w.send(w.on(1,"c")).accepted);
    w.s->localStop(1);w.verifyOff(1);
    w.s.reset();auto alt=std::make_unique<Supervisor>(w.profile,w.clock,w.store,w.driver,"boot-1");CHECK(!alt->boot());
  },pass,fail);
  run("budget reservation persists, no reset or refund after interrupt",[&]{
    auto p=testProfile();p.limits[0].maxTotalMs=600;p.maxTotalMs=600;
    World w(p);w.unlock(1);CHECK(w.send(w.on(1,"a")).accepted);w.s->localStop(1);w.boot("boot-2");w.unlock(1);
    CHECK(w.send(w.on(1,"b","\"relayMode\":\"FOR_DURATION\",\"durationMs\":101")).reason=="BUDGET_LIMIT");
    CHECK(w.send(w.on(1,"c","\"relayMode\":\"FOR_DURATION\",\"durationMs\":100")).accepted);
    CHECK(w.s->snapshot().totalMs==600);
  },pass,fail);
  run("planned local duration and expired slot, no complete plan protocol",[&]{
    World w;w.unlock(1);w.s->network(false);
    auto plan=[&](std::string id,std::string at,std::string latest){return w.head("SCHEDULED_DURATION",1,id)+",\"operationId\":\"plan-"+id+"\",\"occurrenceId\":\"occ01\",\"feederId\":\"fixture-feeder-1\",\"relayMode\":\"FOR_DURATION\",\"durationMs\":200,\"scheduledAt\":\""+at+"\",\"latestStartAt\":\""+latest+"\"}";};
    const auto fresh=plan("a","2026-12-20T00:00:00.100Z","2026-12-20T00:00:00.500Z");
    w.auth.trustedLocalPlan=false;CHECK(w.send(fresh).reason=="UNAUTHORIZED");w.auth.trustedLocalPlan=true;
    CHECK(w.send(fresh).accepted);w.advance(200);w.verifyOff(1);
    CHECK(w.send(plan("b","2026-12-20T00:00:00Z","2026-12-20T00:00:00Z")).reason=="ALREADY_RESERVED");
    World expired;expired.unlock(1);CHECK(expired.send(plan("c","2026-12-19T23:59:59Z","2026-12-20T00:00:00Z")).reason=="OUTSIDE_WINDOW");
  },pass,fail);
  run("faults before durable marker, arm failure, post-ON failure and STOP failure",[&]{
    World a;a.unlock(1);a.store.commitFailure=true;CHECK(!a.send(a.on(1,"a")).accepted);a.verifyOff(1);CHECK(a.s->storageFault());
    World b;b.unlock(1);b.driver.failArm=true;CHECK(!b.send(b.on(1,"a")).accepted);b.verifyOff(1);CHECK(b.s->view(0).latched);
    World c;c.unlock(1);c.store.failOnCommit=c.store.writes+2;CHECK(!c.send(c.on(1,"a")).accepted);c.verifyOff(1);CHECK(c.store.saved.operations[0].outcome==Outcome::Starting);
    World d(testProfile(4));d.unlock(1);d.unlock(2);CHECK(d.send(d.on(1,"a")).accepted);CHECK(d.send(d.on(2,"b")).accepted);
    d.store.commitFailure=true;auto stop=d.send(d.head("STOP",0,"stop")+"}");CHECK(!stop.committed);d.verifyOff(1);d.verifyOff(2);
  },pass,fail);
  run("journal capacity and corrupt/missing state fail closed",[&]{
    World w;w.unlock(1);CHECK(w.send(w.on(1,"a")).accepted);
    for(unsigned i=0;i<300&&!w.s->storageFault();++i)w.s->ingest("{}",w.auth);
    CHECK(w.s->storageFault());w.verifyOff(1);CHECK(w.s->snapshot().events.size()<=journalCapacity);
    World m;m.s.reset();m.store.exists=false;m.s=std::make_unique<Supervisor>(m.profile,m.clock,m.store,m.driver,"boot-2");CHECK(!m.s->boot());m.verifyOff(1);
  },pass,fail);
  run("wraparound and independent model cutoff during suspended supervisor",[&]{
    World w;w.clock.ticks=0xffffff00u;w.unlock(1);auto r=w.send(w.on(1,"a"));CHECK(r.accepted&&r.deadline<1000);
    w.advance(499);CHECK(w.s->view(0).logicalOn);w.advance(1);w.verifyOff(1);
    w.advance(100);CHECK(w.send(w.on(1,"b")).accepted);w.advance(600,false);w.verifyOff(1);w.s->tick();CHECK(w.s->snapshot().operations.back().actualMs==500);
  },pass,fail);
  run("no extension while persisting marker; clock fault stops active",[&]{
    World w;w.unlock(1);w.store.driver=&w.driver;w.store.commitDelay=200;
    auto r=w.send(w.on(1,"a"));CHECK(r.accepted);w.advance(100);w.verifyOff(1);CHECK(w.s->snapshot().operations[0].actualMs<=300);
    World x;x.unlock(1);CHECK(x.send(x.on(1,"a")).accepted);x.clock.healthy=false;x.s->tick();x.verifyOff(1);CHECK(x.s->view(0).latched);
  },pass,fail);
  run("POSIX durable store, restart and CRC / torn-write refusal",[&]{
    char path[]="/tmp/fish-03-test-XXXXXX";CHECK(::mkdtemp(path)!=nullptr);
    const auto dir=std::filesystem::path(path);try{
      auto p=testProfile();
      {FileStore file(dir);CHECK(file.provision(initialSnapshot(p)));CHECK(!file.provision(initialSnapshot(p)));Snapshot copy;CHECK(file.load(copy));CHECK(copy.profileKey==profileKey(p));FileStore locked(dir);CHECK(!locked.load(copy));copy.lastBootId="persisted";CHECK(file.commit(copy));}
      {FileStore file(dir);Snapshot copy;CHECK(file.load(copy)&&copy.lastBootId=="persisted");}
      {std::ofstream torn(dir/"snapshot.next");torn<<"torn";}
      {FileStore file(dir);Snapshot copy;CHECK(!file.load(copy));}
      std::filesystem::remove(dir/"snapshot.next");
      {std::fstream f(dir/"snapshot.bin",std::ios::binary|std::ios::in|std::ios::out);f.seekp(7);f.put('x');}
      {FileStore file(dir);Snapshot copy;CHECK(!file.load(copy));}
    }catch(...){std::filesystem::remove_all(dir);throw;}
    std::filesystem::remove_all(dir);
  },pass,fail);
  std::cout<<"TOTAL "<<pass<<" passed, "<<fail<<" failed\n";return fail?1:0;
}
