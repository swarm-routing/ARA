# ARA

<!-- org-sync:begin badges -->
| Group | Badges |
| --- | --- |
| Build | [![CI](https://github.com/swarm-routing/ARA/actions/workflows/ns3.yml/badge.svg)](https://github.com/swarm-routing/ARA/actions/workflows/ns3.yml) [![Built on: ns3-dev](https://img.shields.io/badge/built%20on-ns3--dev%20image-blue?logo=docker)](https://github.com/orgs/swarm-routing/packages/container/package/ns3-dev) |
| Quality | [![Quality Gate Status](https://sonarcloud.io/api/project_badges/measure?project=swarm-routing_ARA&metric=alert_status)](https://sonarcloud.io/summary/new_code?id=swarm-routing_ARA) [![Bugs](https://sonarcloud.io/api/project_badges/measure?project=swarm-routing_ARA&metric=bugs)](https://sonarcloud.io/summary/new_code?id=swarm-routing_ARA) [![Security Rating](https://sonarcloud.io/api/project_badges/measure?project=swarm-routing_ARA&metric=security_rating)](https://sonarcloud.io/summary/new_code?id=swarm-routing_ARA) [![Maintainability Rating](https://sonarcloud.io/api/project_badges/measure?project=swarm-routing_ARA&metric=sqale_rating)](https://sonarcloud.io/summary/new_code?id=swarm-routing_ARA) [![codecov](https://codecov.io/gh/swarm-routing/ARA/branch/main/graph/badge.svg)](https://codecov.io/gh/swarm-routing/ARA/tree/main) [![CodeRabbit Pull Request Reviews](https://img.shields.io/coderabbit/prs/github/swarm-routing/ARA?utm_source=oss&utm_medium=github&utm_campaign=swarm-routing%2FARA&labelColor=171717&color=FF570A&link=https%3A%2F%2Fcoderabbit.ai&label=CodeRabbit+Reviews)](https://coderabbit.ai) |
| Release | [![Release](https://img.shields.io/github/v/release/swarm-routing/ARA?sort=semver&cacheSeconds=1800)](https://github.com/swarm-routing/ARA/releases) [![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.24125198.svg)](https://doi.org/10.5281/zenodo.24125198) [![Cite](https://img.shields.io/badge/cite-CITATION.cff-blue)](CITATION.cff) [![Licence: GPL-2.0-only, core/ tools/ MIT OR GPL-2.0-only](https://img.shields.io/badge/licence-GPL--2.0--only%2C%20core%2F%20tools%2F%20MIT%20OR%20GPL--2.0--only-blue)](LICENSING.md) |
| Trust | [![OpenSSF Scorecard](https://api.securityscorecards.dev/projects/github.com/swarm-routing/ARA/badge)](https://scorecard.dev/viewer/?uri=github.com/swarm-routing/ARA) [![OpenSSF Best Practices](https://www.bestpractices.dev/projects/16812/badge)](https://www.bestpractices.dev/projects/16812) |
| Stack | [![C++23](https://img.shields.io/badge/C%2B%2B-23-blue?logo=cplusplus)](AGENTS.md) [![Runs on ns-3](https://img.shields.io/badge/runs%20on-ns--3-informational)](https://www.nsnam.org) |
| Community & docs | [![Colony Arena: ARA](https://img.shields.io/badge/Colony%20Arena-project%20page-orange)](https://swarm-routing.github.io/projects/ARA/) [![Open RCAPA](https://img.shields.io/github/issues/swarm-routing/ARA/rcapa?label=open%20RCAPA&color=blue)](https://github.com/swarm-routing/ARA/blob/main/docs/rcapa/README.md) [![Conventional Commits](https://img.shields.io/badge/Conventional%20Commits-1.0.0-yellow)](https://www.conventionalcommits.org) |
<!-- org-sync:end badges -->

ARA is a routing protocol for mobile ad hoc networks modelled on foraging ants, from [Güneş, Sorges and Bouazizi, 2002](https://doi.org/10.1109/icppw.2002.1039715): a node floods ants only when it has data and no route, the ants lay pheromone trails, and the data itself keeps the trails alive.
This repository implements the 2002 version as a simulator-free `core/` (C++23) and the ns-3 module `ara`, on [`swarm-core`](https://github.com/swarm-routing/swarm-core). Features of the authors' [2003 revision](https://doi.org/10.1007/978-0-387-35703-4_9) are switches, off by default.
It is for researchers who study or compare ad hoc routing protocols, and for anyone who wants to embed the algorithm without a simulator.

## Status

- **Released:** v1.0.0 (2026-12-04). The ant header's wire format and the public API of `core/` and the ns-3 module are frozen ([docs/api-policy.md](docs/api-policy.md)). v0.1.0 came before the org's gates: no number from it counts as a benchmark result.
- **Works:** route discovery, route maintenance by data, loop prevention, and going back to the previous hop when a link fails.
- **Do not cite ARA's delivery here as a reproduction of the papers.** Both report a delivery that this implementation does not reach against ns-3's AODV: the 2002 paper has ARA above AODV at high mobility, the 2003 chapter about equal. Both runs were registered beforehand; ARA minus AODV over 20 paired seeds with nodes that never pause (95 % CI, percentage points of delivered packets):

  | Configuration | Paper | Here | Verdict |
  |---|---|---|---|
  | 2002: every 2003 switch off | above AODV | −12.61 [−15.32, −9.90] | [missed](docs/benchmarks/v0.2.0-anchor.md) |
  | 2003: five of its switches on | about equal | −14.71 [−17.31, −12.11] | [missed](docs/benchmarks/v0.3.0-anchor.md) |

  Both ran with `DeterministicMath` off, today on by default; the verdict pages list every setting. The other half of the papers' result does hold: ARA's routing load is below AODV's in both runs, at every pause time.
- **Not implemented:** the 2003 version's MAC-Tap, which the chapter does not specify.

The plan: [docs/roadmap.md](docs/roadmap.md).

## Quick start

With `git`, `make` and Docker on Linux x64, simulate 20 moving nodes with five data flows in ns-3:

```bash
git clone https://github.com/swarm-routing/ARA.git && cd ARA
make swarm-adapter   # clones the ns-3 module swarm-core next to this checkout, at the pinned release
docker run --rm -v "$PWD:/src/ara:ro" -v "$PWD/../swarm-adapter-ns3:/src/swarm-adapter-ns3:ro" \
    ghcr.io/swarm-routing/ns3-dev:latest-debug \
    ns3-build-contrib --run "ara-example --seed=1" swarm-core=/src/swarm-adapter-ns3 ara=/src/ara/ns3
```

After the build it prints the packets sent and received per flow, and a total, the same on every run with the same seed:

```text
##FLOW## src=10.1.0.1 dst=10.1.0.20 tx=54 rx=52
##FLOW## src=10.1.0.2 dst=10.1.0.19 tx=53 rx=51
##FLOW## src=10.1.0.3 dst=10.1.0.18 tx=52 rx=50
##FLOW## src=10.1.0.4 dst=10.1.0.17 tx=51 rx=0
##FLOW## src=10.1.0.5 dst=10.1.0.16 tx=50 rx=38
##TOTAL## protocol=ara nodes=20 flows=5 tx=260 rx=191 pdr=0.7346 fants=191 bants=27
```

Installing it, `core/` without ns-3 included: [docs/install.md](docs/install.md). Building, testing and the comparison harness: [docs/development.md](docs/development.md). The repository also opens as a dev container (GitHub Codespaces, VS Code) that builds the module and runs its tests ([how](docs/development.md#docker-and-dev-containers)).

## How it works

```mermaid
sequenceDiagram
    participant S as Source
    participant A as Relay A
    participant D as Destination
    S->>A: forward ant, a broadcast
    A->>D: forward ant, relayed once: trail back to S
    D-->>A: backward ant
    A-->>S: backward ant, on the same path: trail to D
    S->>A: data
    A->>D: data: strengthens the trail in both directions
```

**Finding a route.** A source with no trail floods a forward ant. Each node relays it once and notes the neighbour it came from as a trail to the source, stronger the fewer hops the ant has made. The destination answers with a backward ant, which lays the trail to the destination on its way back.

**Keeping it.** There are no periodic control packets. Each node sends data to the neighbour with the most pheromone for the destination, and each data packet adds pheromone in both directions. All pheromone fades with time, so trails nobody uses disappear.

**When a link fails,** the node tries its next trail to the destination. If it has none, it sends the packet back to the node it came from, which tries its own, up to the source. A packet that returns to a node it has already visited goes back marked as a duplicate, and the sender drops that trail.

Every mechanism against its paper section, and each deviation: [docs/fidelity.md](docs/fidelity.md).

## Configuration

Every protocol constant and switch is an ns-3 attribute of `ns3::ara::RoutingProtocol`. The ones a first user changes:

- `BufferDuringDiscovery` (default `false`): hold data while a route is being looked for. Off, it is dropped, which is this repository's choice: the 2002 version sent the first packet inside the forward ant, a switch of its own here (`DataAsFant`).
- `EvaporationRate` (default `0.1`): the share of its pheromone a trail loses per `EvaporationPeriod` (default 1 second).
- `StatisticalPathSelection` (default `false`): spread data over all trails in proportion to their pheromone, as in the 2003 version, instead of always using the strongest.
- `MaxDiscoveryRetries` (default `2`): how often an unanswered forward ant is sent again, while data for that destination keeps coming.

The Quick start's run with data held during discovery, from the same directory:

```bash
docker run --rm -v "$PWD:/src/ara:ro" -v "$PWD/../swarm-adapter-ns3:/src/swarm-adapter-ns3:ro" \
    ghcr.io/swarm-routing/ns3-dev:latest-debug \
    ns3-build-contrib --run "ara-example --seed=1 --ns3::ara::RoutingProtocol::BufferDuringDiscovery=true" \
    swarm-core=/src/swarm-adapter-ns3 ara=/src/ara/ns3
```

Every parameter, with its default and source: [docs/configuration.md](docs/configuration.md).

## Documentation

| Page | What it answers |
|---|---|
| [docs/README.md](docs/README.md) | The map of the pages. |
| [docs/architecture.md](docs/architecture.md) | The layers, the classes, and a packet's way through them. |
| [docs/configuration.md](docs/configuration.md) | Every parameter: default, unit, range, source. |
| [docs/fidelity.md](docs/fidelity.md) | What matches the papers, every deviation, every value. |
| [docs/benchmarks.md](docs/benchmarks.md) | Each registered run and its verdict. |
| [docs/wire-format.md](docs/wire-format.md) | The ant header, byte by byte. |
| [docs/install.md](docs/install.md) | Installing it: the vcpkg port `ara-core` and the ns-3 module. |
| [Class documentation](https://swarm-routing.github.io/ARA/api/) | Every public class, port and function. |
| [Project page](https://swarm-routing.github.io/projects/ARA/) | The project on the org's site. |

How to work here, for people and AI agents alike: [AGENTS.md](AGENTS.md).

<!-- org-sync:begin citing -->
## Releases & citing

Versions follow [SemVer](https://semver.org) ([CHANGELOG.md](CHANGELOG.md)). Each release is listed under [Releases](https://github.com/swarm-routing/ARA/releases), built by the org's release workflow and archived on [Zenodo](https://zenodo.org) with its own DOI.

To cite this repository, use the “Cite this repository” button (from [CITATION.cff](CITATION.cff)):

| DOI | resolves to |
|---|---|
| [`10.5281/zenodo.24125198`](https://doi.org/10.5281/zenodo.24125198) | **concept DOI**: always the latest release. This is the badge above, and the right citation when you mean this project. |

Each release also has its own **version DOI**, listed on [its Zenodo record](https://doi.org/10.5281/zenodo.24125198): cite that one when you reproduce a number measured at that release.

Please also cite the work it builds on:

- M. Gunes, U. Sorges, I. Bouazizi, *ARA-the ant-colony based routing algorithm for MANETs*, Proceedings. International Conference on Parallel Processing Workshop, pp. 79–85, 2002, [doi:10.1109/icppw.2002.1039715](https://doi.org/10.1109/icppw.2002.1039715). The algorithm this repository implements; docs/fidelity.md maps each of its sections to the code and marks the repository choices.
- D. H. Joppi, *ns3-swarm-core*, 2026, [doi:10.5281/zenodo.24138628](https://doi.org/10.5281/zenodo.24138628). The shared swarm-routing primitives core/ builds on (pinned by release: swarm-core.lock) and the ns-3 glue the ara module derives from.

What this implementation reproduces from its sources, and every deliberate deviation, is in [docs/fidelity.md](docs/fidelity.md).

Using it in your work? Contributions are welcome, and citing the DOI helps just as much.
<!-- org-sync:end citing -->

<!-- org-sync:begin develop -->
## Develop

New here? [docs/development.md](docs/development.md) is the developer guide:
the tools to install, how to get the code and its dependencies, how to
build, test, run and lint it, the Docker images, what CI checks and how to
read a red run. How changes are proposed, reviewed and released is the org's
[CONTRIBUTING.md](https://github.com/swarm-routing/.github/blob/main/CONTRIBUTING.md).
Where this repository sits among the org's layers and hosts:
[the org's architecture](https://github.com/swarm-routing/.github/blob/main/docs/architecture.md).
Whether a regression here gets an RCAPA (root cause analysis with corrective
and preventive actions), and how: [docs/rcapa/README.md](docs/rcapa/README.md).
<!-- org-sync:end develop -->

## Epics

<!-- epics:begin -->
<!-- Generated by swarm-routing/.github tools/epics/epics.py from the issues labelled `epic`; edit the issues, then re-run it. -->

What is planned and in progress here: the issues labelled [`epic`](https://github.com/swarm-routing/ARA/issues?q=label%3Aepic). An epic's open sub-issues carry a `priority:*` and a `model:*` label, so a contributor or an AI agent can pick one up ([how issues work](https://github.com/swarm-routing/.github/blob/main/CONTRIBUTING.md#issues)). The whole org's plan: the [roadmap](https://github.com/swarm-routing/.github/blob/main/ROADMAP.md#epics).

| Epic | Status | Sub-issues closed |
|------|--------|-------------------|
| [#173](https://github.com/swarm-routing/ARA/issues/173) developer experience: a newcomer can build, test and contribute from the docs alone | In progress | 2 / 3 |

<details><summary>Closed: 1 epic</summary>

| Epic | Closed |
|------|--------|
| [#3](https://github.com/swarm-routing/ARA/issues/3) ARA as a standalone hexagonal protocol (Phase 3) | Done 2026-12-25 |

</details>

<!-- epics:end -->

## Licence

See [LICENSING.md](LICENSING.md).
