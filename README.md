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

ARA, the Ant-Colony-Based Routing Algorithm (Güneş, Sorges & Bouazizi, 2002),
as a standalone protocol: a simulator-agnostic `core/` and the ns-3 contrib
module `ara` on
[`swarm-core`](https://github.com/swarm-routing/ns3-swarm-core). **Status:**
the org's Phase 3; the three slices of `core/` (route discovery, route
maintenance by data, duplicate errors with route-failure backtracking) run in
ns-3 as the module `ara` (header codec, adapter, helper, example,
`test.py -s ara`, and the `ara` arm of ns3-tools' `routing-compare`). The
anchor ([#5](https://github.com/swarm-routing/ARA/issues/5)) **misses**: ARA's
routing load is below AODV's, its delivery is not above it, and the written
infeasibility verdict is [docs/benchmarks/v0.2.0-anchor.md](docs/benchmarks/v0.2.0-anchor.md).

**Release status:** the first release, v0.1.0, comes before the comparator gates (maintainer decision 2026-11-10): it has **not** cleared them (org golden rule 6: fidelity sheet, per-PR delivery smoke, anchor). No number from v0.1.0 counts as a benchmark result. v0.2.0 (2026-11-13, Zenodo version DOI [10.5281/zenodo.24202635](https://doi.org/10.5281/zenodo.24202635)) is the release with the gates run: the anchor missed, and it ships with the written infeasibility verdict ([docs/benchmarks/v0.2.0-anchor.md](docs/benchmarks/v0.2.0-anchor.md)), so ARA's delivery against AODV is not presented as a reproduction of the paper. Releases are cut by [`release.yml`](https://github.com/swarm-routing/ARA/blob/main/.github/workflows/release.yml) and listed under [Releases](https://github.com/swarm-routing/ARA/releases).

To use it: [docs/install.md](docs/install.md) (the vcpkg port `ara-core`, the ns-3 module).
To work on it, open the repository as a dev container (GitHub Codespaces, VS Code):
it builds the module and runs its tests
([how](docs/development.md#docker-and-dev-containers)).

How to work here, for people and AI agents alike: [AGENTS.md](AGENTS.md) has
the rules and how to build and verify; the org conventions are in
[CONTRIBUTING.md](https://github.com/swarm-routing/.github/blob/main/CONTRIBUTING.md).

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
