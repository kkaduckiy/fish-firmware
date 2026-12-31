"""Executable G1 A lifecycle fixture with fake clocks and no network binding."""
from dataclasses import dataclass
import re
from typing import Callable

MAX_SEQUENCE = (1 << 32) - 1
COALESCE_SECONDS = 2
CHANGE_SPACING = 10
RETRY_SECONDS = 2
PROOF_SECONDS = 30


def valid_id(value):
    return isinstance(value, str) and value != "0" * 32 and re.fullmatch(r"[a-f0-9]{32}", value)


@dataclass(frozen=True)
class Metadata:
    profile: str
    groups: tuple[tuple[str, int | None], ...]
    config_revision: int | None


@dataclass(frozen=True)
class Report:
    device_id: str
    generation: int
    boot: str
    session: str
    sequence: int
    cause: str
    metadata: Metadata
    utc: int | None
    qos: int = 0
    retained: bool = False


class Publisher:
    """One pending effective snapshot, with a nonblocking offer supplied by the test."""

    def __init__(self, boot, generation=1, device_id="1" * 32):
        if not valid_id(boot) or not valid_id(device_id) or boot == device_id:
            raise ValueError("invalid or reused id")
        if type(generation) is not int or not 1 <= generation <= MAX_SEQUENCE:
            raise ValueError("invalid generation")
        self.boot = boot
        self.generation = generation
        self.device_id = device_id
        self._session = None
        self._last_session = None
        self._snapshot = None
        self._sent = None
        self._last_change = float("-inf")
        self._due = None
        self._retry = False
        self._next_sequence = 1

    @property
    def pending(self):
        return self._due is not None

    def ready(self, session, now, metadata, *, tls_ready=True, storage_ready=True):
        if not tls_ready or not storage_ready or not valid_id(session):
            self.disconnect()
            return False
        if session in (self.boot, self.device_id, self._last_session):
            return False
        self.disconnect()
        self._session = self._last_session = session
        self._snapshot = metadata
        self._due = now
        return True

    def changed(self, now, metadata):
        if not self._session or metadata == self._snapshot:
            return False
        self._snapshot = metadata
        if self._sent is None:
            # READY carries the newest effective snapshot and must precede CHANGE.
            return True
        if metadata == self._sent:
            self._due = None
        elif self._next_sequence <= MAX_SEQUENCE:
            if not self.pending or self._retry:
                self._due = max(now + COALESCE_SECONDS, self._last_change + CHANGE_SPACING)
        self._retry = False
        return True

    def disconnect(self):
        self._session = None
        self._snapshot = self._sent = None
        self._due = None
        self._last_change = float("-inf")
        self._retry = False
        self._next_sequence = 1

    def step(self, now, offer: Callable[[Report], bool], *, utc=None):
        if not self.pending or now < self._due:
            return "IDLE"
        cause = "READY" if self._sent is None else "CHANGE"
        if self._next_sequence > MAX_SEQUENCE:
            self._due = None
            return "EXHAUSTED"
        report = Report(self.device_id, self.generation, self.boot, self._session,
                        self._next_sequence, cause, self._snapshot, utc)
        if offer(report):
            self._sent = self._snapshot
            self._next_sequence += 1
            if cause == "CHANGE":
                self._last_change = now
            self._due = None
            self._retry = False
            return "OFFERED"
        if self._retry:
            self._due = None
            self._retry = False
            return "DROPPED"
        self._due = now + RETRY_SECONDS
        self._retry = True
        return "RETRY"


@dataclass(frozen=True)
class Binding:
    broker: str = "B1"
    route: str = "tele/Fixture-N/FISH_DISCOVERY"
    scope: str = "F1"
    principal: str = "pub-N"
    revision: int = 1
    exclusive: bool = True
    revoked: bool = False
    hold: bool = False
    verified_profile: str | None = None


@dataclass(frozen=True)
class Delivery:
    broker: str = "B1"
    route: str = "tele/Fixture-N/FISH_DISCOVERY"
    scope: str = "F1"
    revision: int = 1
    live: bool = True
    retained: bool = False
    duplicate: bool = False
    queued: bool = False


@dataclass(frozen=True)
class BrokerProof:
    """Fixture evidence, injected out of band by the test. Never parsed from a report."""

    broker: str
    route: str
    principal: str
    revision: int
    epoch: int
    observed_at: int
    report: Report


@dataclass(frozen=True)
class Verdict:
    outcome: str
    online_until: int | None = None
    auto: bool = False


class Receiver:
    """Independent review model for one configured slot, with a bounded session cursor."""

    def __init__(self, binding=Binding()):
        self.binding = binding
        self.current = None
        self.epoch = 0
        self.closed = None
        self.gaps = 0

    def observe(self, report, delivery, now, proof=None):
        b = self.binding
        if b.revoked or b.hold or (
            delivery.broker, delivery.route, delivery.scope, delivery.revision
        ) != (b.broker, b.route, b.scope, b.revision):
            return Verdict("DENY")
        if not b.exclusive:
            return Verdict("QUARANTINE")
        if (not delivery.live or delivery.retained or delivery.queued or report.retained
                or (report.utc is not None and not -5 <= now - report.utc <= 30)):
            return Verdict("STALE")
        if delivery.duplicate or (self.closed is not None and report.session == self.closed):
            return Verdict("REPLAY")
        if not all(valid_id(value) for value in (report.device_id, report.boot, report.session)):
            return Verdict("REJECT")
        if len({report.device_id, report.boot, report.session}) != 3:
            return Verdict("REJECT")
        if (type(report.sequence) is not int or not 1 <= report.sequence <= MAX_SEQUENCE
                or type(report.generation) is not int or not 1 <= report.generation <= MAX_SEQUENCE
                or report.cause not in ("READY", "CHANGE")
                or (report.cause == "READY" and report.sequence != 1)):
            return Verdict("REJECT")
        proved = proof is not None and (
            proof.broker, proof.route, proof.principal, proof.revision, proof.report
        ) == (b.broker, b.route, b.principal, b.revision, report) and (
            type(proof.epoch) is int and proof.epoch > 0
            and 0 <= now - proof.observed_at < PROOF_SECONDS
        )
        previous = self.current
        if previous is not None:
            if (report.device_id, report.generation) != (previous.device_id, previous.generation):
                return Verdict("CONFLICT")
            if report.session == previous.session:
                if report.boot != previous.boot:
                    return Verdict("CONFLICT")
                if report.sequence <= previous.sequence:
                    return Verdict("REPLAY")
                if proved and self.epoch and proof.epoch != self.epoch:
                    return Verdict("CONFLICT")
                self.gaps += report.sequence - previous.sequence - 1
            else:
                if not proved:
                    return Verdict("SESSION_UNPROVEN")
                if proof.epoch <= self.epoch:
                    return Verdict("REPLAY")
                if report.cause != "READY":
                    return Verdict("SESSION_UNPROVEN")
                self.closed = previous.session
        elif report.cause != "READY":
            return Verdict("SESSION_UNPROVEN")
        self.current = report
        if proved:
            self.epoch = proof.epoch
        if (proved and report.utc is not None and b.verified_profile is not None
                and report.metadata.profile == b.verified_profile):
            return Verdict("SESSION_VERIFIED", proof.observed_at + PROOF_SECONDS)
        return Verdict("REVIEW")
