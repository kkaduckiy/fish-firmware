// Host composition of existing supervisor, STOP and HX711 policies.
#include "../host-reference/firmware/host/fixture.hpp"
#include "../../tasmota/tasmota_xdrv_driver/fish_stop_input.h"
#include "../../tasmota/tasmota_xsns_sensor/fish_hx_runtime.h"
#include <cassert>
#include <iostream>
#include <optional>
#include <tuple>

namespace {
using namespace fish;
using namespace fish::host;
constexpr uint32_t retryDelay = 2000;

struct ReportingFixture {
  std::optional<uint32_t> pending;
  uint32_t failureAt{};
  bool retry{};
  unsigned offered{}, replaced{}, peak{};

  void schedule(uint32_t revision) {
    if (pending) ++replaced;
    pending = revision;
    peak = 1;
  }
  void disconnect() { pending.reset(); retry = false; }
  void step(uint32_t now) {
    if (!pending || (retry && uint32_t(now - failureAt) < retryDelay)) return;
    ++offered;
    if (retry) {
      disconnect();
    } else {
      failureAt = now;
      retry = true;
    }
  }
};
static_assert(sizeof(ReportingFixture) <= 64, "host fixture queue state cap");

std::string prefix(const char* type, const char* command, const char* source) {
  return std::string("{\"schemaVersion\":1,\"kind\":\"") + type +
      "\",\"deviceId\":\"host-sim-03\",\"bootId\":\"fwd04-host\","
      "\"commandId\":\"" + command + "\",\"correlationId\":\"fwd04-" + command +
      "\",\"channel\":1,\"bindingEpoch\":1,\"profileRevision\":1,"
      "\"configRevision\":1,\"source\":\"" + source + "\"";
}

using Sample = std::tuple<bool, bool, bool, bool, bool, unsigned, int,
                          uint32_t, uint64_t, std::size_t>;
struct Trace {
  std::vector<Sample> states;
  ReportingFixture reports;
  uint32_t actual{};
};

Trace run(bool report, bool stop, bool localPlan, bool storageFault) {
  const auto profile = testProfile();
  FakeClock clock;
  clock.ticks = 0xffffff00u;
  FakeActuator actuator(clock);
  MemoryStore store(initialSnapshot(profile));
  Supervisor supervisor(profile, clock, store, actuator, "fwd04-host");
  assert(supervisor.boot());
  supervisor.network(true);

  FishStopInput input;
  input.sample(clock.now().mono, false);
  actuator.advance(100);
  input.sample(clock.now().mono, false);
  assert(!input.blocked());
  const auto auth = fullAuthority();
  assert(supervisor.ingest(prefix("RESUME", "unlock", "MANUAL") +
      ",\"lockGeneration\":" + std::to_string(supervisor.view(0).lockGeneration) +
      "}", auth).accepted);
  actuator.advance(100);
  supervisor.tick();

  auto command = prefix(localPlan ? "SCHEDULED_DURATION" : "RELAY_FORCE_ON",
                        "run", localPlan ? "SCHEDULE" : "MANUAL");
  command += ",\"operationId\":\"fwd04-run\",\"feederId\":\"fixture-feeder-1\","
             "\"relayMode\":\"FOR_DURATION\",\"durationMs\":500";
  if (localPlan) {
    supervisor.network(false);
    command += ",\"occurrenceId\":\"fwd04-occurrence\","
               "\"scheduledAt\":\"2026-12-20T00:00:00.200Z\","
               "\"latestStartAt\":\"2026-12-20T00:00:00.500Z\"";
  } else {
    command += ",\"issuedAt\":\"2026-12-20T00:00:00.200Z\","
               "\"expiresAt\":\"2026-12-20T00:00:05.200Z\"";
  }
  assert(supervisor.ingest(command + "}", auth).accepted);
  assert(supervisor.view(0).logicalOn);

  Trace trace;
  FishHxRuntime hx;
  hx.begin(clock.now().mono);
  unsigned polls = 0;
  for (uint32_t t = 0; t <= 2500; t += 10) {
    const auto now = clock.now().mono;
    if (t % 20 == 0) {
      hx.sample(now);
      hx.window();
      ++polls;
    }
    if (stop && t == 170) {
      store.commitFailure = storageFault;
      if (input.sample(now, true)) supervisor.localStop(1);
    }
    supervisor.tick();
    if (t == 80 || t == 260) {
      supervisor.network(false);
      trace.reports.disconnect();
    }
    if (t == 110 || t == 310) supervisor.network(true);

    // Every reporting offer fails immediately. The test models a bounded
    // slot under burst and never calls real transport, GPIO or persistence.
    if (report) {
      if (t == 0 || t == 110 || t == 310) trace.reports.schedule(t);
      if (t >= 310 && t < 800)
        for (unsigned n = 0; n < 20; ++n) trace.reports.schedule(t + n);
      trace.reports.step(now);
    }
    const auto view = supervisor.view(0);
    trace.states.emplace_back(view.logicalOn, view.latched, view.storageFault,
        hx.fresh(), hx.expired(now), polls, store.writes,
        supervisor.snapshot().totalStarts, supervisor.snapshot().totalMs,
        supervisor.snapshot().events.size());
    assert(view.physicalState == "UNKNOWN" && view.feedback == "NO_FEEDBACK");
    actuator.advance(10);
  }
  assert(!supervisor.view(0).logicalOn && polls == 126);
  assert(supervisor.snapshot().totalStarts == 1);
  assert(supervisor.snapshot().operations.size() == 1);
  trace.actual = supervisor.snapshot().operations.front().actualMs;
  return trace;
}

void compare(const char* name, bool stop, bool plan, bool fault) {
  const auto base = run(false, stop, plan, fault);
  const auto loaded = run(true, stop, plan, fault);
  assert(base.states == loaded.states && base.actual == loaded.actual);
  assert(std::get<2>(loaded.states.back()) == fault);
  assert(loaded.reports.peak == 1 && loaded.reports.replaced == 980);
  assert(loaded.reports.offered == 4 && !loaded.reports.pending);
  if (!fault) assert(loaded.actual == (stop ? 170u : 500u));
  std::cout << "PASS " << name << " samples=" << loaded.states.size()
            << " sensor_polls=" << std::get<5>(loaded.states.back())
            << " writes=" << std::get<6>(loaded.states.back())
            << " reporting_peak=" << loaded.reports.peak
            << " offers=" << loaded.reports.offered
            << " actual_ms=" << loaded.actual << '\n';
}
}  // namespace

int main() {
  compare("deadline_wrap_reconnect", false, false, false);
  compare("offline_local_plan", false, true, false);
  compare("stop_fixture", true, false, false);
  compare("stop_with_persistence_error", true, false, true);
}
