#!/bin/sh
set -eu
sh build/build-host.sh
python3 tests/check_release.py bin/SFPACK32.EXE
