#!/usr/bin/env bash

if [[ "$1" == "--clean" ]]; then
echo "Performing clean build..."
rm -rf build
fi

cmake -S . -B build
cmake --build build