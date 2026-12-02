// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: MIT OR GPL-2.0-only
//
// Algorithmic trends of ARA's router on swarm-core's discrete-event testbench
// (core/testbench/swarm-testbench.h; #151): N routers over a scripted
// topology and an ideal MAC, ants and data both on the air, no simulator. A
// failure here is the algorithm's, not a PHY's or a harness's. Asserted as
// trends and bounds, never exact counts (swarm-routing/AntHocNet#155).
//
//   partition    the destination is cut off: control stays bounded by the
//                retry rule and stops once the source stops sending
//   link break   the trail in use breaks: data comes back to the source
//                ([G02] §3.3), which finds the other path, and delivery resumes
//   determinism  one seed and script, one digest (org rule 5)
//
// The adapter does what the ns-3 adapter (ns3/model/ara-routing-protocol.cc)
// does with the router's decisions, on the testbench's ports instead of
// ns-3's. A plain ctest executable outside the NamedTest list, as
// test-contract.cc: the ns-3 suite builds core/ on a swarm-core module that
// need not ship the testbench.
#include "ara-ant.h"
#include "ara-config.h"
#include "ara-router.h"
#include "testbench/swarm-testbench.h"

#include <cstdint>
#include <cstdio>
#include <memory>
#include <optional>

namespace {

namespace tb = swarm::core::testbench;
using ara::core::AntDecision;
using ara::core::AntMessage;
using ara::core::Config;
using ara::core::DataKey;
using ara::core::FailureDecision;
using ara::core::Router;
using swarm::core::kInvalidAddress;
using swarm::core::NodeAddress;
using swarm::core::RouteAction;
using swarm::core::Time;

/// What a data packet carries besides its key: the ns-3 adapter's DataFlagTag.
enum class Flag : std::uint8_t { None, DuplicateError, Backtrack };

/// One frame on the testbench's air: an ant, or a data packet.
struct Frame {
    std::optional<AntMessage> ant;
    DataKey key;  ///< data only
    Flag flag = Flag::None;
};

/// The kind byte for the counters and the trace: the ant's type (1, 2), data 10.
constexpr std::uint8_t kFant = 1;
constexpr std::uint8_t kData = 10;
std::uint8_t KindOf(const Frame& f) {
    return f.ant ? static_cast<std::uint8_t>(f.ant->type) : kData;
}

/// The testbench clock as the non-const IClock the router takes.
class ClockView : public swarm::core::IClock {
public:
    explicit ClockView(const swarm::core::IClock& clock) : clock_(clock) {}
    Time now() const override { return clock_.now(); }

private:
    const swarm::core::IClock& clock_;
};

/// Node 0 sends data toward `dest` every `period` s in [start, stop).
struct Traffic {
    NodeAddress dest = kInvalidAddress;
    Time start = 1.0;
    Time stop = 1.0;
    Time period = 0.5;
};

class AraNode : public tb::INodeAdapter<Frame> {
public:
    AraNode(tb::NodePorts<Frame>& ports, const Traffic& traffic)
        : ports_(ports), clock_(ports.clock()),
          router_(ports.address(), Config{}, clock_, ports.rng(), ports.timers(),
                  [this](const AntDecision& d) { sendAnt(d); }),
          traffic_(traffic) {}

    void start() override {
        if (ports_.address() == 0 && traffic_.dest != kInvalidAddress) {
            ports_.timers().schedule(traffic_.start, [this] { sendData(); });
        }
    }

    void receive(NodeAddress from, const Frame& f) override {
        if (f.ant) {
            router_.onAnt(*f.ant, from);
            return;
        }
        const NodeAddress dest = f.key.dest;
        switch (f.flag) {
        case Flag::DuplicateError:
            router_.onDuplicateError(dest, from);
            return;
        case Flag::Backtrack:
            carryOut(router_.onRouteFailure(f.key, from), f);
            return;
        case Flag::None:
            break;
        }
        if (!router_.admitData(f.key, from)) {
            ports_.unicast(from, Frame{std::nullopt, f.key, Flag::DuplicateError});
            return;
        }
        router_.onDataReceived(f.key.source, from);
        if (dest == ports_.address()) {
            (void)router_.onTransitData(dest);
            ++delivered;
            lastDelivery = ports_.clock().now();
            return;
        }
        const AntDecision d = router_.onTransitData(dest, from);
        if (d.action == RouteAction::Unicast) {
            forward(f.key, d.nextHop, Flag::None);
        }
    }

    void undelivered(NodeAddress to, const Frame& f) override {
        // The MAC gave up: [G02] §3.3 for data; a BANT is simply lost.
        if (!f.ant) {
            carryOut(router_.onRouteFailure(f.key, to), f);
        }
    }

    const Router& router() const { return router_; }
    std::uint64_t delivered = 0;
    Time lastDelivery = -1.0;

private:
    void sendData() {
        const Time now = ports_.clock().now();
        if (now >= traffic_.stop) return;
        const DataKey key{ports_.address(), traffic_.dest, 17, nextId_++};
        const AntDecision d = router_.onLocalData(traffic_.dest);
        if (d.action == RouteAction::Unicast) {
            forward(key, d.nextHop, Flag::None);
        }  // else no trail: dropped, and the router has started a discovery
        ports_.timers().schedule(traffic_.period, [this] { sendData(); });
    }
    void forward(const DataKey& key, NodeAddress next, Flag flag) {
        if (flag == Flag::None) router_.onDataSent(key.dest, next);
        ports_.unicast(next, Frame{std::nullopt, key, flag});
    }
    void carryOut(const FailureDecision& d, const Frame& f) {
        if (d.decision.action != RouteAction::Unicast) return;  // dropped
        forward(f.key, d.decision.nextHop, d.backtrack ? Flag::Backtrack : Flag::None);
    }
    void sendAnt(const AntDecision& d) {
        if (!d.message) return;
        const Frame f{*d.message, DataKey{}, Flag::None};
        if (d.action == RouteAction::Broadcast) {
            ports_.broadcast(f);
        } else if (d.action == RouteAction::Unicast) {
            ports_.unicast(d.nextHop, f);
        }
    }

    tb::NodePorts<Frame>& ports_;
    ClockView clock_;
    Router router_;
    Traffic traffic_;
    std::uint16_t nextId_ = 0;
};

int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL  %s\n", what);
    }
}

std::unique_ptr<tb::Network<Frame>> makeNetwork(tb::Topology topology, std::uint64_t seed,
                                                const Traffic& traffic) {
    auto net = std::make_unique<tb::Network<Frame>>(std::move(topology),
                                                    tb::NetworkConfig{.seed = seed}, KindOf);
    net->install(
        [traffic](tb::NodePorts<Frame>& p) { return std::make_unique<AraNode>(p, traffic); });
    return net;
}

/// FANTs node `node` originated or relayed (a broadcast counts once) after `t`.
std::uint64_t fantsAfter(const tb::Network<Frame>& net, Time t, NodeAddress node) {
    std::uint64_t n = 0;
    for (const tb::TraceRecord& r : net.trace()) {
        n += r.t > t && r.event == tb::TraceEvent::Broadcast && r.kind == kFant &&
             (node == kInvalidAddress || r.from == node);
    }
    return n;
}

// The destination is cut off for the whole run: 6-node line, link 2-3 down.
// Node 0 sends 2 packets a second for 10 s (20 packets), then stops. Each
// packet that finds no trail starts a discovery only when none is running,
// and a discovery sends at most 1 + maxDiscoveryRetries FANTs, each retry only
// while the source keeps sending (fidelity "FANT retries"). So:
//  - node 0's own FANTs are at most 20 x (1 + 2): bounded by the traffic, not
//    by time;
//  - once the source stops at 10 s, the last discovery ends within its
//    timeouts, 2.8 + 5.6 + 11.2 = 19.6 s (the timeout doubles), so after
//    10 + 19.6 s no node sends a FANT: the partition does not keep control
//    alive on its own.
void partitionStaysBounded() {
    tb::Topology t = tb::Topology::line(6);
    t.disconnect(2, 3);
    auto net = makeNetwork(std::move(t), 1, Traffic{5, 1.0, 11.0, 0.5});
    net->run(60.0);
    const Config c{};
    const std::uint64_t own = fantsAfter(*net, -1.0, 0);
    check(own > 0, "partition: the source tried to discover");
    check(own <= 20u * (1u + static_cast<std::uint64_t>(c.maxDiscoveryRetries)),
          "partition: the source's FANTs stay within 1 + retries per packet");
    check(fantsAfter(*net, 11.0 + 2.8 + 5.6 + 11.2, kInvalidAddress) == 0,
          "partition: no FANT anywhere once the last discovery's timeouts ran out");
    check(net->nodeAs<AraNode>(5).delivered == 0, "partition: nothing reaches the far side");
    check(net->nodeAs<AraNode>(0).router().pendingDiscoveries() == 0,
          "partition: no discovery left pending at the end");
}

/// The ring 0-1-2-3-4-0, node 0 sending to node 2 four packets a second for
/// 20 s, run to 5 s; then the last link of the path the data takes is cut
/// (which way the discovery settled depends on the FANT relay jitter, so the
/// path is read, not assumed). Returns the path's first hop and the cut link.
struct Break {
    NodeAddress firstHop = kInvalidAddress;
    NodeAddress cutFrom = kInvalidAddress;
};
Break ringToTheBreak(tb::Network<Frame>& net) {
    net.run(5.0);
    Break b;
    b.firstHop = net.nodeAs<AraNode>(0).router().peekNextHop(2);
    NodeAddress at = 0;
    for (int hops = 0; hops < 5 && at != 2 && at != kInvalidAddress; ++hops) {
        const NodeAddress next = net.nodeAs<AraNode>(at).router().peekNextHop(2);
        if (next == 2) b.cutFrom = at;
        at = next;
    }
    if (b.cutFrom != kInvalidAddress) net.setLink(b.cutFrom, 2, false);
    return b;
}
std::unique_ptr<tb::Network<Frame>> ring(std::uint64_t seed) {
    tb::Topology t(5);
    t.connect({{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 0}});
    return makeNetwork(std::move(t), seed, Traffic{2, 1.0, 21.0, 0.25});
}

// A trail in use breaks and the network still has another path. At 5 s the
// link into the destination on the path in use goes down (ringToTheBreak).
// The next packet's unicast over it fails at the MAC: the relay has no other
// trail, so the packet backtracks hop by hop to the source, each hop dropping
// its dead trail ([G02] §3.3), and the source takes its other neighbour,
// laying a trail by data or by a new discovery. Bounds: the MAC failure is
// seen (the break was on the path), delivery resumes and lasts to the end,
// at most one discovery's FANTs (1 + retries) from the source after the
// break, and the source ends on its other neighbour.
void linkBreakRecovers() {
    auto net = ring(1);
    const Break b = ringToTheBreak(*net);
    const auto& src = net->nodeAs<AraNode>(0);
    const auto& dst = net->nodeAs<AraNode>(2);
    const std::uint64_t before = dst.delivered;
    check(before > 0, "link break: data delivered before the break");
    check(b.cutFrom != kInvalidAddress, "link break: the path in use reaches the destination");
    net->run(22.0);
    const Config c{};
    check(net->undeliveredTotal() > 0, "link break: the MAC saw the broken link");
    check(dst.delivered > before, "link break: delivery resumes after the break");
    check(dst.lastDelivery > 15.0, "link break: still delivering in the last stretch");
    check(fantsAfter(*net, 5.0, 0) <= 1u + static_cast<std::uint64_t>(c.maxDiscoveryRetries),
          "link break: at most one discovery's FANTs from the source after the break");
    const NodeAddress other = b.firstHop == 1 ? 4 : 1;
    check(src.router().peekNextHop(2) == other,
          "link break: the source routes over its other neighbour");
}

std::uint64_t digestOf(std::uint64_t seed) {
    auto net = ring(seed);
    (void)ringToTheBreak(*net);
    net->run(22.0);
    return net->digest();
}

void sameSeedSameDigest() {
    const std::uint64_t first = digestOf(1);
    const std::uint64_t second = digestOf(1);  // a second, independent run
    check(first == second, "determinism: one seed and script, one digest");
}

}  // namespace

int main() {
    partitionStaysBounded();
    linkBreakRecovers();
    sameSeedSameDigest();
    std::printf("%s: %d failure(s)\n", failures == 0 ? "ok" : "FAIL", failures);
    return failures == 0 ? 0 : 1;
}
