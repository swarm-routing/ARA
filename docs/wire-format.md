# Wire format

What ARA puts on the wire, byte by byte. The source is `core/ara-ant.h`; this
page follows it, and `core/test/test-ant-codec.cc` ("ant codec: the bytes of
wire version 1") pins the bytes below as literals, so the page, the header
and the test change together or a test fails.

**Status: a description, and the accepted v1.0.0 contract.** The layout is
what `main` ships. The stability statement at the end is the wire contract of
v1.0.0 ([#83](https://github.com/swarm-routing/ARA/issues/83)), accepted by
the maintainer on 2026-12-01
([#338](https://github.com/swarm-routing/ARA/issues/338#issuecomment-7296872577)).
It binds from the v1.0.0 release on, which is cut on the maintainer's request
only; until then the 0.x rule of [api-policy.md](api-policy.md) holds.

## The ant header, wire version 1

ARA has one control header: the ant, a forward ant (FANT) or a backward ant
(BANT) ([G02] §3.1; [fidelity.md](fidelity.md), "FANT"/"BANT" rows). It is a
fixed 16 bytes (`kAntWireSize`), with no variable-length part and no padding.
Multi-byte fields are little-endian, whatever the host (swarm-core's
`swarm-wire.h`).

| Bytes | Field | Type | Meaning |
|---|---|---|---|
| 0 | version | u8 | The wire version, `kAntWireVersion` = 1 |
| 1 | type | u8 | 1 = FANT, 2 = BANT (`AntType`) |
| 2–5 | source | i32 LE | The node that created this ant |
| 6–9 | destination | i32 LE | Where it is going |
| 10–13 | sequence | u32 LE | The creator's sequence number; a BANT repeats its FANT's |
| 14 | hops | u8 | Hops travelled before this one |
| 15 | ttl | u8 | Hops it may still travel |

[G02] §3.5 gives a control packet a sequence number beside what the IP header
holds (source, destination); the hop count and the TTL are repo choices
([fidelity.md](fidelity.md), "Initial FANT/BANT pheromone f(hops)" and "FANT
maximum hops / TTL"), as is the layout itself (org rule 3).

Addresses are swarm-core `NodeAddress` values (a signed 32-bit integer). What
a node's address is on a given host is the adapter's mapping, not part of the
format: the ns-3 adapter maps a node's main IPv4 address to it.

### Examples

A FANT from `0x01020304` to `-2`, sequence `0xA1B2C3D4`, 7 hops, TTL 35:

```text
01 01 04 03 02 01 FE FF FF FF D4 C3 B2 A1 07 23
```

A BANT from `0x12345678` to `9`, sequence `0x80000001`, 255 hops, TTL 0:

```text
01 02 78 56 34 12 09 00 00 00 01 00 00 80 FF 00
```

### What a decoder rejects

`decodeAnt` reads untrusted bytes and fails closed (`std::nullopt`) on:

- a version byte other than `kAntWireVersion`;
- a type other than 1 or 2;
- fewer than 16 bytes;
- any byte after the sixteenth.

Every field value is accepted beyond that (a TTL of 0 decodes; the router
decides what to do with it). An accepted buffer re-encodes to itself (the
seeded fuzz, "ant codec: seeded fuzz").

### On ns-3

`ns3::ara::AntHeader` (`ns3/model/ara-header.h`) is this codec as an
`ns3::Header`: the same 16 bytes, written with `writeAnt`. The adapter sends
an ant as a one-hop UDP datagram on port 5541 (`kAraPort`) carrying that
header; the port is the adapter's, not part of the format.

## What is not on the wire

- **The data flags.** A data packet's duplicate-error and backtrack flags
  ([G02] §3.2, §3.3) are an ns-3 packet tag (`DataFlagTag`), which exists only
  inside the simulator; `core/` defines no data header. A versioned data
  header in `core/`, for hosts that are not ns-3, is
  [#189](https://github.com/swarm-routing/ARA/issues/189), open.
- **Pheromone values, routes, neighbour lists.** No ARA message carries them;
  each node derives its trails from the ants and data it sees.

## The version rule

Org rule 3: a control header is a POD with a leading version byte, and
changing a field, its order, its width or its units bumps that byte. A node
drops an ant whose version it does not know. `kAntWireVersion` has been 1
since v0.1.0.

## The v1.0.0 contract (accepted 2026-12-01)

From v1.0.0 on:

1. Wire version 1 means the 16 bytes above, for good. A 1.x release neither
   changes them nor reuses the number 1 for another layout.
2. Any change to the ant's bytes takes a new version number and a major
   release, since a version 1 node drops what it cannot read.
3. A new header carries its own version byte and its own section on this
   page; adding one does not change the ant's version. The data header of
   [#189](https://github.com/swarm-routing/ARA/issues/189) is such a header:
   it comes after v1.0.0, if at all, as a 1.x minor (decided on #338), since
   ns-3 keeps `DataFlagTag` and no host reads it yet.
4. The type values 1 (FANT) and 2 (BANT) are never renumbered, and a new ant
   type bumps the version (so, by 2, a major): a version 1 decoder rejects a
   type other than 1 or 2, so a new type within version 1 would be dropped by
   v1 nodes with nothing on the wire to show why. A version 1 node reads every
   version 1 byte.

## References

- [G02] M. Güneş, U. Sorges, I. Bouazizi, 2002, <https://doi.org/10.1109/icppw.2002.1039715>.
- `core/ara-ant.h`, `core/ara-ant.cc`, `core/test/test-ant-codec.cc`.
- swarm-core's `core/swarm-wire.h` (the little-endian readers and writers).
