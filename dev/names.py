# Names that Windows' own headers have taken (rpcndr.h: "#define small char"): Microsoft's compiler stops at them, the one here doesn't. dev/buildfl.sh asks before it builds.
import re, sys
for f in sys.argv[1:]:
    s = open(f, encoding="utf-8").read()
    s = re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', lambda m: re.sub(r"[^\n]", " ", m.group(0)), s, flags=re.S)  # neither comments nor texts
    for i, line in enumerate(s.split("\n"), 1):
        for m in re.finditer(r"(?<![\w.>])(small|near|far|hyper|interface|cdecl|IN|OUT|OPTIONAL)\b", line):
            if not line.lstrip().startswith("#"): print(f"{f}:{i}: error: Windows' headers have taken the name '{m.group(1)}'")
