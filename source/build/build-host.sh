#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/.." && pwd)
mkdir -p "$ROOT/bin"
cc -std=c99 -O2 -Wall -Wextra -Werror -o "$ROOT/bin/sfpack32-host" "$ROOT/src/sfpack32.c"
