#include "fixture.hpp"
#include "store.hpp"
#include <iostream>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <string>
#include <stdexcept>
using namespace fish;
using namespace fish::host;
namespace {
std::string q(const std::string& value){
  std::ostringstream s;s<<'"';
  for(unsigned char c:value){if(c=='"'||c=='\\')s<<'\\'<<c;else if(c<32)s<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<static_cast<unsigned>(c)<<std::dec;else s<<c;}
  return s.str()+'"';
}
const char* b(bool v){return v?"true":"false";}
void status(const Supervisor& s){
  std::cout<<"{\"type\":\"status\",\"bootId\":"<<q(s.bootId())<<",\"physicalActuation\":false,\"storageFault\":"<<b(s.storageFault())<<",\"channels\":[";
  for(std::size_t i=0;i<channels;++i){
    if(i)std::cout<<',';
    const auto v=s.view(i);
    std::cout<<"{\"channel\":"<<i+1<<",\"phase\":"<<q(v.phase)<<",\"logicalState\":\""<<(v.logicalOn?"VIRTUAL_ON":"VIRTUAL_OFF")<<"\",\"physicalState\":\"UNKNOWN\",\"feedbackQuality\":\"NO_FEEDBACK\",\"latched\":"<<b(v.latched)<<",\"lockGeneration\":"<<v.lockGeneration<<",\"remainingMs\":"<<v.remainingMs<<",\"reservedMs\":"<<v.reservedMs<<'}';
  }
  std::cout<<"]}\n";
}
void events(const Supervisor& s){
  const bool gap=s.storageFault()||std::any_of(s.snapshot().events.begin(),s.snapshot().events.end(),[](const auto& e){return e.reason=="REBOOT_GAP_POSSIBLE";});
  std::cout<<"{\"type\":\"journal\",\"physicalActuation\":false,\"gapPossible\":"<<b(gap)<<",\"durable\":"<<b(!s.storageFault())<<",\"events\":[";
  bool first=true;
  if(!s.storageFault())for(const auto&e:s.snapshot().events){
    if(!first)std::cout<<',';
    first=false;
    std::cout<<"{\"eventId\":"<<q(e.deviceId+"-"+std::to_string(e.seq))<<",\"deviceId\":"<<q(e.deviceId)<<",\"bootId\":"<<q(e.bootId)<<",\"sequence\":"<<e.seq<<",\"channel\":"<<e.channel<<",\"bindingEpoch\":"<<e.epoch<<",\"profileRevision\":"<<e.profileRevision<<",\"configRevision\":"<<e.configRevision<<",\"feederId\":"<<q(e.feederId)<<",\"commandId\":"<<q(e.commandId)<<",\"operationId\":"<<q(e.operationId)<<",\"occurrenceId\":"<<q(e.occurrenceId)<<",\"correlationId\":"<<q(e.correlationId)<<",\"actorId\":"<<q(e.actor)<<",\"source\":"<<q(e.source)<<",\"kind\":"<<q(e.kind)<<",\"reasonCode\":"<<q(e.reason)<<",\"relayMode\":"<<q(e.mode)<<",\"logicalOn\":"<<b(e.logicalOn)<<",\"previousOn\":"<<b(e.previousOn)<<",\"physicalState\":\"UNKNOWN\",\"feedbackQuality\":\"NO_FEEDBACK\",\"mono\":"<<e.mono<<",\"utcMs\":";
    if(e.utcTrusted)std::cout<<e.utcMs;else std::cout<<"null";
    std::cout<<",\"requestedMs\":"<<e.requestedMs<<",\"requestedStopAtUtcMs\":"<<e.stopAtUtc<<",\"acceptedMaxOnMs\":"<<e.acceptedMs<<",\"deadline\":"<<e.deadline<<",\"actualLogicalMs\":";
    if(e.actualKnown)std::cout<<e.actualMs;else std::cout<<"null";
    std::cout<<'}';
  }
  std::cout<<"]}\n";
}
void ack(const Reply&r){
  std::cout<<"{\"type\":\"ack\",\"physicalActuation\":false,\"feedbackQuality\":\"NO_FEEDBACK\",\"accepted\":"<<b(r.accepted)<<",\"duplicate\":"<<b(r.duplicate)<<",\"committed\":"<<b(r.committed)<<",\"reasonCode\":"<<q(r.reason)<<",\"operationId\":"<<q(r.operationId)<<",\"acceptedMaxOnMs\":"<<r.acceptedMs<<",\"deadline\":"<<r.deadline<<",\"lockGeneration\":"<<r.lockGeneration<<",\"commandId\":"<<q(r.commandId)<<",\"correlationId\":"<<q(r.correlationId)<<",\"bootId\":"<<q(r.bootId)<<",\"channel\":"<<r.channel<<",\"relayMode\":"<<q(r.relayMode)<<",\"requestedStopAtUtcMs\":"<<r.stopAtUtc<<",\"currentLogicalOn\":";
  if(r.currentLogicalOn.has_value())std::cout<<b(*r.currentLogicalOn);else std::cout<<"null";
  std::cout<<"}\n";
}
}
int main(int argc,char** argv){
  std::cout<<std::unitbuf;
  if(argc<3||std::string(argv[1])!="--fixture-only"){
    std::cerr<<"Host fixture only. Usage: fish-supervisor-fixture --fixture-only <private-dir> --init | --run <new-boot-id>\n";return 2;
  }
  try{
    FileStore store(argv[2]);auto profile=testProfile();
    if(argc==4&&std::string(argv[3])=="--init"){
      if(!store.provision(initialSnapshot(profile))){std::cerr<<"Refused provisioning: existing/untrusted storage\n";return 1;}
      std::cout<<"{\"type\":\"provisioned\",\"physicalActuation\":false}\n";return 0;
    }
    if(argc!=5||std::string(argv[3])!="--run")return 2;
    FakeClock clock;FakeActuator driver(clock);Supervisor supervisor(profile,clock,store,driver,argv[4]);auto authority=fullAuthority();
    const bool ready=supervisor.boot();if(ready)supervisor.network(true);status(supervisor);
    std::string line;
    while(std::getline(std::cin,line)){
      if(line=="@quit")break;
      if(line=="@status"){status(supervisor);continue;}
      if(line=="@events"){events(supervisor);continue;}
      if(line=="@network offline"){supervisor.network(false);status(supervisor);continue;}
      if(line=="@network online"){supervisor.network(true);status(supervisor);continue;}
      if(line=="@viewer"){authority=fullAuthority();authority.forceOn=authority.forceOff=authority.stop=authority.resume=authority.untilOff=authority.trustedLocalPlan=false;continue;}
      if(line=="@operator"){authority=fullAuthority();continue;}
      if(line=="@utc-invalid"){clock.trusted=false;supervisor.tick();status(supervisor);continue;}
      if(line.rfind("@advance ",0)==0||line.rfind("@suspend ",0)==0){
        auto token=line.substr(9);std::size_t pos{};auto ms=std::stoull(token,&pos);
        if(pos!=token.size()||ms>maxInterval)throw std::runtime_error("invalid fixture ms");
        driver.advance(static_cast<uint32_t>(ms));if(line.rfind("@advance ",0)==0)supervisor.tick();status(supervisor);continue;
      }
      if(line=="@tick"){supervisor.tick();status(supervisor);continue;}
      if(line=="@local-stop"){supervisor.localStop(0);status(supervisor);continue;}
      ack(supervisor.ingest(line,authority));
    }
    return 0;
  }catch(const std::exception&){std::cerr<<"Fixture failed safely\n";return 1;}
}
