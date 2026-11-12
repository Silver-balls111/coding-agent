#!/bin/sh
set -e

cd "$(dirname "$0")"

cmake -B build -G Ninja --preset=conan-release
cmake --build build

set -a
[ -f .env ] && . ./.env
set +a

exec ./build/coding-agent "$@"
