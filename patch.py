#!/usr/bin/env python3
# Injects the "5GHz (C5)" menu entry into Bruce's WiFi menu.
import sys
from pathlib import Path

root = Path(sys.argv[1] if len(sys.argv) > 1 else ".")
f = root / "src/core/menu_items/WifiMenu.cpp"
t = f.read_text()

PATCHES = [
    (
        '#include "modules/wifi/channel_analyzer.h"\n',
        '#include "modules/wifi/channel_analyzer.h"\nvoid ext5g_setup();\n',
    ),
    (
        '    options.push_back({"Channel Analyzer", channel_analyzer_setup});\n',
        '    options.push_back({"Channel Analyzer", channel_analyzer_setup});\n'
        '    options.push_back({"5GHz (C5)", ext5g_setup});\n',
    ),
]

ok = True
for old, new in PATCHES:
    n = t.count(old)
    if n != 1:
        print(f"[patch] FAIL: expected 1 match, found {n}:\n{old}")
        ok = False
        continue
    t = t.replace(old, new)

if not ok:
    sys.exit(1)

f.write_text(t)
print("[patch] WifiMenu.cpp patched OK")
