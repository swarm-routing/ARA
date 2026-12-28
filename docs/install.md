# Install ARA

What a user installs from this repository: the C++ core as the vcpkg port `ara-core` (CMake package `ara-core`, target `ara::core`), and the ns-3 contrib module `ara`, built in the org's ns-3 container image. The core needs no simulator; the module needs ns-3 and `swarm-core`'s ns-3 module. Developing here, rather than using it, is [development.md](development.md).

## Supported platforms

| Part | Platform | Compiler, C++ standard | CMake | Simulator |
|------|----------|------------------------|-------|-----------|
| `core/` (port `ara-core`) | Linux x64 (Ubuntu 24.04, as CI) | GCC 13 / Clang 18, C++23 | 3.28 (`core/` itself asks 3.20) | none |
| ns-3 module `ara` | Linux x64, in the `ns3-dev` image | GCC 13.3, as the image | as the image (3.28) | ns-3 `latest` (3.49 today) |

## Linux through vcpkg (manifest mode)

The C++ core is published as the port `ara-core` in the org's registry,
[swarm-routing/vcpkg-registry](https://github.com/swarm-routing/vcpkg-registry);
every release opens its port PR (`vcpkg-ports` of the release workflow). It
brings `swarm-core` with it. Install vcpkg once:

```bash
git clone https://github.com/microsoft/vcpkg.git "$HOME/vcpkg"
"$HOME/vcpkg/bootstrap-vcpkg.sh" -disableMetrics
export VCPKG_ROOT="$HOME/vcpkg"
```

Then, in your project, declare the dependency. `vcpkg.json`:

```json
{
  "name": "my-simulation",
  "version": "0.1.0",
  "dependencies": ["ara-core"]
}
```

`vcpkg-configuration.json` takes the ports from the org's registry and
vcpkg's helper ports from the builtin one; each `baseline` is a commit of
that registry (`git -C "$VCPKG_ROOT" rev-parse HEAD` for the builtin one,
the registry's `main` for ours):

```json
{
  "default-registry": {
    "kind": "builtin",
    "baseline": "<vcpkg commit>"
  },
  "registries": [
    {
      "kind": "git",
      "repository": "https://github.com/swarm-routing/vcpkg-registry",
      "baseline": "<vcpkg-registry commit>",
      "packages": ["swarm-core", "ara-core"]
    }
  ]
}
```

`CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.28)
project(my-simulation CXX)
set(CMAKE_CXX_STANDARD 23)
find_package(ara-core CONFIG REQUIRED)
add_executable(my-simulation main.cc)
target_link_libraries(my-simulation PRIVATE ara::core)
```

Configure with the vcpkg toolchain, which installs the manifest's ports
first:

```bash
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build -j
```

A minimal `main.cc` that includes the router header and prints a line (the
core's headers are `ara-router.h`, `ara-ant.h` and `ara-config.h`, in
`include/ara-core/`):

```cpp
#include "ara-router.h"

#include <cstdio>

int main() {
    std::puts("ara-core linked");
    return 0;
}
```

It prints `ara-core linked`. (Run on 2026-11-30 against the registry's
`main` with `ara-core` 0.4.0 and `swarm-core` 2.2.0.)

## ns-3

CI builds the module on one ns-3 release: `latest`, the release ns-3
supports (3.49 today), in the `ns3-dev` image, debug and sanitized
(`.github/workflows/ns3.yml`). An older release runs only on demand
(`workflow_dispatch` with `ns3-versions`), so no older release is a
supported install here.

### ns-3.49

- **Required tools**: Docker. Everything else (GCC 13.3, CMake 3.28, ns-3,
  Python, Ninja) is in the image `ghcr.io/swarm-routing/ns3-dev`.
- **Optional tools**: none; CI uses nothing beyond the image.
- **Install**: the module builds beside `swarm-core`'s ns-3 module
  (swarm-routing/swarm-adapter-ns3) at the release `ns3.yml` names. These
  commands are the module build `make test` runs on `ns3-dev`: they compile
  `ara` and run its `test.py` suite. They are not CI's exact setup: CI's
  automatic legs build in `ns3-protocol-dev` (swarm-core and `routing-bench`
  prebuilt) and also run the delivery smoke and the determinism check
  (job `ci / ns-latest debug`).

```bash
git clone --branch v0.4.0 --depth 1 https://github.com/swarm-routing/ARA.git
git clone --branch v2.2.1 --depth 1 https://github.com/swarm-routing/swarm-adapter-ns3.git
docker run --rm -v "$PWD/ARA:/src/ara:ro" -v "$PWD/swarm-adapter-ns3:/src/swarm-adapter-ns3:ro" \
    ghcr.io/swarm-routing/ns3-dev:latest-debug \
    ns3-build-contrib --strict-warnings --quality-modules ara --test \
    swarm-core=/src/swarm-adapter-ns3 ara=/src/ara/ns3
```

  (`v2.2.1` is the swarm-adapter-ns3 tag `v0.4.0`'s `ns3.yml` pins in
  `dependencies:`; for another ARA tag, read that file at the tag. `main`
  pins `v2.2.2`.)
  To run the example and the harness arm too, see
  [development.md](development.md) ("Run").
- **Known bugs on this release**: the table below lists the register's
  entries; none is a defect of this module, and this repository's
  benchmark plans carry the AODV workarounds (AGENTS.md, `anchor-3.yaml`).

## OMNeT++

Not supported yet: swarm-adapter-omnet adds it. This section gets one
subsection per OMNeT++ release once a release of this repository supports it.

## Known simulator bugs

<!-- org-sync:begin known-bugs -->
<!-- Generated from swarm-routing/sim-tools docs/ns3-bugs.md by swarm-routing/.github
     cmd/ns3-bugs (swarm-routing/.github#884); never edit by hand: a change goes to the register. -->
Upstream ns-3 defects our repositories meet, from the org's [ns-3 bug register](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-bugs.md).
Each ID links its RCAPA (the reproduction, the root cause, the upstream report).

| ID | What breaks | ns-3 versions | Status | Our fix or workaround |
|----|-------------|---------------|--------|-----------------------|
| [NS3-001](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-icmp-livelock.md) | AODV livelocks in a zero-time ICMP "net unreachable" storm | 3.49 and ns-3-dev `master` `8ec9b4a1` (run); not 3.48 | open upstream; reported, fix proposed (not ours); worked around | AODV-family arms on `ns3-dev:3.48` (AntHocNet CI) until the harness guard reaches them: `routing-bench` wraps the `aodv` arm in a guard ([swarm-routing/sim-tools#322](https://github.com/swarm-routing/sim-tools/pull/322)) applying [nsnam/ns-3-dev!3101](https://gitlab.com/nsnam/ns-3-dev/-/merge_requests/3101)'s rules (maintainer decision 2026-11-23, swarm-routing/sim-tools#238); strict XFAIL `3.49 sparse-aodv` in swarm-routing/sim-containers `test/known-failures.txt`; the patch `ns3/patches/NS3-001/` ([nsnam/ns-3-dev!3101](https://gitlab.com/nsnam/ns-3-dev/-/merge_requests/3101) at `d3fbcacb`; `apply.sh` applies it only to a source with the bug, [swarm-routing/sim-tools#378](https://github.com/swarm-routing/sim-tools/issues/378)), which the vcpkg `ns3` port applies by the same rule (maintainer decision 2026-11-25, [swarm-routing/vcpkg-registry#81](https://github.com/swarm-routing/vcpkg-registry/pull/81); its own copy until it takes the released asset, [swarm-routing/sim-tools#380](https://github.com/swarm-routing/sim-tools/issues/380)) |
| [NS3-002](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-socket-map-heap-order.md) | AODV and DSDV order per-interface sockets by heap address | 3.42, 3.48, 3.49 and ns-3-dev `master` `8ec9b4a1`, `a150de8f` (run); 3.42, 3.48, 3.49 (read) | open upstream; reported; worked around | `--isolateArms` (default since v1.1.0); AntHocNet: its own maps ordered, stock `aodv` in its own process, the order gate on `anthocnet` rows only |
| [NS3-003](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-dsdv-null-route.md) | DSDV sends on a route with a null output device (assert, or a silent SIGSEGV when optimized) | 3.36–3.48 and ns-3-dev 2026-08 (run); 3.49 (read) | open upstream; reported, fix proposed; worked around | AntHocNet's `isl-grid` refuses `dsdv` on multi-interface topologies, checked by its satellite arm smoke |
| [NS3-004](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-hello-restart.md) | AODV never restarts its hello timer when an interface comes back up (a restarted node sends no HELLO for the rest of the run) | 3.49 and ns-3-dev `master` `8a06b457` (run); 3.49, `master` (read) | open upstream; draft ready | none: `--failures` is opt-in; `ns3/routing-bench/README.md` "Scripted failures" names the limit ([swarm-routing/sim-tools#361](https://github.com/swarm-routing/sim-tools/pull/361), open) |
| [NS3-005](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-lifetime-overflow.md) | AODV route lifetime overflows int64 when an interface comes up after t=0 (`GetMaximumSimulationTime() + Now()`: UBSan aborts; undefined behaviour otherwise) | 3.49 and ns-3-dev `master` `d07400ba` (run); 3.7–3.49, `master` (read) | open upstream; reported; patch kept here and in the patched images | the patch `ns3/patches/NS3-005/` (`apply.sh` applies it only to a source with the bug), applied in swarm-routing/sim-containers `ns3-dev:3.49-{debug,sanitized}-patched-5c58dfa` (publish run 45712453689, the patch at sim-tools `1b36c739`); `--failures` AODV restarts ([swarm-routing/sim-tools#361](https://github.com/swarm-routing/sim-tools/pull/361)) abort on sanitized stock builds: the suite leaves them out where the source has the bug and runs them on the patched sanitized image (`ns3.yml` `failures-patched`) |
| [NS3-006](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-wifi-energy-early-off.md) | WifiRadioEnergyModel switches itself OFF before its BasicEnergySource depletes (the battery stops draining; the PHY never turns off) | 3.49 (run, read) | upstream not checked; worked around | `routing-bench --energySource` drains its `BasicEnergySource` with its own device energy model, never `WifiRadioEnergyModel` ([swarm-routing/sim-tools#482](https://github.com/swarm-routing/sim-tools/pull/482)) |
| [NS3-007](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-wifi-off-mid-tx.md) | `WifiPhy::SetOffMode` during a no-ack (broadcast) transmission: the frame exchange's end-of-TX lambda dereferences a null MPDU | 3.49 (run, read) | upstream not checked; worked around | `routing-bench --energySource` turns a depleted radio off only outside a transmission ([swarm-routing/sim-tools#482](https://github.com/swarm-routing/sim-tools/pull/482)) |
| [NS3-008](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-icmp-flood.md) | No-route ICMP errors flood route discoveries under AODV: a relay's no-route drop of another host's data gets an RFC 1812 net unreachable on top of AODV's RERR, each needing a route back to the source (26 pp PDR, 3.4× NRL on a near-static cell) | 3.49 (run, read); not 3.48 (run); ns-3-dev `master` not checked | upstream not checked; draft in progress; worked around | `routing-bench`'s `aodv` arm vetoes every no-route ICMP error (`IcmpNoRouteMode::VetoAll`, named on `##CONFIG##` as `routing-bench::aodv::IcmpNoRoute=veto-all`; ns-3.48 and earlier unchanged); RFC 3561 6.11 (AODV reports by RERR); maintainer decision 2026-12-10 on [swarm-routing/sim-tools#510](https://github.com/swarm-routing/sim-tools/issues/510) |
| [NS3-009](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-queued-source.md) | AODV and DSDV rewrite a queued packet's source address when its route is found: on a node with several interfaces UDP loses the packet and TCP never connects when checksums are on, and FlowMonitor never counts the delivery | 3.42, 3.48, 3.49 and `master` `da109f02` (run); 3.19, 3.36, 3.42, 3.48, 3.49 and `master` `da109f02` (read); not 3.10 (read) | open upstream; worked around | `isl-grid` and `leo-walker` report the skipped deliveries to FlowMonitor (`CountRewrittenSources`); `routing-compare`'s nodes have one interface |
| [NS3-010](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-reply-seqno.md) | AODV's destination raises its sequence number only for a request exactly one ahead: suspected refused replies, which cannot occur in stock `aodv` | 3.49 and `master` `da109f02` (run); 3.42, 3.48, 3.49 and the same `master` (read) | **not a bug**: no request is ever ahead (0 of 26,495 on 3.49, 0 of 26,524 on `master`); RFC 3561 6.1 and 6.6.1 contradict each other, ns-3 follows 6.6.1 | none needed |
| [NS3-011](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-stale-route.md) | AODV does not raise a lost destination's sequence number when a route breaks (RFC 3561 6.11, step 1), so a node can accept a stale route and a loop can close | 3.49 and `master` `da109f02` (run); 3.20, 3.30, 3.42, 3.48, 3.49 and the same `master` (read) | open upstream | none; step 1 gives the `aodv` arm about 4 points more PDR at less than half the routing load (20 seeds, two cells) |
| [NS3-012](https://github.com/swarm-routing/sim-tools/blob/main/docs/ns3-rcapa/ns3-rcapa-aodv-bound-queue.md) | AODV stops sending the packets queued for a destination at the first one bound to another interface than the route's; those behind it wait for the next route discovery or are lost | 3.49 and `master` `da109f02` (run); since 3.8 (`git tag --contains`) | open upstream | none needed: `routing-compare`'s nodes have one interface |

Fixed upstream, but present in an older ns-3 release you may still pin:

| What breaks | ns-3 versions | Fixed in | Our fix or workaround |
|-------------|---------------|----------|-----------------------|
| 802.11b HR/DSSS (5.5, 11 Mb/s) frames dropped as an unsupported modulation: `GetModulationClassForStandard(WIFI_STANDARD_80211b)` returns `WIFI_MOD_CLASS_DSSS`, and since 3.41 `WifiPhy::StartReceivePreamble` refuses any class above it | 3.42 (run); 3.41, 3.42 (read); not 3.40 or earlier (no gate, read) | 3.43 (`da9fcebe`) | strict XFAIL `3.41`/`3.42` `dsdv-manet`, `dense-{aodv,olsr,dsdv}` (`no-packets-delivered`) in swarm-routing/sim-containers `test/known-failures.txt` ([swarm-routing/sim-containers#250](https://github.com/swarm-routing/sim-containers/pull/250)); [swarm-routing/AntHocNet#923](https://github.com/swarm-routing/AntHocNet/issues/923) to check for 802.11b above 2 Mb/s on 3.42 |
| Four wifi unit suites (`wifi-txop`, `wifi-mlo`, `wifi-gcr`, `wifi-emlsr-basic-exchanges`) fail when `test-runner` is built without the `test` module: the tests match frames by packet UID, which needs packet metadata on, and 3.48 turns it on only through `src/test`'s `ns3tcp` suites (a test bug; `wifi-txop` then reads past its frame list) | 3.48 (run) | 3.49 (the tests use the MPDU's own UID) | strict XFAIL `3.48 unit:<suite>` in swarm-routing/sim-containers `test/known-failures.txt` |
<!-- org-sync:end known-bugs -->

## Troubleshooting

- **`find_package(ara-core)` fails: not found.** The manifest lacks the
  registry entry or `ara-core` is not in its `packages` list; configure with
  `-DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"` so
  vcpkg installs the manifest first.
- **vcpkg: no version of `ara-core` found.** The registry `baseline` is older
  than the port: set it to the registry's current `main`.
- **Compile errors about `std::` features.** The core is C++23: set
  `CMAKE_CXX_STANDARD 23` and use GCC 13 / Clang 18 or newer.
- **The ns-3 build cannot find `swarm-core`.** Mount swarm-adapter-ns3 at
  `/src/swarm-adapter-ns3` and pass `swarm-core=/src/swarm-adapter-ns3` before
  `ara=/src/ara/ns3`, as above.
