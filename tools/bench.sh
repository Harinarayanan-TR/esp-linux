#!/bin/bash
# bench.sh [stop string] [runs]: median reset-to-string time
T=$(cd "$(dirname "$0")" && pwd)
for _ in $(seq "${2:-5}"); do "$T/venv/bin/python" "$T/bootlog.py" -p "${PORT:-/dev/ttyACM0}" -q -t 4 -u "${1:-Kernel panic}"; done | awk '{print $NF}' | sort -n | tr '\n' ' ' | awk '{print "sorted:",$0," median:",$(int((NF+1)/2))}'
