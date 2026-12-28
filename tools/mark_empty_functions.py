#!/usr/bin/env python3
"""Marks the game tree's empty function bodies that were not empty in the original game, so the
first call of each is reported at run time (TWW_EMPTY_FUNCTION in src/compat/include/tww_compat.h).

A body counts when it holds only blanks and comments and its function is not a constructor or a
destructor (the compiler emits their member and base calls). The address comment above a function
gives its size in the original executable: 4 bytes is a lone blr, empty there too, and is skipped.
Functions without that comment are marked.
"""

import re
import sys
from pathlib import Path

ADDRESS = re.compile(r"/\*\s*([0-9A-Fa-f]{8})-([0-9A-Fa-f]{8})")
BODY = re.compile(r"\)\s*(?:const\s*)?(?:override\s*)?\{((?:\s|//[^\n]*\n|/\*(?:(?!\*/).)*\*/)*)\}", re.S)
NAME = re.compile(r"^[A-Za-z_~][\w:~]*$")
KEYWORDS = {"if", "for", "while", "switch", "catch", "return", "sizeof", "defined"}


def signature(text, start):
    line_start = text.rfind("\n", 0, start) + 1
    begin = max(text.rfind(";", 0, line_start), text.rfind("}", 0, line_start), text.rfind("*/", 0, line_start) + 1)
    return begin, " ".join(text[begin + 1 : start + 1].split())


def candidates(text):
    for m in BODY.finditer(text):
        begin, sig = signature(text, m.start())
        head = sig.split("(")[0].split()
        if not head or "{" in sig or sig.startswith("#") or "=" in sig.split("(")[0]:
            continue
        name = head[-1]
        if name in KEYWORDS or not NAME.match(name):
            continue
        parts = name.split("::")
        if "~" in name or (len(parts) >= 2 and parts[-1] == parts[-2]):
            continue
        addresses = list(ADDRESS.finditer(text[max(0, begin - 300) : begin + 2]))
        if addresses and int(addresses[-1].group(2), 16) - int(addresses[-1].group(1), 16) == 4:
            continue
        yield m, name


def main():
    root = Path(sys.argv[1])
    marked = 0
    for path in sorted(list(root.rglob("*.cpp")) + list(root.rglob("*.c"))):
        text = path.read_text(errors="surrogateescape")
        found = list(candidates(text))
        if not found:
            continue
        for m, name in reversed(found):
            line = text.count("\n", 0, m.start()) + 1
            label = f"{path.relative_to(root)}:{line} {name}".replace("\\", "/").replace('"', "")
            brace = text.index("{", m.start())
            text = text[: brace + 1] + f' TWW_EMPTY_FUNCTION("{label}"); ' + text[brace + 1 :]
            marked += 1
        path.write_text(text, errors="surrogateescape")
    print(f"mark_empty_functions: {marked} empty bodies report their first call")


if __name__ == "__main__":
    main()
