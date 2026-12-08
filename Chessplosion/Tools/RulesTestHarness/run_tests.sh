#!/usr/bin/env bash
# Compiles the pure rules code (rules engine + combat resolver) with a tiny Unreal
# shim and runs the Chessplosion.Rules.* automation tests. Needs g++ (C++20).
# This does not replace building in Unreal; it catches rules regressions quickly.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="$HERE/../../Source/Chessplosion"
OUT="${TMPDIR:-/tmp}/chessplosion_rules_tests"
g++ -std=c++20 -Wall -Wno-unused-variable -Wno-unused-function -O2 \
  -I "$HERE/shim" -I "$SRC/Public" -I "$SRC/Public/Core" \
  -o "$OUT" "$HERE/main.cpp" "$SRC/Private/Rules/ChessRulesEngine.cpp" "$SRC/Private/Rules/ChessCombatResolver.cpp" "$SRC/Private/AI/ChessAI.cpp"
"$OUT"
