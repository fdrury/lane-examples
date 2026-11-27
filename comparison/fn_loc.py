"""Non-blank, non-comment lines of each top-level function in a C or Rust
file (from the signature line to the closing `}` at column 0).
usage: python -I fn_loc.py euler.c euler.rs"""
import re
import sys

for path in sys.argv[1:]:
    lines = open(path, encoding="utf-8").read().splitlines()
    i = 0
    while i < len(lines):
        line = lines[i]
        is_c = line.startswith("static") and "(" in line and line.rstrip().endswith("{")
        if is_c or line.startswith("fn "):
            name = re.search(r"(\w+)\(", line).group(1)
            n, j = 0, i
            while True:
                s = lines[j].strip()
                if s and not s.startswith("//"):
                    n += 1
                if lines[j] == "}":
                    break
                j += 1
            print(path, name, n)
            i = j
        i += 1
