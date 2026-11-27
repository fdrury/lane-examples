"""Non-blank, non-comment lines of every top-level function/procedure in
the given Lane files (a block runs from its `function`/`procedure` line
to the first line that is just `}`), plus whole-file totals.
usage: python -I lane_loc.py file.lane ..."""
import sys

for path in sys.argv[1:]:
    lines = open(path, encoding="utf-8").read().splitlines()
    total = sum(1 for l in lines if l.strip() and not l.strip().startswith("//"))
    print("%s total %d" % (path, total))
    i = 0
    while i < len(lines):
        l = lines[i]
        if l.startswith(("function ", "procedure ")) and not l.rstrip().endswith(";"):
            name = l.split("(")[0].split()[1]
            n, j = 0, i
            while True:
                s = lines[j].strip()
                if s and not s.startswith("//"):
                    n += 1
                if lines[j] == "}":
                    break
                j += 1
            print("  %-34s %3d" % (name, n))
            i = j
        i += 1
