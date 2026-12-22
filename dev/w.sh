#!/bin/bash
mkdir -p /tmp/b; cd /tmp/b; exec env -i PATH=/usr/bin:/bin HOME="${WHOME:-/root}" LANG=C.UTF-8 LC_ALL=C.UTF-8 DISPLAY="${WDISPLAY:-:9}" WINEDEBUG=-all timeout "${WTIME:-400}" wine "$@"
