// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: GPL-2.0-only
//
// ARA as an arm of swarm-routing/ns3-tools' comparison harness (routing-bench,
// AntHocNet ADR-0027): compiled only when routing-bench is installed beside
// this module (CMakeLists.txt). routing-compare finds this file and calls
// RegisterArms_ara() at start-up; the arm's name is `ara`, the token AntHocNet's
// `adaptive` arm used, so v2.5.0's command lines run the new module unchanged.
// The two never share a build: a duplicate name aborts.
#include "ns3/ara-helper.h"
#include "ns3/ara-routing-protocol.h"
#include "ns3/routing-bench-arm.h"

namespace ns3 {
namespace ara {
namespace {

/// DataDiscard (#468) into the harness's book of each packet's fate: a route
/// drop, since the node had no trail left for it, or its trail was a loop.
void BookDiscard(bench::Measurement* m, const Ipv4Header& ip, Ptr<const Packet> p,
                 RoutingProtocol::DiscardReason) {
    m->BookPacketFate(ip, p, bench::PacketFate::Route);
}

class AraArm : public bench::Arm {
public:
    std::string Name() const override { return "ara"; }
    void InstallRouting(InternetStackHelper& internet, bench::RunContext&) override {
        internet.SetRoutingHelper(m_helper);
    }
    int64_t AssignStreams(bench::RunContext& run, int64_t stream) override {
        return m_helper.AssignStreams(run.nodes, stream);
    }
    // InstallRouting only names the helper; the monitors AraHelper::Install
    // would add (a WifiLinkMonitor per wifi node) are added here instead.
    // The bench sets the protocol's attributes as defaults, so the queue disc
    // of PrioritizeAnts (#137) is installed here, before the bench assigns
    // the addresses, only where the switch is on.
    void AfterStack(bench::RunContext& run) override {
        SwarmMonitorHelper().Install(run.nodes);
        InstallAntPriority(run.nodes);
    }
    // ARA sends a packet again after a MAC loss, so it can be lost on several
    // hops: its drops are booked per packet (its terminal fate), not per loss
    // event (#467). UDP only, as the harness keys a packet by (flow, seq).
    // The packets ARA discards without an ns-3 drop are booked too (#468).
    void ConnectTraces(bench::RunContext& run, bench::Measurement& m) override {
        if (run.transport == "tcp") return;
        m.TrackPacketFate();
        for (uint32_t i = 0; i < run.nodes.GetN(); ++i) {
            run.nodes.Get(i)->GetObject<RoutingProtocol>()->TraceConnectWithoutContext(
                "DataDiscard", MakeBoundCallback(&BookDiscard, &m));
        }
    }

private:
    AraHelper m_helper;
};

Ptr<bench::Arm> MakeAraArm() {
    return Create<AraArm>();
}

}  // namespace
}  // namespace ara

namespace bench {

void RegisterArms_ara();

void RegisterArms_ara() {
    RegisterArm("ara", "ARA, standalone on swarm-core (Gunes, Sorges & Bouazizi 2002)",
                &ara::MakeAraArm);
}

}  // namespace bench
}  // namespace ns3
