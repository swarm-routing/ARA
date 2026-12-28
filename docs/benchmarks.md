# Benchmarks

ARA's change tests and anchors run in this repository; released versions are
recorded in [swarm-routing/benchmarks](https://github.com/swarm-routing/benchmarks)
(its ADR-0002). Each page below is a pre-registered run, its verdict, and its
raw cells in `results/cells/<generation>/`.

Since 2026-12-08 every registered or published campaign runs on the org's
shared pins: ns3-dev 3.49-optimized by digest (`adf4c85`) and routing-bench at
swarm-routing/sim-tools `5c2e6b9` (maintainer decision,
swarm-routing/.github#1197). The v0.2.0 and v0.3.0 anchor verdicts below were
read on ns3-dev 3.48-optimized (`fb7596b`) with routing-bench `3d279b8`; they
keep their record as run, and each needs one confirmation run on the shared
pins, under the cross-image rule in AntHocNet `docs/benchmarks/methodology.md`,
before it counts as a release result
([#397](https://github.com/swarm-routing/ARA/issues/397)). The v0.2.0 verdict
is confirmed there (`anchor-3-confirm`, 2026-12-08), and so is the v0.3.0
verdict (`anchor-2003-confirm`, 2026-12-09). Both confirmations ran on
routing-bench `5c2e6b9`, which predates the NS3-008 AODV fix
(swarm-routing/sim-tools#510: an ICMP no-route flood that cut AODV's PDR and
inflated its NRL on 3.49). Both were re-run on `ns3-image.lock`'s pins
(ns3-dev `sha256:3217557…`, routing-bench `c0b3238`, which carries the fix):
`anchor-3-confirm-2` and `anchor-2003-confirm-2`, 2026-12-20. Every gate
reaches the same outcome again, so both verdicts stand and no new write-up is
needed (each page's "Re-check on the NS3-008 AODV fix").

**Drop columns.** Up to v1.0.0 the `mac` share of `# drops` counts loss events:
a packet ARA sends again after a MAC loss can count there more than once. From
the first release after v1.0.0 on, `mac`, `route`, `ttl` and `chan` count each
packet once, by where it ended (#467). The recorded cells below keep the old
count; PDR, delay and NRL never used it. The new sum stays below 100 % by the
packets ARA discards without reporting a drop, most of them sent back to a
source that has no other trail; `##DROPID##` counts them as `termAtNode`.

| Page | What it is | Verdict |
|---|---|---|
| [v0.2.0 anchor](benchmarks/v0.2.0-anchor.md) | The paper's trend ([G02] §4.2), ARA minus AODV, 4 pause times × 20 paired seeds; the default and `BufferDuringDiscovery` on; the switch's A/B | **misses**: written infeasibility verdict ([#5](https://github.com/swarm-routing/ARA/issues/5)); confirmed on the shared 3.49 pins, every gate the same ([#397](https://github.com/swarm-routing/ARA/issues/397)), again on the NS3-008 AODV fix (swarm-routing/sim-tools#510) |
| [v0.3.0 anchor](benchmarks/v0.3.0-anchor.md) | The 2003 version's trend ([GS03] §5.3), ARA 2003 (every 2003 switch on) minus AODV, Broch's traffic, 4 pause times × 20 paired seeds | **misses**: PDR −15.94 pp [−18.84, −13.05] at pause 0 and −13.83 [−16.14, −11.52] at 30 s, outside the 5 pp margin; NRL below AODV's; written infeasibility verdict ([#125](https://github.com/swarm-routing/ARA/issues/125)); confirmed on the shared 3.49 pins, every gate the same ([#397](https://github.com/swarm-routing/ARA/issues/397)), again on the NS3-008 AODV fix (swarm-routing/sim-tools#510) |
| [q sweep](benchmarks/q-sweep.md) | The evaporation rate at the 2003 chapter's two readings, q = 0.1 against 0.9: the anchor's pause 0 and 30 s and the two smoke families × 20 paired seeds, AODV beside ARA | q = 0.9 is −1.94 pp PDR [−3.48, −0.39] on the near-static mesh; not resolved in the other cells (CIs span zero); ARA minus AODV stays below zero at pause 0 and 30 s with either; the default stays 0.1 pending [#140](https://github.com/swarm-routing/ARA/issues/140) |
