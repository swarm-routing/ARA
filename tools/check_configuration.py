#!/usr/bin/env python3
# Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
# SPDX-License-Identifier: MIT OR GPL-2.0-only
"""docs/configuration.md against the code (#470).

The table under `## Parameters` has one row for each field of `core::Config`
and each attribute of `ns3::ara::RoutingProtocol`. This check compares every
row's Type, Default, Range and attribute (Set by) with docs/api-surface.txt,
the API record that tools/api_surface.py generates from the headers and the
TypeId; run `api_surface.py check` first, so the record is the code's. A new,
renamed or removed field or attribute without its row fails too.

    python3 -I tools/check_configuration.py
    python3 -I tools/check_configuration.py --self-test

The last line is the verdict (`configuration: ok` or `configuration: FAIL`);
the exit status is 0 or 1. Standard library only.
"""

import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RECORD = "docs/api-surface.txt"
PAGE = "docs/configuration.md"
FIELD = re.compile(r"^core/ara-config\.h: ara::core::Config: (\S+) (\w+) = (.+);$")
FIELDS = "core/ara-config.h: ara::core::Config: "
ATTRIBUTES = ": TypeId ns3::ara::RoutingProtocol: attribute "
ATTRIBUTE = re.compile(
    r"^\S+: TypeId ns3::ara::RoutingProtocol: attribute (\w+): \w+Value\(([^;]+)\); Make(\w+)Checker(?:<(\w+)>)?\((.*)\)$"
)
HEADER = ["Name", "Type", "Default", "Unit", "Range", "Source", "Set by"]


def allowed(kind, ctype, args):
    """The Range cell for an attribute's checker; an integer type's maximum is its upper bound."""
    if kind == "Boolean":
        return "`true`, `false`"
    low, _, high = (a.strip() for a in args.partition(","))
    if not high and (bits := re.fullmatch(r"(u?)int(\d+)_t", ctype or "")):
        high = str(2 ** (int(bits[2]) - (not bits[1])) - 1)
    text = "> 0" if low == "positive" else f">= {number(low)}"
    return f"{text}, <= {number(high)}" if high else text


def number(text):
    """A number as the page writes it: 0.010 is 0.01, 1.0 is 1; no digit is lost."""
    if text in ("true", "false"):
        return text
    if re.fullmatch(r"-?\d+", text):
        return text  # as written: a float would round a 64-bit bound
    value = float(text)
    return str(int(value)) if value.is_integer() else repr(value)


def expected(record):
    """{name: (type, default, range, attribute)} from the API record, and the problems found."""
    fields, rows, problems = {}, {}, []
    for line in record.splitlines():
        if m := FIELD.match(line):
            fields[m[2]] = (m[1].removeprefix("std::"), number(m[3]))
        elif line.startswith(FIELDS):
            problems.append(f"cannot read (write it `type name = value;`): {line}")
    left = dict(fields)
    for line in record.splitlines():
        if not (m := ATTRIBUTE.match(line)):
            if ATTRIBUTES in line:
                problems.append(f"cannot read: {line}")
            continue
        attribute, value, kind, ctype, args = m.groups()
        if value.startswith("d."):
            field = value[2:]
            if field in rows:
                problems.append(f"{field}: two attributes, {rows[field][3]} and {attribute}")
            rows[field] = (*fields[field], allowed(kind, ctype, args), attribute)
            left.pop(field, None)
        else:  # an adapter switch, no field of the core's
            rows[attribute] = ("bool", number(value), allowed(kind, ctype, args), attribute)
    for field, (kind, default) in left.items():
        rows[field] = (kind, default, None, None)  # no attribute: the row says `rebuild`
    return rows, problems


def table(page):
    """{name: cells} of the table under `## Parameters`, and the problems found."""
    rows, problems, lines = {}, [], page.partition("\n## Parameters\n")[2].partition("\n## ")[0]
    cells = [
        [c.strip() for c in line.strip().strip("|").split("|")]
        for line in lines.splitlines()
        if line.startswith("|")
    ]
    if not cells or cells[0] != HEADER:
        return rows, [f"no table with the columns {', '.join(HEADER)} under ## Parameters"]
    for row in cells[2:]:
        name = re.match(r"`(\w+)`", row[0])
        if len(row) != len(HEADER) or not name:
            problems.append(f"not a row of {len(HEADER)} cells with a name: {' | '.join(row)[:80]}")
        elif name[1] in rows:
            problems.append(f"{name[1]}: two rows")
        else:
            rows[name[1]] = row
            problems += [f"{name[1]}: empty {h}" for h, c in zip(HEADER, row) if not c]
    return rows, problems


def compare(record, page):
    """Every difference between the page's table and the record, as text."""
    want, unread = expected(record)
    if not want:
        return [f"{RECORD} names no Config field and no attribute", *unread]
    rows, problems = table(page)
    problems += unread
    problems += [f"{n}: in the code, no row" for n in sorted(want.keys() - rows.keys())]
    problems += [f"{n}: a row, not in the code" for n in sorted(rows.keys() - want.keys())]
    for name in sorted(want.keys() & rows.keys()):
        kind, default, values, attribute = want[name]
        cells = dict(zip(HEADER, rows[name]))
        checks = {"Type": f"`{kind}`", "Default": f"`{default}`"}
        checks["Set by"] = f"`{attribute}`" if attribute else "rebuild"
        if values:
            checks["Range"] = values
        problems += [
            f"{name}: {column} is {cells[column]}, the code has {value}"
            for column, value in checks.items()
            if cells[column] != value
        ]
    return problems


def verdict(problems):
    for p in problems:
        print(f"  {p}")
    print("configuration: FAIL" if problems else "configuration: ok")
    return 1 if problems else 0


def self_test():
    record = (
        "core/ara-config.h: ara::core::Config: Time wait = 0.010;\n"
        "core/ara-config.h: ara::core::Config: std::size_t cap = 64;\n"
        "core/ara-config.h: ara::core::Config: double rate = 0.1;\n"
        "x.cc: TypeId ns3::ara::RoutingProtocol: attribute Rate: DoubleValue(d.rate); MakeDoubleChecker<double>(positive, 1.0)\n"
        "x.cc: TypeId ns3::ara::RoutingProtocol: attribute Wait: DoubleValue(d.wait); MakeDoubleChecker<double>(0.0)\n"
        "x.cc: TypeId ns3::ara::RoutingProtocol: attribute Ants: BooleanValue(false); MakeBooleanChecker()\n"
        "x.cc: TypeId ns3::ara::RoutingProtocol: attribute Cap: UintegerValue(d.cap); MakeUintegerChecker<uint16_t>(1)\n"
    )
    good = (
        "# C\n\n## Parameters\n\n| " + " | ".join(HEADER) + " |\n|" + "---|" * 7 + "\n"
        "| `rate` (x) | `double` | `0.1` | none | > 0, <= 1 | s | `Rate` |\n"
        "| `wait` (x) | `Time` | `0.01` | s | >= 0 | s | `Wait` |\n"
        "| `cap` (x) | `size_t` | `64` | entries | >= 1, <= 65535 | s | `Cap` |\n"
        "| `Ants` (x) | `bool` | `false` | none | `true`, `false` | s | `Ants` |\n\n## Next\n"
    )
    cases = [
        ("the page as the code", good, 0),
        ("a changed default", good.replace("`0.1`", "`0.2`"), 1),
        ("a changed range", good.replace("> 0, <= 1", "> 0"), 1),
        ("a changed type", good.replace("`size_t`", "`int`"), 1),
        ("a renamed attribute", good.replace("`Wait` |", "`Delay` |"), 1),
        ("a missing row", re.sub(r"\| `cap`.*\n", "", good), 1),
        (
            "a row too many",
            good.replace(
                "\n\n## Next", "\n| `old` | `int` | `1` | none | any | s | rebuild |\n\n## Next"
            ),
            1,
        ),
        ("the same row twice", re.sub(r"(\| `cap`.*\n)", r"\1\1", good), 1),
        ("an empty source", good.replace("| >= 0 | s |", "| >= 0 |  |"), 1),
        ("no table", "# C\n", 4 + 1),
    ]
    failed = [name for name, page, n in cases if len(compare(record, page)) != n]
    records = [
        (
            "a default that differs in the eighth digit",
            record.replace("rate = 0.1;", "rate = 0.10000001;"),
        ),
        ("a wider integer type", record.replace("uint16_t", "uint32_t")),
        ("a field it cannot read", record + FIELDS + "bool extra{false};\n"),
        ("an attribute it cannot read", record + "x.cc" + ATTRIBUTES + "Extra: StringValue(x)\n"),
        (
            "two attributes for one field",
            record.splitlines()[3].replace("Rate", "ARate", 1) + "\n" + record,
        ),
    ]
    failed += [name for name, changed in records if len(compare(changed, good)) != 1]
    for bits, high in ((32, "4294967295"), (64, "18446744073709551615")):
        wider = record.replace("uint16_t", f"uint{bits}_t")
        if compare(wider, good.replace("65535", high)):
            failed.append(f"the exact bound of uint{bits}_t")
    failed += ["an empty record"] if len(compare("", good)) != 1 else []
    print(f"self-test: FAIL: {', '.join(failed)}" if failed else "self-test: ok")
    return 1 if failed else 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    if argv:
        print(__doc__)
        return 2
    text = []
    for path in (RECORD, PAGE):
        with open(os.path.join(REPO, path), encoding="utf-8") as f:
            text.append(f.read())
    return verdict(compare(*text))


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
