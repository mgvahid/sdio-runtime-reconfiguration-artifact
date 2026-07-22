#!/usr/bin/env bash
set -euo pipefail

EXP_DIR="experiments/article_E3_controller_portfolio"
SRC_DIR="$EXP_DIR/controllers/c_src"
WASM_DIR="$EXP_DIR/controllers/wasm"

mkdir -p "$WASM_DIR"

echo "controller,wasm_path,size_bytes,checksum,export_found,memory_info" > "$EXP_DIR/controller_build_summary.csv"

for src in "$SRC_DIR"/*.c; do
  name="$(basename "$src" .c)"
  out="$WASM_DIR/${name}.wasm"

  echo "Building $name with constrained WASM memory"

  clang --target=wasm32 \
    -Oz \
    -nostdlib \
    -fno-builtin \
    -Wl,--no-entry \
    -Wl,--export=controller_update \
    -Wl,--strip-all \
    -Wl,--initial-memory=65536 \
    -Wl,--max-memory=65536 \
    -Wl,-z,stack-size=512 \
    "$src" \
    -o "$out"

  size="$(wc -c < "$out")"
  checksum="$(python3 - "$out" <<'PYC'
import sys
from pathlib import Path
data = Path(sys.argv[1]).read_bytes()
print(sum(data) & 0xffffffff)
PYC
)"

  export_found="not_checked"
  memory_info="not_checked"

  if command -v wasm-objdump >/dev/null 2>&1; then
    if wasm-objdump -x "$out" | grep -q "controller_update"; then
      export_found="yes"
    else
      export_found="no"
    fi

    memory_info="$(wasm-objdump -x "$out" | grep -E "Memory|initial|maximum" | tr ',' ';' | tr '\n' ' ' | sed 's/  */ /g')"
  fi

  echo "$name,$out,$size,$checksum,$export_found,$memory_info" >> "$EXP_DIR/controller_build_summary.csv"
done

cat "$EXP_DIR/controller_build_summary.csv"
