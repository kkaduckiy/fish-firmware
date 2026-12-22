#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

// Portable host-tested core. No GPIO, sockets, real actuator or board target.
namespace fish {
constexpr std::size_t channels = 4;
constexpr std::size_t journalCapacity = 256;
constexpr std::size_t commandCapacity = 128;
constexpr uint32_t maxInterval = 0x7fffffffu;
struct Time {
  uint32_t mono{};
  int64_t utcMs{};
  bool utcTrusted{};
  bool monotonicHealthy{true};
};
struct Clock {
  virtual ~Clock() = default;
  virtual Time now() const = 0;
};
enum class Kind { On, Off, Stop, Resume, Scheduled };
enum class Mode { None, ForDuration, UntilTime, UntilOff };
enum class Outcome { Starting, Running, Completed, Interrupted, Unknown };
struct Command {
  Kind kind{};
  Mode mode{};
  std::string deviceId, bootId, commandId, correlationId, operationId,
      occurrenceId, feederId, expectedOperationId, source;
  uint32_t channel{}, bindingEpoch{}, profileRevision{}, configRevision{},
      lockGeneration{};
  int64_t issuedAt{}, expiresAt{}, stopAtUtc{}, scheduledAt{}, latestStartAt{};
  uint32_t durationMs{};
  std::string canonical; // immutable wire identity; no credentials
};
struct Authority {
  // These are a trusted adapter context, NEVER fields supplied by the command.
  bool authenticated{}, freshHandshake{}, forceOn{}, forceOff{}, stop{}, resume{}, untilOff{}, trustedLocalPlan{};
  std::string actor;
};
struct Limits {
  std::string feederId;
  uint32_t epoch{}, hardMs{}, minOffMs{}, maxStarts{}, resourceMask{};
  uint64_t maxTotalMs{};
  bool durationProfile{}, interlockRequired{};
};
struct Profile {
  std::string deviceId;
  uint32_t revision{}, configRevision{}, maxConcurrent{1}, ttlMs{};
  uint64_t maxTotalMs{};
  uint32_t maxStarts{};
  bool virtualApproved{}; // never a hardware approval
  std::array<Limits, channels> limits;
};
struct Event {
  uint64_t seq{};
  std::string deviceId, bootId, commandId, operationId, occurrenceId, correlationId, actor, feederId, kind, reason, mode, source;
  uint32_t channel{}, epoch{}, profileRevision{}, configRevision{}, mono{}, requestedMs{}, acceptedMs{}, deadline{}, actualMs{};
  int64_t utcMs{}, stopAtUtc{};
  bool utcTrusted{}, previousOn{}, logicalOn{}, actualKnown{};
};
struct Operation {
  std::string id, occurrenceId, commandId, correlationId, actor, feederId, source, bootId;
  Mode mode{};
  Outcome outcome{};
  uint32_t channel{}, epoch{}, requestedMs{}, acceptedMs{}, started{}, deadline{}, actualMs{};
  int64_t stopAtUtc{};
  bool actualKnown{};
};
struct ChannelRecord {
  uint64_t budgetMs{};
  uint32_t starts{}, lockGeneration{};
  bool latched{true};
};
struct Receipt {
  std::string commandId, canonical, reason, operationId;
  bool accepted{};
  uint32_t acceptedMs{}, deadline{}, lockGeneration{};
};
struct Snapshot {
  std::string profileKey, lastBootId;
  uint64_t nextSeq{1}, totalMs{};
  uint32_t totalStarts{};
  std::array<ChannelRecord, channels> channel;
  std::vector<Operation> operations;
  std::vector<Receipt> receipts;
  std::vector<Event> events;
};
struct Store {
  virtual ~Store() = default;
  // no auto-provisioning on missing/corrupt state
  virtual bool load(Snapshot&) = 0;
  virtual bool commit(const Snapshot&) = 0;
};
struct Actuator {
  virtual ~Actuator() = default;
  virtual bool virtualOnly() const = 0;
  // One-shot simulated cutoff; real target requires independent physical protection.
  virtual bool arm(std::size_t ch, uint32_t maxMs) = 0;
  virtual bool on(std::size_t ch) = 0;
  virtual void off(std::size_t ch) noexcept = 0;
  virtual bool logicalOn(std::size_t ch) const = 0;
  virtual bool timerTripped(std::size_t ch) const = 0;
  virtual std::optional<uint32_t> logicalElapsed(std::size_t ch) const = 0;
};
struct Reply {
  bool accepted{}, duplicate{}, committed{};
  std::string reason, operationId;
  uint32_t acceptedMs{}, deadline{}, lockGeneration{};
  std::string commandId, correlationId, bootId, relayMode;
  uint32_t channel{};
  int64_t stopAtUtc{};
  std::optional<bool> currentLogicalOn;
};
struct View {
  bool logicalOn{}, latched{}, storageFault{};
  uint32_t lockGeneration{}, remainingMs{};
  uint64_t reservedMs{};
  std::string phase, feedback{"NO_FEEDBACK"}, physicalState{"UNKNOWN"};
};
std::string profileKey(const Profile&);
bool validProfile(const Profile&);
Snapshot initialSnapshot(const Profile&);
std::string modeName(Mode);
std::string outcomeName(Outcome);
bool parseCommand(const std::string&, Command&, std::string& reason);
class Supervisor {
 public:
  Supervisor(Profile, Clock&, Store&, Actuator&, std::string bootId);
  ~Supervisor();
  Supervisor(const Supervisor&)=delete;
  Supervisor& operator=(const Supervisor&)=delete;
  bool boot();
  // raw ingress parser: invalid/retained messages never energize outputs.
  Reply ingest(const std::string&, const Authority&, bool retained=false);
  void tick();
  void network(bool online);
  void maintenance(bool enabled);
  void interlock(std::size_t ch, bool known, bool allowed);
  void localStop(uint32_t channel, const std::string& reason="EMERGENCY_STOP");
  View view(std::size_t) const;
  const Snapshot& snapshot() const { return state_; }
  bool storageFault() const { return storageFault_; }
  const std::string& bootId() const { return bootId_; }
 private:
  Profile profile_;
  Clock& clock_;
  Store& store_;
  Actuator& actuator_;
  std::string bootId_;
  Snapshot state_;
  bool booted_{}, storageFault_{}, online_{}, maintenance_{};
  bool valid_{};
  std::array<bool,channels> inputKnown_{}, inputAllowed_{}, localFault_{};
  std::array<uint32_t,channels> lastOff_{};
  std::array<std::optional<std::size_t>,channels> active_{};
  std::array<bool,channels> precheck_{};
  Reply dispatch(const Command&, const Authority&);
  void forceAllOff() noexcept;
  void failedStorage() noexcept;
  bool save();
  bool room(std::size_t extra) const;
  bool event(const std::string& kind, const std::string& reason, uint32_t channel,
             const Command* c=nullptr, const Authority* a=nullptr,
             const Operation* op=nullptr, bool previous=false, bool next=false);
  Reply reject(const Command&, const Authority&, const std::string&);
  Reply record(const Command&, const Authority&, bool accepted, const std::string& reason,
               uint32_t acceptedMs=0, uint32_t deadline=0, uint32_t generation=0);
  void finish(std::size_t, const std::string&, bool completed, bool latch,
              bool elapsedKnown=true, const Command* =nullptr, const Authority* =nullptr);
  bool preconditions(std::size_t) const;
  void stopGroup(uint32_t channel, const std::string&, const Command* =nullptr,const Authority* =nullptr);
};
} // namespace fish
