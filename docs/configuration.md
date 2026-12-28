# Configuration

Every parameter of ARA: its default, its unit, where the default comes
from and how to change it. For someone reproducing a result or tuning a
scenario.

## How to set a parameter

Each field of `core::Config` is an ns-3 attribute of
`ns3::ara::RoutingProtocol` with the same name in CamelCase. Its default is
read from `core::Config{}`, so the code holds one copy of every value.

```text
# on the command line of a program that calls CommandLine::Parse
# (ara-example, routing-compare)
--ns3::ara::RoutingProtocol::EvaporationRate=0.2

# in a script, before the nodes are installed
Config::SetDefault("ns3::ara::RoutingProtocol::EvaporationRate", DoubleValue(0.2));
```

Set them before the simulation starts: the router is built from them once, when
the node is initialized. `PrioritizeAnts` must be set earlier, before
`AraHelper::Install`, which reads it to install the priority queue: use
`AraHelper::Set` or `Config::SetDefault`. A device that already has a root
queue disc keeps it and gets no priority queue. An attribute refuses a value
outside its range. Times
are plain numbers of seconds. Without ns-3, pass a `core::Config` to
`core::Router`'s constructor; it checks no range.

With `BufferDuringDiscovery` on, held packets wait in swarm-adapter-ns3's
`ns3::DeferredPacketQueue`, whose attributes `MaxPackets` and `MaxAge` limit
them.

## Parameters

The long form of each row (the paper's wording, the readings, the deviations) is
in [`fidelity.md`](fidelity.md#parameters).

| Name | Type | Default | Unit | Range | Source | Set by |
|---|---|---|---|---|---|---|
| `evaporationRate` ([`core/ara-config.h`](../core/ara-config.h)): share of the pheromone lost per `evaporationPeriod` | `double` | `0.1` | none | > 0, <= 1 | repo choice ([#4](https://github.com/swarm-routing/ARA/issues/4)), swept in [#140](https://github.com/swarm-routing/ARA/issues/140); [Güneş & Spaniol, 2003](https://doi.org/10.1007/978-0-387-35703-4_9) §4.2 can be read as 0.1 or 0.9 | `EvaporationRate` |
| `evaporationPeriod` ([`core/ara-config.h`](../core/ara-config.h)): the time `evaporationRate` applies to; pheromone fades continuously | `Time` | `1` | s | > 0 | [Güneş & Spaniol, 2003](https://doi.org/10.1007/978-0-387-35703-4_9) §4.2 | `EvaporationPeriod` |
| `deposit` ([`core/ara-config.h`](../core/ara-config.h)): pheromone a data packet adds on each hop, in both directions | `double` | `0.1` | none | > 0 | [Güneş & Spaniol, 2003](https://doi.org/10.1007/978-0-387-35703-4_9) §4.2 | `Deposit` |
| `expiryThreshold` ([`core/ara-config.h`](../core/ara-config.h)): a trail with less pheromone is gone | `double` | `0.01` | none | >= 0 | repo choice, the old arm's value ([#4](https://github.com/swarm-routing/ARA/issues/4)) | `ExpiryThreshold` |
| `antTtl` ([`core/ara-config.h`](../core/ara-config.h)): how far an ant may travel | `uint8_t` | `35` | hops | >= 1, <= 255 | repo choice, the old arm's value ([#4](https://github.com/swarm-routing/ARA/issues/4)) | `AntTtl` |
| `relayJitterMax` ([`core/ara-config.h`](../core/ara-config.h)): a relayed forward ant waits a random time up to this | `Time` | `0.01` | s | >= 0 | repo choice, the old arm's value ([#4](https://github.com/swarm-routing/ARA/issues/4)) | `RelayJitterMax` |
| `discoveryTimeout` ([`core/ara-config.h`](../core/ara-config.h)): time without an answer before the forward ant is sent again; doubles each time | `Time` | `2.8` | s | > 0 | repo choice, the old arm's value ([#4](https://github.com/swarm-routing/ARA/issues/4)) | `DiscoveryTimeout` |
| `maxDiscoveryRetries` ([`core/ara-config.h`](../core/ara-config.h)): how often it is sent again, each time only if new data for the destination has arrived | `int` | `2` | none | >= 0, <= 2147483647 | repo choice, the old arm's value ([#4](https://github.com/swarm-routing/ARA/issues/4)) | `MaxDiscoveryRetries` |
| `historyCapacity` ([`core/ara-config.h`](../core/ara-config.h)): size of each list of ants and packets already seen; the oldest entry leaves first | `size_t` | `64` | entries | >= 1, <= 4294967295 | repo choice: a cap is required (golden rule 7, [#5](https://github.com/swarm-routing/ARA/issues/5)) | `HistoryCapacity` |
| `historyLifetime` ([`core/ara-config.h`](../core/ara-config.h)): how long an entry in those lists lives | `Time` | `30` | s | > 0 | repo choice, the old arm's value ([#4](https://github.com/swarm-routing/ARA/issues/4), [#109](https://github.com/swarm-routing/ARA/issues/109)) | `HistoryLifetime` |
| `pheromoneCapacity` ([`core/ara-config.h`](../core/ara-config.h)): (destination, neighbour) pairs in the pheromone table; a new one beyond it is not stored | `size_t` | `4096` | entries | >= 1, <= 4294967295 | repo choice: a cap is required (golden rule 7) | `PheromoneCapacity` |
| `maxDiscoveries` ([`core/ara-config.h`](../core/ara-config.h)): routes a node looks for at the same time | `size_t` | `64` | destinations | >= 1, <= 4294967295 | repo choice: a cap is required (golden rule 7) | `MaxDiscoveries` |
| `bufferDuringDiscovery` ([`core/ara-config.h`](../core/ara-config.h)): hold a source's data while its route is looked for, instead of dropping it | `bool` | `false` | none | `true`, `false` | off: repo choice, [#4](https://github.com/swarm-routing/ARA/issues/4) (the 2002 version: `dataAsFant`); on: [Güneş & Spaniol, 2003](https://doi.org/10.1007/978-0-387-35703-4_9) §4.5, [#5](https://github.com/swarm-routing/ARA/issues/5) | `BufferDuringDiscovery` |
| `statisticalPathSelection` ([`core/ara-config.h`](../core/ara-config.h)): draw data's next hop in proportion to the pheromone, instead of taking the strongest trail | `bool` | `false` | none | `true`, `false` | off: [#15](https://github.com/swarm-routing/ARA/issues/15); on: [Güneş & Spaniol, 2003](https://doi.org/10.1007/978-0-387-35703-4_9) §2.2, §5.2, [#135](https://github.com/swarm-routing/ARA/issues/135) | `StatisticalPathSelection` |
| `floodBackwardAnts` ([`core/ara-config.h`](../core/ara-config.h)): flood backward ants, instead of sending them back along the forward ant's path | `bool` | `false` | none | `true`, `false` | off: [#15](https://github.com/swarm-routing/ARA/issues/15); on: [Güneş & Spaniol, 2003](https://doi.org/10.1007/978-0-387-35703-4_9) §4.5, [#136](https://github.com/swarm-routing/ARA/issues/136) | `FloodBackwardAnts` |
| `oneRetryOnFailure` ([`core/ara-config.h`](../core/ara-config.h)): try only one other trail per packet and node after a failure | `bool` | `false` | none | `true`, `false` | off: [Güneş et al., 2002](https://doi.org/10.1109/icppw.2002.1039715) §3.3; on: [Güneş & Spaniol, 2003](https://doi.org/10.1007/978-0-387-35703-4_9) §4.3, [#138](https://github.com/swarm-routing/ARA/issues/138) | `OneRetryOnFailure` |
| `dataAsFant` ([`core/ara-config.h`](../core/ara-config.h)): send data without a route inside a forward ant; takes precedence over `bufferDuringDiscovery` | `bool` | `false` | none | `true`, `false` | off: repo choice, [#4](https://github.com/swarm-routing/ARA/issues/4); on: [Güneş & Spaniol, 2003](https://doi.org/10.1007/978-0-387-35703-4_9) §4.5 on the 2002 version, [#132](https://github.com/swarm-routing/ARA/issues/132) | `DataAsFant` |
| `lazyDecay` ([`core/ara-config.h`](../core/ara-config.h)): age only the table row an event touches | `bool` | `false` | none | `true`, `false` | repo choice: a cost switch, [#50](https://github.com/swarm-routing/ARA/issues/50) | `LazyDecay` |
| `minimumPheromone` ([`core/ara-config.h`](../core/ara-config.h)): keep a faded trail at `expiryThreshold` until a failed link, a duplicate error or a reset removes it | `bool` | `false` | none | `true`, `false` | off: [Güneş et al., 2002](https://doi.org/10.1109/icppw.2002.1039715) §3.4; on: [Güneş & Spaniol, 2003](https://doi.org/10.1007/978-0-387-35703-4_9) §4.4, [#335](https://github.com/swarm-routing/ARA/issues/335) | `MinimumPheromone` |
| `deterministicMath` ([`core/ara-config.h`](../core/ara-config.h)): use swarm-core's own `pow`, not the C library's | `bool` | `true` | none | `true`, `false` | repo choice: the same bits on every platform, [#353](https://github.com/swarm-routing/ARA/issues/353) | `DeterministicMath` |
| `backtrackWithoutTrail` ([`core/ara-config.h`](../core/ara-config.h)): a relay without a trail sends the packet back, instead of dropping it | `bool` | `false` | none | `true`, `false` | repo choice: the papers do not say, [#282](https://github.com/swarm-routing/ARA/issues/282) | `BacktrackWithoutTrail` |
| `PrioritizeAnts` ([`ns3/model/ara-routing-protocol.cc`](../ns3/model/ara-routing-protocol.cc)): send ants and returned data ahead of other packets; an adapter switch, installed by `AraHelper::Install` | `bool` | `false` | none | `true`, `false` | off: [#15](https://github.com/swarm-routing/ARA/issues/15); on: [Güneş & Spaniol, 2003](https://doi.org/10.1007/978-0-387-35703-4_9) §4.5, [#137](https://github.com/swarm-routing/ARA/issues/137) | `PrioritizeAnts` |

The attributes also have the upper bound of their ns-3 type: 4294967295 for
`HistoryCapacity`, `PheromoneCapacity` and `MaxDiscoveries`, 2147483647 for
`MaxDiscoveryRetries`. They refuse a larger value.

`python3 -I tools/check_configuration.py` compares the Type, Default, Range and
Set by columns with the code; it is part of `make api-surface` and runs on every
pull request.

## Changing a default

A default changes in `core/ara-config.h`, in one pull request with:

- the source of the new value, in its comment and in `fidelity.md`;
- a paired comparison over at least 20 seeds that shows its effect (golden
  rule 6), read with `ns3-campaign verdicts`;
- its row here, and the API record (`python3 -I tools/api_surface.py generate`).

It is a breaking change under [`api-policy.md`](api-policy.md): the record's old
line goes.
