// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: MIT OR GPL-2.0-only
//
// The const readers (swarm-routing/ARA#346): forEachTrail, peekNextHop and
// pendingDiscoveries answer what pheromone() and nextHop() would return now
// and write nothing. A scripted run with the readers interleaved gives the
// same trace, bit for bit, as the run without them, and each reader's answer
// equals what the writing call returns next. Eager, lazyDecay, minimumPheromone
// and statisticalPathSelection.
#include "ara-core-tests.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

namespace ara::core::test {

namespace {

using swarm::core::kInvalidAddress;

struct Trail {
    NodeAddress dest;
    NodeAddress neighbor;
    double value;
    bool operator==(const Trail&) const = default;
};

struct Run {
    std::vector<std::string> trace;  ///< everything the router did and answered, bit-exact
    int draws = 0;
    int mismatches = 0;  ///< readers that differed from the writing call (peeking run only)
    std::size_t peeks = 0;
};

std::string hex(double v) {
    char buf[40];
    std::snprintf(buf, sizeof buf, "%a", v);
    return buf;
}

constexpr NodeAddress kDests[] = {1, 3, 4};
constexpr NodeAddress kNeighbors[] = {5, 6, 7};

/// One scripted run: ants lay trails, time passes, data reads and reinforces,
/// the trails evaporate. `peek` interleaves every reader before each step's
/// writing calls.
Run run(const Config& cfg, bool peek) {
    Harness h(9, cfg);
    TrailLog log;
    h.router.setObserver(&log);
    Run r;
    auto note = [&](const std::string& s) { r.trace.push_back(s); };

    h.router.onAnt(AntMessage{AntType::Forward, 1, 99, 1, 1, 35}, 5);  // ϕ = 1/2
    h.router.onAnt(AntMessage{AntType::Forward, 1, 99, 2, 0, 35}, 6);  // ϕ = 1
    h.router.onAnt(AntMessage{AntType::Forward, 3, 99, 3, 2, 35}, 5);
    h.router.onAnt(AntMessage{AntType::Forward, 3, 99, 4, 2, 35}, 7);  // ties with 5 at ϕ = 1/3
    h.router.onAnt(AntMessage{AntType::Forward, 4, 99, 5, 0, 35}, 7);
    h.router.onLocalData(60);  // no trail: starts a discovery, which stays pending a while

    const Time expiry = expiryTime(cfg);
    const Time times[] = {0.4, 3.0, 11.7, 29.0, expiry - 0.5, expiry + 1.0, expiry + 60.0};
    int step = 0;
    for (const Time t : times) {
        h.events.runUntil(t);
        std::vector<Trail> seen;
        std::vector<NodeAddress> hops;
        std::size_t pending = 0;
        if (peek) {
            h.router.forEachTrail(
                [&](NodeAddress d, NodeAddress n, double v) { seen.push_back({d, n, v}); });
            for (const NodeAddress d : kDests)
                hops.push_back(h.router.peekNextHop(d));
            pending = h.router.pendingDiscoveries();
            ++r.peeks;
        }
        // The writing calls, in both runs.
        std::vector<Trail> got;
        for (const NodeAddress d : kDests) {
            for (const NodeAddress n : kNeighbors) {
                const double v = h.router.pheromone(d, n);
                note("phi " + std::to_string(step) + " " + std::to_string(d) + " " +
                     std::to_string(n) + " " + hex(v));
                if (v > 0.0) got.push_back({d, n, v});
            }
        }
        std::size_t i = 0;
        for (const NodeAddress d : kDests) {
            const NodeAddress hop = h.router.nextHop(d);
            note("hop " + std::to_string(step) + " " + std::to_string(d) + " " +
                 std::to_string(hop));
            if (peek && hops[i++] != hop) ++r.mismatches;
        }
        if (peek) {
            // forEachTrail lists the live trails, in (destination, neighbour)
            // order, with pheromone()'s values; pheromone() also reports a
            // value of 0 for an absent one, which `got` left out.
            if (seen != got) ++r.mismatches;
            if (pending != h.router.pendingDiscoveries()) ++r.mismatches;
        }
        note("pending " + std::to_string(step) + " " +
             std::to_string(h.router.pendingDiscoveries()));
        const AntDecision d = h.router.onTransitData(1, 5);
        note("transit " + std::to_string(step) + " " + std::to_string(static_cast<int>(d.action)) +
             " " + std::to_string(d.nextHop));
        if (step % 2 == 0) h.router.onDataSent(3, 5);  // a deposit between reads
        ++step;
    }
    for (const auto& l : log.lines)
        note("obs " + l);
    for (const auto& s : h.out)
        note("out " + hex(s.at) + " " + std::to_string(static_cast<int>(s.decision.action)) + " " +
             std::to_string(s.decision.nextHop));
    r.draws = h.rng.draws();
    return r;
}

Config eager() {
    return Config{};
}
Config lazy() {
    Config c;
    c.lazyDecay = true;
    return c;
}
Config floored() {
    Config c;
    c.minimumPheromone = true;
    return c;
}
Config statistical() {
    Config c;
    c.statisticalPathSelection = true;
    c.lazyDecay = true;
    return c;
}

void interleaved(Checker& c, const char* name, const Config& cfg) {
    const Run plain = run(cfg, false);
    const Run seen = run(cfg, true);
    const std::string n = name;
    c.check(plain.trace.size() > 60 && seen.peeks == 7,
            n + ": the run did something, peeked at each step");
    c.check(seen.trace == plain.trace, n + ": the same trace with the readers interleaved");
    c.check(seen.draws == plain.draws, n + ": no random draw of their own");
    c.check(seen.mismatches == 0, n + ": every reader equals what the writing call returned");
}

}  // namespace

void TestConstReadersWriteNothing(Checker& c) {
    interleaved(c, "eager", eager());
    interleaved(c, "lazy", lazy());
    interleaved(c, "minimum pheromone", floored());
    interleaved(c, "statistical selection", statistical());
}

void TestConstReadersValues(Checker& c) {
    for (const bool lazyDecay : {false, true}) {
        Config cfg;
        cfg.lazyDecay = lazyDecay;
        const std::string n = lazyDecay ? "lazy: " : "eager: ";
        Harness h(9, cfg);
        const Router& r = h.router;
        c.check(r.pendingDiscoveries() == 0 && r.peekNextHop(1) == kInvalidAddress, n + "empty");
        std::size_t calls = 0;
        r.forEachTrail([&](NodeAddress, NodeAddress, double) { ++calls; });
        c.check(calls == 0, n + "no trail, no call");

        h.router.onAnt(AntMessage{AntType::Forward, 1, 99, 1, 1, 35}, 5);  // ϕ = 1/2
        h.router.onAnt(AntMessage{AntType::Forward, 1, 99, 2, 0, 35}, 6);  // ϕ = 1
        h.router.onAnt(AntMessage{AntType::Forward, 2, 99, 3, 0, 35}, 5);
        h.router.onLocalData(60);
        c.check(r.pendingDiscoveries() == 1, n + "one discovery pending");

        std::vector<Trail> at0;
        r.forEachTrail([&](NodeAddress d, NodeAddress nb, double v) { at0.push_back({d, nb, v}); });
        c.check((at0 == std::vector<Trail>{{1, 5, 0.5}, {1, 6, 1.0}, {2, 5, 1.0}}),
                n + "ordered by destination then neighbour, the laid values at t = 0");
        c.check(r.peekNextHop(1) == 6 && r.peekNextHop(2) == 5, n + "the best trail");

        h.events.advance(expiryTime(cfg) - 0.05);  // ϕ = 1/2 is gone by now, ϕ = 1 is not
        std::vector<Trail> late;
        r.forEachTrail(
            [&](NodeAddress d, NodeAddress nb, double v) { late.push_back({d, nb, v}); });
        c.check(late.size() == 2 && late[0].neighbor == 6 && late[1].dest == 2,
                n + "an entry below the threshold now is skipped, though still stored");
        c.check(late.size() == 2 && late[0].value == h.router.pheromone(1, 6) &&
                    late[1].value == h.router.pheromone(2, 5),
                n + "the value is pheromone()'s, bit for bit");
        c.check(r.peekNextHop(1) == h.router.nextHop(1), n + "peekNextHop is nextHop's answer");

        h.events.advance(10.0);
        c.check(r.peekNextHop(1) == kInvalidAddress && r.peekNextHop(2) == kInvalidAddress,
                n + "no trail left");
    }
}

}  // namespace ara::core::test
