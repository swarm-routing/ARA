# AGENTS.md — guide for AI coding agents

Operational guide for LLM agents working in `swarm-routing/ARA`. Read this
before changing anything. Org-wide conventions:
[`swarm-routing/.github` CONTRIBUTING.md](https://github.com/swarm-routing/.github/blob/main/CONTRIBUTING.md). Shape and rules mirror
[AntHocNet's AGENTS.md](https://github.com/swarm-routing/AntHocNet/blob/main/AGENTS.md), the source repository.

## What this repo is

**Status: `core/` and `ns3/` in progress (Phase 3, #5).** The core's first slice, route discovery (FANT/BANT, trails, evaporation, next hop, discovery retries, the ant wire header), builds and tests on its own and inside ns-3 as the contrib module `ara`, whose adapter carries it out on swarm-core's `SwarmRoutingBase`; data reinforcement, the router observer, and duplicate errors with route-failure backtracking ([G02] §3.2–3.3) are in, and the adapter carries the last out on swarm-core's `OnDataUndelivered`/`ResendData` (#96, #98). The anchor (#5) misses: three pre-registered runs (`anchor.yaml`, `anchor-3.yaml`, `anchor-buffer.yaml`) and the switch's A/B are read in the written infeasibility verdict, `docs/benchmarks/v0.2.0-anchor.md`, with their raw cells in `results/cells/` (maintainer decision 2026-11-13). The 2003 anchor (#125, `anchor-2003.yaml`) misses too: routing load below AODV's, delivery 13–16 pp below at pause 0 and 30 s, outside its 5 pp margin; written infeasibility verdict, `docs/benchmarks/v0.3.0-anchor.md`, cells in `results/cells/anchor-2003-1/`.

ARA, the Ant-Colony-Based Routing Algorithm (Güneş, Sorges & Bouazizi, 2002),
as a standalone hexagonal protocol: a simulator-agnostic `core/` and an ns-3
`ns3/` adapter (contrib module `ara`) linking against `swarm-core`. It
replaces AntHocNet's `ara` comparator arm.

```
core/       simulator-agnostic algorithm + unit tests (no ns-3 headers; MIT OR GPL-2.0-only, core/LICENSE),
            on swarm-core's dual-licensed core/ primitives (its vcpkg port, at the release swarm-core.lock names; swarm-routing/.github#489)
  ara-ant.*       FANT/BANT, their versioned wire header and kAntKindNames (the observer's names for the type bytes)
  ara-config.h    the protocol constants, each citing its docs/fidelity.md row
  ara-router.*    per-node state and decisions (ports in, RouteDecisions out); reports ants sent and received, trail adds and
                  removes, data decisions and the trail table's size to an optional swarm-core IRouterObserver (setObserver)
  test/           the core tests (plain CMake + ctest; the ns-3 suite runs the same list); test/consumer-package/: a find_package(ara-core) consumer;
                  test/test-contract.cc: swarm-core's protocol contract suite (testbench/swarm-contract-tests.h) on the router, ctest only (#296)
  ara-coreConfig.cmake.in   the CMake package ara-core (ARA_CORE_INSTALL, on swarm-core's package; #167)
ns3/        contrib module `ara` (GPL-2.0-only), compiling core/ on swarm-core
  model/ara-header.*            AntHeader (core/'s ant codec as an ns3::Header) and DataFlagTag (a data packet's duplicate-error or backtrack flag)
  model/ara-routing-protocol.*  the adapter: one core::Router per node on SwarmRoutingBase; converts and carries out, no constant of its own; core::Config's fields as attributes, with its defaults (#108)
  helper/ara-helper.*           AraHelper (stack + protocol)
  helper/ara-bench-arms.cc      the `ara` arm of ns3-tools' routing-bench (compiled only beside it)
  examples/ara-example.cc       a small MANET; CI's determinism program
  test/ara-test-suite.cc        test.py -s ara: the core tests, codec roundtrip + fuzz, delivery, backtracking, determinism, the attributes
docs/       fidelity sheet (paper section -> implementation), parameters with sources; benchmarks.md and
            benchmarks/<version>-anchor.md: each pre-registered anchor's verdict (v0.2.0: misses, written infeasibility verdict)
results/cells/<generation>/   the raw cells of each pre-registered run, as `ns3-campaign collect` wrote them (GPL-2.0-only data);
                         `ns3-campaign verdicts <plan> --dir results/cells/<generation>` recomputes a page's numbers
.devcontainer/   devcontainer.json (ns3-dev:latest-debug, pinned by digest) and post-create.sh: clones ns3.yml's dependencies beside the checkout, builds ara, runs its suite (#179)
.github/workflows/core.yml   core/ alone: strict warnings, tests, ASan + UBSan, clang-tidy (org .clang-tidy, findings as errors), clang-format (check `core`)
.github/workflows/ns3.yml    ns3/ in ns3-dev latest debug + sanitized (reusable-ns3-ci.yml; checks `ci / ns-latest debug`, `ci / ns-latest sanitized`, `ci / format`), the smoke and the determinism gate
.github/workflows/swarm-core-pin.yml   the swarm-core pin is one SHA and current (check `swarm-core / pin`)
.github/workflows/api-surface.yml      docs/api-surface.txt matches the source; a PR removing or changing a recorded line is titled breaking; docs/configuration.md matches the record (check `api-surface`, required)
.github/workflows/benchmark-cell.yml   one benchmark cell at a pinned source_sha (reusable-benchmark-cell.yml, build mode); dispatched by ns3-campaign
.github/workflows/campaign-tag.yml     tags a plan's ref as campaign/<generation>, for a `freeze: true` plan dispatched where the token may not create tags (#288)
tools/api_surface.py             the API record of docs/api-policy.md: `generate` writes docs/api-surface.txt from the installed headers and the ns-3 TypeId, `check` compares (#340; --self-test; `make api-surface`)
tools/check_configuration.py     docs/configuration.md has one row per core::Config field and ns-3 attribute, with the type, default and range of docs/api-surface.txt (#470; --self-test; `make api-surface`)
tools/bench/check_plan_deps.py   a plan's source_sha and named dependency commits against benchmark-cell.yml's, before a dispatch and on collected cells (#105; --self-test)
tools/bench/anchor_extra.py      an anchor's reported, not gated, metrics (routing packets, nrl_bytes), paired by seed with ns3-tools' stats_util (--self-test)
tools/bench/campaigns/   campaign plans: smoke.yaml (the change-test smoke against the base), anchor-3.yaml (the paper's trend, ARA vs AODV; dispatched 2026-11-13, misses), anchor.yaml (its first pre-registration: dispatched 2026-11-13 and read on #5, its cells built on swarm-core 360ceef and 501dd7e, not the 0919dbf it names; superseded, kept as the record, #105),
                         buffer-ab.yaml (BufferDuringDiscovery off vs on, #5), anchor-buffer.yaml (anchor-3 with the switch on, at 83a1020, #5), q-sweep.yaml (q = 0.1 against 0.9, #140; read in docs/benchmarks/q-sweep.md),
                         ab-2003.yaml (StatisticalPathSelection and FloodBackwardAnts, alone, on the buffer, together, #125, #135, #136;
                         stale mid-dispatch after the pin bump #283, kept as the record), ab-2003-2.yaml (the same design re-registered after it),
                         ab-2003b.yaml (OneRetryOnFailure, PrioritizeAnts and DataAsFant, alone, on the buffer, together, #137, #138, #132; ab-2003-2's default and buf cells reused),
                         anchor-2003.yaml (the 2003 anchor, #125: ARA 2003 against AODV, [GS03] §5.3's trend, Broch's traffic; reading accepted 2026-11-25; freeze: true),
                         minimum-pheromone-ab.yaml (MinimumPheromone off vs on at a197dbc, smoke.yaml's families, #335),
                         history-lifetime-smoke.yaml (#109's smoke: HistoryLifetime 1e9 s vs the 30 s default at c41b8bc, smoke.yaml's cells;
                         stale before dispatch after the pin bump #373, kept as the record), history-lifetime-smoke-2.yaml (the same design at 61844a6, freeze: true; read on #109),
                         backtrack-without-trail-ab.yaml (BacktrackWithoutTrail off vs on at 142a27e, smoke.yaml's families, freeze: true, #282),
                         anchor-3-confirm.yaml, anchor-2003-confirm.yaml (anchor-3's and anchor-2003's designs on the shared 3.49 pins at 18cbceb,
                         DeterministicMath pinned off, freeze: true; the confirmation runs of #397),
                         anchor-3-confirm-2.yaml, anchor-2003-confirm-2.yaml (the same two on ns3-image.lock's 3217557 and
                         routing-bench c0b3238, with the NS3-008 AODV fix, swarm-routing/sim-tools#510; freeze: true)
```

## Build & verify

`core/` builds and tests alone, with no ns-3 tree (CI: `.github/workflows/core.yml`):

```bash
make core-test VCPKG_ROOT=/path/to/vcpkg   # cmake -S core -B build/core -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake, build, ctest
cmake -S core -B build/asan -DARA_CORE_SANITIZE=ON -DSWARM_CORE_DIR=/path/to/ns3-swarm-core/core   # a local swarm-core
```

swarm-core comes from its vcpkg port (swarm-routing/.github#489), in manifest
mode: `vcpkg.json` pins its version and port-version (`overrides`: the version
`swarm-core.lock` names), `vcpkg-configuration.json` the
swarm-routing/vcpkg-registry baseline commit (the port's version and the
SHA512 of its release asset), and `core/CMakeLists.txt` finds it with
`find_package(swarm-core CONFIG REQUIRED)`; CI sets vcpkg up with
swarm-routing/.github's `setup-vcpkg` action (a pinned vcpkg, the binary
cache on GitHub Packages). `SWARM_CORE_DIR` names a checkout's `core/`
instead (development against an unreleased swarm-core). `swarm-core.lock`
stays the record of the release the ns-3 build uses (tag, commit, version,
and the SHA256 of `swarm-core-<ver>.tar.gz` from the release's `SHA256SUMS`;
swarm-routing/ns3-swarm-core#134). The `Makefile`'s `SWARM_CORE_REF` and the ns-3
build's `swarm-core=` dependency name the lock's tag; `core-deps` in
`.github/workflows/licence.yml` and `.github/workflows/ns3.yml` (the licence
boundary is pinned by commit, golden rule 2) and the `swarm-core=` line of
`.github/workflows/benchmark-cell.yml` (a cell's build mode takes a commit)
name the commit the tag names. Never bump by hand: the
`swarm-core / pin` check (`swarm-core-pin.yml`, swarm-routing/.github
`check-swarm-core-pin.py` in vcpkg mode) verifies the lock against the
release, that the vcpkg override and registry baseline name the same version,
and fails when a newer swarm-core release is out; org-bot's `swarm-core-pin`
task then opens the bump PR with the lock written from that release, the
override and the baseline moved with it. The ns-3 CI builds on released swarm-core and ns3-tools tags; its
`canary-dependencies` leg builds on their `main` on push, schedule and
dispatch, never on a PR, and never fails the run (swarm-routing/.github#411).
`[review] moving_refs = "fail"` in `.github/org-sync.toml` makes the
`protocol-review` check fail on a new dependency on a moving ref.

CI for `ns3/` is [`reusable-ns3-ci.yml`](https://github.com/swarm-routing/.github/blob/main/.github/workflows/reusable-ns3-ci.yml):
the module builds inside `ghcr.io/swarm-routing/ns3-dev:latest-{debug,sanitized}`
(warm ns-3 tree; only the module compiles) and runs its test.py suites.
`latest` is the release ns-3 supports (it maintains its latest only), so
automatic CI follows ns-3 with no edit; an older ns-3 release runs only on
demand, through a manual `workflow_dispatch` passing `ns3-versions`, a JSON list such as `["3.48"]` (org
CONTRIBUTING invariant 7). The
same locally:

```bash
docker run --rm -v "$PWD:/src/ara:ro" -v "$PWD/../swarm-adapter-ns3:/src/swarm-adapter-ns3:ro" \
    ghcr.io/swarm-routing/ns3-dev:latest-debug \
    ns3-build-contrib --strict-warnings --quality-modules ara --test \
    swarm-core=/src/swarm-adapter-ns3 ara=/src/ara/ns3
```

(`make test` does the same on `SWARM_ADAPTER_NS3=<checkout>` of
swarm-routing/swarm-adapter-ns3, default `../swarm-adapter-ns3`, cloned at
`SWARM_ADAPTER_REF` when missing: the tag `ns3.yml`'s `dependencies:` pins,
read from the workflow; an existing checkout is used as it is, with a warning
when it is not at that tag). To build the harness arm and run it in the same
container, also mount `swarm-routing/ns3-tools` at `/src/ns3-tools`, add
`routing-bench=/src/ns3-tools/ns3/routing-bench` before `ara=`, and pass
`--run "routing-compare --scenario=paper --nNodes=20 --time=30 --runs=1
--protocols=ara"` to `ns3-build-contrib`. CI
(`.github/workflows/ns3.yml`) passes `dependencies:
swarm-core=swarm-routing/swarm-adapter-ns3@<a swarm-adapter-ns3 release>` and
`routing-bench=swarm-routing/ns3-tools@<an ns3-tools release>:ns3/routing-bench` (releases; the same at `@main` in `canary-dependencies`, a non-blocking leg outside PRs), runs
`routing-compare --scenario=paper --nNodes=20 --time=30 --runs=1
--protocols=ara` as the smoke and `ara-example --seed={seed}` as the
determinism program.

Benchmarks (#36, swarm-routing/.github#156): change tests and the anchor
run here, released versions in swarm-routing/benchmarks (its ADR-0002).
`.github/workflows/benchmark-cell.yml` is a thin caller of
swarm-routing/.github's `reusable-benchmark-cell.yml` in build mode: each cell
checks out its `source_sha`, builds `ara` with swarm-core at
the commit `swarm-core.lock` names and routing-bench at a pinned ns3-tools commit on the ns3-dev
image given by digest, and runs `routing-compare`. Every new campaign uses the
org's shared pins (maintainer decision 2026-12-08, swarm-routing/.github#1197):
ns3-dev 3.49-optimized by digest (`sha256:baa47ac…`, the image `smoke.yaml`
names) and routing-bench at swarm-routing/sim-tools `c0b3238` (the NS3-001 AODV
guard); the 3.48 anchors below keep their record as run and wait on one
confirmation run on these pins (#397, `docs/benchmarks.md`). Campaign plans live in
`tools/bench/campaigns/` and run through `ns3-campaign` (swarm-routing/ns3-tools
`python/ns3_tool/change_plan.py`; its docstring is the plan format).
`smoke.yaml` is the change-test smoke: ARA at a PR's head against its base,
two families (`grid-rwp`, `static-mesh`), 20 paired seeds. For a PR that
changes `core/` or `ns3/`, copy it with a new `generation` and the PR's base
and head commits in `pins`, then:

```bash
pip install pyyaml                                    # a YAML plan needs PyYAML
C="python3 ../ns3-tools/python/ns3_tool/campaign.py"   # or ns3-campaign (pip install ../ns3-tools/python)
$C plan P.yaml                                        # every job; dispatches nothing
$C dispatch P.yaml --cap 4                            # resumable: re-run until every label is logged
$C status P.yaml --brief                              # poll lightly (15 min)
G=$(python3 -c 'import sys,yaml; print(yaml.safe_load(open(sys.argv[1]))["generation"])' P.yaml)
$C collect P.yaml --out ".campaign/$G/cells"          # rejects a cell whose ##PROV## is not its pin or the campaign's one dependency set
$C verdicts P.yaml --dir ".campaign/$G/cells"         # head minus base, paired 95 % CI per cell
```

and put the `verdicts` lines in the PR (no hand numbers, ns3-tools rule 13).
The dependency commits come from `benchmark-cell.yml` at the dispatch ref
(`main`), not from the plan, and `collect` (ns3-tools v0.2.0 or later,
swarm-routing/ns3-tools#148) also rejects a cell whose `##PROV## modules=`
dependency commits are not the one set the campaign's cells recorded first: do
not merge a change to that file's `dependencies` while a campaign is in
flight, or its later cells are rejected.
Before a dispatch, the plan and that file must already agree (#105):
`python3 -I tools/bench/check_plan_deps.py P.yaml` reads `benchmark-cell.yml`
at the plan's dispatch ref and fails unless every
`source_sha` pins the swarm-core commit the cells would build
(`swarm-core.lock`'s, or `SWARM_CORE_REF` at a commit from before the lock; when the workflow
builds swarm-adapter-ns3, the swarm-core its own `swarm-core.lock` names at that commit, #220), and the plan names each dependency as `<name>@<commit>`
(swarm-core and routing-bench) with the commits the workflow builds. Run it
when a plan is pre-registered and again right before `dispatch`; if a pin bump
merged in between, the plan is stale: pre-register a new one (new
`generation`, a `source_sha` at or after the bump), never edit the old. After
`collect`, the same command with `--cells ".campaign/$G/cells"` compares every
cell's `##PROV##` with those commits; its last lines go next to the verdict.
A change-test plan (`smoke.yaml`'s copies) whose base predates a pin bump
fails the first check by design: both arms build on the workflow's
dependencies, so say so in the PR.
State lives in `.campaign/<generation>/` (git-ignored); a cell's artifact is
kept 7 days.
`python3 -I tools/bench/feed.py PLAN [PLAN...]` runs the dispatch, status
and collect steps above until every plan is collected (one line per plan
per round, the cap shared, `--cells` checked at the end), and stops (exit 3)
if `benchmark-cell.yml`'s dependencies move on the dispatch ref mid-campaign
(#288, #289), or (exit 5) if a `freeze: true` plan's state records no frozen
ref after a dispatch, as with an `ns3-campaign` from before
swarm-routing/sim-tools#368, which ignores the key (#125). A plan with `freeze: true` dispatches every cell at the tag
`campaign/<generation>`, which its first `dispatch` creates; where the token
may not create tags (this org's agent sessions), dispatch
`.github/workflows/campaign-tag.yml` with the plan's `generation` and `ref`
first, then `dispatch` adopts the tag if `ref` has not moved since. `ADAPTER=<swarm-adapter-ns3> BENCH=<ns3-tools>
tools/bench/local-perf.sh ns3::ara::RoutingProtocol::<Attr>=<v>` builds this
checkout with the cells' dependency commits on `ns3-dev:latest-optimized` and
prints one cell's `##PERF##` lines with and without the attribute (a local
cost reading, not a paired verdict).

`anchor-3.yaml` is the anchor (the third gate of org rule 6): the trend and
pass rule of `docs/fidelity.md` "Anchor candidate" (ARA minus AODV, paired by
seed; PDR CI above zero at pause 0 and 30 s, NRL CI below zero at pause 0; 120
and 600 s reported), ARA and AODV in one `routing-compare` invocation per
seed, 20 seeds per cell in two blocks of 10, on ns3-dev 3.48-optimized by
digest (ns-3.49's AODV livelocks, swarm-routing/sim-containers#35),
pre-registered at `source_sha` 71d2166 (the commit that merges #113, the
swarm-core pin bump to 6966421, so with the 30 s history lifetime of #111),
swarm-core 6966421 and routing-bench 3d279b8 (maintainer decision 2026-11-13:
"Bump, then anchor-3", #105). Its one arm pairs protocols, not commits:
`reference: aodv` makes `ns3-campaign verdicts` print ARA minus AODV, paired
by seed, for every cell (swarm-routing/ns3-tools#152). It supersedes
`anchor.yaml` (`source_sha` c7d6acb, #101; kept unchanged as the record: it
names swarm-core 0919dbf, but its cells, dispatched on 2026-11-13, built on
360ceef (p0, p30) and 501dd7e (p120, p600), as their `##PROV##` lines show,
and `check_plan_deps.py` fails on it; its read is on #5, superseded, #105),
whose trend, cells, seeds and pass rule it copies. `anchor-buffer.yaml` is
anchor-3 with BufferDuringDiscovery on, at 83a1020 (71d2166 plus #112, whose
default path is byte-identical), and `buffer-ab.yaml` the switch's own A/B
(#5, option 2). A plan `anchor-2` at swarm-core 501dd7e was drafted in
#113 and dropped before it reached `main`. All three anchors miss the PDR
gates and pass the NRL gate (anchor.yaml's outputs are byte-identical to
anchor-3's); the written infeasibility verdict is
`docs/benchmarks/v0.2.0-anchor.md`. A new anchor (the 2003 version, #27) is a
new plan, never an edit of these.

`core/` builds at C++23, the C++ standard of the ns-3 release the org
supports (ns-3's `CMAKE_CXX_STANDARD_MINIMUM`, C++23 from ns-3.46), the same
standard the ns-3 module compiles at inside ns-3 and the one swarm-core's
`core/` targets (swarm-routing/ns3-swarm-core#141, its `docs/api-policy.md`
"C++ standard"). `swarm::core` passes C++23 on as a compile feature from
swarm-routing/ns3-swarm-core#142 on; a swarm-core commit or release before it
(v0.3.0 included) builds swarm-core's own sources at C++20 and passes on
`cxx_std_20`, so `core/CMakeLists.txt` sets the standard here itself either
way.
When ns-3 raises its minimum, `core/CMakeLists.txt`'s `CMAKE_CXX_STANDARD`
follows.

<!-- org-sync:begin dependencies -->
## How this repository gets swarm-core and ns3-tools

- **swarm-core's `core/`**: through vcpkg in manifest mode (swarm-routing/.github#489),
  so CI builds against the published port. `vcpkg.json` depends on `swarm-core`
  and pins its version and port-version with an `overrides` entry;
  `vcpkg-configuration.json` takes the port from
  [swarm-routing/vcpkg-registry](https://github.com/swarm-routing/vcpkg-registry)
  at a `baseline` commit (the port's version and the SHA512 of its release
  asset) and vcpkg's helper ports from the builtin registry.
  `core/CMakeLists.txt` calls `find_package(swarm-core CONFIG REQUIRED)`
  (imported target `swarm::core`); configure it with the vcpkg toolchain,
  `-DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"`.
  The core CI job sets vcpkg up with swarm-routing/.github's `setup-vcpkg`
  action (the tool at a pinned commit, the binary cache on the org's GitHub
  Packages NuGet feed; the job needs `packages: write`).
- **The ns-3 build and the lock**: vcpkg has no ns-3 port, so the ns-3 build
  keeps the release tag. `swarm-core.lock` names that release (repository,
  tag, the commit the tag names, version, and the SHA256 of
  `swarm-core-<ver>.tar.gz` from the release's `SHA256SUMS`); the `Makefile`
  and the ns-3 dependency name its tag; `core-deps` (the licence boundary is
  pinned by commit, org rule 2) and a benchmark cell's dependency (its build
  mode takes a commit) name the commit the tag names.
- **One version**: the `swarm-core / pin` check (swarm-routing/.github
  `tools/checks/check-swarm-core-pin.py`, vcpkg mode) verifies the lock against
  the release, that the override pins the lock's version, and that the
  registry baseline is a commit on the registry's `main` holding exactly that
  version and port-version; it reports a newer swarm-core release
  (swarm-routing/.github#586: a warning on a PR or a merge group, red on
  `main` only while org-bot's bump PR is open).
- **Bumping**: never by hand. org-bot's `swarm-core-pin` task opens one PR
  (`org-bot/swarm-core-pin`) that writes the lock from the new release, moves
  the tag and its commit on every line above, the override, and the registry
  baseline to the registry's `main`, once that `main` holds the release (its
  port PR merged; until then it waits). Between releases nothing moves.
- **The ns-3 canary**: `dependencies` of `reusable-ns3-ci.yml` names release
  tags; `canary-dependencies` names `@main`, one non-blocking leg on push,
  schedule and dispatch, never on a PR (swarm-routing/.github#411). A red
  canary on `main` means the next release of a dependency needs work here.
- **Working against an unreleased swarm-core**: `-DSWARM_CORE_DIR=<checkout>/core`
  builds `core/` on a local checkout instead of the port (development only).
<!-- org-sync:end dependencies -->

## Golden rules (invariants — do not break)

Org-wide (1–9), then this repo's own.

<!-- org-sync:begin org-rules -->
1. **Licensing per directory, as AntHocNet** ([`LICENSING.md`](LICENSING.md);
   AntHocNet [LICENSING.md](https://github.com/swarm-routing/AntHocNet/blob/main/LICENSING.md),
   [ADR-0028](https://github.com/swarm-routing/AntHocNet/blob/main/docs/adr/0028-core-is-dual-licensed.md)). A
   simulator-free `core/` and the standalone tooling are `MIT OR GPL-2.0-only`;
   ns-3 modules, the site, docs and data are `GPL-2.0-only`. Every original
   `.h`/`.hpp`/`.cc`/`.cpp`/`.go`/`.py`/`.sh` starts with
   `// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)` +
   `// SPDX-License-Identifier: <MIT OR GPL-2.0-only | GPL-2.0-only>` (`#`
   comments where needed), matching its directory in `LICENSING.md`; an
   outside contributor may add their own `Copyright (c) <year> <Name>` line
   beneath the org line, never replace it, and signs off every commit (DCO,
   CONTRIBUTING "Outside contributions"). CI (`reusable-licence-check.yml`)
   checks the SPDX line, and the org line's place when a header names more
   than one holder; a header with a single, other holder (a replaced org line,
   or third-party code) passes it, so review catches that. A new directory
   gets its row in `LICENSING.md` in the same PR.
2. **The licence boundary only goes one way.** GPL code may use the dual
   parts; dual code never pulls GPL-only code in: a `core/` file includes only
   the C++ standard library, other `core/` files and the dual-licensed `core/`
   of a dependency pinned by commit and declared as the `core-deps` input of
   every workflow that runs the licence check (one calling
   `reusable-licence-check.yml`, or one calling `reusable-ns3-ci.yml`, which
   forwards it; workflow file names differ per repo), each with the same pin,
   with `core-roots` naming the repo's own `core/`
   (without it the check skips core includes; a protocol's `core/` on
   swarm-core's; CI checks it, `check-headers --core-dep`), and a dual script imports no GPL-only code. Code coming from AntHocNet keeps its
   licence: its `core/`/`tools/` (dual) may land in dual or GPL paths here; its
   `ns3/` modules and `web/` (GPL-2.0-only) only in GPL paths. Third-party code
   (AntHocNet's vendored `aomdv`/`gpsr`, IITP RAS) lands only in GPL paths with
   its provenance recorded. Write clean implementations against public ns-3
   interfaces rather than copying ns-3's `src/aodv`/`src/olsr`.
3. **Wire formats are POD + versioned.** Control headers are
   simulator-independent POD structs with bounds-checked little-endian
   readers/writers, a leading version byte, and deterministic roundtrip + fuzz
   tests. Changing a field or its units bumps the version byte.
4. **No contrib module named `core`** (collides with ns-3's `src/core`). The
   shared module is `swarm-core` (`#include "ns3/swarm-core-module.h"`), and
   every protocol builds on it, AntHocNet included: `core/` on its `core/`, the
   ns-3 adapter on `SwarmRoutingBase` (swarm-routing/swarm-adapter-ns3#14).
5. **Determinism.** A fixed `--seed=<N>` gives byte-identical output. All
   randomness through the simulator's seeded streams or an injected RNG port;
   never libc `rand()`, wall-clock time, or unordered-container iteration order
   in anything that reaches an output.
6. **Comparisons are paired.** Per-seed deltas across >= 20 seeds, emitting the
   canonical `##CONFIG##`, `##RUN##`, `##BENCH##`, `##DIAG##` lines. A
   comparator arm (a protocol we did not design) counts only after its three
   gates: a fidelity sheet from its paper, the per-PR delivery smoke, and an
   anchor reproducing the paper's own trend. Non-paper mechanisms ship
   default-off (CONTRIBUTING invariant 9).
7. **Keep bounded structures bounded** (visited paths, dedup histories, queues
   carry a configured cap).
8. **CI hygiene.** Actions pinned by full commit SHA with a `# vX.Y.Z` comment;
   buildx caches scoped per profile; transient artifacts `retention-days` <= 7.
   Every job that runs steps has a `timeout-minutes` cap (a job that only
   calls a reusable workflow cannot take one: the called workflow's jobs carry it), and every apt, npm or installer step
   its own, sized from recent green runs; `apt-get update` runs with
   `--error-on=any` inside a shell retry. Ubuntu mirror outages are the usual
   cause of a red run.
9. **Nothing shipped depends on `.claude/`.** Skills hold procedures; scripts
   that anything shipped needs live in `tools/` (AntHocNet ADR-0014).
<!-- org-sync:end org-rules -->
10. **`core/` never includes a simulator header**; the adapter only converts headers, executes `RouteDecision`s and owns timers/queues (AntHocNet golden rules 1–2).
11. **Paper fidelity is written down.** Every parameter default cites its paper section or is marked a repo choice; deviations live in `docs/fidelity.md`.
12. **Mind the licence split when promoting AntHocNet's `ara` arm.** It is GPL-2.0-only: its ns-3 code may land in `ns3/` (GPL) as-is, but the algorithm extracted into `core/` (dual) must be written fresh or carry the copyright holder's dual-licence grant recorded in an issue (AntHocNet ADR-0028's provenance gate).

## Conventions

<!-- org-sync:begin conventions -->
- Issues follow the org taxonomy ([CONTRIBUTING.md](https://github.com/swarm-routing/.github/blob/main/CONTRIBUTING.md#issues), from
  [AntHocNet ADR-0013](https://github.com/swarm-routing/AntHocNet/blob/main/docs/adr/0013-track-bugs-and-findings-as-issues.md)): one type label
  (`bug`/`enhancement`/`chore`/`documentation`/`verification`, plus `epic` for
  umbrellas), area label(s) (`protocol`/`adapter`/`ns3`/`benchmark`/
  `observability`/`packaging`/`ci`/`learn-site`/`literature`), one `model:*`
  suggestion (a model on the Claude Pro plan), one `priority:P1|P2|P3` on
  non-epic issues (none on an epic), and a `release:vX.Y.Z` label only when
  a release in the repository's ladder (`docs/roadmap.md`, else the org
  ROADMAP's release train) gates the issue: that label set is the version's
  scope, released when its issues are done (CONTRIBUTING "Cutting a
  release"). Labels come from `.github`'s `labels.json`, applied to every
  repository as soon as it changes (never deleting one); a release version
  it lacks is added there (and to CONTRIBUTING's label table), or, in a
  repository that keeps its own release labels (AntHocNet), created with
  `gh label create release:vX.Y.Z`.
- Issue bodies: **Context** (evidence, numbers, links) · **Scope** ·
  **Acceptance criteria** (checkboxes) · **Depends on** (cross-repo form
  `swarm-routing/<repo>#N`) · **References**. Children of an epic say "Part of
  #N" and are linked as sub-issues. Comments you post end with the Claude Code
  footer.
- Issues migrated from AntHocNet carry `migrated` and start with *Migrated from
  `danieljoppi/AntHocNet#N`*.
- Epics are listed in a public repository's README `## Epics` and the org
  [ROADMAP](https://github.com/swarm-routing/.github/blob/main/ROADMAP.md#epics),
  generated from the `epic` issues by `.github`'s `tools/epics/epics.py`. An
  open epic is Planned (no sub-issue closed) or In progress (some closed); it
  is Done or Dropped only once the epic itself is closed (completed or not
  planned). The lists follow the issues with no hand step: an issue change
  that can move them makes the org-managed `epics-changed.yml` run org-bot's
  `epics` task, which opens the refresh PRs. Never edit a generated section
  by hand; private repositories keep none.
<!-- org-sync:end conventions -->

## Git workflow

<!-- org-sync:begin git-workflow -->
- Branch from `main` (`claude/<short-topic>`), one focused change per PR.
- **Always open a PR to `main`** once the branch is pushed — every change is
  tracked through one.
- **PRs are squash-merged** (the only merge method enabled). The PR title is
  the commit on `main`: a lowercase Conventional Commit, `type(scope)!:
  subject`, type one of `feat fix docs style refactor perf test build ci
  chore revert`, subject starting lowercase.
- Push with `git push -u origin <branch>`; merge when CI is green.
- **`main` takes no direct push**, in any repo: its ruleset requires a PR and
  the required checks, not an up-to-date branch. Bots push `bot/<name>`
  branches and open PRs; a release is the bump PR from `bot/release`, tagged
  after it merges (CONTRIBUTING "Cutting a release").
- A PR behind `main` may merge as it is. Update it
  (`gh api -X PUT "repos/<owner>/<repo>/pulls/<n>/update-branch"`, the PR's
  base repository) only when `main` changed what it touches (a template, a
  workflow, a required check), then merge after its CI. Never update a
  merge-queue PR by hand: enable auto-merge and the queue tests it on the
  latest `main` (CONTRIBUTING "Merge when CI is green"). Never force-push a
  branch someone else pushed. A behind `bot/release` PR: dispatch the release
  `bump` again.
- **Settings are code.** Settings, rulesets, required checks and the Actions
  allowlist change only by a PR to the repo's `[settings]` in
  `.github/org-sync.toml` or to `templates/rulesets/` in
  `swarm-routing/.github`, never in the UI or by a direct API write. A
  rulesets change applies on merge, a `[settings]` change on its push through
  the org-managed `settings-apply.yml` (swarm-routing/.github#569). A required
  check runs on every PR (no `paths:` filter; skip work inside a gate job) and
  is named exactly as its check run. A new third-party action goes into
  `defaults.json` `selected_actions` (`templates/rulesets/`) in swarm-routing/.github
  before or with the workflow that uses it, or `repo-settings` refuses the repo.
<!-- org-sync:end git-workflow -->

<!-- org-sync:begin skills -->
## Agent skills

The org's procedures ship as the Claude Code plugin **`swarm-routing`**
([`swarm-routing/skills`](https://github.com/swarm-routing/skills)), which this
repository's `.claude/settings.json` enables; other agents install the same
skills with `npx skills add swarm-routing/skills` ([skills.sh](https://skills.sh)).
A skill is the procedure; its script does the work without it (golden rule 9),
so an agent without the skill starts from the script. Plugin missing? Run
`claude plugin marketplace update swarm-routing` and start a new session.

| Task | Script (any agent; in `swarm-routing/.github` unless named) | Skill |
|---|---|---|
| Bring a repository onto the org templates, or fix drift | `tools/org-sync/org_sync.py` | `org-repo` |
| Write or review a protocol's paper-fidelity sheet (`docs/fidelity.md`) | `tools/fidelity/fidelity.py` | `fidelity-sheet` |
| Check a diff against the org golden rules before a PR or review | `tools/protocol-review/check_invariants.py` | `protocol-review` |
| Bring the README, AGENTS/CLAUDE/CONTEXT and docs/ to the org standard | `tools/docs-review/check_docs.py` | `docs-review` |
| Find new papers on a topic, or confirm a reference (free sources only) | `tools/lit-search/lit_search.py` | `lit-search` |
| Write or review docs/references.bib (every paper and org release relied on, confirmed from its record) | `tools/fidelity/fidelity.py` (bib), `tools/zenodo/zenodo.py` | `references` |
| Take open pull requests from review to merge | `tools/pr-status/pr_status.py` | `pr-shepherd` |
| Measure what the agent files cost a session, or where its tokens went | `swarm-routing/skills` `tools/token-audit/token_audit.py` | `token-audit` |
| Register for the OpenSSF Best Practices badge, or check the answers | `cmd/bestpractices` (Go) | `bestpractices` |
| Check or bump the release a repository builds on (`swarm-core.lock`, `ns3-tools.lock`) | `tools/checks/release_lock.py`, `tools/checks/check-swarm-core-pin.py` | `dependency-bump` |
| Repair or add a port of the org's vcpkg registry | `swarm-routing/vcpkg-registry` `tools/port_bump.py` | `vcpkg-port` |
| Cut a release on the maintainer's request, and its aftercare | `tools/release/release_check.py`, `tools/zenodo/zenodo.py` | `release` |
| Run a benchmark campaign from a plan | `swarm-routing/sim-tools` `python/ns3_tool/campaign.py` | `ns3-campaign` |
| Record a reviewed SonarQube Cloud false positive or accepted finding | `tools/sonar-triage/sonar_triage.py` | `sonar-triage` |
| Coordinate workers across repositories (tickets, PRs, handoffs) | `tools/issues/handoff.py`, `tools/status/status.py`, `tools/issues/criteria.py` | `orchestrate` |

A skill only this repository uses lives in its own `.claude/skills/`; one two
repositories need moves to the plugin. Skills that file, cite and extract
papers stay in the maintainer's private library; a public skill may point to
them, never carry their content.
<!-- org-sync:end skills -->

<!-- org-sync:begin agent-defaults -->
## Working defaults

Condensed from [andrej-karpathy-skills](https://github.com/forrestchang/andrej-karpathy-skills).

- **Assumptions:** state the ones that matter. Ask only when the choice
  belongs to the maintainer (a default, a published number, a cell, the
  scope), with your recommendation and its reason, never the options alone.
  Otherwise pick the sensible option, say which, and keep going: long
  unattended runs, like campaigns, depend on that.
- **Simplicity:** the least code that solves the task. No speculative
  features, configurability or abstractions for one use.
- **Surgical diffs:** every changed line traces to the request. Match the
  surrounding style. Mention unrelated dead code rather than deleting it, and
  remove only the orphans your own change created. Update the doc or ADR of a
  documented decision you change.
- **Verifiable goals:** a bug gets a reproducing test first; a refactor passes
  before and after. Finish when the check passes, not when the code looks right.

## Session habits

- **Handoffs are always a ticket**: work in flight at a session's end, or a
  handoff asked for, is an issue from the *Handoff* template (label
  `handoff`), never a file in the repo; a session continuing a handoff
  updates that issue. Continued work starts from the newest open `handoff`
  issue for it, a new task from the request; close the issue, and any older
  one it superseded, when its work is done ([AntHocNet ADR-0013](https://github.com/swarm-routing/AntHocNet/blob/main/docs/adr/0013-track-bugs-and-findings-as-issues.md) item 5).
- **Attach only the repositories the task needs**: every request loads each
  attached repository's agent files.
- **Start from the record, not from memory:** the matching `handoff` issue,
  then the issue's acceptance criteria, then `main`. Check a claim against its
  source before it goes into an issue or a PR.
- **Script what repeats**: a check or lookup run more than a few times
  becomes a script in `tools/` that prints a summary; read the verdict, not
  the raw data (AntHocNet ADR-0014).
- **Automate what can be automated** (org CONTRIBUTING invariant 8): a step
  stays manual only when no API or permission exists for it, or the
  maintainer reserves the decision; list it in swarm-routing/.github#568.
- **Measure before cutting or adding agent text** with the `token-audit`
  skill (`swarm-routing/skills` `tools/token-audit/token_audit.py`). MCP
  servers, plugins, token habits and the long form of each pitfall below:
  [`docs/agents.md`](https://github.com/swarm-routing/.github/blob/main/docs/agents.md)
  in swarm-routing/.github (ADR-0005).

## Response style — caveman (token economy)

Answer in tight, low-filler prose: no hedging, pleasantries or preamble; same
information, fewer output tokens. **The record stays full:** code, commands,
paths, error text and benchmark numbers byte-for-byte, and commit messages,
PR bodies, ADRs, `docs/` and issue threads detailed (AntHocNet's AC_BE_NQOS /
A2 investigation was recoverable only from thorough threads). Caveman the
chat, not the record.

## Agent pitfalls

- **Before every push, run `make check`** (none: the "Build & verify"
  commands; `make pre-push TITLE='…'` where it exists) **and check the PR
  title** (Git workflow): a skipped step costs a CI round
  (swarm-routing/.github#586).
- `gh api … -F body=@file` reads the file; `-f body=@file` posts the literal
  text `@file`.
- When the permission system refuses a command (a merge, say), stop and report
  it. Never retry it another way, and never ask another agent to run it.
- Edit files with the editor tools, never a shell heredoc or `sed -i`, and
  touch one repository per command (swarm-routing/.github#578).
- Stage files by name, never `git add -A`; keep build output in `.gitignore`
  (swarm-routing/.github#644).
- A Go test reads only files under `cmd/` or `internal/` (`testdata/`)
  (swarm-routing/.github#587).
- Clean up only your own directory, never a shared one
  (swarm-routing/.github#644).
- Search an output the harness saved to a file (`grep`, `head`, `sed -n`),
  never read it whole; wait on a PR with `pr_status.py wait` or `wait
  --merged`, not by subscribing to its activity (swarm-routing/.github#794).
- A PR body's `Closes #N` closes the issue on merge; write `Part of #N` while
  acceptance criteria remain open.
- Before saying a tool or check is missing, look at `main` (`git fetch`,
  `origin/main`), not a stale local checkout.
- Write another repository's issue in full, `swarm-routing/<repo>#N`, also in
  a list or range: a bare `#N` links to the repository the text is in
  (swarm-routing/.github#277). An ns-3 item is its GitLab URL (or link text
  `nsnam/ns-3-dev#N`); text bound for ns-3's GitLab names ours by full GitHub
  URL (CONTRIBUTING "ns-3 bugs (RCAPA)").
- An issue called done in `ROADMAP.md` or an AGENTS.md is not evidence: read
  its acceptance criteria (swarm-routing/.github#274).
- Change text inside `org-sync:begin/end` markers only through
  `swarm-routing/.github` `templates/`, then org-bot's refresh PRs; never add
  such commits to an unrelated PR (swarm-routing/.github#236).
- With a merge queue, merge by enabling auto-merge (squash); a direct merge is
  refused (HTTP 405). Only the required checks (`rules/branches/main`) gate
  a merge; a report-only check (`codecov/patch`, Sonar) is triaged, not
  waited on. Merge an outside contributor's PR only after `dco` passed on its
  head, and never push to it (swarm-routing/.github#288; CONTRIBUTING "Merge
  when CI is green").
- `review / coderabbit` is required (swarm-routing/.github#294), so
  auto-merge may go on (outsiders: after `dco`); verify each thread, then
  fix or answer it, then resolve (CONTRIBUTING "AI review
  findings"). Thread-free: `pulls/N/comments` and the reviews show none.
  Where not required, wait with `pr_status.py gate REPO#N`
  (swarm-routing/.github#238).
- Never add a `Signed-off-by` trailer, for the maintainer or anyone else.
- Never delete a stale branch or ask the maintainer to: org-bot's daily
  `branch-sweep` does (swarm-routing/.github#595).
- Releases are cut on request only, once the version's `release:vX.Y.Z`
  issues and its ladder exit criteria are done; never approve a gated publish;
  recover a failed publish with "Re-run all jobs"; read a DOI from Zenodo,
  never type it; never dispatch the site's `release-sync.yml` by hand
  (swarm-routing/.github#571).
- Cite a paper by its `https://doi.org/<DOI>` link, read from its record
  (`lit-search`), or a DOI-less work by its publisher's page; never point into
  or name the private paper library.
- Never dismiss a security alert or handle a leaked secret: both are the
  maintainer's; review `security-autofix.yml`'s PRs like any other
  (swarm-routing/.github#629).
- A suspected bug gets its RCAPA ticket before any investigation, pausing
  other work: ns-3 in swarm-routing/sim-tools, a published-library
  regression in its repository. Open it with swarm-routing/.github
  `tools/rcapa/rcapa.py open` (the API sets no form labels), log each step
  (`rcapa.py log`). Workarounds link the ID; upstream reports go only through
  swarm-routing/ns3-upstream-report; `git tag --contains` decides, never
  memory (CONTRIBUTING "RCAPA"; swarm-routing/.github#952).
- Coordination (swarm-routing/.github#1140): tags by `campaign-tag.yml`
  (maintainer; orchestrator: reviewed frozen plans), no REST `git/refs`
  write (use `git push`); say "needs <repo>" first; reply to `@parent`;
  tick boxes, then close; a post-merge review: a normal "do not merge" PR.
<!-- org-sync:end agent-defaults -->

## Where to look

| You want to… | Go to |
|--------------|-------|
| The arm being promoted (GPL-2.0-only) | AntHocNet `ns3/baselines/adaptive/model/ara-routing-protocol.{h,cc}`, AntHocNet #586 (closed) |
| Shared primitives | `swarm-routing/ns3-swarm-core` |
| Benchmark against AODV/OLSR/AntHocNet | `swarm-routing/ns3-tools` arenas, results into `swarm-routing/benchmarks` |
| The org's invariants, labels, issue shape | [`swarm-routing/.github` CONTRIBUTING.md](https://github.com/swarm-routing/.github/blob/main/CONTRIBUTING.md) |
| The reference implementation and its history | [`swarm-routing/AntHocNet`](https://github.com/swarm-routing/AntHocNet) (`AGENTS.md`, `CONTEXT.md`, `docs/adr/`) |
| Know which release a piece of work serves, or why something is not planned | [`docs/roadmap.md`](docs/roadmap.md): the release ladder v0.2.0 → v1.0.0, exit criteria, non-goals; issues carry `release:` labels |
| Pick up open work | this repo's issues — highest open `priority:P*` first; newest open `handoff` issue for work in flight |
