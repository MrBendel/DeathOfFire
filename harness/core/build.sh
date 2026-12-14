#!/usr/bin/env bash
# Build the wasm core and regenerate the JS bindings in harness/vendor/gba.
# Needs: rustup (stable-x86_64-pc-windows-gnu on Windows), the
# wasm32-unknown-unknown target and wasm-bindgen-cli matching Cargo.lock.
set -euo pipefail
cd "$(dirname "$0")"
export PATH="$HOME/.cargo/bin:$PATH"
cargo build --release --target wasm32-unknown-unknown
wasm-bindgen --target web --out-dir ../vendor/gba --out-name dof_gba \
  target/wasm32-unknown-unknown/release/dof_gba_core.wasm
ls -la ../vendor/gba/dof_gba_bg.wasm
