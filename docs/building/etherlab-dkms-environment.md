# EtherLab DKMS Environment

## Observed target

Recorded on 2026-07-24 on host `1G2C-122`.

| Item | Observed value |
|---|---|
| Kernel | `6.1.0-49-rt-amd64` |
| Kernel build | Debian `6.1.174-1` |
| Real-time mode | `PREEMPT_RT`; `/sys/kernel/realtime` is `1` |
| Architecture | `x86_64` |
| Compiler used for kernel | GCC 12 |
| EtherLab package | `ethercat-dkms` |
| EtherLab DKMS version | `1.6.9` |
| Debian EtherLab package version | `1.6.9.gb709e58-1+28.2` |
| EtherLab runtime version | `1.6.9 1.6.9.gb709e58-1+28.2` |
| EtherLab API header | `/usr/src/ethercat-dkms-1.6.9/include/ecrt.h` |
| Kernel build directory | `/lib/modules/6.1.0-49-rt-amd64/build` |
| Matching EtherLab symbol file | `/var/lib/dkms/ethercat-dkms/1.6.9/6.1.0-49-rt-amd64/x86_64/module/Module.symvers` |
| Installed master module | `/lib/modules/6.1.0-49-rt-amd64/updates/dkms/ec_master.ko` |
| Active EtherLab modules | `ec_master`, `ec_igc` |

The loaded `ec_master` reports vermagic:

```text
6.1.0-49-rt-amd64 SMP preempt_rt mod_unload modversions
```

The matching DKMS `Module.symvers` is retained by this package's
`POST_BUILD="save_module_symvers $dkms_tree"` hook. It is not in the EtherLab
source directory or the kernel's own `Module.symvers`.

## Setup-hold private layout gate

Setup-hold must write EtherLab's internal `requested_state` because public
`ecrt` does not export a request-AL API.

When EtherLab **sources** are available (normal DKMS source layout:
`ETHERLAB_SOURCE/master/slave_config.h` exists), `elc_etherlab_layout_check.c`
is linked into the module and reaches `ec_slave_config->slave` and
`slave->requested_state` through the real struct definitions. No offset is
used at runtime on that path, so a future EtherLab layout change cannot
silently mis-write. The same unit asserts the measured offsets, so the
header-only fallback cannot go stale unnoticed.

When only `ecrt.h` and `Module.symvers` are installed, the static inline
fallback in `kernel/elc_etherlab_layout.h` uses measured offsets selected by
the `EC_HAVE_PDO_MODE` feature macro (EtherLab 1.7+) with a build warning that
the gate is off.

| Check | Command | Failure mode |
|---|---|---|
| Compile-time `offsetof` | `make test-etherlab-layout` | Wrong offsets → build error (negative array size) |
| Gate still bites | same test, wrong-offset subcase | Deliberately broken constant must fail to compile |
| Semantic hold | `ELC_MOTION_INHIBITED=YES ./tools/elc_test_setup_hold.sh` | Slave not PREOP under hold / not OP after release |

Prefer building against full EtherLab sources so the gate is always on. After
any EtherLab upgrade: run `make test-etherlab-layout` before shipping; if it
fails, re-measure the fallback offsets and re-prove setup-hold on hardware.

## EtherLab 1.7 compatibility

Verified 2026-12-05 by building EtherLab 1.6.9 (`b709e58`) and `stable-1.7`
(`b51e2bb`) from source against Linux 6.12.117 headers and building this
module against each, both with EtherLab sources and with `ecrt.h` only.

| Subject | 1.6.9 | 1.7.x |
|---|---|---|
| Public `ecrt.h` | baseline | Additive only (`ecrt_master_sii_caching()`, `ecrt_slave_config_pdo_mode()`, `EC_HAVE_SII_CACHING`, `EC_HAVE_PDO_MODE`); no changed signatures |
| `ec_slave_config_t.slave` | 40 | 48 (two `ec_pdo_mode_t` fields inserted before it) |
| `ec_slave_t.requested_state` / `error_flag` | 128 / 136 | 128 / 136 |
| `no_llseek` | present | still present in EtherLab code; Linux 6.12 removed it from the kernel, handled by `ELC_FOP_LLSEEK` |

Mailbox changes in 1.7 (runtime review; no hardware evidence yet):

- one receive state machine per slave, shared by CoE, FoE, SoE, EoE and VoE,
  with mailbox buffers allocated once per slave and protocols able to run
  concurrently;
- the mailbox read lock is released on every abort and timeout path and is
  usable in realtime context;
- mailbox error responses (`MBXERR_*`) are delivered to the protocol state
  machine, so a CoE transfer reports an SDO abort code or `-EPROTO` instead of
  running into a timeout;
- mailboxes are cleared after a rescan, and a ratelimited warning is emitted
  if a response is overwritten before its request fetched it.

This module uses only CoE through the blocking `ecrt_master_sdo_download()` /
`ecrt_master_sdo_upload()` calls, so it does not rely on single-protocol
mailbox ownership. The practical effect is that aborted setup or upload
transfers surface their abort code, and a failed transfer should no longer
leave the per-slave mailbox read lock held until the next re-scan.

Distributed clocks: 1.7 pre-fills the sync datagram with the application time,
so DC slaves in front of the reference clock are no longer disturbed by a zero
system time, and the frame-order limitation is documented. Keep the reference
clock at or before the first DC-synchronised slave.

Adopted in API 0.20, compile-gated on the 1.7 feature macros so 1.6 builds
compile the calls out:

- `ecrt_slave_config_pdo_mode()` — per-slave policy via
  `ELC_IOC_CONFIG_SET_PDO_MODE` (`ELC_CAP_PDO_MODE`).
  `WRITE_IF_DIFFERENT` keeps the scan readback and skips the destructive
  assignment/mapping rewrite when nothing changed; `FIXED`/`WRITE` are exposed
  but remove that verification. The scan-side suppression only applies to a
  slave scanned after the configuration exists, so on a normal
  request/configure/activate start the write behaviour is what changes.
- `ecrt_master_sii_caching()` — the `sii_caching` module parameter
  (`ELC_CAP_SII_CACHING`), applied after `ecrt_master_activate()`. The cache
  and setting last for the master's lifetime and affect later rescans and
  application starts, not the initial idle scan. Nonzero on a 1.6 build fails
  module load instead of being ignored.

Neither substitution changes 1.6 behaviour: `EC_HAVE_PDO_MODE` and
`EC_HAVE_SII_CACHING` are absent from 1.6 `ecrt.h`, the capability bits are
not reported, and a requested non-default PDO mode returns `EOPNOTSUPP`.

## Confirmed external API

The installed EtherLab source and matching symbol file export the APIs needed
for the planned stages, including:

- `ecrt_request_master`, `ecrt_release_master`, and `ecrt_version_magic`;
- master/domain creation, activation, receive/process/queue/send, and state;
- scanned-slave lookup with `ecrt_master_get_slave`;
- slave configuration, declarative PDO setup, and PDO-entry registration;
- synchronous master SDO upload/download and configuration SDO helpers;
- asynchronous runtime SDO request functions;
- distributed-clock application time, synchronization, and monitoring.

The first probe deliberately uses only version checking plus master acquisition
and release. Later APIs remain unproven until exercised by their own stages.

`ecrt_request_master()` is documented as blocking and returns `NULL` on
failure. The target implementation reserves the master exclusively, enters its
operation phase, and returns `NULL` for conditions including invalid master,
busy master, missing device, and operation-phase failure. Because this public
API discards the internal errno, the first probe can report failure but cannot
distinguish those causes programmatically.

`ecrt_release_master()` is blocking, leaves the operation phase, frees the
application configuration, releases device-module references, and clears the
master reservation. It must not run in real-time context.

## Multi-kernel support

Policy and the central shim layer are documented in
[`kernel-support.md`](kernel-support.md). Summary:

- **Goal:** support kernels where EtherLab builds (compile floor **≥ 4.19**).
- **Shims:** `kernel/elc_kcompat.h` only — not scattered through the main file.
- **Primary acceptance evidence** remains Debian RT **6.1**; older RT hosts
  (for example 4.19 + source EtherLab) are first-class for build and grow
  hardware evidence as they are validated.

Manual / source EtherLab example (remember paths on the machine):

```sh
make \
  ETHERLAB_INCLUDE=/usr/src/ethercat-stable/include \
  ETHERLAB_SYMVERS=/usr/src/ethercat-stable/Module.symvers \
  save-build-env

make -j"$(nproc)"
sudo make install
```

`save-build-env` writes gitignored `local.mk` so later builds need no path
arguments. Template: `local.mk.example`. `ETHERLAB_INCLUDE` is the directory
that **contains** `ecrt.h` (usually `.../include`), not the tree root.

## Build contract

The top-level build resolves and validates:

```text
KERNEL_RELEASE
KERNEL_BUILD
ETHERLAB_INCLUDE
ETHERLAB_SYMVERS
```

For this target:

```sh
make
```

is equivalent to:

```sh
make \
  KERNEL_RELEASE=6.1.0-49-rt-amd64 \
  KERNEL_BUILD=/lib/modules/6.1.0-49-rt-amd64/build \
  ETHERLAB_INCLUDE=/usr/src/ethercat-dkms-1.6.9/include \
  ETHERLAB_SYMVERS=/var/lib/dkms/ethercat-dkms/1.6.9/6.1.0-49-rt-amd64/x86_64/module/Module.symvers
```

The build fails if `ecrt.h`, the selected kernel build tree, the symbol file, or
the `ecrt_request_master` symbol is absent. Explicit overrides are the intended
path for manually built EtherLab trees.

Automatic DKMS resolution also fails when more than one
`/usr/src/ethercat-dkms-*` source tree exists. Select `ETHERLAB_VERSION`, or
provide both `ETHERLAB_INCLUDE` and `ETHERLAB_SYMVERS`; the build never chooses
the first ambiguous installation silently.

Never select a `Module.symvers` belonging to another kernel release or EtherLab
build. Symbol CRCs are required because this kernel enables module versioning.

## Explicit manual-layout contract test

On 2026-07-24, the installed 1.6.9 `ecrt.h` and its exact matching DKMS
`Module.symvers` were copied into arbitrary temporary paths shaped like a
separate source/build tree:

```text
TEMP/source/include/ecrt.h
TEMP/build/Module.symvers
```

Both `make check-build-env` and `make modules` passed when those paths were
supplied explicitly as `ETHERLAB_INCLUDE` and `ETHERLAB_SYMVERS`. The rebuilt
module reported:

```text
license:  GPL
vermagic: 6.1.0-49-rt-amd64 SMP preempt_rt mod_unload modversions
```

A Linux kernel-header `Module.symvers` was rejected because it lacked
`ecrt_request_master`; a missing manual header path was also rejected.
Simulated multiple auto-detected DKMS source trees failed with a clear
ambiguity error, while explicit paths continued to pass.

This proves that the build contract does not require the DKMS directory layout
and fails closed for the tested missing/wrong inputs. It does **not** prove
compatibility with a separately compiled EtherLab source revision, because no
independent manual EtherLab build is present on this host. Such a build must
still supply its own header and matching `Module.symvers`, build successfully,
load under the target kernel, and pass the standalone lifecycle tests before
compatibility is claimed.

The repeatable no-hardware check is:

```sh
make test-build-contract
```

It stages the selected header/symbol pair under temporary arbitrary paths,
rebuilds the modules, checks GPL license and target vermagic, verifies the
default DKMS path, and requires rejection of a missing header, kernel-only
symbol file, and ambiguous automatic DKMS selection. `ETHERLAB_INCLUDE`,
`ETHERLAB_SYMVERS`, `KERNEL_RELEASE`, and `KERNEL_SYMVERS` may be overridden
to exercise another prepared build.

## Runtime baseline and probe result

At inspection time, `ec_master` and the EtherCAT-enabled `ec_igc` device module
were loaded. A host-level `ethercat master` reported:

```text
Master0
  Phase: Idle
  Active: no
  Slaves: 29
  Main link: UP
```

The restricted development sandbox initially hid `/dev/EtherCAT0`; that was
not a host EtherLab configuration fault. Host-level lifecycle checks must be
used when device-node access or kernel module operations are required.

On 2026-07-24, the probe passed ten consecutive iterations of:

```text
insmod elc_ethercat_probe.ko
  -> API magic matched: 0x106
  -> acquired master 0
  -> released master 0
rmmod elc_ethercat_probe
```

The kernel log contained the expected acquire/release/unload messages for each
iteration. Afterward, the probe was absent from the module list and
`ethercat master` still exited successfully with master 0 idle, link up, and
29 slaves.

Clockwork was shut down before this test. The result therefore proves external
symbol linkage and basic acquire/release semantics only while the master is
unreserved. It does **not** prove contention behavior or coexistence with
Clockwork.

The inspected EtherLab implementation protects master reservation with
`master_sem` and rejects an already reserved master internally with `-EBUSY`.
The public kernel function `ecrt_request_master()` converts that error to
`NULL`, so the current probe reports `-EBUSY` from module initialization without
being able to distinguish internal failure causes. This expected behavior must
still be verified while the existing Clockwork backend owns master 0. The
acceptance condition is:

```text
Clockwork remains operational and retains ownership
probe module load fails cleanly
no EtherLab state or configuration is changed
no kernel warning or oops occurs
probe can acquire/release normally after Clockwork exits
```

The completed test also does not yet prove configuration, discovery through
`ecrt_master_get_slave`, cyclic operation, or long-duration memory safety.

## Reproduction commands

Useful read-only checks:

```sh
uname -a
cat /sys/kernel/realtime
dkms status
modinfo ec_master
modinfo ec_igc
ethercat version
ethercat master
```

Build environment validation without compiling:

```sh
make check-build-env
```

Build and inspect the probe:

```sh
make
modinfo kernel/elc_ethercat_probe.ko
```

The privileged lifecycle test is:

```sh
sudo ELC_TEST_REPEAT=10 tools/elc_test_master.sh
```

The script refuses to disturb a probe module that was already loaded.

## DKMS packaging for this module

`elc_ethercat` can be registered as DKMS package `elc-ethercat` so it rebuilds
on kernel upgrades. That packaging still depends on this EtherLab header and
symbol contract (it does not replace EtherLab DKMS). See
[`elc-dkms.md`](elc-dkms.md).

```sh
sudo make dkms-install
sudo make dkms-uninstall
```

## Open items

- Both the minimal probe and Phase 2 character-device open contention tests
  passed while IOD owned master 0.
- Extend lifecycle repetition and run kmemleak/fault-injection testing when the
  module begins allocating persistent objects.
- Obtain and test an independently compiled manual EtherLab build before
  claiming binary/source-revision compatibility. The explicit arbitrary-path
  contract itself is validated.
