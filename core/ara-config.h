// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: MIT OR GPL-2.0-only
//
// ARA's protocol constants. [G02] (Güneş, Sorges & Bouazizi 2002) gives no
// value for any of them; each default cites its docs/fidelity.md Parameters
// row, which records the maintainer decisions of 2026-11-10 on ARA#4 (the old
// arm's values, kept for continuity with v2.5.0's runs) and ARA#5 (retries
// only while the source keeps sending, the 64-entry history cap).
#ifndef ARA_CORE_CONFIG_H
#define ARA_CORE_CONFIG_H

#include "swarm-types.h"

#include <cstddef>
#include <cstdint>

namespace ara::core {

using swarm::core::Time;

struct Config {
    /// Evaporation rate q of eq. 2, ϕ := (1 − q)·ϕ, per evaporationPeriod.
    /// Fidelity "Evaporation rate q, value": 0.1 per period (#4); range (0, 1]
    /// from [G02] eq. 2.
    double evaporationRate = 0.1;
    /// Fidelity "Evaporation period": 1 s, evaluated continuously (#4).
    Time evaporationPeriod = 1.0;
    /// Fidelity "Deposit Δϕ per data packet": 0.1 (#4). [G02] §3.2's route
    /// maintenance adds it on every data hop, toward both ends.
    double deposit = 0.1;
    /// Fidelity "Route-expiry threshold": an entry below 0.01 is gone (#4).
    double expiryThreshold = 0.01;
    /// Fidelity "FANT maximum hops / TTL": 35; the BANT carries the same (#4).
    std::uint8_t antTtl = 35;
    /// Fidelity "FANT relay jitter": U[0, 10 ms) from the injected RNG (#4).
    Time relayJitterMax = 0.010;
    /// Fidelity "Discovery retry timeout and count": 2.8 s, doubling per
    /// retry (#4) ...
    Time discoveryTimeout = 2.8;
    /// ... and 2 retries, each only if data for the destination arrived since
    /// the last FANT (#4, #5).
    int maxDiscoveryRetries = 2;
    /// Fidelity "Ant and data dedup history size": at most 64 entries, oldest
    /// evicted first (#5). The same cap bounds the BANT's reverse pointers,
    /// which are recorded with the FANT history entries.
    std::size_t historyCapacity = 64;
    /// The same row: an entry also expires 30 s after it is recorded (#4),
    /// in the four histories alike (FANT, BANT, reverse pointers, data). The
    /// age is read against the clock when a history is read or written; there
    /// is no purge timer.
    Time historyLifetime = 30.0;
    /// Fidelity "Pheromone table capacity": 4096 (destination, neighbour)
    /// entries, repo choice under org rule 7.
    std::size_t pheromoneCapacity = 4096;
    /// Fidelity "Concurrent discoveries per node": 64, repo choice under
    /// org rule 7.
    std::size_t maxDiscoveries = 64;
    /// Fidelity "Data packets waiting for a route": off, as [G02] (#4; buffering
    /// is ARA2's). On (a repo switch for the anchor's A/B, maintainer decision
    /// 2026-11-13 on #5), a source holds the data it has no trail for while its
    /// discovery for the destination runs (onLocalData answers Queue), and the
    /// held packets go with a discovery that ends with no trail (a
    /// DiscardPending through the sink). The adapter's queue bounds them (org
    /// rule 7).
    bool bufferDuringDiscovery = false;
    /// Fidelity "Next-hop choice for data among the trails": off, the highest
    /// ϕ, as [G02] (#15). On (a repo switch, #135; the reading accepted by the
    /// maintainer 2026-11-24), data takes neighbour j with probability
    /// ϕ(d, j) / Σ ϕ(d, k), the statistical path selection of [GS03] §2.2 and
    /// §5.2; at a relay the hop the packet came from is left out while another
    /// trail exists (a repo choice; [GS03] is silent). Ants, nextHop() and the
    /// route-failure alternative stay deterministic.
    bool statisticalPathSelection = false;
    /// Fidelity "How the BANT travels back": off, unicast back along the
    /// FANT's path, as [G02] (#15; [GS03] §4.5 confirms it for 2002). On (a
    /// repo switch, #136; the reading accepted by the maintainer 2026-11-24),
    /// a BANT is relayed like a FANT ([GS03] §4.5, "flooded from the target to
    /// the source node similar to the FANT"): the destination broadcasts it,
    /// and each node relays it once per discovery as a broadcast with TTL − 1
    /// after U[0, relayJitterMax); the trail and the duplicate rule are
    /// unchanged.
    bool floodBackwardAnts = false;
    /// Fidelity "On a failed link": off, every failure of a packet at a node
    /// takes the next other trail, as [G02] §3.3. On (a repo switch, #138; the
    /// reading accepted by the maintainer 2026-11-24), a node takes one other
    /// trail per packet ([GS03] §4.3, "only one additional try makes sense");
    /// a second failure of the same packet there goes back to the previous
    /// hop, flagged, as "No other link", up to the source. The mark lives on
    /// the packet's data-history entry (bounded, expiring), created for a
    /// source's own packet.
    bool oneRetryOnFailure = false;
    /// Fidelity "Data packets waiting for a route": off, a source's packet
    /// with no trail is dropped and a minimal FANT goes out (or it is held,
    /// with bufferDuringDiscovery). On (a repo switch, #132; the reading
    /// accepted by the maintainer 2026-11-24, amended 2026-11-25), every such
    /// packet goes out as a FANT carrying it, as the 2002 version did ([GS03]
    /// §4.5): onLocalData answers Broadcast with a FANT of a new sequence
    /// number, the first packet and every later one while the discovery runs,
    /// and the discovery timer sends no FANT of its own. Takes precedence over
    /// bufferDuringDiscovery. The adapter carries the data behind the FANT.
    bool dataAsFant = false;
    /// Fidelity "Evaporation by eq. 2": off, every read or write first ages
    /// the whole table to now (one pass). On (a repo switch, #50), it ages
    /// only the row of the destination it touches, from that row's own
    /// timestamp: the same law, ϕ·(1 − q)^(Δt / period), equal on every read
    /// up to floating-point rounding. An entry never read is no longer
    /// dropped when it decays below expiryThreshold: it keeps its slot until
    /// its row is touched, or until a write is refused for a full table, which
    /// first ages every row (and drops what expired) and then retries. Not
    /// byte-identical to off (rounding, expiry timing, the observer's state
    /// size).
    bool lazyDecay = false;
    /// Fidelity "A trail decays to zero": off, an entry that evaporation takes
    /// below expiryThreshold is dropped, as [G02] §3.4. On (a repo switch,
    /// #335), evaporation holds it at expiryThreshold instead and never
    /// removes it: the 2003 version's minimum pheromone value ([GS03] §4.4,
    /// where the pheromone decays to a minimum value, not to zero). [GS03] gives no number
    /// for the minimum that the review of 2026-11-28 found; expiryThreshold is
    /// a repo choice (fidelity "Minimum pheromone value"). A trail then leaves
    /// the table only by a route failure, a DUPLICATE_ERROR or a reset; the
    /// table stays bounded by pheromoneCapacity. With lazyDecay the same, row
    /// by row (no entry ever expires, so a full table reclaims nothing).
    bool minimumPheromone = false;
    /// Fidelity "Deterministic math": on (the default; a repo choice, SWC-001,
    /// swarm-routing/swarm-core#113; #353), evaporation and the data draw go
    /// through swarm-core's swarm::core::det:: variants of evaporationFactor()
    /// and selectionWeights() (swarm-core 2.2.0's deterministic pow), the same
    /// bits on every platform and libm. Off, they call the libm-based ones;
    /// the output is then byte-identical to the code before the switch.
    bool deterministicMath = true;
    /// Fidelity "Data packets waiting for a route": off (the default), a relay
    /// with no trail toward a transit packet's destination drops it, and
    /// nothing tells the hops upstream. On (a repo switch, #282; the reading
    /// accepted 2026-11-25, the papers being silent on a relay with no trail),
    /// the relay treats it as "No other link" ([G02] §3.3): back to the
    /// previous hop flagged Backtrack, which drops its trail over this node and
    /// tries another, or backtracks further, up to the source, which
    /// rediscovers. Router::onNoTrail.
    bool backtrackWithoutTrail = false;
};

}  // namespace ara::core

#endif  // ARA_CORE_CONFIG_H
