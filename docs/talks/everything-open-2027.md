# Everything Open 2027 — speaker brief

**Working title:** *Putting the EtherCAT cycle in the kernel*

**Thesis:** an industrial controller's determinism is a property of the whole
transport path, not of a latency benchmark. Moving the cyclic EtherCAT work
into one kernel task made the path measurable and gateable, and gave the
userspace controller a small, versioned boundary that survived an EtherLab
1.6 → 1.7 upgrade without a rewrite.

This is a speaker brief, not a product page. It records what the code does,
what was measured, and what the talk should not claim.

---

## 1. The problem the talk starts from

A userspace cyclic controller on PREEMPT_RT looks fine on `cyclictest` and can
still miss the fieldbus deadline. The cycle is a chain:

```text
timer wake -> userspace loop -> ioctl/syscall -> master FSM -> NIC -> wire
     -> wire -> NIC -> master FSM -> copy to process image -> userspace read
```

Every hop has its own scheduling and queueing. A latency number for one hop
does not describe the chain, and a missed EtherCAT frame is not a scheduling
statistic — it is a stale input or an output that did not land.

The second problem is failure. If the controller process dies, or a drive
loses power, what owns the last output value? In a userspace loop the answer
is usually "whatever was in the process image", which is not a safety
property.

The third problem is upgrade. The fieldbus master is a public driver with a
public application API and a very private internal layout. A minor upgrade can
change a struct offset under an application that reaches inside.

## 2. What the kernel transport is

A generic Linux kernel module (`elc_ethercat`) that sits between a userspace
controller and the EtherLab master:

```text
user space: topology, ESI/XML, PDO maps, CiA 402, recipes, policy
                         |
                versioned ioctl UAPI (/dev/elc_ethercat0)
                         |
kernel: validation, one cyclic task, copied process images,
        output authority/gating, DC, health, recovery
                         |
                  EtherLab master (ec_master)
                         |
                    EtherCAT wire
```

The kernel does **not** know the machine. It accepts a runtime description of
slaves, sync managers, PDOs, entries, setup SDOs, DC policy and validity
domains, validates it, configures EtherLab, and runs one exchange per cycle.
Device identity, XML parsing, revision-selected maps and application semantics
stay in user space.

The one thing user space gives up is the cycle itself: one kernel task performs
receive / process / DC / queue / send on one timeline. There is no userspace
wake and no syscall per frame in the cyclic path.

## 3. What it buys — the talk's four claims

### 3.1 One path, one timeline

The cyclic task owns the whole exchange, including the DC sync calls, so the
application time and the frame are produced by the same schedule. The module
publishes coherent cycle records (scheduled vs actual wake, lateness, missed
deadlines, WC, generation) so the path can be measured rather than inferred.

### 3.2 Outputs are a permission, not a value

Publishing a process image never arms it. Arming is generation-bound and
requires a healthy bus and a fresh publication. A domain can be disarmed
independently; a drive-domain fault does not have to disarm a healthy I/O
domain, while master/link loss gates every domain. Controller exit, expiry of
an optional lease, and deactivation select zero outputs and require a fresh
publication before re-arm.

This is the part a userspace loop cannot express cleanly: "the last value" is
not an authority.

### 3.3 Failure is a state, not an exception

Configured slaves that disappear and return are tracked; stale outputs stay
gated until user space re-arms. Per-slave validity follows its declared
validity domain, not a global working counter. Setup CoE after a power return
can be held in PREOP/SAFEOP (setup-hold) while the transport keeps cycling.

The result is that a recoverable field event does not require a controller
restart, and an unrecoverable one does not leave motion enabled.

### 3.4 The machine-specific part stays out

The same module supports a 13-slave core, a 15/16-slave grab, a 34-slave
development controller, different PDO maps and different DC policies. Adding a
machine is a configuration change, not a kernel change. That is also what
makes the EtherLab upgrade tractable: the machine knowledge is not in the
binary that has to be rebuilt.

## 4. Evidence to use (and how to phrase it)

Numbers from the development and field controllers. Use them as measurements,
not as a general performance claim.

| Claim | Evidence | Qualifier |
|---|---|---|
| Full topology at 2 kHz, disarmed and zero-arm | 13/15/13/16-slave cells, `errors=0`, all slaves OP, WC complete | one controller class; 2 kHz |
| 4 kHz is not universal | a 2G4C cell with I210/`ec_generic` degrades (4000 → 3648, skips); a different reference controller sustains 4000 | do not present 4 kHz as a property of the design |
| Start path is stable under the current fixes | 40 warm restarts across four cells: 40/40 reached OP, no PDO-assignment latch | E24 off, idle cells; not a production start |
| The destructive PDO sweep is removable | with `WRITE_IF_DIFFERENT` on every slave: 8/10/8/12 assignment writes → 0, cycles clean | EtherLab 1.7 only |
| SII caching works on rescans | 20/22/20/24 cache hits across the four cells | 1.7 only; cache key vendor+product+revision |
| The module builds against 1.6 and 1.7 | source and header-only builds, offset gate and build-contract tests pass on both | no hardware run on 1.7 for the production IOD stack |

Say "on this hardware" and "in this configuration" out loud. The credibility of
the talk is in the qualifiers.

## 5. The EtherLab 1.6 → 1.7 transition

This is the second half of the talk and the part the kernel module changes.

### 5.1 What 1.7 changes

- **Mailbox rework:** one receive state machine per slave shared by CoE, FoE,
  SoE, EoE and VoE; buffers allocated once; the read lock released on every
  abort/timeout path; mailbox error responses delivered to the protocol state
  machine instead of becoming timeouts.
- **PDO handling mode:** per-slave choice of whether the assignment/mapping is
  read at scan and written at configuration (`READ_WRITE`,
  `WRITE_IF_DIFFERENT`, `WRITE`, `FIXED`).
- **SII caching:** a master-lifetime cache keyed by vendor/product/revision/
  serial/alias, so rescans do not re-read every SII page.
- **DC:** the sync datagram is pre-filled with application time, and the
  frame-order limitation of the reference clock is documented.
- **Security and drivers:** fixes for malicious subdevices; newer NIC support.

### 5.2 What broke

The public `ecrt.h` was additive — no changed signatures. The private layout
was not: 1.7 inserts two `ec_pdo_mode_t` fields before
`ec_slave_config_t.slave`, moving it from offset 40 to 48 on x86-64. An
application that writes `requested_state` through measured offsets writes to
the wrong address.

That is the general lesson: **a public driver can keep its API and still move
its ABI.** The module's answer:

- when EtherLab sources are present, reach the private fields through the real
  struct definitions, so no runtime offset is used;
- keep a measured fallback for header-only builds, selected by an `ecrt.h`
  feature macro and still `offsetof`-asserted at build time;
- make the build fail rather than mis-write.

### 5.3 What the module adds for the transition

The new features are compile-gated on the 1.7 feature macros
(`EC_HAVE_PDO_MODE`, `EC_HAVE_SII_CACHING`). One UAPI covers both master
generations: the capability bits are present only on 1.7 builds, and a
non-default request on a 1.6 build fails with `EOPNOTSUPP` instead of being
silently ignored.

`WRITE_IF_DIFFERENT` is the important one for this codebase: it keeps the
scan readback but skips the destructive "zero the assignment, re-add every
PDO" sequence when the map already matches. That sequence is the failure path
that can leave a slave in PREOP after a lost mailbox exchange. The module
exposes it per slave, not as a global switch.

The mailbox rework matters for the SDO scheduler: aborted transfers surface
abort codes, and a failed transfer should no longer hold the per-slave mailbox
read lock until the next rescan.

### 5.4 What is still not proven

- The production IOD stack on 1.7 (setup SDOs, DC, cw2cw, a real E24-on start)
  has not run; the feature tests use the transport test tools with the
  application stopped.
- `stable-1.7` is a pre-release branch, not a tagged release.
- The 34-slave controller and the 4 kHz configuration were not part of the 1.7
  test.
- The scan-side suppression of `assign_mode` is not reachable in the normal
  request/configure/activate flow; only the configuration-write behavior is
  exercised.
- A slave that loses its map without a topology change can make the cached
  comparison skip a needed repair; that is why the mode is opt-in and why the
  fallback to `READ_WRITE` exists.

## 6. The upgrade pattern worth stealing

Not EtherCAT-specific:

1. **Put the machine knowledge outside the binary that upgrades.** A public,
   versioned boundary around the driver means an upgrade is a rebuild plus a
   capability negotiation, not a port.
2. **Gate features at build time, verify them at run time.** The module is
   built per driver generation; userspace asks the capability bits instead of
   assuming.
3. **Treat private layout as a build-time assertion.** Direct struct access
   where sources exist; measured offsets only as a fallback; a deliberate
   negative test that a wrong offset fails the build.
4. **Measure the path, not one hop.** Report wake lateness, frame rate, WC,
   DC deviation and missed deadlines from the same cycle record.
5. **Make failure a first-class state.** Publish/arm separation, per-domain
   authority, stale gating, and an explicit recovery path are design, not
   error handling.

## 7. Suggested slide flow (about 30 minutes)

1. **Hook (2 min):** a missed frame is a stale input, not a slow function.
2. **The before picture (3 min):** userspace loop, syscalls, scheduler; what
   `cyclictest` does not tell you.
3. **The boundary (4 min):** the diagram in §2; what moved and what did not.
4. **One timeline (4 min):** receive/process/DC/queue/send; the coherent cycle
   record; why the DC call belongs in the same task.
5. **Output authority (4 min):** publish ≠ arm; per-domain gates; controller
   death and lease expiry.
6. **Failure as state (3 min):** power loss, stale data, setup-hold, re-arm.
7. **Evidence (4 min):** the table in §4; say the qualifiers.
8. **EtherLab 1.7 (5 min):** mailbox rework, PDO mode, SII cache; the offset
   break; the measured 8–12 → 0 writes.
9. **The pattern (3 min):** §6.
10. **What we do not claim (2 min):** no functional safety, pre-release,
    hardware limits.
11. **Close (1 min):** the kernel is not the safety layer; it is the
    deterministic transport that lets the safety layer see the truth in time.

## 8. Demo / artefact ideas

- `elc_config cycle` disarmed and zero-arm on a live controller; show the
  cycle record (`errors=0`, WC, lateness).
- `ethercat master` frame rate at 2 kHz; then the same box at a rate it cannot
  sustain, to show the ceiling is hardware, not the design.
- `dmesg` before/after `WRITE_IF_DIFFERENT`: the "Setting PDO assignment"
  lines disappear while the slaves stay OP.
- Capability bits on a 1.6 build vs a 1.7 build; the same userspace binary.
- A short clip of the controller dying while outputs are armed: the transport
  gates them and requires a fresh publication.

Do not demo motion. Use E24-off, disarmed or zero-arm outputs, and say so.

## 9. Questions the audience will ask

**"Is this a safety function?"** No. It is a deterministic transport and an
output-authority gate. Functional safety still needs a certified path; the
transport can make that path's inputs timely and its failures visible.

**"Why not Xenomai / PREEMPT_RT userspace?"** Both can work. The point is the
whole path: a kernel task removes the userspace wake and syscall from the
cyclic chain and gives one place to gate outputs. The real-time Linux
comparison is a separate measurement.

**"Why EtherLab and not a userspace master?"** EtherLab is the master in this
fleet, and the module is deliberately a client of its public API. The boundary
would work with another master; the 1.7 story is specific to this one.

**"What happens on an upgrade?"** Rebuild against the new master, negotiate
capabilities, keep the old generation supported. The private-layout gate fails
the build if the driver moved something the module reaches into.

**"What is the failure mode you have not solved?"** A slave that loses its map
without a topology change, and the scan-snapshot assumption behind
`WRITE_IF_DIFFERENT`. That is why the mode is opt-in and documented.

## 10. Source material

- `docs/architecture.md` — ownership, lifecycle, locking, state model.
- `docs/uapi.md` — the normative ABI and the 0.20 additions.
- `docs/safety-and-failure-behaviour.md` — output authority and failure states.
- `docs/testing.md` — the test matrix and recorded evidence.
- `docs/building/etherlab-dkms-environment.md` — the 1.6/1.7 build matrix.
- `docs/distributed-clocks.md` — DC policy and the reference-clock order.
- The fleet knowledge base notes on the transport bring-up, the PDO-map
  revision trap, the rate ceiling on I210/`ec_generic`, and the mailbox/SDO
  scheduler.
