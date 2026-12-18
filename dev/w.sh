#!/bin/bash
mkdir -p /tmp/b; cd /tmp/b; exec env -i PATH=/usr/bin:/bin HOME=/root LANG=C.UTF-8 LC_ALL=C.UTF-8 DISPLAY=:9 WINEDEBUG=-all timeout 200 wine "$@"
