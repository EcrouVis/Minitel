mkdir build
cmake -DUSE_TLS=On -DCMAKE_BUILD_TYPE=Release -DUSE_LOCAL_WORKING_DIRECTORY=On -DUSE_WINMAIN=On -DCMAKE_C_COMPILER="C:/mingw32-msvcrt_win2000-16/bin/i686-w64-mingw32-gcc.exe" -DCMAKE_CXX_COMPILER="C:/mingw32-msvcrt_win2000-16/bin/i686-w64-mingw32-g++.exe" -DCMAKE_RC_COMPILER="C:/mingw32-msvcrt_win2000-16/bin/windres.exe" -DCPU_ARCHITECTURE="pentium4" -DFORCE_STATIC_LINKING=On -DWINDOWS_VERSION="0x0501" -DGLFW_TAG="3.4" -DPROJECT_NAME_SUFFIX="-XP-experimental" -G Ninja -B build
cmake --build build --clean-first
cpack --config ./build/CPackConfig.cmake -G ZIP