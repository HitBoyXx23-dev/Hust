#!/bin/sh
# Build-orchestration tests. Mock toolchain; does not test Windows machine code.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/repo/bin" "$work/repo/runtime/native" "$work/tools"
cp "$root/bin/build_hust_interpreter.sh" "$work/repo/bin/"
cat > "$work/tools/as" <<'TOOL'
#!/bin/sh
set -eu
[ "$1" = -o ]
[ "${FAIL_AS:-0}" = 0 ] || exit 2
printf 'object\n' > "$2"
TOOL
cat > "$work/tools/ld" <<'TOOL'
#!/bin/sh
set -eu
[ "$1" = -o ]
out=$2
shift 2
for object in "$1" "$2" "$3"; do test -s "$object"; done
printf 'partial\n' > "$out"
[ "${FAIL_LD:-0}" = 0 ] || exit 3
printf 'new executable\n' > "$out"
TOOL
chmod +x "$work/tools/as" "$work/tools/ld"
export AS="$work/tools/as" LD="$work/tools/ld"
cd "$work/repo"
clean() { test -z "$(find bin -maxdepth 1 -name '.hust-build.*' -print)"; }
printf 'old executable\n' > bin/HustInterpreter.exe
if FAIL_AS=1 sh bin/build_hust_interpreter.sh; then exit 1; fi
[ "$(cat bin/HustInterpreter.exe)" = 'old executable' ]; clean
printf 'PASS: assembler failure preserves prior executable and cleans up\n'
if FAIL_LD=1 sh bin/build_hust_interpreter.sh; then exit 1; fi
[ "$(cat bin/HustInterpreter.exe)" = 'old executable' ]; clean
printf 'PASS: linker failure preserves prior executable and cleans up\n'
sh bin/build_hust_interpreter.sh
[ "$(cat bin/HustInterpreter.exe)" = 'new executable' ]; clean
printf 'PASS: successful build publishes new executable and cleans up\n'
sh bin/build_hust_interpreter.sh & first=$!
sh bin/build_hust_interpreter.sh & second=$!
wait "$first"; wait "$second"
[ "$(cat bin/HustInterpreter.exe)" = 'new executable' ]; clean
printf 'PASS: concurrent builds use independent workspaces\n'
