// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: MIT OR GPL-2.0-only
//
// Deterministic math (#353, the deterministicMath switch; SWC-001,
// swarm-routing/swarm-core#113): evaporation goes through swarm-core's
// det:: evaporationFactor, the same bits on every libm. Golden values where
// the two differ: with q = 0.5 and a trail laid at ϕ = 1, the value after
// 5.9732 s is 0x3f904cccc18d18ea through the libm's pow and 0x3f904cccc18d18e9
// through det::pow (one ulp apart). Off is the libm's, bit for bit; on, the
// data draw still takes one uniform() and only over two or more trails.
#include "ara-core-tests.h"

#include <bit>
#include <cstdint>
#include <map>
#include <string>

namespace ara::core::test {

namespace {

using swarm::core::kInvalidAddress;
using swarm::core::RouteAction;

constexpr double kElapsed = 5.9732;
constexpr std::uint64_t kLibm = 0x3f904cccc18d18eaULL;
constexpr std::uint64_t kDet = 0x3f904cccc18d18e9ULL;

Config config(bool det, bool lazy, bool statistical = false) {
    Config c;
    c.evaporationRate = 0.5;
    c.deterministicMath = det;
    c.lazyDecay = lazy;
    c.statisticalPathSelection = statistical;
    return c;
}

/// The trail toward 1 over 2 laid at ϕ = 1, read after kElapsed.
std::uint64_t evaporatedBits(const Config& cfg) {
    Harness h(5, cfg);
    h.router.onAnt(AntMessage{AntType::Forward, 1, 9, 1, 0, 35}, 2);
    h.events.advance(kElapsed);
    return std::bit_cast<std::uint64_t>(h.router.pheromone(1, 2));
}

}  // namespace

void TestDeterministicMathDefaultIsOff(Checker& c) {
    c.check(!Config{}.deterministicMath, "deterministicMath is off by default");
}

void TestDeterministicMathEvaporationGolden(Checker& c) {
    for (const bool lazy : {false, true}) {
        const char* mode = lazy ? "lazy: " : "eager: ";
        c.check(evaporatedBits(config(false, lazy)) == kLibm,
                std::string(mode) + "off: the libm's bits");
        c.check(evaporatedBits(config(true, lazy)) == kDet,
                std::string(mode) + "on: det::'s bits (golden)");
    }
}

void TestDeterministicMathReadersAgree(Checker& c) {
    // The const readers (#346) apply the factor the writers do, on either setting.
    for (const bool det : {false, true}) {
        Harness h(5, config(det, false));
        h.router.onAnt(AntMessage{AntType::Forward, 1, 9, 1, 0, 35}, 2);
        h.events.advance(kElapsed);
        double seen = 0.0;
        h.router.forEachTrail([&](NodeAddress, NodeAddress, double v) { seen = v; });
        c.check(std::bit_cast<std::uint64_t>(seen) == (det ? kDet : kLibm),
                det ? "on: forEachTrail reads det::'s value"
                    : "off: forEachTrail reads the libm's");
        c.check(std::bit_cast<std::uint64_t>(h.router.pheromone(1, 2)) ==
                    std::bit_cast<std::uint64_t>(seen),
                "the writer's value is the reader's");
    }
}

void TestDeterministicMathStatisticalDraw(Checker& c) {
    // Trails 1 and 0.5 toward 1: on, the draw is still ϕ / Σϕ, one uniform per decision.
    Harness h(5, config(true, false, true));
    h.router.onAnt(AntMessage{AntType::Forward, 1, 9, 1, 0, 35}, 2);
    h.router.onAnt(AntMessage{AntType::Forward, 1, 9, 2, 1, 35}, 3);
    constexpr int kDecisions = 6000;
    const int before = h.rng.draws();
    std::map<NodeAddress, int> count;
    for (int i = 0; i < kDecisions; ++i) {
        const AntDecision d = h.router.onTransitData(1, 6);
        ++count[d.action == RouteAction::Unicast ? d.nextHop : kInvalidAddress];
    }
    c.check(h.rng.draws() - before == kDecisions, "one draw per decision with two trails");
    c.check(count.size() == 2 && count[2] > 3700 && count[2] < 4300,
            "neighbour 2 takes about two thirds of the draws");
}

}  // namespace ara::core::test
