#!/bin/sh
set -e

cd "$(dirname "$0")"

cmake --build build --config Debug

set -a
[ -f .env ] && . ./.env
set +a

exec ./build/Debug/coding-agent "$@"
