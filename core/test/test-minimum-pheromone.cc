// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: MIT OR GPL-2.0-only
//
// The 2003 minimum pheromone value (#335, the minimumPheromone switch; [GS03]
// §4.4): evaporation holds an entry at expiryThreshold where the default
// drops it. Above the threshold the values are the default's, bit for bit; a
// held trail is still a route, is raised by a deposit, and leaves only by a
// route failure; the table stays bounded. Eager and lazyDecay alike.
#include "ara-core-tests.h"

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ara::core::test {

namespace {

using swarm::core::kInvalidAddress;
using swarm::core::RouteAction;

Config floorOn(bool lazy) {
    Config c;
    c.minimumPheromone = true;
    c.lazyDecay = lazy;
    return c;
}

std::string label(bool lazy, const char* what) {
    return std::string(lazy ? "lazy: " : "eager: ") + what;
}

struct TrailLog : swarm::core::IRouterObserver {
    std::vector<std::string> lines;
    void onControlSent(std::uint8_t, bool, std::uint32_t) override {}
    void onControlReceived(std::uint8_t, std::uint32_t) override {}
    void onRouteChanged(NodeAddress dest, NodeAddress nextHop, bool added) override {
        lines.push_back(std::to_string(dest) + " " + std::to_string(nextHop) +
                        (added ? " add" : " remove"));
    }
    void onDataDecision(NodeAddress, RouteAction) override {}
    void onStateSize(std::uint32_t entries, std::uint32_t) override {
        lines.push_back("state " + std::to_string(entries));
    }
};

/// When a trail laid at ϕ = 1 falls below expiryThreshold.
Time expiryTime(const Config& c) {
    return c.evaporationPeriod * std::log(c.expiryThreshold) / std::log(1.0 - c.evaporationRate);
}

bool near(double a, double b, double tol = 1e-9) {
    return std::fabs(a - b) <= tol;
}

AntMessage fantFrom(NodeAddress source, std::uint32_t sequence, std::uint8_t hops = 0) {
    return AntMessage{AntType::Forward, source, 99, sequence, hops, 35};
}

}  // namespace

void TestMinimumPheromoneHoldsTheFloor(Checker& c) {
    c.check(!Config{}.minimumPheromone, "off by default");
    for (const bool lazy : {false, true}) {
        const Config cfg = floorOn(lazy);
        Config offCfg;
        offCfg.lazyDecay = lazy;
        const Time t = expiryTime(cfg);
        Harness on(9, cfg);
        Harness off(9, offCfg);
        for (Harness* h : {&on, &off}) {
            h->router.onAnt(fantFrom(1, 1), 5);  // ϕ = 1
            h->events.advance(t - 0.05);
        }
        c.check(on.router.pheromone(1, 5) == off.router.pheromone(1, 5) &&
                    on.router.pheromone(1, 5) > cfg.expiryThreshold,
                label(lazy, "above the threshold, the default's value bit for bit"));
        for (Harness* h : {&on, &off})
            h->events.advance(0.1);
        c.check(off.router.pheromone(1, 5) == 0.0 && off.router.nextHop(1) == kInvalidAddress,
                label(lazy, "off: gone below the threshold"));
        c.check(on.router.pheromone(1, 5) == cfg.expiryThreshold && on.router.nextHop(1) == 5,
                label(lazy, "on: held at the threshold, still the next hop"));
        on.events.advance(100000.0);
        c.check(on.router.pheromone(1, 5) == cfg.expiryThreshold && on.router.nextHop(1) == 5,
                label(lazy, "on: held however long nothing visits it"));
        c.check(on.router.onLocalData(1).action == RouteAction::Unicast,
                label(lazy, "on: a source sends on the held trail, no discovery"));
    }
}

void TestMinimumPheromoneDepositsAndTies(Checker& c) {
    for (const bool lazy : {false, true}) {
        const Config cfg = floorOn(lazy);
        Harness h(9, cfg);
        h.router.onAnt(fantFrom(1, 1, 0), 6);  // ϕ = 1
        h.router.onAnt(fantFrom(1, 2, 3), 5);  // a weaker trail over the lower address
        c.check(h.router.nextHop(1) == 6, label(lazy, "the stronger trail first"));
        h.events.advance(expiryTime(cfg) + 1.0);
        c.check(h.router.pheromone(1, 5) == cfg.expiryThreshold &&
                    h.router.pheromone(1, 6) == cfg.expiryThreshold && h.router.nextHop(1) == 5,
                label(lazy, "both held at the floor: the tie goes to the lowest address"));
        h.router.onDataSent(1, 6);
        c.check(near(h.router.pheromone(1, 6), cfg.expiryThreshold + cfg.deposit) &&
                    h.router.nextHop(1) == 6,
                label(lazy, "a deposit raises a held trail by Δϕ"));
        h.events.advance(1.0);
        c.check(near(h.router.pheromone(1, 6),
                     (cfg.expiryThreshold + cfg.deposit) * (1.0 - cfg.evaporationRate)),
                label(lazy, "and it evaporates by eq. 2 again"));
        h.events.advance(expiryTime(cfg));
        c.check(h.router.pheromone(1, 6) == cfg.expiryThreshold,
                label(lazy, "back to the floor, not below"));
    }
}

void TestMinimumPheromoneFailureAndBound(Checker& c) {
    for (const bool lazy : {false, true}) {
        Config cfg = floorOn(lazy);
        cfg.pheromoneCapacity = 2;
        Harness h(9, cfg);
        TrailLog log;
        h.router.setObserver(&log);
        h.router.onAnt(fantFrom(1, 1), 5);
        h.router.onAnt(fantFrom(3, 2), 5);
        log.lines.clear();
        h.events.advance(expiryTime(cfg) + 1.0);
        const bool held = h.router.nextHop(1) == 5 && h.router.nextHop(3) == 5;
        c.check(held && log.lines.empty(),
                label(lazy, "decay removes nothing: the observer hears no removal, no new size"));

        // Org rule 7: held trails keep their slots, so a full table refuses.
        h.router.onAnt(fantFrom(4, 3), 6);
        c.check(h.router.nextHop(4) == kInvalidAddress,
                label(lazy, "a full table of held trails refuses a new one"));

        // A route failure still removes a held trail ([G02] §3.3).
        const DataKey key{9, 1, 17, 7};
        log.lines.clear();
        const FailureDecision d = h.router.onRouteFailure(key, 5);
        c.check(h.router.pheromone(1, 5) == 0.0 && h.router.nextHop(1) == kInvalidAddress,
                label(lazy, "a route failure drops the held trail"));
        c.check(d.decision.action != RouteAction::Unicast,
                label(lazy, "and with no other trail the packet is not forwarded"));
        c.check(!log.lines.empty() && log.lines.front() == "1 5 remove",
                label(lazy, "the observer hears that removal"));
        h.router.onAnt(fantFrom(4, 4), 6);
        c.check(h.router.nextHop(4) == 6, label(lazy, "the freed slot takes a new trail"));
    }
}

void TestMinimumPheromoneDeterminism(Checker& c) {
    const auto run = [](bool lazy) {
        Harness h(9, floorOn(lazy), 7);
        std::vector<double> values;
        std::uint32_t seq = 1;
        for (int step = 0; step < 80; ++step) {
            const auto src = static_cast<NodeAddress>(1 + step % 4);
            const auto over = static_cast<NodeAddress>(5 + (step * 7) % 3);
            h.events.advance(0.05 + 9.7 * static_cast<double>((step * 13) % 7));
            h.router.onAnt(fantFrom(src, seq++, static_cast<std::uint8_t>(step % 5)), over);
            if (step % 3 == 0) h.router.onDataSent(src, over);
            for (NodeAddress d = 1; d <= 4; ++d) {
                values.push_back(static_cast<double>(h.router.nextHop(d)));
                for (NodeAddress n = 5; n <= 7; ++n)
                    values.push_back(h.router.pheromone(d, n));
            }
        }
        return values;
    };
    for (const bool lazy : {false, true})
        c.check(run(lazy) == run(lazy), label(lazy, "the same events, the same values"));
}

}  // namespace ara::core::test
