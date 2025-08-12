#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")"/.. && pwd)"
OUT_DIR="$ROOT/src/protocol/gen"
PROTO_DIR="$ROOT/src/protocol/proto"

mkdir -p "$OUT_DIR"

if ! command -v protoc >/dev/null 2>&1; then
  echo "Error: protoc not found. Install protobuf compiler (e.g., brew install protobuf)." >&2
  exit 1
fi

protoc -I"$PROTO_DIR" --cpp_out="$OUT_DIR" "$PROTO_DIR"/*.proto

echo "Generated C++ sources into $OUT_DIR"


