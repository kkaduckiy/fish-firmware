#include "store.hpp"
#include <algorithm>
#include <cerrno>
#include <fcntl.h>
#include <fstream>
#include <stdexcept>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits>

namespace fish::host {
namespace {
constexpr std::size_t sizeLimit=2U*1024U*1024U;
constexpr uint32_t magic=0x33485346; // FSH3
uint32_t checksum(const std::vector<uint8_t>& b,std::size_t n){
  uint32_t c=0xffffffffu;
  for(std::size_t i=0;i<n;++i){c^=b[i];for(int j=0;j<8;++j)c=(c>>1)^((c&1u)?0xedb88320u:0u);}
  return ~c;
}
struct Writer {
  std::vector<uint8_t> v;
  void u64(uint64_t n){for(int i=0;i<8;++i)v.push_back(static_cast<uint8_t>(n>>(i*8)));}
  void u32(uint32_t n){for(int i=0;i<4;++i)v.push_back(static_cast<uint8_t>(n>>(i*8)));}
  void boolean(bool b){v.push_back(b?1:0);}
  void time(int64_t t){if(t<0)throw std::runtime_error("invalid time");u64(static_cast<uint64_t>(t));}
  void str(const std::string& s){if(s.size()>4096)throw std::runtime_error("oversize");u32(static_cast<uint32_t>(s.size()));v.insert(v.end(),s.begin(),s.end());}
};
struct Reader {
  const std::vector<uint8_t>& v;std::size_t pos{},end{};
  uint64_t num(int count){
    if(pos>end||static_cast<std::size_t>(count)>end-pos)throw std::runtime_error("truncated");
    uint64_t n=0;for(int i=0;i<count;++i)n|=static_cast<uint64_t>(v[pos++])<<(i*8);return n;
  }
  uint64_t u64(){return num(8);}
  uint32_t u32(){return static_cast<uint32_t>(num(4));}
  bool boolean(){auto n=num(1);if(n>1)throw std::runtime_error("bool");return n!=0;}
  int64_t time(){auto n=u64();if(n>static_cast<uint64_t>(std::numeric_limits<int64_t>::max()))throw std::runtime_error("time");return static_cast<int64_t>(n);}
  std::string str(){auto n=u32();if(n>4096||n>end-pos)throw std::runtime_error("string");std::string s(v.begin()+static_cast<std::ptrdiff_t>(pos),v.begin()+static_cast<std::ptrdiff_t>(pos+n));pos+=n;return s;}
};
std::vector<uint8_t> encode(const Snapshot& s){
  if(s.operations.size()>commandCapacity||s.receipts.size()>commandCapacity||s.events.size()>journalCapacity)throw std::runtime_error("capacity");
  Writer w;w.u32(magic);w.u32(1);w.str(s.profileKey);w.str(s.lastBootId);w.u64(s.nextSeq);w.u64(s.totalMs);w.u32(s.totalStarts);
  for(auto& c:s.channel){w.u64(c.budgetMs);w.u32(c.starts);w.u32(c.lockGeneration);w.boolean(c.latched);}
  w.u32(static_cast<uint32_t>(s.operations.size()));
  for(auto&o:s.operations){
    for(auto*p:{&o.id,&o.occurrenceId,&o.commandId,&o.correlationId,&o.actor,&o.feederId,&o.source,&o.bootId})w.str(*p);
    w.u32(static_cast<uint32_t>(o.mode));w.u32(static_cast<uint32_t>(o.outcome));
    for(auto n:{o.channel,o.epoch,o.requestedMs,o.acceptedMs,o.started,o.deadline,o.actualMs})w.u32(n);
    w.time(o.stopAtUtc);w.boolean(o.actualKnown);
  }
  w.u32(static_cast<uint32_t>(s.receipts.size()));
  for(auto&r:s.receipts){
    w.str(r.commandId);w.str(r.canonical);w.str(r.reason);w.str(r.operationId);w.boolean(r.accepted);w.u32(r.acceptedMs);w.u32(r.deadline);w.u32(r.lockGeneration);
  }
  w.u32(static_cast<uint32_t>(s.events.size()));
  for(auto&e:s.events){
    w.u64(e.seq);for(auto*p:{&e.deviceId,&e.bootId,&e.commandId,&e.operationId,&e.occurrenceId,&e.correlationId,&e.actor,&e.feederId,&e.kind,&e.reason,&e.mode,&e.source})w.str(*p);
    for(auto n:{e.channel,e.epoch,e.profileRevision,e.configRevision,e.mono,e.requestedMs,e.acceptedMs,e.deadline,e.actualMs})w.u32(n);
    w.time(e.utcMs);w.time(e.stopAtUtc);w.boolean(e.utcTrusted);w.boolean(e.previousOn);w.boolean(e.logicalOn);w.boolean(e.actualKnown);
  }
  w.u32(checksum(w.v,w.v.size()));if(w.v.size()>sizeLimit)throw std::runtime_error("capacity");return w.v;
}
Snapshot decode(const std::vector<uint8_t>& b){
  if(b.size()<12||b.size()>sizeLimit)throw std::runtime_error("size");
  Reader crc{b,b.size()-4,b.size()};if(crc.u32()!=checksum(b,b.size()-4))throw std::runtime_error("checksum");
  Reader r{b,0,b.size()-4};if(r.u32()!=magic||r.u32()!=1)throw std::runtime_error("schema");
  Snapshot s;s.profileKey=r.str();s.lastBootId=r.str();s.nextSeq=r.u64();s.totalMs=r.u64();s.totalStarts=r.u32();
  for(auto& c:s.channel){c.budgetMs=r.u64();c.starts=r.u32();c.lockGeneration=r.u32();c.latched=r.boolean();}
  auto n=r.u32();if(n>commandCapacity)throw std::runtime_error("operations");
  for(uint32_t i=0;i<n;++i){
    Operation o;for(auto*p:{&o.id,&o.occurrenceId,&o.commandId,&o.correlationId,&o.actor,&o.feederId,&o.source,&o.bootId})*p=r.str();
    auto mode=r.u32(),outcome=r.u32();if(mode>static_cast<uint32_t>(Mode::UntilOff)||outcome>static_cast<uint32_t>(Outcome::Unknown))throw std::runtime_error("enum");
    o.mode=static_cast<Mode>(mode);o.outcome=static_cast<Outcome>(outcome);
    for(auto*p:{&o.channel,&o.epoch,&o.requestedMs,&o.acceptedMs,&o.started,&o.deadline,&o.actualMs})*p=r.u32();
    o.stopAtUtc=r.time();o.actualKnown=r.boolean();s.operations.push_back(std::move(o));
  }
  n=r.u32();if(n>commandCapacity)throw std::runtime_error("receipts");
  for(uint32_t i=0;i<n;++i){
    Receipt a;a.commandId=r.str();a.canonical=r.str();a.reason=r.str();a.operationId=r.str();a.accepted=r.boolean();a.acceptedMs=r.u32();a.deadline=r.u32();a.lockGeneration=r.u32();s.receipts.push_back(std::move(a));
  }
  n=r.u32();if(n>journalCapacity)throw std::runtime_error("events");
  for(uint32_t i=0;i<n;++i){
    Event e;e.seq=r.u64();for(auto*p:{&e.deviceId,&e.bootId,&e.commandId,&e.operationId,&e.occurrenceId,&e.correlationId,&e.actor,&e.feederId,&e.kind,&e.reason,&e.mode,&e.source})*p=r.str();
    for(auto*p:{&e.channel,&e.epoch,&e.profileRevision,&e.configRevision,&e.mono,&e.requestedMs,&e.acceptedMs,&e.deadline,&e.actualMs})*p=r.u32();
    e.utcMs=r.time();e.stopAtUtc=r.time();e.utcTrusted=r.boolean();e.previousOn=r.boolean();e.logicalOn=r.boolean();e.actualKnown=r.boolean();s.events.push_back(std::move(e));
  }
  if(r.pos!=r.end)throw std::runtime_error("trailing bytes");
  return s;
}
bool absent(const std::filesystem::path& p){struct stat st{};return ::lstat(p.c_str(),&st)<0&&errno==ENOENT;}
bool allWrite(int fd,const std::vector<uint8_t>& b){
  std::size_t pos=0;while(pos<b.size()){auto n=::write(fd,b.data()+pos,b.size()-pos);if(n<0&&errno==EINTR)continue;if(n<=0)return false;pos+=static_cast<std::size_t>(n);}return true;
}
}
FileStore::FileStore(std::filesystem::path dir):dir_(std::move(dir)),data_(dir_/"snapshot.bin"),next_(dir_/"snapshot.next"){
  struct stat st{};
  if(::lstat(dir_.c_str(),&st)<0||!S_ISDIR(st.st_mode)||st.st_uid!=::geteuid()||(st.st_mode&0077))return;
  auto lockPath=dir_/"fixture.lock";
  lock_=::open(lockPath.c_str(),O_RDWR|O_CREAT|O_CLOEXEC|O_NOFOLLOW,0600);
  valid_=lock_>=0&&::flock(lock_,LOCK_EX|LOCK_NB)==0;
}
FileStore::~FileStore(){if(lock_>=0)::close(lock_);}
bool FileStore::provision(const Snapshot& s){
  if(!valid_||!absent(data_)||!absent(next_))return false;
  provisioned_=write(s);return provisioned_;
}
bool FileStore::load(Snapshot& s){
  if(!valid_||!absent(next_))return false;
  int fd=::open(data_.c_str(),O_RDONLY|O_CLOEXEC|O_NOFOLLOW);if(fd<0)return false;
  struct stat st{};if(::fstat(fd,&st)<0||!S_ISREG(st.st_mode)||st.st_uid!=::geteuid()||(st.st_mode&0077)||st.st_size<0||static_cast<uint64_t>(st.st_size)>sizeLimit){::close(fd);return false;}
  std::vector<uint8_t> bytes(static_cast<std::size_t>(st.st_size));std::size_t pos=0;
  while(pos<bytes.size()){auto n=::read(fd,bytes.data()+pos,bytes.size()-pos);if(n<0&&errno==EINTR)continue;if(n<=0){::close(fd);return false;}pos+=static_cast<std::size_t>(n);}
  ::close(fd);
  try{s=decode(bytes);provisioned_=true;return true;}catch(...){return false;}
}
bool FileStore::commit(const Snapshot& s){return valid_&&provisioned_&&write(s);}
bool FileStore::write(const Snapshot& s){
  try{
    auto bytes=encode(s);
    int fd=::open(next_.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC|O_NOFOLLOW,0600);if(fd<0)return false;
    bool ok=allWrite(fd,bytes)&&::fsync(fd)==0; if(::close(fd)<0)ok=false;
    // Leave torn .next in place: uncertain state blocks rather than restoring old.
    if(!ok||::rename(next_.c_str(),data_.c_str())<0)return false;
    int d=::open(dir_.c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);if(d<0)return false;
    ok=::fsync(d)==0;::close(d);return ok;
  }catch(...){return false;}
}
}
