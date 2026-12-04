## v1.0.0 (2026-12-04)
### Release status

v1.0.0 freezes ARA's wire format and its API (#83). From this release on, the ant header's wire format, as `docs/wire-format.md` describes it at the tag, and the `core/` and ns-3 module surface recorded in `docs/api-surface.txt` change only under `docs/api-policy.md`: a breaking change is a new major. Of the three gates of org golden rule 6, two are passed: the fidelity sheet against its sources (`docs/fidelity.md`) and the per-PR delivery smoke. The anchor is closed by written infeasibility verdicts, not a pass. Neither the 2002 anchor (`docs/benchmarks/v0.2.0-anchor.md`) nor the 2003 anchor (`docs/benchmarks/v0.3.0-anchor.md`) reproduces its paper's delivery trend against AODV. Both pass routing load. ARA's numbers are therefore not presented as a reproduction of either paper. The ant header reserves no room for authentication. Security comes in a later release, planned for every protocol of the org (swarm-routing/.github#272). A secure profile that changes the wire format takes a new version byte (org rule 3) and is a new major of ARA (maintainer decision 2026-12-04, #83). It builds on the latest swarm-core release, the one `swarm-core.lock` names at the tag. It ships `core/` (MIT OR GPL-2.0-only, with `core/LICENSE`), the ns-3 contrib module `ara` (`ns3/`, GPL-2.0-only) and `docs/`, as they stand on `main` at the release commit.


### Feat

- **protocol**: backtrackWithoutTrail, a default-off switch: a relay with no trail tells the source (#376)
- **tools**: generate and check the api record of the v1.0.0 api policy (#369)

### Fix

- **adapter**: key duplicate detection by fragment offset, so a fragment is no loop (#372)

## v0.5.0 (2026-11-30)

### Feat

- **core**: deterministicmath on by default (#356)
- **core**: deterministic math behind a default-off switch (#354)

## v0.4.0 (2026-11-29)

### Feat

- **core**: const readers for the trail table (#347)
- **core**: the 2003 minimum pheromone value behind a default-off switch (#336)

## v0.3.0 (2026-11-26)

### Feat

- **bench**: pre-register the 2003 anchor, anchor-2003.yaml (#298)
- **bench**: a campaign feeder with a dependency guard, and a local perf run (#293)
- **core**: lazy per-row pheromone decay behind a default-off switch (#286)
- **core**: data sent as the FANT behind a default-off switch (#280)
- **core**: clear and restart on node shutdown, crash and start (#281)
- **ns3**: prioritized ants and flagged data behind a default-off switch (#274)
- **core**: one more try on a failed link behind a default-off switch (#269)
- **core**: flooded BANTs behind a default-off switch (#266)
- **core**: statistical path selection behind a default-off switch (#264)

### Fix

- **bench**: feed.py stops when a freeze: true plan is dispatched unfrozen (#299)
- **bench**: feed.py prints each round as it happens (#295)
- **core**: a reset drops the FANT relays scheduled before it (#291)
- **bench**: check_plan_deps compares the lock with the adapter's own lock (#290)
- **make**: core-test builds each swarm-core source in its own directory (#203)

### Perf

- non-allocating ant header path and cancellable discovery timeouts (#284)

## v0.2.1 (2026-11-16)

### Feat

- **core**: take swarm-core from its vcpkg port (manifest mode), the pilot of swarm-routing/.github#489 (#176)
- **release**: each release opens the ara-core port pr in swarm-routing/vcpkg-registry (#170)
- **core**: core/ installs as the cmake package ara-core, for its vcpkg port (#168)
- **core**: build core/ at C++23, the standard of the ns-3 release the org supports (#160)
- **core**: consume swarm-core by release: swarm-core.lock, URL + URL_HASH, ns-3 dependencies on tags with a canary on main (#159)
- **bench**: pre-register the q sweep, 0.1 against 0.9 (#142)
- **ns3**: core::Config's fields as ns-3 attributes, defaults read from the core (#134)

### Fix

- **bench**: check_plan_deps.py reads only plans and cells inside the repository (#131)

## v0.2.0 (2026-11-13)
### Release status

v0.2.0 is the gated release, and its anchor **misses**. Of the three gates of org golden rule 6 it clears two: the fidelity sheet against its source, Güneş, Sorges & Bouazizi, IWAHN 2002 (<https://doi.org/10.1109/icppw.2002.1039715>; `docs/fidelity.md`), and the per-PR delivery smoke. The third, the anchor on that paper's trend against AODV, misses: ARA's routing load is below AODV's at every pause time, but its delivery is below AODV's at pause 0 and 30 s, so both gated PDR checks fail (`docs/benchmarks/v0.2.0-anchor.md`; maintainer decision 2026-11-13 on #5). Org rule 6 counts a comparator's numbers only after its three gates, so v0.2.0 ships with that written infeasibility verdict, and its delivery numbers are not presented as a reproduction of the paper. The next anchor is the 2003 version's, a different source with its own trend (#27, #125, v0.3.0). It ships `core/` (MIT OR GPL-2.0-only, with `core/LICENSE`), the ns-3 contrib module `ara` (`ns3/`, GPL-2.0-only) and `docs/`, as they stand on `main` at the release commit; the anchor's raw cells are in the repository at the tag, under `results/cells/`.


### Feat

- **core**: a default-off switch that holds data while its discovery runs (#112)
- **ns3**: the adapter carries out duplicate errors and route-failure backtracking (#98)
- **bench**: the anchor plan, the paper trend as a paired campaign (#97)
- **core**: duplicate errors and route-failure backtracking (#96)
- **bench**: benchmark pipeline: a caller of the reusable cell and the change-test smoke plan (#93)
- **observer**: report through swarm-core's router observer (#54)

### Fix

- audit follow-ups (a plan-dependency check for the anchor, the dedup lifetime, stale status text) (#111)

### Perf

- **core**: age() lists only the entries about to expire (#94)
- **core**: read pheromone rows without entries() copies (#92)

## v0.1.0 (2026-11-11)
### Release status

v0.1.0 is cut before the comparator gates (maintainer decision 2026-11-10). It has **not** cleared the three gates of org golden rule 6 (a fidelity sheet from its source, the per-PR delivery smoke, and an anchor reproducing the source's own trend). The anchor is pending. No result from this release counts as a benchmark number, and it does not enter the benchmarks suite until a release clears the gates; that gated release is proposed as v0.2.0 (swarm-routing/.github ROADMAP "Releases"). It ships `core/` (MIT OR GPL-2.0-only, with `core/LICENSE`), the ns-3 contrib module `ara` (`ns3/`, GPL-2.0-only) and `docs/`, as they stand on `main` at the release commit.


### Feat

- **core**: route maintenance by data, Δϕ toward both ends on every hop (#44)
- **ns3**: the ara contrib module on swarm-core: codec, adapter, helper, arm, tests (#40)
- **core**: route discovery on swarm-core: fant/bant, trails, evaporation, retries (#33)
