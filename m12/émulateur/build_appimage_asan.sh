#!/bin/sh
mkdir build
cmake -DUSE_TLS=On -DUSE_OPEN_SSL=On -DCMAKE_BUILD_TYPE=RelWithDebInfo -DUSE_LOCAL_WORKING_DIRECTORY=Off -DCMAKE_C_FLAGS="-fsanitize=address -static-libasan -g" -DCMAKE_CXX_FLAGS="-fsanitize=address -static-libasan -g" -DPROJECT_NAME_SUFFIX="-asan" -G Ninja -B build
cmake --build build --clean-first
cpack --config ./build/CPackConfig.cmake -G AppImage