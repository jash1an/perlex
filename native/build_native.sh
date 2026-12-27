#!/usr/bin/env bash
set -euo pipefail
mkdir -p build/native
g++ -shared -fPIC -O2 -std=c++20 -Wall -Wextra native/perlex_hooks.cpp -o build/native/libperlex_hooks.so -ldl
ls -lh build/native/libperlex_hooks.so
