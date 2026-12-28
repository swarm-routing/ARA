# API and deprecation policy

**Status: accepted on 2026-12-01; binding from the v1.0.0 release.** v1.0.0
freezes the wire format and the `core/` API "with a deprecation policy"
([#83](https://github.com/swarm-routing/ARA/issues/83); the v1.0.0 row of the
[roadmap](roadmap.md)). This page is that policy
([#340](https://github.com/swarm-routing/ARA/issues/340); the maintainer's
[decision](https://github.com/swarm-routing/ARA/issues/340#issuecomment-7296872973)
accepting [the recommendations](https://github.com/swarm-routing/ARA/issues/340#issuecomment-7296493600)):
what ARA promises its consumers from v1.0.0 on, how the promise is versioned,
and how an API is retired. The freeze itself is the v1.0.0 release, cut on
the maintainer's request only; until it ships, the 0.x rule at the end is the
one in force. The model is swarm-core's own policy
(swarm-routing/swarm-core `docs/api-policy.md`), which ARA builds on.

The consumers today: the ns-3 module in this repository (the adapter on
`core/`), swarm-routing/ns3-tools' harness (the `ara` arm of `routing-bench`),
swarm-routing/benchmarks (released runs), and any project that takes `core/`
as the CMake package `ara-core`.

## What the API is

Everything a consumer can name or observe without reading ARA's sources:

| Part | What is covered |
|---|---|
| `core/` public headers | The three headers the package installs (`core/CMakeLists.txt`, the install rules): `ara-ant.h`, `ara-config.h`, `ara-router.h`. The names in namespace `ara::core` (`AntType`, `AntMessage`, `kAntWireVersion`, `kAntWireSize`, `kAntKindNames`, `writeAnt`, `encodeAnt`, `decodeAnt`; `Config`; `Router`, `AntDecision`, `DataKey`, `FailureDecision`), their signatures, and the behaviour each header's comments document: the comments are the contract. `Router`'s whole public interface is covered, not only what the ns-3 adapter calls: the const readers `forEachTrail`, `peekNextHop` and `pendingDiscoveries` have an outside consumer (#346), and `discovering(dest)`, today called only by core tests, is frozen with the rest. |
| `core::Config` | Every field: its name, type, default and what the default means. Each default is sourced in [fidelity.md](fidelity.md); a switch (`bufferDuringDiscovery`, `statisticalPathSelection`, `floodBackwardAnts`, `oneRetryOnFailure`, `dataAsFant`, `lazyDecay`, `minimumPheromone`, `backtrackWithoutTrail`) is off by default; `deterministicMath` is on by default (#353). |
| The wire format | The ant header, byte by byte: [wire-format.md](wire-format.md). |
| `core/` as a CMake project | The target `ara_core` and its alias `ara::core`; installed (`ARA_CORE_INSTALL`), the package `ara-core`: `find_package(ara-core CONFIG)` gives `ara::core`, the headers under `include/ara-core/`, and a package version compatible within its major from 1.0 (`SameMajorVersion`; `SameMinorVersion` before). The vcpkg port of the same name. |
| The ns-3 module | The contrib module name `ara` and its installed headers (`ns3/CMakeLists.txt`, `HEADER_FILES`): `ara-routing-protocol.h` and `ara-helper.h`. The `TypeId` `ns3::ara::RoutingProtocol`, every attribute (name, value type, default: the core's) and the trace source `AntTx` (name and callback signature); `AraHelper`. The trace sources and services it inherits from `SwarmRoutingBase` are swarm-core's API, not this page's. |
| Default output | With every switch at its default, the same seed gives the same bytes (org rule 5): a consumer's `##RUN##` lines do not move because ARA was updated, except by a bug fix, which follows the patch rule below. |

Not API, and free to change in any release: `core/test/` (namespace
`ara::core::test`), `core/bench/`, private members, `ns3/model/ara-header.h`
(not installed; the bytes it writes are the wire format's), log output, the
`ara` arm's source in `ns3/helper/ara-bench-arms.cc`, `tools/`, the campaign
plans, CI workflows, timings and memory use. The promise is source
compatibility: a consumer rebuilds against a new minor or patch release
unchanged. Binary (ABI) compatibility is not promised.

What ARA takes from swarm-core (`swarm::core` types in its signatures:
`NodeAddress`, `Time`, the ports, `RouteAction`, `IRouterObserver`) is
swarm-core's API under swarm-core's policy. ARA's major does not have to
follow swarm-core's: a swarm-core major that changes a type in ARA's
signatures is a breaking change here too, and one that does not is a
dependency bump.

## Versions

Releases follow [SemVer](https://semver.org), read against the table above:

- **Major** (`X.0.0`): any breaking change. Removing or renaming anything in
  the table; changing a signature, a type, a `Config` field's default or its
  meaning, an attribute's name, type or default, the trace source's
  signature, the wire layout (which also bumps `kAntWireVersion`); changing
  default output on purpose.
- **Minor** (`1.Y.0`): additive changes. A new function, `Config` field,
  attribute or trace source; a new switch that is off by default and leaves
  default output byte-identical (the determinism gate and the smoke's marker
  lines, stated in its PR); a deprecation (below). `Config` grows by fields:
  the promise covers code that names the fields it sets (member access or
  designated initializers), not code that depends on the number or order of
  fields (a structured binding, positional aggregate initialization).
- **Patch** (`1.Y.Z`): fixes and documentation. A bug fix that changes output
  is still a fix, but its PR says which output moves and its changelog entry
  says so.

Two cases this repository meets often:

- **A default that moves** (a switch turned on, a constant changed) is a
  major: it changes default output on purpose. It also needs its A/B on
  identical seeds and a maintainer decision (org rule 6; the roadmap's
  non-goals), whatever the version.
- **A new default-off switch** is a minor, with its row in
  [fidelity.md](fidelity.md) in the same PR (golden rule 11).
- **What a switch does when on** is covered by these rules just as default
  output is. Changing it is a minor when default output stays byte-identical
  and the change is a documented paper reading, recorded in its
  [fidelity.md](fidelity.md) row (for example, the 2003 chapter's own floor
  value, [GS03] §4.4 in [fidelity.md](fidelity.md),
  for `minimumPheromone`, [#363](https://github.com/swarm-routing/ARA/issues/363));
  any other change to a switch's behaviour when on is a major.
- **A new wire header** (the data header of
  [#189](https://github.com/swarm-routing/ARA/issues/189), if it comes) is a
  1.x minor: it carries its own version byte and changes no ant byte
  ([wire-format.md](wire-format.md), "The v1.0.0 contract").

Commit titles drive the bump (Commitizen, `.cz.toml`): `feat:` is a minor,
`fix:` a patch, and a breaking change is marked `feat!:` / `fix!:`. A
`BREAKING CHANGE:` footer in the PR's body explains the change but does not mark
it: the squash commit on `main` takes the title, not the body.

## Deprecation

An API is retired in two steps, never one:

1. **Deprecate in a minor release.** The C++ name gets
   `[[deprecated("use <replacement>; removed in <next major>")]]`; an
   attribute or trace source is registered with ns-3's
   `TypeId::SupportLevel::DEPRECATED` and the same message. The replacement
   ships in the same release. The changelog lists it as deprecated, and the PR
   opens an issue in each consumer that uses it.
2. **Remove in a major release**, no earlier than two minor releases after
   the deprecation shipped (the window swarm-core uses: minors come days apart
   here, and consumers that take swarm-core and ARA together face one rule).

A deprecated API keeps working unchanged until it is removed: deprecation
never changes behaviour or default output. A deprecation does not break a
consumer's build at default warnings. A consumer that builds with `-Werror`
must add `-Wno-error=deprecated-declarations` beside it, as `core/` does for
its own sources (the flag is not passed on to consumers); without it, that
build fails on each deprecated name it uses.

## Before 1.0 (0.x)

Until v1.0.0, any minor release may break the API (SemVer's 0.x rule;
`major_version_zero = true` in `.cz.toml`; the package version is compatible
within its minor only). What already holds in 0.x: a wire change bumps
`kAntWireVersion` (org rule 3), no default moves without its A/B and a
maintainer decision, and a new mechanism comes behind a default-off switch.

Additions to `Router`'s public interface since the first draft (additive: no
behaviour change, the default path byte-identical), covered by the table
above:

- `forEachTrail(f)`, `peekNextHop(dest)` and `pendingDiscoveries()`
  ([#346](https://github.com/swarm-routing/ARA/issues/346)): const readers for
  an inspector. They compute what `pheromone()` and `nextHop()` would return
  now, evaporating the stored value over the elapsed time on a copy, and write
  nothing (no ageing, no timestamp, no observer report, no random draw), so a
  run watched through them is the run unwatched. `forEachTrail` skips a trail
  that ageing would drop now; `peekNextHop` is `nextHop()`'s answer, not the
  statistical draw of `statisticalPathSelection`. Covered by `test-readers.cc`.

## Decisions (2026-12-01)

The questions this page left open, as the maintainer settled them on
[#340](https://github.com/swarm-routing/ARA/issues/340#issuecomment-7296872973):

1. **The table** is the frozen surface, with `Router`'s whole public
   interface in it (`discovering(dest)` included) and the sentence on what a
   switch does when on (Versions).
2. **The deprecation window** is two minor releases (Deprecation).
3. **A generated API record and a check**, on the model of swarm-core's
   `docs/api-surface.txt` and its `api-surface` check, are built before the
   freeze, in their own PR, so v1.0.0's surface is recorded at the release
   that promises it.
4. **The data header** ([#189](https://github.com/swarm-routing/ARA/issues/189))
   is a 1.x minor, after the freeze (Versions; [#338](https://github.com/swarm-routing/ARA/issues/338)).
5. **The freeze itself** is done last, in the release, on the maintainer's
   request only: `major_version_zero = false` in `.cz.toml`, then
   `release.yml` with `mode: bump` and `increment: MAJOR`.

## References

- [roadmap.md](roadmap.md) (the v1.0.0 row), [#83](https://github.com/swarm-routing/ARA/issues/83), [#337](https://github.com/swarm-routing/ARA/issues/337).
- swarm-routing/swarm-core `docs/api-policy.md`: the model.
- [SemVer 2.0.0](https://semver.org).
