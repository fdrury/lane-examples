"""Extract the first entry of a language from a saved Rosetta Code raw page
and print it with its non-blank, non-comment line count.
usage: python -I rc_extract.py page.txt C|Rust|Ada
The "first entry" is the first <syntaxhighlight>/<lang> block under the
language's == heading (or == {{header|X}} ==), taken whole."""
import re, sys

page, lang = sys.argv[1], sys.argv[2]
text = open(page, encoding="utf-8", errors="replace").read()
m = re.search(r"^==\s*\{\{header\|%s\}\}\s*==\s*$" % re.escape(lang), text, re.M)
if not m:
    print("NO SECTION"); sys.exit(0)
rest = text[m.end():]
nxt = re.search(r"^==\s*\{\{header\|", rest, re.M)
sec = rest[:nxt.start()] if nxt else rest
b = re.search(r"<(syntaxhighlight|lang)[^>]*>(.*?)</(syntaxhighlight|lang)>|<lang\s+\w+>(.*?)</lang>", sec, re.S)
if not b:
    print("NO CODE"); sys.exit(0)
code = b.group(2) or b.group(4)
cm = {"C": ("//", "/*"), "Rust": ("//", None), "Ada": ("--", None)}[lang]
n = 0
incomment = False
for line in code.splitlines():
    s = line.strip()
    if not s:
        continue
    if incomment:
        if "*/" in s:
            incomment = False
        continue
    if s.startswith(cm[0]):
        continue
    if cm[1] and s.startswith(cm[1]):
        if "*/" not in s:
            incomment = True
        continue
    n += 1
print("LINES", n)
print(code)
