#include "supervisor.hpp"
#include <algorithm>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <set>

namespace fish {
namespace {
bool ident(const std::string& s){
  return !s.empty()&&s.size()<=64&&std::all_of(s.begin(),s.end(),[](char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.';});
}
uint32_t elapsed(uint32_t now,uint32_t start){return now-start;}
Reply denial(std::string reason){Reply r;r.reason=std::move(reason);return r;}
bool live(Outcome s){return s==Outcome::Starting||s==Outcome::Running;}
bool enough(uint64_t used,uint64_t limit,uint64_t amount){return used<=limit&&amount<=limit-used;}
bool trustedUtc(const Time& t){return t.utcTrusted&&t.utcMs>=0&&t.utcMs<=4102444799999LL;}
}
std::string modeName(Mode m){
  switch(m){case Mode::None:return "NONE";case Mode::ForDuration:return "FOR_DURATION";case Mode::UntilTime:return "UNTIL_TIME";case Mode::UntilOff:return "UNTIL_OFF";}return "INVALID";
}
std::string outcomeName(Outcome o){
  switch(o){case Outcome::Starting:return "STARTING";case Outcome::Running:return "RUNNING";case Outcome::Completed:return "COMPLETED";case Outcome::Interrupted:return "INTERRUPTED";case Outcome::Unknown:return "UNKNOWN";}return "UNKNOWN";
}
std::string profileKey(const Profile& p){
  std::ostringstream s;s<<"virtual-stage03/"<<p.deviceId<<'/'<<p.revision<<'/'<<p.configRevision<<'/'<<p.maxConcurrent<<'/'<<p.ttlMs<<'/'<<p.maxTotalMs<<'/'<<p.maxStarts<<'/'<<p.virtualApproved;
  for(const auto& l:p.limits)s<<'/'<<l.feederId<<','<<l.epoch<<','<<l.hardMs<<','<<l.minOffMs<<','<<l.maxStarts<<','<<l.resourceMask<<','<<l.maxTotalMs<<','<<l.durationProfile<<','<<l.interlockRequired;
  return s.str();
}
bool validProfile(const Profile& p){
  if(!p.virtualApproved||!ident(p.deviceId)||!p.revision||!p.configRevision||!p.maxConcurrent||p.maxConcurrent>channels||!p.ttlMs||p.ttlMs>maxInterval||!p.maxStarts||!p.maxTotalMs)return false;
  std::set<std::string> feeders;
  for(const auto& l:p.limits){
    if(!ident(l.feederId)||!feeders.insert(l.feederId).second||!l.epoch||!l.hardMs||l.hardMs>maxInterval||!l.minOffMs||l.minOffMs>maxInterval||!l.maxStarts||!l.maxTotalMs)return false;
  }
  return true;
}
Snapshot initialSnapshot(const Profile& p){
  if(!validProfile(p))throw std::invalid_argument("unapproved virtual profile");
  Snapshot s;s.profileKey=profileKey(p);return s;
}
Supervisor::Supervisor(Profile p,Clock& c,Store& s,Actuator& a,std::string bootId):profile_(std::move(p)),clock_(c),store_(s),actuator_(a),bootId_(std::move(bootId)){}
Supervisor::~Supervisor(){forceAllOff();}
void Supervisor::forceAllOff() noexcept {if(actuator_.virtualOnly())for(std::size_t i=0;i<channels;++i)actuator_.off(i);}
void Supervisor::failedStorage() noexcept {
  forceAllOff();storageFault_=true;
  for(std::size_t i=0;i<channels;++i){
    state_.channel[i].latched=true;
    if(active_[i]){auto& o=state_.operations[*active_[i]];o.outcome=Outcome::Unknown;o.actualKnown=false;active_[i].reset();}
    precheck_[i]=false;
  }
}
bool Supervisor::save(){
  if(storageFault_)return false;
  try{if(store_.commit(state_))return true;}catch(...){}
  failedStorage();return false;
}
bool Supervisor::room(std::size_t extra) const{
  const auto running=std::count_if(active_.begin(),active_.end(),[](const auto& a){return a.has_value();});
  return state_.events.size()+extra+2*static_cast<std::size_t>(running)<=journalCapacity&&state_.nextSeq<std::numeric_limits<uint64_t>::max()-journalCapacity;
}
bool Supervisor::event(const std::string& kind,const std::string& reason,uint32_t ch,const Command* c,const Authority* a,const Operation* op,bool previous,bool next){
  if(state_.events.size()>=journalCapacity||state_.nextSeq==std::numeric_limits<uint64_t>::max())return false;
  const auto t=clock_.now();Event e;
  e.seq=state_.nextSeq++;e.deviceId=profile_.deviceId;e.bootId=bootId_;e.channel=ch;e.kind=kind;e.reason=reason;
  e.mono=t.mono;e.utcTrusted=trustedUtc(t);e.utcMs=e.utcTrusted?t.utcMs:0;e.previousOn=previous;e.logicalOn=next;
  e.profileRevision=profile_.revision;e.configRevision=profile_.configRevision;
  if(ch&&ch<=channels){e.epoch=profile_.limits[ch-1].epoch;e.feederId=profile_.limits[ch-1].feederId;}
  if(op){e.operationId=op->id;e.occurrenceId=op->occurrenceId;e.commandId=op->commandId;e.correlationId=op->correlationId;e.actor=op->actor;e.source=op->source;e.mode=modeName(op->mode);e.requestedMs=op->requestedMs;e.acceptedMs=op->acceptedMs;e.deadline=op->deadline;e.stopAtUtc=op->stopAtUtc;e.actualMs=op->actualMs;e.actualKnown=op->actualKnown;}
  if(c){e.commandId=c->commandId;e.correlationId=c->correlationId;if(!c->operationId.empty())e.operationId=c->operationId;if(!c->occurrenceId.empty())e.occurrenceId=c->occurrenceId;if(!c->expectedOperationId.empty())e.operationId=c->expectedOperationId;e.source=c->source;if(!op){e.mode=modeName(c->mode);e.requestedMs=c->durationMs;e.stopAtUtc=c->stopAtUtc;}}
  if(a&&a->authenticated&&ident(a->actor))e.actor=a->actor;
  state_.events.push_back(std::move(e));return true;
}
bool Supervisor::boot(){
  forceAllOff();if(booted_)return false;booted_=true;
  valid_=actuator_.virtualOnly()&&validProfile(profile_)&&ident(bootId_);
  if(!valid_||!store_.load(state_)||state_.profileKey!=profileKey(profile_)||state_.lastBootId==bootId_||std::any_of(state_.events.begin(),state_.events.end(),[&](const auto& e){return e.bootId==bootId_;})||
     state_.operations.size()>commandCapacity||state_.receipts.size()>commandCapacity||state_.events.size()>journalCapacity||
     state_.nextSeq!=state_.events.size()+1||!enough(state_.totalMs,profile_.maxTotalMs,0)||state_.totalStarts>profile_.maxStarts){failedStorage();return false;}
  uint64_t sumMs=0,sumStarts=0;
  for(std::size_t i=0;i<channels;++i){
    auto& ch=state_.channel[i];const auto& l=profile_.limits[i];
    if(!enough(ch.budgetMs,l.maxTotalMs,0)||ch.starts>l.maxStarts||ch.lockGeneration==std::numeric_limits<uint32_t>::max()||
       sumMs>std::numeric_limits<uint64_t>::max()-ch.budgetMs){failedStorage();return false;}
    sumMs+=ch.budgetMs;sumStarts+=ch.starts;
  }
  if(sumMs!=state_.totalMs||sumStarts!=state_.totalStarts){failedStorage();return false;}
  // Validate durable high-water IDs, logical reservation and journal sequence.
  std::set<std::string> ops,occ,cmds;
  std::array<uint64_t,channels> reserved{};std::array<uint32_t,channels> starts{};
  for(const auto& o:state_.operations){
    if(o.channel<1||o.channel>channels||!ident(o.id)||!ops.insert(o.id).second||
       (!o.occurrenceId.empty()&&!occ.insert(o.occurrenceId).second)||!o.acceptedMs||o.acceptedMs>profile_.limits[o.channel-1].hardMs||
       o.epoch!=profile_.limits[o.channel-1].epoch||reserved[o.channel-1]>std::numeric_limits<uint64_t>::max()-o.acceptedMs){failedStorage();return false;}
    reserved[o.channel-1]+=o.acceptedMs;++starts[o.channel-1];
  }
  for(std::size_t i=0;i<channels;++i)if(reserved[i]!=state_.channel[i].budgetMs||starts[i]!=state_.channel[i].starts){failedStorage();return false;}
  for(const auto& r:state_.receipts)if(!ident(r.commandId)||!cmds.insert(r.commandId).second||r.canonical.empty()||r.canonical.size()>4096){failedStorage();return false;}
  for(std::size_t i=0;i<state_.events.size();++i)if(state_.events[i].seq!=i+1||state_.events[i].deviceId!=profile_.deviceId||state_.events[i].channel>channels){failedStorage();return false;}
  const auto t=clock_.now();
  // Every reboot pauses ALL channels, including a torn STOP write with no marker.
  // Resume must reference a new generation and this boot, not a stale request.
  for(std::size_t i=0;i<channels;++i){auto& ch=state_.channel[i];ch.latched=true;++ch.lockGeneration;lastOff_[i]=t.mono;}
  const bool restarted=!state_.lastBootId.empty();state_.lastBootId=bootId_;
  if(!event("BOOT_SAFE",restarted?"REBOOT_GAP_POSSIBLE":"INITIAL_BOOT",0)){failedStorage();return false;}
  for(auto& o:state_.operations)if(live(o.outcome)){
    o.outcome=Outcome::Unknown;o.actualKnown=false;
    if(!event("RECOVERY","INTERRUPTED_UNKNOWN",o.channel,nullptr,nullptr,&o)){failedStorage();return false;}
  }
  return save();
}
bool Supervisor::preconditions(std::size_t i) const{
  const auto& l=profile_.limits[i];
  if(!booted_||!valid_||storageFault_||maintenance_||localFault_[i])return false;
  for(std::size_t j=0;j<channels;++j)if((j==i||(l.resourceMask&profile_.limits[j].resourceMask))&&profile_.limits[j].interlockRequired&&(!inputKnown_[j]||!inputAllowed_[j]))return false;
  return true;
}
Reply Supervisor::record(const Command& c,const Authority& a,bool accepted,const std::string& reason,uint32_t runtime,uint32_t deadline,uint32_t generation){
  Reply r;r.accepted=accepted;r.reason=reason;r.operationId=c.operationId.empty()?c.expectedOperationId:c.operationId;
  r.acceptedMs=runtime;r.deadline=deadline;r.lockGeneration=generation;
  if(storageFault_)return denial("STORAGE_ERROR");
  if(state_.receipts.size()>=commandCapacity||!room(1)){failedStorage();return denial("JOURNAL_FULL");}
  if(!event(accepted?"ACCEPTED":"REJECTED",reason,c.channel,&c,&a)){failedStorage();return denial("JOURNAL_FULL");}
  state_.receipts.push_back({c.commandId,c.canonical,reason,r.operationId,accepted,runtime,deadline,generation});
  r.committed=save();if(!r.committed)return denial("STORAGE_ERROR");return r;
}
Reply Supervisor::reject(const Command& c,const Authority& a,const std::string& why){
  if(!booted_||!valid_||storageFault_)return denial(storageFault_?"STORAGE_ERROR":why);
  // Untrusted requests must not poison dedup IDs for a later authenticated command.
  if(!a.authenticated){
    if(room(1)&&event("REJECTED",why,c.channel,&c,&a))save();
    else failedStorage();
    return denial(why);
  }
  return record(c,a,false,why);
}
Reply Supervisor::ingest(const std::string& wire,const Authority& a,bool retained){
  Command c;std::string reason;
  if(retained||!parseCommand(wire,c,reason)){
    if(booted_&&valid_&&!storageFault_){
      if(room(1)&&event("REJECTED",retained?"RETAINED_COMMAND":reason,0))save();else failedStorage();
    }
    return denial(retained?"RETAINED_COMMAND":reason);
  }
  auto reply=dispatch(c,a);
  reply.commandId=c.commandId;reply.correlationId=c.correlationId;reply.bootId=bootId_;reply.channel=c.channel;
  reply.relayMode=modeName(c.mode);reply.stopAtUtc=c.stopAtUtc;
  if(c.channel)reply.currentLogicalOn=view(c.channel-1).logicalOn;
  return reply;
}
Reply Supervisor::dispatch(const Command& c,const Authority& a){
  // STOP is independent of normal start checks and journal availability. Trusted
  // local STOP is additionally available without any wire message.
  if(!booted_||!valid_)return denial("UNCOMMISSIONED");
  if(!a.authenticated)return reject(c,a,"UNAUTHORIZED");
  if(c.deviceId!=profile_.deviceId||c.bootId!=bootId_||c.profileRevision!=profile_.revision||c.configRevision!=profile_.configRevision||
     (c.channel?c.bindingEpoch!=profile_.limits[c.channel-1].epoch:c.bindingEpoch!=0)){
    // Stale identities cannot consume the current boot's receipt namespace.
    if(!storageFault_&&room(1)&&event("REJECTED","TOPOLOGY_MISMATCH",c.channel,&c,&a))save();
    return denial("TOPOLOGY_MISMATCH");
  }
  if((c.kind==Kind::On&&!a.forceOn)||(c.kind==Kind::Off&&!a.forceOff)||(c.kind==Kind::Stop&&!a.stop)||
     (c.kind==Kind::Resume&&!a.resume)||(c.kind==Kind::Scheduled&&!a.trustedLocalPlan)){
    if(!storageFault_&&room(1)&&event("REJECTED","UNAUTHORIZED",c.channel,&c,&a))save();
    return denial("UNAUTHORIZED");
  }
  if(!storageFault_){
    auto old=std::find_if(state_.receipts.begin(),state_.receipts.end(),[&](const auto& r){return r.commandId==c.commandId;});
    if(old!=state_.receipts.end()){
      if(old->canonical!=c.canonical){
        if(room(1)&&event("REJECTED","REVISION_CONFLICT",c.channel,&c,&a))save();
        return denial("REVISION_CONFLICT");
      }
      Reply prior;prior.accepted=old->accepted;prior.duplicate=true;prior.committed=true;prior.reason=old->reason;
      prior.operationId=old->operationId;prior.acceptedMs=old->acceptedMs;prior.deadline=old->deadline;prior.lockGeneration=old->lockGeneration;
      return prior;
    }
  }
  if(c.kind==Kind::Stop){
    stopGroup(c.channel,"EMERGENCY_STOP",&c,&a);
    if(storageFault_)return denial("STORAGE_ERROR_OUTPUT_COMMANDED_OFF");
    return record(c,a,true,"OUTPUT_COMMANDED_OFF",0,0,c.channel?state_.channel[c.channel-1].lockGeneration:0);
  }
  const auto i=static_cast<std::size_t>(c.channel-1);auto& ch=state_.channel[i];const auto& l=profile_.limits[i];
  if(c.kind==Kind::Off){
    if(active_[i]){
      if(state_.operations[*active_[i]].id!=c.expectedOperationId)return reject(c,a,"OPERATION_MISMATCH");
      finish(i,"MANUAL_OFF",false,false,true,&c,&a);
    }else{
      // No matching live operation; normal OFF is not an implicit resume.
      // During storage fault physical state is unknown; command virtual OFF again.
      actuator_.off(i);
      if(storageFault_)return denial("STORAGE_ERROR_OUTPUT_COMMANDED_OFF");
      return reject(c,a,"OPERATION_MISMATCH");
    }
    if(storageFault_)return denial("STORAGE_ERROR_OUTPUT_COMMANDED_OFF");
    return record(c,a,true,"OUTPUT_COMMANDED_OFF");
  }
  tick();
  if(storageFault_)return denial("STORAGE_ERROR");
  const auto t=clock_.now();
  if(c.kind==Kind::Resume){
    if(!online_||!a.freshHandshake||!trustedUtc(t)||!t.monotonicHealthy||!preconditions(i)||active_[i]||
       !ch.latched||c.lockGeneration!=ch.lockGeneration)return reject(c,a,"RESUME_REJECTED");
    if(state_.receipts.size()>=commandCapacity||!room(2))return reject(c,a,"JOURNAL_FULL");
    ch.latched=false;lastOff_[i]=t.mono;return record(c,a,true,"RESUMED",0,0,ch.lockGeneration);
  }
  if(c.kind==Kind::On&&(!online_||!a.freshHandshake))return reject(c,a,"OFFLINE");
  if(!trustedUtc(t)||!t.monotonicHealthy)return reject(c,a,"TIME_INVALID");
  if(!preconditions(i)||ch.latched)return reject(c,a,"BLOCKED");
  if(!l.durationProfile||c.feederId!=l.feederId)return reject(c,a,"UNSUPPORTED");
  if(active_[i])return reject(c,a,"BUSY");
  if(std::any_of(state_.operations.begin(),state_.operations.end(),[&](const auto& o){return o.id==c.operationId||o.commandId==c.commandId||(!c.occurrenceId.empty()&&o.occurrenceId==c.occurrenceId);}))return reject(c,a,"ALREADY_RESERVED");
  if(c.kind==Kind::On&&(c.issuedAt>t.utcMs||c.expiresAt<=t.utcMs||c.expiresAt<=c.issuedAt||c.expiresAt-c.issuedAt>profile_.ttlMs))return reject(c,a,"EXPIRED");
  if(c.kind==Kind::Scheduled&&(c.latestStartAt<c.scheduledAt||t.utcMs<c.scheduledAt||t.utcMs>c.latestStartAt))return reject(c,a,"OUTSIDE_WINDOW");
  uint64_t requested=c.durationMs;
  if(c.mode==Mode::UntilOff){if(!a.untilOff)return reject(c,a,"UNTIL_OFF_FORBIDDEN");requested=l.hardMs;}
  if(c.mode==Mode::UntilTime){if(c.stopAtUtc<=t.utcMs)return reject(c,a,"TIME_INVALID");requested=static_cast<uint64_t>(c.stopAtUtc-t.utcMs);}
  if(!requested||requested>l.hardMs||requested>maxInterval)return reject(c,a,"SAFETY_LIMIT");
  if(elapsed(t.mono,lastOff_[i])<l.minOffMs)return reject(c,a,"MIN_OFF");
  std::size_t running=0;
  for(std::size_t j=0;j<channels;++j)if(active_[j]){
    ++running;if(l.resourceMask&profile_.limits[j].resourceMask)return reject(c,a,"RESOURCE_BUSY");
  }
  if(running>=profile_.maxConcurrent)return reject(c,a,"CONCURRENCY_LIMIT");
  if(!enough(ch.budgetMs,l.maxTotalMs,requested)||!enough(state_.totalMs,profile_.maxTotalMs,requested)||ch.starts>=l.maxStarts||state_.totalStarts>=profile_.maxStarts)return reject(c,a,"BUDGET_LIMIT");
  if(state_.receipts.size()>=commandCapacity||state_.operations.size()>=commandCapacity||!room(6))return reject(c,a,"JOURNAL_FULL");
  precheck_[i]=true;
  const auto duration=static_cast<uint32_t>(requested);
  Operation op;op.id=c.operationId;op.occurrenceId=c.occurrenceId;op.commandId=c.commandId;op.correlationId=c.correlationId;
  op.actor=ident(a.actor)?a.actor:"";op.feederId=c.feederId;op.source=c.source;op.bootId=bootId_;op.mode=c.mode;op.outcome=Outcome::Starting;
  op.channel=c.channel;op.epoch=c.bindingEpoch;op.requestedMs=c.durationMs;op.acceptedMs=duration;op.started=t.mono;op.deadline=t.mono+duration;op.stopAtUtc=c.stopAtUtc;
  state_.operations.push_back(op);const auto pos=state_.operations.size()-1;auto& stored=state_.operations[pos];
  ch.budgetMs+=duration;++ch.starts;state_.totalMs+=duration;++state_.totalStarts;
  if(!event("ATTEMPT","PRECHECK_OK",c.channel,&c,&a,&stored)||!event("MARKER","STARTING",c.channel,&c,&a,&stored)||!save()){
    failedStorage();return denial("STORAGE_ERROR");
  }
  // Durable marker exists before arming. Time spent committing cannot extend ON.
  auto now=clock_.now();const auto spent=elapsed(now.mono,t.mono);
  uint32_t remaining=spent<duration?duration-spent:0;
  if(c.mode==Mode::UntilTime&&trustedUtc(now)){
    if(now.utcMs>=c.stopAtUtc)remaining=0;else remaining=static_cast<uint32_t>(std::min<uint64_t>(remaining,static_cast<uint64_t>(c.stopAtUtc-now.utcMs)));
  }
  active_[i]=pos;
  if(!now.monotonicHealthy||!trustedUtc(now)||!remaining||
     (c.kind==Kind::On&&(now.utcMs<c.issuedAt||now.utcMs>=c.expiresAt))||
     (c.kind==Kind::Scheduled&&(now.utcMs<c.scheduledAt||now.utcMs>c.latestStartAt))||
     !actuator_.arm(i,remaining)){
    finish(i,"ARM_FAILED_OR_EXPIRED",false,true,false);precheck_[i]=false;return reject(c,a,"ARM_FAILED_OR_EXPIRED");
  }
  const auto armedDeadline=now.mono+remaining;
  now=clock_.now();const auto armedElapsed=elapsed(now.mono,t.mono);
  if(!now.monotonicHealthy||!trustedUtc(now)||armedElapsed>=duration||
     (c.mode==Mode::UntilTime&&now.utcMs>=c.stopAtUtc)||
     (c.kind==Kind::On&&now.utcMs>=c.expiresAt)||
     (c.kind==Kind::Scheduled&&now.utcMs>c.latestStartAt)||
     !actuator_.on(i)){
    finish(i,"ACTUATOR_REJECTED",false,true,false);precheck_[i]=false;return reject(c,a,"ACTUATOR_REJECTED");
  }
  stored.started=now.mono;stored.deadline=armedDeadline;stored.outcome=Outcome::Running;precheck_[i]=false;
  if(!event("LOGICAL_ON","STARTED",c.channel,&c,&a,&stored,false,true)) {failedStorage();return denial("JOURNAL_FULL");}
  auto result=record(c,a,true,"STARTED",duration,stored.deadline);
  // Even if recording took a long time, the fixture's independent timer has run.
  tick();return result;
}
void Supervisor::finish(std::size_t i,const std::string& reason,bool completed,bool latch,bool elapsedKnown,const Command* c,const Authority* a){
  // Never wait on clock, journal or networking before requesting OFF.
  actuator_.off(i);
  if(storageFault_)return;
  const auto t=clock_.now();lastOff_[i]=t.mono;
  auto& ch=state_.channel[i];
  if(latch){
    if(ch.lockGeneration==std::numeric_limits<uint32_t>::max()){failedStorage();return;}++ch.lockGeneration;ch.latched=true;
  }
  if(active_[i]){
    auto& o=state_.operations[*active_[i]];
    const bool wasRunning=o.outcome==Outcome::Running;
    auto measured=actuator_.logicalElapsed(i);
    o.actualKnown=wasRunning&&elapsedKnown&&measured.has_value();
    o.actualMs=o.actualKnown?*measured:0;
    o.outcome=completed&&o.actualKnown?Outcome::Completed:o.actualKnown?Outcome::Interrupted:Outcome::Unknown;
    active_[i].reset();
    if(!event("LOGICAL_OFF",reason,static_cast<uint32_t>(i+1),c,a,&o,wasRunning,false)){failedStorage();return;}
  }else if(latch&&!event("LOCK",reason,static_cast<uint32_t>(i+1),c,a)){failedStorage();return;}
  save();
}
void Supervisor::stopGroup(uint32_t channel,const std::string& reason,const Command* c,const Authority* a){
  if(!actuator_.virtualOnly()||channel>channels)return;
  // All affected outputs de-energized before any persistence call.
  for(std::size_t i=0;i<channels;++i)if(!channel||channel==i+1)actuator_.off(i);
  for(std::size_t i=0;i<channels;++i)if(!channel||channel==i+1)finish(i,reason,false,true,true,c,a);
}
void Supervisor::localStop(uint32_t ch,const std::string& reason){
  if(!booted_||!valid_){forceAllOff();return;}
  stopGroup(ch,reason);
}
void Supervisor::tick(){
  if(!booted_||!valid_||storageFault_)return;
  const auto t=clock_.now();
  if(!t.monotonicHealthy){
    if(std::any_of(state_.channel.begin(),state_.channel.end(),[](const auto& ch){return !ch.latched;}))stopGroup(0,"MONOTONIC_FAULT");
    return;
  }
  for(std::size_t i=0;i<channels;++i)if(active_[i]){
    auto& o=state_.operations[*active_[i]];
    if(!preconditions(i)){finish(i,"INTERLOCK_OR_MAINTENANCE",false,true);continue;}
    // Signed half-range comparison using unsigned modular arithmetic (no implementation-defined cast).
    const bool due=elapsed(t.mono,o.deadline)<0x80000000u;
    if(o.mode==Mode::UntilTime&&trustedUtc(t)&&t.utcMs>=o.stopAtUtc)finish(i,"STOP_AT_REACHED",true,false);
    else if(due)finish(i,o.mode==Mode::ForDuration?"TIMER_ELAPSED":"SAFETY_DEADLINE",true,false);
    else if(actuator_.timerTripped(i)||!actuator_.logicalOn(i))finish(i,"WATCHDOG_CUTOFF",false,true);
  }
}
void Supervisor::network(bool online){
  if(online_==online)return;
  online_=online;
  if(booted_&&valid_&&!storageFault_){
    if(room(1)&&event("CONNECTION",online?"ONLINE":"OFFLINE",0))save();else failedStorage();
  }
}
void Supervisor::maintenance(bool enabled){
  if(maintenance_==enabled)return;
  maintenance_=enabled;
  if(enabled&&booted_&&valid_)stopGroup(0,"MAINTENANCE");
}
void Supervisor::interlock(std::size_t i,bool known,bool allowed){
  if(i>=channels)return;
  inputKnown_[i]=known;inputAllowed_[i]=allowed;
  if(!booted_||!valid_||!profile_.limits[i].interlockRequired)return;
  if(!known||!allowed){
    localFault_[i]=true;
    // A common resource fault affects every member, not only the signaled channel.
    const auto mask=profile_.limits[i].resourceMask;
    for(std::size_t j=0;j<channels;++j)if(j==i||(mask&profile_.limits[j].resourceMask))actuator_.off(j);
    for(std::size_t j=0;j<channels;++j)if(j==i||(mask&profile_.limits[j].resourceMask))finish(j,"INTERLOCK",false,true);
  }else localFault_[i]=false;
}
View Supervisor::view(std::size_t i)const{
  if(i>=channels)throw std::out_of_range("channel");
  View v;const auto& ch=state_.channel[i];v.logicalOn=actuator_.virtualOnly()&&actuator_.logicalOn(i);v.latched=ch.latched;v.storageFault=storageFault_;v.lockGeneration=ch.lockGeneration;v.reservedMs=ch.budgetMs;
  v.phase=!booted_?"BOOT_SAFE":storageFault_||!valid_||ch.latched?"BLOCKED":maintenance_?"MAINTENANCE":precheck_[i]?"PRECHECK":active_[i]?"RUNNING":"IDLE";
  if(active_[i]&&v.logicalOn){const auto& o=state_.operations[*active_[i]];const auto t=clock_.now();if(elapsed(t.mono,o.deadline)>=0x80000000u)v.remainingMs=o.deadline-t.mono;}
  return v;
}
}
