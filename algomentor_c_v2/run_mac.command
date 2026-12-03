#!/bin/bash
cd "$(dirname "$0")"
if ! command -v clang >/dev/null 2>&1; then
    echo "Installing Xcode Command Line Tools (clang)..."
    xcode-select --install
    exit 1
fi
make
open "http://127.0.0.1:5008" &
./algonoir
