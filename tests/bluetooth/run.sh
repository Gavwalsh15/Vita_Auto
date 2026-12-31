#!/bin/sh
# Host test. Only a C++17 compiler is needed.
set -eu
here=$(CDPATH= cd "$(dirname "$0")" && pwd)
cd "${1:-$here/../..}"
out=$(mktemp -d "${TMPDIR:-/tmp}/vita-auto-bt.XXXXXXXX")
trap 'if [ -f "$out/test" ]; then rm "$out/test"; fi; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -DVITA_AUTO_VERBOSE_LOGGING=1 \
    -I"$here" -Isrc -Ikernel/include "$here/test.cpp" \
    src/transport/bt_stack.cpp src/transport/bt_bootstrap.cpp src/transport/wireless_status.cpp \
    -o "$out/test"
"$out/test"
