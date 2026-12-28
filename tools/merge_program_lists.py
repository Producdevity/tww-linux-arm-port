#!/usr/bin/env python3
"""Usage: merge_program_lists.py OUT LIST...

Adds the programs of each Starlet program list to OUT (the shipped
packaging/ports/windwaker/windwaker/programs.list), keeping OUT's order and
appending new programs in the order the lists recorded them. Lines that do not
parse (a line cut short when the game exited) are left out."""

import re
import sys

HEADERS = ("# starlet program list 1", "# galaxy program list 1")
WORDS = re.compile(r"^[0-9a-f]+( [0-9a-f]+)*$")


def programs(path):
    with open(path) as f:
        lines = f.read().splitlines()
    if not lines or lines[0] not in HEADERS:
        raise SystemExit(f"{path} is not a Starlet program list")
    return [line for line in lines[1:] if WORDS.match(line)]


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    out, inputs = sys.argv[1], sys.argv[2:]
    merged = programs(out)
    seen = set(merged)
    before = len(merged)
    for path in inputs:
        added = 0
        for line in programs(path):
            if line not in seen:
                seen.add(line)
                merged.append(line)
                added += 1
        print(f"{path}: {added} new")
    with open(out, "w") as f:
        f.write(HEADERS[0] + "\n" + "".join(line + "\n" for line in merged))
    print(f"{out}: {before} -> {len(merged)} programs")


if __name__ == "__main__":
    main()
