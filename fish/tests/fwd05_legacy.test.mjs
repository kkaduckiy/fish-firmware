import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { test } from "node:test";

import { createObservationBindings } from "/work/packages/mqtt/dist/observation-bindings.js";
import { receiveObservation } from "/work/packages/mqtt/dist/observation.js";
import { projectLegacy } from "/work/packages/mqtt/dist/discovery.js";

const sha256 = (bytes) => createHash("sha256").update(bytes).digest("hex");
const manifest = readFileSync("/g1-manifest.json");
const fixtureBytes = readFileSync("/g1-cases.json");
assert.equal(sha256(manifest), "7d0629b9f21ead4f307f4f16822c2e861c1720d28540c861013e2014bd697d96");
assert.equal(sha256(fixtureBytes), JSON.parse(manifest).casesSha256);
const cases = new Map(JSON.parse(fixtureBytes).map((value) => [value.case, value]));
function fixture(id) {
  const value = cases.get(id);
  assert.equal(value.source, "synthetic");
  assert.equal(sha256(value.payload), value.sha256);
  return value;
}

const when = 1_800_000_001_000;
const broker = "B1";
const flags = { qos: 1, retain: false, dup: false };
function bind(kind, extra = {}) {
  return {
    brokerKey: broker,
    facilityId: "facility-a",
    controllerId: "legacy-a",
    revision: 3,
    adapter: "tasmota/1",
    topic: `tele/Fixture-A/${kind}`,
    deviceTopic: "Fixture-A",
    kind,
    activeFromMs: when - 1000,
    activeToMs: null,
    channelRoles: { 1: "actuator", 2: "oled" },
    expectedIntervalSeconds: 60,
    weightUnit: "kg",
    heapUnit: "KiB",
    ...extra,
  };
}
const registry = createObservationBindings(broker, [
  bind("STATE"),
  bind("SENSOR"),
  bind("INFO2"),
  bind("LWT"),
]);
function read(topic, message, delivery = flags, receivedAt = when, bindings = registry) {
  const binding = bindings.lookup(topic, receivedAt);
  return receiveObservation(broker, topic, binding, Buffer.from(message), delivery, receivedAt);
}

test("TC27 actual legacy decoder retains registered STATE, SENSOR, INFO and LWT semantics", () => {
  const state = fixture("L01");
  const sensor = fixture("L02");
  const observed = read(state.topic, state.payload).snapshot;
  assert.equal(observed.values.POWER2Role, "oled");
  assert.deepEqual(read(sensor.topic, sensor.payload).snapshot.metrics.map(({ value, unit }) => [value, unit]), [[125, "g"]]);
  assert.deepEqual(read("tele/Fixture-A/INFO2", '{"Info2":{"WebServerMode":"Admin"}}').snapshot.values, { WebServerMode: "Admin" });
  const retained = read("tele/Fixture-A/LWT", "Offline", { ...flags, retain: true });
  assert.equal(retained.delivery.retain, true);
  assert.ok(retained.snapshot);
  assert.equal(projectLegacy("STATE", Buffer.from(state.payload), "kg").power2, true);
});

test("TC27/28 actual legacy processor does not import Native v1 or unknown schema or map the event as a periodic report", () => {
  const original = read("tele/Fixture-A/STATE", fixture("L01").payload);
  for (const id of ["N01", "N09"]) {
    const native = fixture(id);
    assert.equal(read(native.topic, native.payload).reason, "OUT_OF_SCOPE");
    assert.equal(read("tele/Fixture-A/STATE", native.payload).reason, "UNSUPPORTED_BODY");
  }
  assert.throws(() => createObservationBindings(broker, [bind("FISH_DISCOVERY")]), /Unsupported/);
  const after = read("tele/Fixture-A/STATE", fixture("L01").payload);
  assert.equal(after.expectedIntervalSeconds, original.expectedIntervalSeconds);
  assert.equal(after.controllerId, original.controllerId);
  assert.deepEqual(after.snapshot, original.snapshot);
});

test("TC29 actual legacy binding preserves established identity on reconnect and fails closed for rename, expired and foreign ownership", () => {
  const fixtureState = fixture("L01");
  const original = read(fixtureState.topic, fixtureState.payload);
  const reconnect = read(fixtureState.topic, fixtureState.payload, flags, when + 500);
  assert.equal(original.controllerId, "legacy-a");
  assert.equal(reconnect.controllerId, original.controllerId);
  assert.equal(reconnect.facilityId, original.facilityId);
  assert.equal(reconnect.revision, original.revision);
  for (const topic of ["tele/Renamed/STATE", "tele/fixture-a/STATE"]) {
    assert.equal(read(topic, fixtureState.payload).reason, "OUT_OF_SCOPE");
  }
  const old = createObservationBindings(broker, [bind("STATE", { activeToMs: when + 100 })]);
  assert.equal(read(fixtureState.topic, fixtureState.payload, flags, when + 100, old).reason, "OUT_OF_SCOPE");
  assert.throws(() => createObservationBindings(broker, [
    bind("STATE"),
    bind("SENSOR", { facilityId: "facility-b", controllerId: "legacy-b" }),
  ]), /Conflicting/);
});
