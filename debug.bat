#!/usr/bin/env bash

cd "build"
cmake -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=clang -DCMAKE_C_FLAGS="-m64 -O0 -mavx2 -ferror-limit=0" ..
ninja

if [ $? -ne 0 ]; then
	exit 1
fi

echo build complete