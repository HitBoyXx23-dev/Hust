#!/bin/sh
# Rebuild bin/HustInterpreter.exe from the native Windows x64 sources.
# Requires the mingw-w64 assembler and linker on PATH.
set -eu
cd "$(dirname "$0")/.."
AS=${AS:-x86_64-w64-mingw32-as}
LD=${LD:-x86_64-w64-mingw32-ld}

# Stage in bin so the final rename stays on the same filesystem. Separate
# workspaces prevent concurrent builds from sharing or overwriting objects.
work=$(mktemp -d bin/.hust-build.XXXXXXXX)
trap 'rm -rf -- "$work"' EXIT
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM

"$AS" -o "$work/interpreter.o" runtime/native/hust_interpreter_win64.asm
"$AS" -o "$work/rust2hust.o" runtime/native/hust_rust2hust_win64.asm
"$AS" -o "$work/core.o" runtime/native/hust_interp_core_win64.asm
"$LD" -o "$work/HustInterpreter.exe" \
  "$work/interpreter.o" "$work/rust2hust.o" "$work/core.o" \
  --entry=_start \
  --subsystem=console \
  --image-base=0x140000000 \
  --dynamicbase --nxcompat --high-entropy-va \
  -lkernel32
# Do not replace the previous executable until linking succeeds.
test -s "$work/HustInterpreter.exe"
mv -f -- "$work/HustInterpreter.exe" bin/HustInterpreter.exe
echo "built bin/HustInterpreter.exe"
