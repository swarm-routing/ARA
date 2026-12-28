# Architecture

How ARA is built: its layers, the ports between them, and which class
does what. For someone about to read or change the code. Where it sits in
the org: [the org's architecture](https://github.com/swarm-routing/.github/blob/main/docs/architecture.md).

## Layers

```mermaid
flowchart TB
    ns3["ns-3: IPv4, Wi-Fi, the event queue"]
    adapter["ns3/ adapter<br/>RoutingProtocol on SwarmRoutingBase"]
    core["core/<br/>Router, AntMessage, Config"]
    shared["swarm-core core/<br/>PheromoneTable, RouteDecision, wire helpers"]

    ns3 -->|"packets, failed sends"| adapter
    adapter -->|"onLocalData, onTransitData, onAnt, onRouteFailure"| core
    core -->|"decisions, ants to send, IRouterObserver"| adapter
    adapter -.->|"IClock, IRng, ITimerScheduler"| core
    core --> shared
```

- **`core/`** decides: the pheromone table, the next hop, route discovery,
  what happens after a failure, and the bytes of an ant. It never sees a
  packet, only addresses and ants. It includes only the C++ standard library and
  swarm-core's `core/` (golden rules 2 and 10), so it builds and tests without
  a simulator.
- **`ns3/`** moves the packets. It turns what ns-3 reports into calls on the
  router, and the router's answers into sends, deliveries and drops. It copies
  no default: an attribute for a `core::Config` field reads the core's.
- **swarm-core and swarm-adapter-ns3** hold what the org's protocols share: the
  table and the ports, and the ns-3 base class.

The licences follow the layers: `core/` is `MIT OR GPL-2.0-only`, `ns3/` is
`GPL-2.0-only` ([`LICENSING.md`](../LICENSING.md)).

## Classes and ports

`core::` is `ara::core::`.

| Class or port | File | What it does | Concept |
|---|---|---|---|
| [`core::Router`](https://swarm-routing.github.io/ARA/api/classara_1_1core_1_1Router.html) | [`core/ara-router.h`](../core/ara-router.h) | One node: its pheromone table, its histories and every decision | [Güneş et al., 2002](https://doi.org/10.1109/icppw.2002.1039715) §3 |
| [`core::Config`](https://swarm-routing.github.io/ARA/api/structara_1_1core_1_1Config.html) | [`core/ara-config.h`](../core/ara-config.h) | The protocol constants and switches | [configuration.md](configuration.md) |
| [`core::AntMessage`](https://swarm-routing.github.io/ARA/api/structara_1_1core_1_1AntMessage.html) | [`core/ara-ant.h`](../core/ara-ant.h) | A forward or backward ant, with its codec (`encodeAnt`, `decodeAnt`) | 2002 §3.1 |
| [`core::DataKey`](https://swarm-routing.github.io/ARA/api/structara_1_1core_1_1DataKey.html) | [`core/ara-router.h`](../core/ara-router.h) | What identifies one data packet, so a loop is noticed | 2002 §3.2 |
| [`core::FailureDecision`](https://swarm-routing.github.io/ARA/api/structara_1_1core_1_1FailureDecision.html) | [`core/ara-router.h`](../core/ara-router.h) | What to do with a packet whose next hop failed: another hop, back, or drop | 2002 §3.3 |
| [`ns3::ara::RoutingProtocol`](https://swarm-routing.github.io/ARA/api/classns3_1_1ara_1_1RoutingProtocol.html) | [`ns3/model/ara-routing-protocol.h`](../ns3/model/ara-routing-protocol.h) | The ns-3 adapter: one `core::Router` per node, its decisions carried out | none |
| [`ns3::ara::AntHeader`](https://swarm-routing.github.io/ARA/api/classns3_1_1ara_1_1AntHeader.html) | [`ns3/model/ara-header.h`](../ns3/model/ara-header.h) | The ant as an `ns3::Header` | none |
| [`ns3::ara::DataFlagTag`](https://swarm-routing.github.io/ARA/api/classns3_1_1ara_1_1DataFlagTag.html) | [`ns3/model/ara-header.h`](../ns3/model/ara-header.h) | The flag on a returned data packet: `Backtrack` or `DuplicateError` | 2002 §3.2, §3.3 |
| [`ns3::ara::DataFlagFilter`](https://swarm-routing.github.io/ARA/api/classns3_1_1ara_1_1DataFlagFilter.html) | [`ns3/model/ara-header.h`](../ns3/model/ara-header.h) | With `PrioritizeAnts`, puts returned data into the first queue band | [#137](https://github.com/swarm-routing/ARA/issues/137) |
| [`ns3::AraHelper`](https://swarm-routing.github.io/ARA/api/classns3_1_1AraHelper.html) | [`ns3/helper/ara-helper.h`](../ns3/helper/ara-helper.h) | Installs ARA on nodes | none |

From swarm-core and swarm-adapter-ns3:

| Class or port | What ARA uses it for |
|---|---|
| [`swarm::core::PheromoneTable`](https://swarm-routing.github.io/swarm-core/api/classswarm_1_1core_1_1PheromoneTable.html) | the table: pheromone per destination and neighbour |
| [`swarm::core::RouteDecision`](https://swarm-routing.github.io/swarm-core/api/structswarm_1_1core_1_1RouteDecision.html) | what the router answers: an action, a next hop, an ant |
| [`swarm::core::IClock`](https://swarm-routing.github.io/swarm-core/api/classswarm_1_1core_1_1IClock.html) | **port in:** the time, for evaporation and the histories |
| [`swarm::core::IRng`](https://swarm-routing.github.io/swarm-core/api/classswarm_1_1core_1_1IRng.html) | **port in:** every random draw; ns-3 gives it a seeded stream |
| [`swarm::core::ITimerScheduler`](https://swarm-routing.github.io/swarm-core/api/classswarm_1_1core_1_1ITimerScheduler.html) | **port in:** the relay delay and the discovery timeout |
| `core::Router::Sink` | **port out:** a callback that gets each ant the router sends by itself, and, with `bufferDuringDiscovery`, a `DiscardPending`: drop the packets held for that destination. With `dataAsFant`, `onLocalData` returns the forward ant to its caller instead, which sends it with the data |
| [`swarm::core::IRouterObserver`](https://swarm-routing.github.io/swarm-core/api/classswarm_1_1core_1_1IRouterObserver.html) | **port out:** what the router reports, read-only |
| [`ns3::SwarmRoutingBase`](https://swarm-routing.github.io/swarm-adapter-ns3/api/classns3_1_1SwarmRoutingBase.html) | the base of the adapter: control sockets, the deferred queue, reports of failed sends |

## Data flow

A route is found first. The forward ant leaves a trail back to the source on its
way out, and the backward ant leaves one to the destination on its way home:

```mermaid
sequenceDiagram
    participant S as Source
    participant R as Relay
    participant D as Destination
    Note over S: onLocalData: no trail, so the packet is dropped
    S->>R: forward ant (broadcast)
    Note over R: trail to the source
    R->>D: forward ant (broadcast, after a random delay)
    Note over D: trail to the source
    D->>R: backward ant (unicast)
    Note over R: trail to the destination
    R->>S: backward ant (unicast)
    Note over S: trail to the destination
```

Then one data packet over a relay:

```mermaid
sequenceDiagram
    participant SA as RoutingProtocol (source)
    participant SR as core::Router (source)
    participant RA as RoutingProtocol (relay)
    participant RR as core::Router (relay)
    SA->>SR: onLocalData(destination)
    SR-->>SA: Unicast, next hop
    SA->>SR: onDataSent: strengthens the trail to the destination
    SA->>RA: the packet
    RA->>RR: admitData: seen before?
    RA->>RR: onDataReceived: strengthens the trail to the source
    RA->>RR: onTransitData(destination)
    RR-->>RA: Unicast, next hop
    RA->>RR: onDataSent
    RA->>RA: sends it on
```

What happens when something goes wrong, with every switch at its default:

| Event | What ARA does |
|---|---|
| The source has no trail | drops the packet and starts a discovery |
| A relay has no trail | drops the packet |
| A packet arrives a second time (a loop) | sends it back flagged `DuplicateError`; the hop that gets it back removes that trail |
| The MAC gives up on a next hop | removes that trail and tries another; without one, a relay sends the packet back flagged `Backtrack`, and the source drops it and starts a discovery, unless one for that destination already runs or `maxDiscoveries` are running |
| A packet comes back flagged `Backtrack` | the same, one hop earlier; at the source, without another trail, it is dropped and a discovery starts, with the same exceptions |
| No backward ant arrives in time | sends the forward ant again if new data for that destination has come, up to `maxDiscoveryRetries` times |
| The node shuts down or crashes | forgets every trail, history and discovery (`Router::reset`) |

Pheromone fades with time, and a trail below `expiryThreshold` is gone. There
is no periodic timer for it: the router works the fading out when it is called.
The switches that change these steps are in
[`configuration.md`](configuration.md).

## Wire format

One control header, the ant: 16 bytes, little-endian, its version in the first
byte. It is the whole message, except with `DataAsFant`: there a forward ant
carries a data packet behind it. [`wire-format.md`](wire-format.md) has the
layout; the codec is in [`core/ara-ant.h`](../core/ara-ant.h). Data packets sent
on a trail get no ARA header. The two flags travel as an ns-3 packet tag, which
takes no bytes on the air.

## Decisions

The protocol's design decisions are rows of [`fidelity.md`](fidelity.md): each
is as the paper has it, a reading, a repo choice or a deviation, with the issue
that decided it. The ADRs:

- [0001](adr/0001-record-architecture-decisions.md): record architecture decisions.
