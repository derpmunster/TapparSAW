#!/bin/bash
# Measures what the desk of every cinematic hit has to be set to, and writes it into engine/FactoryHits.h. Run it after a change to a hit's
# numbers (tools/hits.py), its recipe (engine/Hits.h) or the engine (engine/Hit.h): bash niilbongo/dev/hitlevels.sh   (about 15 s)
set -e; cd "$(dirname "$0")/.."; python3 tools/hits.py; out=$(mktemp -d)
g++ -std=c++17 -O2 -w dev/hitlevels.cpp -lpthread -o "$out/hitlevels"; "$out/hitlevels" 32 > "$out/levels.txt"; cp "$out/levels.txt" tools/hit_levels.txt; rm -r "$out"; python3 tools/hits.py
