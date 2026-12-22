#include "supervisor.hpp"
#include <algorithm>
#include <charconv>
#include <limits>
#include <set>
#include <sstream>

namespace fish {
namespace {
// Bounded strict JSON subset: flat object, ASCII identifiers, unsigned integers, UTC
// timestamps. Rejects duplicates, unknown keys, escapes, nested values, floats,
// null, booleans. This is a private host fixture format, not a production parser.
struct Value { std::string text; bool string{}; };
using Object = std::map<std::string,Value>;
struct Parser {
  const std::string& input; std::size_t pos{};
  void ws() { while(pos<input.size() && (input[pos]==' '||input[pos]=='\n'||input[pos]=='\r'||input[pos]=='\t')) ++pos; }
  bool take(char c){ ws(); if(pos<input.size()&&input[pos]==c){++pos;return true;}return false; }
  bool str(std::string& s){
    if(!take('"')) return false;
    while(pos<input.size()){
      char c=input[pos++];
      if(c=='"') return s.size()<=128;
      if(c<32 || c>126 || c=='\\'||s.size()>=128) return false;
      s+=c;
    }
    return false;
  }
  bool val(Value& v){
    ws(); if(pos==input.size())return false;
    if(input[pos]=='"'){v.string=true;return str(v.text);}
    auto start=pos;
    while(pos<input.size() && input[pos]>='0'&&input[pos]<='9') ++pos;
    if(start==pos||pos-start>10||(pos-start>1&&input[start]=='0'))return false;
    v.text=input.substr(start,pos-start);return true;
  }
  bool parse(Object& o){
    if(input.size()>4096||!take('{'))return false;
    if(take('}'))return false;
    do{
      std::string k;Value v;
      if(o.size()>=24||!str(k)||!take(':')||!val(v)||!o.emplace(k,v).second)return false;
    }while(take(','));
    if(!take('}'))return false;
    ws();return pos==input.size();
  }
};
bool id(const std::string& s){
  return !s.empty()&&s.size()<=64&&std::all_of(s.begin(),s.end(),[](char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.';});
}
bool text(const Object& o,const char* k,std::string& out){
  auto i=o.find(k);if(i==o.end()||!i->second.string||!id(i->second.text))return false;
  out=i->second.text;return true;
}
bool number(const Object& o,const char* k,uint32_t& v){
  auto i=o.find(k);if(i==o.end()||i->second.string)return false;
  const auto& s=i->second.text;auto r=std::from_chars(s.data(),s.data()+s.size(),v);
  return r.ec==std::errc{}&&r.ptr==s.data()+s.size();
}
bool leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
bool utc(const Object& o,const char* key,int64_t& ms){
  auto i=o.find(key);if(i==o.end()||!i->second.string)return false;
  const auto& s=i->second.text;
  if((s.size()!=20&&s.size()!=24)||s[4]!='-'||s[7]!='-'||s[10]!='T'||s[13]!=':'||s[16]!=':'||s.back()!='Z'||(s.size()==24&&s[19]!='.'))return false;
  auto digits=[&](std::size_t p,std::size_t n)->int{int v=0;for(std::size_t j=p;j<p+n;++j){if(s[j]<'0'||s[j]>'9')return -1;v=v*10+s[j]-'0';}return v;};
  int y=digits(0,4),m=digits(5,2),d=digits(8,2),h=digits(11,2),min=digits(14,2),sec=digits(17,2),frac=s.size()==24?digits(20,3):0;
  if(y<1970||y>2099||m<1||m>12||d<1||h<0||h>23||min<0||min>59||sec<0||sec>59||frac<0)return false;
  int md[]={31,28,31,30,31,30,31,31,30,31,30,31}; if(leap(y))md[1]=29;
  if(d>md[m-1])return false;
  int64_t days=0;for(int a=1970;a<y;++a)days+=leap(a)?366:365;
  for(int a=1;a<m;++a)days+=md[a-1];
  days+=d-1;ms=((((days*24+h)*60+min)*60+sec)*1000)+frac;return true;
}
}
bool parseCommand(const std::string& wire,Command& c,std::string& reason){
  reason="INVALID_SCHEMA";Object o;if(!Parser{wire}.parse(o))return false;
  Command x;uint32_t version{};std::string kind,mode;
  if(!number(o,"schemaVersion",version)||version!=1||!text(o,"kind",kind)||
      !text(o,"deviceId",x.deviceId)||!text(o,"bootId",x.bootId)||!text(o,"commandId",x.commandId)||
      !text(o,"correlationId",x.correlationId)||!number(o,"channel",x.channel)||
      !number(o,"bindingEpoch",x.bindingEpoch)||!number(o,"profileRevision",x.profileRevision)||
      !number(o,"configRevision",x.configRevision)||!text(o,"source",x.source))return false;
  std::set<std::string> keys={"schemaVersion","kind","deviceId","bootId","commandId","correlationId","channel","bindingEpoch","profileRevision","configRevision","source"};
  auto add=[&](std::initializer_list<std::string> ks){keys.insert(ks.begin(),ks.end());};
  if(kind=="RELAY_FORCE_ON"||kind=="SCHEDULED_DURATION"){
    x.kind=kind=="RELAY_FORCE_ON"?Kind::On:Kind::Scheduled;
    if(!text(o,"operationId",x.operationId)||!text(o,"feederId",x.feederId)||!text(o,"relayMode",mode))return false;
    add({"operationId","feederId","relayMode"});
    if(x.kind==Kind::On){
      if(x.source!="MANUAL"||!utc(o,"issuedAt",x.issuedAt)||!utc(o,"expiresAt",x.expiresAt)){reason="TIME_INVALID";return false;}
      add({"issuedAt","expiresAt"});
    }else{
      if(x.source!="SCHEDULE"||!text(o,"occurrenceId",x.occurrenceId)||!utc(o,"scheduledAt",x.scheduledAt)||!utc(o,"latestStartAt",x.latestStartAt)){reason="TIME_INVALID";return false;}
      add({"occurrenceId","scheduledAt","latestStartAt"});
    }
    if(mode=="FOR_DURATION"){
      x.mode=Mode::ForDuration;if(!number(o,"durationMs",x.durationMs)||!x.durationMs)return false;
      add({"durationMs"});
    }else if(mode=="UNTIL_TIME"&&x.kind==Kind::On){
      x.mode=Mode::UntilTime;if(!utc(o,"stopAtUtc",x.stopAtUtc)){reason="TIME_INVALID";return false;}add({"stopAtUtc"});
    }else if(mode=="UNTIL_OFF"&&x.kind==Kind::On)x.mode=Mode::UntilOff;
    else return false;
  }else if(kind=="RELAY_FORCE_OFF"){
    x.kind=Kind::Off;if(x.source!="MANUAL"||!text(o,"expectedOperationId",x.expectedOperationId))return false;
    add({"expectedOperationId"});
  }else if(kind=="STOP"){x.kind=Kind::Stop;if(x.source!="MANUAL")return false;}
  else if(kind=="RESUME"){
    x.kind=Kind::Resume;if(x.source!="MANUAL"||!number(o,"lockGeneration",x.lockGeneration))return false;add({"lockGeneration"});
  }else return false;
  if((x.kind==Kind::Stop?x.channel>channels:x.channel<1||x.channel>channels)||keys.size()!=o.size())return false;
  for(const auto& [k,v]:o)if(!keys.count(k))return false;
  std::ostringstream canon;
  for(const auto& [k,v]:o)canon<<k<<'='<<(v.string?'s':'n')<<v.text.size()<<':'<<v.text<<';';
  x.canonical=canon.str();c=std::move(x);reason.clear();return true;
}
}
