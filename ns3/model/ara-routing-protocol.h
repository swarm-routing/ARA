// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: GPL-2.0-only
//
// ARA's ns-3 adapter: an ns3::SwarmRoutingBase that hosts one core::Router
// (core/ara-router.h) per node and carries out its decisions (golden rule 10).
// It only converts: ants between AntHeader bytes and core::AntMessage, IPv4
// addresses to core addresses, and the router's RouteDecisions into
// SwarmRoutingBase's sends. Time, randomness and timers are swarm-core's ports
// over ns-3 (Simulator::Now, a stream AssignStreams pins, Simulator::Schedule),
// so a fixed seed gives byte-identical runs (org rule 5). Written fresh on
// swarm-core; the control port is the one AntHocNet's `ara` arm used.
//
// What the core decides, the adapter does:
//  - data this node originates: core::Router::onLocalData. A Unicast is the
//    next hop. A Drop (no trail) has already started a discovery or counted
//    as demand for its retry; the packet is dropped, never held (fidelity
//    "Data packets waiting for a route": no buffering in core/ or here). The
//    base sends a packet with no next hop to its deferred queue and calls
//    StartDiscovery, which discards it at once through its error callback.
//    With the BufferDuringDiscovery attribute (core Config
//    bufferDuringDiscovery, off by default; #5), the core answers Queue while
//    its discovery runs and StartDiscovery leaves the packet in the base's
//    queue (MaxPackets, MaxAge). An ant or a data packet that lays a trail
//    toward a destination with held packets releases them
//    (ReleaseIfRouted); a discovery that ends with no trail sends the core's
//    DiscardPending, which drops them. Only this node's own data is held: a
//    packet in transit with no trail is dropped, as the core decides, even
//    while this node holds packets for the same destination
//    (DiscardTransit).
//  - data in transit: core::Router::nextHop, the highest-pheromone neighbour;
//    none drops the packet the same way.
//  - route maintenance by data ([G02] §3.2): every data packet this node
//    hands to a next hop (OnDataForwarded, at the source and at each relay)
//    goes to core::Router::onDataSent, and every data packet that arrives
//    from a neighbour (OnDataReceived, at a relay and at the destination) to
//    core::Router::onDataReceived.
//  - loop prevention and route failure ([G02] §3.2, §3.3): every arriving
//    data packet goes to core::Router::admitData; a duplicate goes back to
//    its sender flagged DUPLICATE_ERROR, whose arrival drops that link
//    (onDuplicateError). A packet the Wi-Fi MAC gave up on
//    (OnDataUndelivered) or that came back flagged Backtrack goes to
//    onRouteFailure, whose answer ResendData carries out: another trail, or
//    back to the previous hop flagged Backtrack. The flags are a packet tag
//    (DataFlagTag, ara-header.h).
//  - ants: the core's Broadcast and Unicast decisions, as one-hop UDP sends.
//  - the observer: the core reports through SwarmRoutingBase::Observer()
//    (ControlTx/ControlRx/RouteChanged/DataDecision/StateSize trace sources,
//    GetRouterStats), and the FANT/BANT kind names are registered with the
//    TypeId. Transit data asks core::Router::onTransitData; at the
//    destination, OnDataReceived reports the core's Deliver.
#ifndef ARA_ROUTING_PROTOCOL_H
#define ARA_ROUTING_PROTOCOL_H

#include "ns3/swarm-ns3-ports.h"
#include "ns3/swarm-routing-base.h"
#include "ns3/traced-callback.h"

#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <utility>

namespace ara::core {
class Router;
struct FailureDecision;
}  // namespace ara::core

namespace ns3 {
namespace ara {

/// ARA's simulator-free core (core/), from inside ns3::ara.
namespace core = ::ara::core;

class RoutingProtocol : public SwarmRoutingBase {
public:
    /// UDP port of FANTs and BANTs (AntHocNet's `ara` arm: 5541).
    static constexpr uint16_t kAraPort = 5541;

    static TypeId GetTypeId();
    RoutingProtocol();
    ~RoutingProtocol() override;

    /// The neighbour the core would hand data for `dst` to now, or
    /// Ipv4Address() when it has no trail (or the protocol has not started).
    Ipv4Address NextHop(Ipv4Address dst);

    /// The PrioritizeAnts attribute (#137): an adapter switch, not a core
    /// constant (priority is queueing, rule 10). AraHelper::Install and the
    /// bench arm read it to install the PrioQueueDisc (InstallAntPriority).
    bool PrioritizesAnts() const { return m_prioritizeAnts; }

    /// An ant this node sent: (core::AntType as its wire byte, broadcast).
    typedef void (*AntTxCallback)(uint8_t type, bool broadcast);

    /// Why this node discarded a data packet no ns-3 drop reports (#468).
    enum class DiscardReason : uint8_t {
        NoOtherTrail,  ///< sent back to this node, which has no other trail for it
        Loop,          ///< sent back as a duplicate, DUPLICATE_ERROR ([G02] §3.2)
    };
    /// A data packet discarded so: its IP header, and the packet from its
    /// transport header on.
    typedef void (*DataDiscardCallback)(const Ipv4Header& header, Ptr<const Packet> packet,
                                        DiscardReason reason);

    /// Keeps the node's Ipv4 (the base's is private), for DataAsFant's
    /// delivery at the destination (#132), then hands it to the base.
    void SetIpv4(Ptr<Ipv4> ipv4) override;

protected:
    void DoInitialize() override;
    void DoDispose() override;

    uint16_t ControlPort() const override { return kAraPort; }
    Ipv4Address SelectNextHop(Ipv4Address dst, Ipv4Address src, Ipv4Address prev,
                              Ptr<const Packet> p) override;
    void StartDiscovery(Ipv4Address dst) override;
    void RecvControl(Ptr<Packet> p, Ipv4Address from, Ipv4Address receiver) override;
    bool OnDataReceived(Ptr<const Packet> p, const Ipv4Header& header, Ipv4Address prev) override;
    void OnDataForwarded(Ptr<const Packet> p, const Ipv4Header& header, Ipv4Address next) override;
    void OnDataUndelivered(Ptr<const Packet> p, const Ipv4Header& header, Ipv4Address failedNext,
                           Ipv4Address prev) override;
    /// Node lifecycle (#100). ARA defines no leaving message ([G02], [GS03]),
    /// so a shutdown sends nothing and clears as a crash does: the core's
    /// reset (every trail, history and discovery) and the adapter's own
    /// state. The base has already cancelled the timers and dropped the held
    /// packets. ARA has no periodic timer (evaporation is computed on read),
    /// so a start re-initialises nothing.
    void DoNodeShutdown() override;
    void DoNodeCrash() override;

private:
    /// The core's clock port. Clock() is const and the router takes a
    /// mutable reference; SwarmClock is stateless, so this one reads the same.
    SwarmClock m_clock;
    std::unique_ptr<core::Router> m_router;
    /// The BufferDuringDiscovery attribute: core Config bufferDuringDiscovery.
    bool m_buffer;
    /// The StatisticalPathSelection attribute: core Config
    /// statisticalPathSelection (#135).
    bool m_statistical;
    /// The FloodBackwardAnts attribute: core Config floodBackwardAnts (#136).
    bool m_floodBants;
    /// The OneRetryOnFailure attribute: core Config oneRetryOnFailure (#138).
    bool m_oneRetry;
    /// The PrioritizeAnts attribute (#137): ants carry kAntPriority.
    bool m_prioritizeAnts;
    /// The DataAsFant attribute: core Config dataAsFant (#132).
    bool m_dataAsFant;
    /// The LazyDecay attribute: core Config lazyDecay (#50).
    bool m_lazyDecay;
    /// The MinimumPheromone attribute: core Config minimumPheromone (#335).
    bool m_minimumPheromone;
    /// The DeterministicMath attribute: core Config deterministicMath (#353).
    bool m_deterministicMath;
    /// The BacktrackWithoutTrail attribute: core Config backtrackWithoutTrail (#282).
    bool m_backtrackWithoutTrail;
    /// With DataAsFant (#132): the sequence numbers of the FANTs onLocalData
    /// chose for this node's own packets with no trail, per destination, in
    /// order (the rest of each FANT is this node, hops 0 and AntTtl);
    /// StartDiscovery pairs them with the packets the base deferred (bounded
    /// by HistoryCapacity per destination).
    std::map<swarm::core::NodeAddress, std::deque<uint32_t>> m_pendingFants;
    /// A FANT's identity: (its source, its sequence number).
    using FantKey = std::pair<swarm::core::NodeAddress, uint32_t>;
    /// At a relay: the data packet (IP header and payload) each received
    /// FANT carried, until the core relays that FANT; oldest evicted first,
    /// at most HistoryCapacity (org rule 7).
    std::map<FantKey, Ptr<Packet>> m_carried;
    std::deque<FantKey> m_carriedOrder;
    /// At the destination: the FANTs whose data was delivered (once each),
    /// bounded the same way.
    std::set<FantKey> m_delivered;
    std::deque<FantKey> m_deliveredOrder;
    /// The node's Ipv4 (SetIpv4).
    Ptr<Ipv4> m_ipv4Here;
    /// With DataAsFant: sends each of this node's own deferred packets to
    /// `dst` in a FANT onLocalData chose; the rest are dropped as before.
    void SendDataFants(Ipv4Address dst);
    /// With DataAsFant: hands the carried IP packet `ip` up this node's stack
    /// on the interface toward `from` (Ipv4L3Protocol::Receive), so the
    /// normal input path delivers it.
    void DeliverCarried(Ptr<Packet> ip, Ipv4Address from);
    /// A FANT, with the priority tag when PrioritizeAnts is on.
    Ptr<Packet> TagAnt(Ptr<Packet> p) const;
    /// The core's constants (core/ara-config.h), one attribute each (#108),
    /// copied into the router's Config by DoInitialize. Their defaults are
    /// core::Config's, read in GetTypeId and in the constructor, never typed
    /// here; times are doubles in seconds, as in the core, so the default
    /// path hands the router core::Config{} to the bit.
    double m_evaporationRate;
    double m_evaporationPeriod;
    double m_deposit;
    double m_expiryThreshold;
    uint8_t m_antTtl;
    double m_relayJitterMax;
    double m_discoveryTimeout;
    int32_t m_maxDiscoveryRetries;
    uint32_t m_historyCapacity;
    double m_historyLifetime;
    uint32_t m_pheromoneCapacity;
    uint32_t m_maxDiscoveries;
    /// With buffering on: sends the packets held for `dst` when the core now
    /// has a trail toward it. Asks the core nothing when none are held.
    void ReleaseIfRouted(Ipv4Address dst);
    /// With buffering on: the uid of the transit packet SelectNextHop just
    /// found no trail for. RouteInput defers it and calls StartDiscovery
    /// before anything else runs, which reads and clears it.
    std::optional<uint64_t> m_transitNoTrail;
    /// Drops the deferred packet `uid` to `dst` (Discarded, through its error
    /// callback) and keeps the others held for `dst`.
    void DiscardTransit(Ipv4Address dst, uint64_t uid);
    /// Sends a packet as onRouteFailure decided: to another trail, or back to
    /// the previous hop flagged Backtrack; nothing, and false, for a Drop.
    bool CarryOut(const core::FailureDecision& d, Ptr<const Packet> p, const Ipv4Header& header);
    TracedCallback<uint8_t, bool> m_antTx;
    TracedCallback<const Ipv4Header&, Ptr<const Packet>, DiscardReason> m_dataDiscard;
};

}  // namespace ara
}  // namespace ns3

#endif  // ARA_ROUTING_PROTOCOL_H
