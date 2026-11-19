#!/bin/sh
set -e

apt-get update && apt-get install --no-install-recommends -y ninja-build curl ca-certificates && apt-get clean && rm -rf /var/lib/apt/lists/*

# The built-in CMake (3.30) doesn't know GCC can do `import std` — that support
# wasn't added to CMake until 4.5. Pull down the official binary release instead.
CMAKE_VER=4.5.0
curl -fsSL -o /tmp/cmake.tar.gz \
  "https://github.com/Kitware/CMake/releases/download/v${CMAKE_VER}/cmake-${CMAKE_VER}-linux-x86_64.tar.gz"
mkdir -p /opt/cmake && tar -xzf /tmp/cmake.tar.gz -C /opt/cmake --strip-components=1
export PATH="/opt/cmake/bin:$PATH"

cmake -G Ninja -B build -S . -DCMAKE_TOOLCHAIN_FILE=${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake
cmake --build ./build
