# Roadmap

The plan for ARA in one page. The live plan is this page plus the `release:`
labels below; issue state is always truer than a checked-in diagram. The ladder
was adopted by the maintainer on 2026-11-11 ("adopt the release ladder and
replace the phase-targets rule"), on the model of
[AntHocNet's roadmap](https://github.com/swarm-routing/AntHocNet/blob/main/docs/roadmap.md).
The org-wide train that orders this repository against the others is in the
[org ROADMAP](https://github.com/swarm-routing/.github/blob/main/ROADMAP.md).

## How this plan is tracked

Each issue a release gates carries that release's **`release:` label**, so
every row of this plan is a live query rather than a diagram that drifts:

| Release | Board |
|---|---|
| v0.2.0 | [`release:v0.2.0`](https://github.com/swarm-routing/ARA/issues?q=is%3Aopen+label%3A%22release%3Av0.2.0%22) |
| v0.3.0 | [`release:v0.3.0`](https://github.com/swarm-routing/ARA/issues?q=is%3Aopen+label%3A%22release%3Av0.3.0%22) |
| v0.4.0 | [`release:v0.4.0`](https://github.com/swarm-routing/ARA/issues?q=is%3Aopen+label%3A%22release%3Av0.4.0%22) |
| v0.5.0 | [`release:v0.5.0`](https://github.com/swarm-routing/ARA/issues?q=is%3Aopen+label%3A%22release%3Av0.5.0%22) |
| v1.0.0 | [`release:v1.0.0`](https://github.com/swarm-routing/ARA/issues?q=is%3Aopen+label%3A%22release%3Av1.0.0%22) |
| all epics | [`epic`](https://github.com/swarm-routing/ARA/issues?q=is%3Aopen+label%3Aepic) |

Only issues a release actually gates are labelled, one release label per
issue. Unscheduled work lands whenever it lands; the infrastructure track
rides along and never gates. Majors are reserved for breaking changes, and
1.0.0 is the stability promise.

## Release ladder

```mermaid
flowchart LR
    V01["<b>v0.1.0</b><br/>first slice<br/>(ungated)<br/>shipped 2026-11-11"]
    V02["<b>v0.2.0</b><br/>gated<br/>(anchor missed)<br/>shipped 2026-11-13"]
    V021["<b>v0.2.1</b><br/>on the frozen<br/>swarm-core v1.0.0<br/>shipped 2026-11-16"]
    V03["<b>v0.3.0</b><br/>reviewed<br/>(2003 anchor missed)<br/>shipped 2026-11-26"]
    V04["<b>v0.4.0</b><br/>const trail readers<br/>shipped 2026-11-29"]
    V05["<b>v0.5.0</b><br/>swarm-core v2.2.0,<br/>deterministic math<br/>planned"]
    V10["<b>v1.0.0</b><br/>wire + core API<br/>frozen"]

    V01 --> V02 --> V021 --> V03 --> V04 --> V05 --> V10

    style V01 fill:#e2f0ed,stroke:#0f7f70,stroke-width:2px
    style V02 fill:#e2f0ed,stroke:#0f7f70,stroke-width:2px
    style V021 fill:#e2f0ed,stroke:#0f7f70,stroke-width:2px
    style V03 fill:#e2f0ed,stroke:#0f7f70,stroke-width:2px
    style V04 fill:#e2f0ed,stroke:#0f7f70,stroke-width:2px
    style V05 fill:#fdf0d5,stroke:#b9770e,stroke-width:2px
    style V10 fill:#f6dede,stroke:#c0392b,stroke-width:2px
```

Green is shipped; amber is planned. v0.1.0 shipped on 2026-11-11 ([release
v0.1.0](https://github.com/swarm-routing/ARA/releases/tag/v0.1.0)), ungated:
the core's first slice and the `ara` module building on swarm-core. v0.2.0
shipped on 2026-11-13 ([release
v0.2.0](https://github.com/swarm-routing/ARA/releases/tag/v0.2.0), Zenodo
version DOI
[10.5281/zenodo.24202635](https://doi.org/10.5281/zenodo.24202635)), gated:
the anchor missed, and the release ships with the written infeasibility
verdict ([benchmarks/v0.2.0-anchor.md](benchmarks/v0.2.0-anchor.md)). v0.2.1
shipped on 2026-11-16 ([release
v0.2.1](https://github.com/swarm-routing/ARA/releases/tag/v0.2.1), Zenodo
version DOI
[10.5281/zenodo.24269622](https://doi.org/10.5281/zenodo.24269622)), the
patch built on the frozen swarm-core v1.0.0.

## What blocks what

Solid arrows are hard dependencies; dashed are "informs". Cross-repository
dependencies are the org release train's: this repository's v0.2.0 is in wave
B and cannot ship before ns3-tools v0.2.0 and ns3-swarm-core v0.2.0.

```mermaid
flowchart TB
    subgraph ARA["swarm-routing/ARA"]
        I5["#5 the anchor verdict<br/>(written: the anchor misses)"]
        I27["#27 fidelity review vs the 2003 chapter + Broch<br/>(closed: reviewed in #133)"]
        I125["#125 the 2003 features, default off<br/>#135–#139, then the 2003 anchor"]
        I132["#132 the 2002 data-as-FANT, default off"]
        I140["#140 q sweep: 0.1 against 0.9<br/>(closed: q stays 0.1)"]
        I50["#50 lazy decay, default off"]
        I99["#99 non-allocating headers, cancellable timers"]
        I100["#100 node lifecycle: clear and restart"]
        V02["<b>v0.2.0</b> gated<br/>shipped"]
        V03["<b>v0.3.0</b> reviewed<br/>shipped"]
        V04["<b>v0.4.0</b> const readers<br/>shipped"]
        V05["<b>v0.5.0</b> swarm-core v2.2.0"]
        V10["<b>v1.0.0</b>"]
    end
    subgraph XR["other repositories"]
        T02["ns3-tools v0.2.0<br/>campaigns and CLI"]
        S02["ns3-swarm-core v0.2.0<br/>adapter complete"]
        S10["ns3-swarm-core v1.0.0<br/>API frozen"]
        BM["benchmarks<br/>global suite"]
    end

    I5 --> V02
    T02 --> I5
    S02 --> V02
    V02 --> V03
    I27 --> V03
    I27 -.-> I125
    I27 -.-> I132
    I27 -.-> I140
    I140 -->|"q for its A/Bs and the 2003 anchor;<br/>the switches' code may come first"| I125
    I125 --> V03
    I132 --> V03
    I140 --> V03
    I50 --> V03
    I99 --> V03
    I100 --> V03
    V03 --> V04
    V04 --> V05
    V05 --> V10
    S10 --> V10
    V10 -.->|"released run recorded"| BM

    style V02 fill:#e2f0ed,stroke:#0f7f70,stroke-width:2px
    style V03 fill:#e2f0ed,stroke:#0f7f70,stroke-width:2px
    style V04 fill:#e2f0ed,stroke:#0f7f70,stroke-width:2px
    style V05 fill:#fdf0d5,stroke:#b9770e,stroke-width:2px
    style V10 fill:#f6dede,stroke:#c0392b,stroke-width:2px
```

## What each release must show to ship

| Release | Exit criteria |
|---|---|
| **v0.1.0** | The core's first slice (route discovery: FANT/BANT, trails, evaporation, next hop, discovery retries, the ant wire header) builds and tests alone and inside ns-3 as the contrib module `ara`, carried out on swarm-core's `SwarmRoutingBase`. **Shipped 2026-11-11** ([release v0.1.0](https://github.com/swarm-routing/ARA/releases/tag/v0.1.0)), ungated. |
| **v0.2.0** "gated" | The module is green; swarm-core's router observer is adopted; ARA has its own benchmark pipeline; the anchor verdict is in (PASS, or a written infeasibility verdict); the fidelity open items are settled. Scope: the rest of [#5](https://github.com/swarm-routing/ARA/issues/5): duplicate errors and route-failure backtracking are in (core and adapter), and its anchor verdict is written: the anchor misses, recorded as a written infeasibility verdict ([`benchmarks/v0.2.0-anchor.md`](benchmarks/v0.2.0-anchor.md), 2026-11-13). [#36](https://github.com/swarm-routing/ARA/issues/36) (paired smoke and anchor campaigns on the org reusable cell workflow), [#51](https://github.com/swarm-routing/ARA/issues/51) (hot-path pheromone reads off `entries()`, swarm-core#47) and the observer item, [#41](https://github.com/swarm-routing/ARA/issues/41) (its CI checks and adapter coverage landed), are closed, so they no longer gate. Needs ns3-tools v0.2.0 and ns3-swarm-core v0.2.0 (wave B). **Shipped 2026-11-13** ([release v0.2.0](https://github.com/swarm-routing/ARA/releases/tag/v0.2.0), Zenodo version DOI [10.5281/zenodo.24202635](https://doi.org/10.5281/zenodo.24202635)), with the written infeasibility verdict. |
| **v0.2.1** "on the frozen swarm-core" | **Shipped 2026-11-16** ([release v0.2.1](https://github.com/swarm-routing/ARA/releases/tag/v0.2.1), Zenodo version DOI [10.5281/zenodo.24269622](https://doi.org/10.5281/zenodo.24269622)). A patch release built on swarm-core v1.0.0, whose API is frozen (swarm-routing/ns3-swarm-core#83): `swarm-core.lock` locks v1.0.0 (org-bot's pin bump, #184) and CI is green on it, with no API change on either side. It also ships what `main` gained since v0.2.0 without changing the protocol: `core/` at C++23 (#160), swarm-core consumed by release (#159) and from its vcpkg port (#176), `core/` installed as the CMake package `ara-core` and its vcpkg port (#168, #170), and `core::Config` as ns-3 attributes with the core's defaults (#134). Forced to a patch (`increment: PATCH`) by the maintainer's decision of 2026-11-16 (swarm-routing/ns3-swarm-core#83); the comparator gates are v0.2.0's, unchanged. |
| **v0.3.0** "reviewed" | **Exit criteria:** (1) every `release:v0.3.0` issue is closed against its acceptance criteria; (2) each new mechanism is behind a default-off switch, exposed as an ns-3 attribute, with core unit tests and the default path byte-identical (the determinism gate and the smoke's marker lines, stated in its PR); (3) each switch's paired A/B (≥ 20 seeds, the two smoke families and the anchor's pause 0 and 30 s cells) is read with `ns3-campaign verdicts` and posted on its issue, except LazyDecay ([#50](https://github.com/swarm-routing/ARA/issues/50)), a cost switch that changes neither outputs nor wall time at the paper's scale and is read by its microbenchmark (`core/bench/`) instead (maintainer decision 2026-11-25); (4) every reading of a paper is pre-registered on its issue and accepted by the maintainer before its code (org rule 11); (5) the 2003 anchor is pre-registered as a new plan, `check_plan_deps.py` ok before its first dispatch, and its verdict, PASS or a written infeasibility verdict, is in `docs/benchmarks/v0.3.0-anchor.md` with the raw cells in `results/cells/`; (6) `docs/fidelity.md` names every switch and its source; (7) no default moves without its A/B and a maintainer decision; (8) CI green on `main` on the supported ns-3 release. **Shipped 2026-11-26** ([release v0.3.0](https://github.com/swarm-routing/ARA/releases/tag/v0.3.0), Zenodo version DOI [10.5281/zenodo.24545990](https://doi.org/10.5281/zenodo.24545990)), with the 2003 anchor's written infeasibility verdict ([`benchmarks/v0.3.0-anchor.md`](benchmarks/v0.3.0-anchor.md)); every 2003 switch stays off by default (maintainer decision 2026-11-25, #125). **Scope:** the paper-review issues, performance follow-ups and default-off A/Bs. [#27](https://github.com/swarm-routing/ARA/issues/27), the fidelity sheet reviewed against the authors' 2003 chapter (Günes & Spaniol, IFIP Net-Con 2003, <https://doi.org/10.1007/978-0-387-35703-4_9>) and Broch et al. (MobiCom 1998) in #133, is closed (2026-11-22): the maintainer accepted the 2003 chapter in place of the Med-Hoc-Net 2003 paper ("ARA2"), which is not held; its open questions have the tickets below. All closed by the release: [#125](https://github.com/swarm-routing/ARA/issues/125) (the 2003 features behind default-off switches and the 2003 anchor; closed 2026-11-25 with every switch off by default, maintainer decision), one ticket per feature, each closed with its A/B read with `ns3-campaign verdicts` and posted on it (`tools/bench/campaigns/ab-2003-2.yaml` for #135 and #136, `ab-2003b.yaml` for #137, #138 and #132): [#135](https://github.com/swarm-routing/ARA/issues/135) statistical path selection (noise), [#136](https://github.com/swarm-routing/ARA/issues/136) flooded BANTs (about −8 pp PDR at high mobility), [#137](https://github.com/swarm-routing/ARA/issues/137) ant priority (byte-identical: the queue never backs up at the cells' load), [#138](https://github.com/swarm-routing/ARA/issues/138) one more try on a failed link (noise), [#139](https://github.com/swarm-routing/ARA/issues/139) the MAC-Tap (not specified by the 2003 chapter, not implemented); the send buffer is `BufferDuringDiscovery`; [#132](https://github.com/swarm-routing/ARA/issues/132) (the 2002 version's data packet sent as the FANT, behind a default-off switch; −17 to −18 pp PDR at high mobility), [#220](https://github.com/swarm-routing/ARA/issues/220) (its v0.3.0 part, `check_plan_deps.py` ok on `main`, landed in #290; the rest moved to #296, outside v0.3.0), [#140](https://github.com/swarm-routing/ARA/issues/140) (the q sweep, [`benchmarks/q-sweep.md`](benchmarks/q-sweep.md); q = 0.1 kept as the default and for the A/Bs and the 2003 anchor), [#50](https://github.com/swarm-routing/ARA/issues/50) (lazy on-read pheromone decay behind a default-off switch, read by its microbenchmark per criterion (3)), [#99](https://github.com/swarm-routing/ARA/issues/99) (swarm-core's non-allocating header path and cancellable timers), [#100](https://github.com/swarm-routing/ARA/issues/100) (clear and restart on node shutdown, crash and start). The 2003 anchor (`anchor-2003.yaml`, #298) misses its delivery rule and passes its routing-load rule: the written infeasibility verdict is [`benchmarks/v0.3.0-anchor.md`](benchmarks/v0.3.0-anchor.md) (#303). **Not in v0.3.0** (maintainer decision 2026-11-24): [#106](https://github.com/swarm-routing/ARA/issues/106) (a fragmented datagram taken for a loop; no cell's packets are fragmented) and [#109](https://github.com/swarm-routing/ARA/issues/109) (the dedup histories' 30 s lifetime), unscheduled. |
| **v0.4.0** "const readers" | **Exit criteria:** (1) CI green on `main` on the supported ns-3 release; (2) the readers' core test (`test-readers.cc`) passes: they write nothing, so a run watched through them is the run unwatched; (3) the draft [`api-policy.md`](api-policy.md) lists them among the `Router` additions; (4) every `release:v0.4.0` issue is closed against its acceptance criteria. **Scope** (maintainer decision, [#346](https://github.com/swarm-routing/ARA/issues/346): "Proceed with all"; cut so the site can pin it): the const trail readers `forEachTrail`, `peekNextHop` and `pendingDiscoveries` ([#346](https://github.com/swarm-routing/ARA/issues/346), landed in [#347](https://github.com/swarm-routing/ARA/issues/347); additive, the default path byte-identical); the `MinimumPheromone` switch of [GS03] §4.4 (#335), which stays **off by default** (maintainer decision 2026-11-29): its paired A/B (`minimum-pheromone-ab.yaml`) read noise; [GS03] §4.4 gives no floor value, so it stays the 0.01 repo choice ([#363](https://github.com/swarm-routing/ARA/issues/363)); the swarm-core v2.1.1 pin ([#344](https://github.com/swarm-routing/ARA/issues/344), org-bot). Preparation: [#348](https://github.com/swarm-routing/ARA/issues/348). Cut on the maintainer's request only. |
| **v0.5.0** "swarm-core v2.2.0" | **Exit criteria:** (1) CI green on `main` on the supported ns-3 release; (2) `swarm-core.lock` names swarm-core v2.2.0 and the `swarm-core / pin` check passes; (3) the core test `test-deterministic-math.cc` passes and pins `DeterministicMath` on by default, and `docs/fidelity.md` and [`api-policy.md`](api-policy.md) say so; (4) the install guide ([`install.md`](install.md)) and the Doxygen class docs build with no warnings; (5) every `release:v0.5.0` issue is closed against its acceptance criteria. **Scope** (maintainer decision 2026-11-30, swarm-routing/.github#1004: "Yes to all five, proceed with the recommendations"): the swarm-core v2.2.0 pin ([#352](https://github.com/swarm-routing/ARA/issues/352), org-bot); the `DeterministicMath` switch, swarm-core 2.2.0's `det::` variants for the evaporation factor and the statistical path selection's weights ([#353](https://github.com/swarm-routing/ARA/issues/353), landed in [#354](https://github.com/swarm-routing/ARA/issues/354)), its paired A/B pre-registered in [#355](https://github.com/swarm-routing/ARA/issues/355) (exactly zero in PDR, delay99 and NRL over 20 paired seeds in the two smoke families), and **on by default** ([#356](https://github.com/swarm-routing/ARA/issues/356), maintainer decision 2026-11-29): not a breaking change, since the A/B read exactly zero in PDR, delay99 and NRL, but a run with the switch off is not byte-comparable with one on (one ulp on about 1 evaporation call in 1300); the class docs and the install guide to the org standard ([#358](https://github.com/swarm-routing/ARA/issues/358), closing [#278](https://github.com/swarm-routing/ARA/issues/278)). Preparation: [#359](https://github.com/swarm-routing/ARA/issues/359). |
| **v1.0.0** | Wire format and `core/` API frozen; paper-faithful with the deviations documented; the three gates (fidelity sheet, per-PR delivery smoke, anchor) each have a recorded verdict, the anchor's a pass or a written infeasibility verdict ([#83](https://github.com/swarm-routing/ARA/issues/83)'s criterion; maintainer decision 2026-12-01, [#337](https://github.com/swarm-routing/ARA/issues/337)); green on the supported ns-3 release; a released run recorded in the benchmarks global suite. Built against the latest swarm-core release, the one `swarm-core.lock` names (v2.3.0 once released), with no API change (maintainer decision 2026-12-02, [#83](https://github.com/swarm-routing/ARA/issues/83#issuecomment-7346868280); it replaces "follows ns3-swarm-core v1.0.0"). Both at once: the lock must name the latest published release, so while a newer release's pin bump is still open, v1.0.0 waits for it to merge. The release checks this itself, by comparing `swarm-core.lock` with swarm-core's latest published release: the `swarm-core / pin` check only warns about a newer release on a pull request or a merge group, and fails on `main` only while org-bot's bump branch exists, so it does not gate the release PR alone. v1.0.0 also needs the release workflow's `increment` input for a major (a swarm-routing/.github ticket). **The anchor gate:** both anchors miss their delivery rule and pass routing load, and their written infeasibility verdicts ([v0.2.0](benchmarks/v0.2.0-anchor.md), [v0.3.0](benchmarks/v0.3.0-anchor.md)) meet the gate, as they did for v0.2.0 and v0.3.0. Under org rule 6, ARA's numbers therefore do not count as a reproduction of the paper's trend. Not measured: `MinimumPheromone` at the anchor's pause 0 and 30 s cells. [GS03] §4.4 gives no floor value ([#363](https://github.com/swarm-routing/ARA/issues/363)), so nothing triggers a revisit; v1.0.0 does not. **State, 2026-12-01** (the criteria one by one, with evidence: [#337](https://github.com/swarm-routing/ARA/issues/337)). Met: the fidelity sheet, confirmed against the papers on 2026-11-28 ([#333](https://github.com/swarm-routing/ARA/issues/333)), with the minimum pheromone value a stated repo choice ([#335](https://github.com/swarm-routing/ARA/issues/335), closed; [GS03] §4.4 gives no number, [#363](https://github.com/swarm-routing/ARA/issues/363)); the per-PR delivery smoke; the anchor (above); green on the supported ns-3 release; built on swarm-core v1.0.0 (v0.2.1), and now on the lock's release (v2.2.1 at the time of writing; org-bot's pin bump moves it to v2.3.0 once that is released); the `increment` input takes `MAJOR`. Accepted by the maintainer on 2026-12-01, binding from the release: the wire format ([`wire-format.md`](wire-format.md), its bytes pinned by a core test, [#338](https://github.com/swarm-routing/ARA/issues/338)) and the API and deprecation policy ([`api-policy.md`](api-policy.md), [#340](https://github.com/swarm-routing/ARA/issues/340)). No open bug gates the release: the data header ([#189](https://github.com/swarm-routing/ARA/issues/189)) is a 1.x minor, and [#106](https://github.com/swarm-routing/ARA/issues/106), [#109](https://github.com/swarm-routing/ARA/issues/109) and [#282](https://github.com/swarm-routing/ARA/issues/282) stay unscheduled. Open: the generated API record and its check, before the freeze ([#340](https://github.com/swarm-routing/ARA/issues/340)); the released run in swarm-routing/benchmarks, of v0.5.0 (re-run if a default moves before v1.0.0); the release itself, on the maintainer's request ([#83](https://github.com/swarm-routing/ARA/issues/83)). |

## Infrastructure track

CI, packaging and tooling items ride along with whichever release is cut
next, carry no `release:` label (that label is reserved for issues a release
gates), and never gate a release. The
checks and adapter coverage of [#41](https://github.com/swarm-routing/ARA/issues/41)
are the example: done, and not an exit criterion.

## Deliberate non-goals

Not planned for 1.0.0, kept as issues for after it:

- The trust-weighted ACO comparator
  ([#9](https://github.com/swarm-routing/ARA/issues/9)) and the ACO + watchdog
  comparator (Kalinin et al. 2018,
  [#10](https://github.com/swarm-routing/ARA/issues/10)): security comparators
  wait until the protocol itself is gated and frozen.
- Any change that moves a default without a default-off switch and an A/B on
  identical seeds (org golden rule 6; AntHocNet golden rule 8).

## See also

- The [org ROADMAP](https://github.com/swarm-routing/.github/blob/main/ROADMAP.md): the cross-repository release train (waves A to E).
- [CONTRIBUTING](https://github.com/swarm-routing/.github/blob/main/CONTRIBUTING.md): invariants, issues and labels.
- [`fidelity.md`](fidelity.md): the paper-to-implementation sheet the gates rest on.
- [AntHocNet's roadmap](https://github.com/swarm-routing/AntHocNet/blob/main/docs/roadmap.md): the model for this page.

## Shipped releases

Every published release with its Zenodo version DOI, read from Zenodo by swarm-routing/.github `tools/zenodo/zenodo.py shipped` (org-bot's `release-aftercare` task); never edit the block by hand.

<!-- releases:shipped:begin (zenodo.py shipped --write; never edit by hand) -->
- **v1.0.0** shipped 2026-12-04 ([release](https://github.com/swarm-routing/ARA/releases/tag/v1.0.0), Zenodo version DOI [10.5281/zenodo.24841020](https://doi.org/10.5281/zenodo.24841020))
- **v0.5.0** shipped 2026-11-30 ([release](https://github.com/swarm-routing/ARA/releases/tag/v0.5.0), Zenodo version DOI [10.5281/zenodo.24685501](https://doi.org/10.5281/zenodo.24685501))
- **v0.4.0** shipped 2026-11-29 ([release](https://github.com/swarm-routing/ARA/releases/tag/v0.4.0), Zenodo version DOI [10.5281/zenodo.24655191](https://doi.org/10.5281/zenodo.24655191))
- **v0.3.0** shipped 2026-11-26 ([release](https://github.com/swarm-routing/ARA/releases/tag/v0.3.0), Zenodo version DOI [10.5281/zenodo.24545990](https://doi.org/10.5281/zenodo.24545990))
- **v0.2.1** shipped 2026-11-16 ([release](https://github.com/swarm-routing/ARA/releases/tag/v0.2.1), Zenodo version DOI [10.5281/zenodo.24269622](https://doi.org/10.5281/zenodo.24269622))
- **v0.2.0** shipped 2026-11-13 ([release](https://github.com/swarm-routing/ARA/releases/tag/v0.2.0), Zenodo version DOI [10.5281/zenodo.24202635](https://doi.org/10.5281/zenodo.24202635))
- **v0.1.0** shipped 2026-11-11 ([release](https://github.com/swarm-routing/ARA/releases/tag/v0.1.0), Zenodo version DOI [10.5281/zenodo.24125199](https://doi.org/10.5281/zenodo.24125199))
<!-- releases:shipped:end -->
