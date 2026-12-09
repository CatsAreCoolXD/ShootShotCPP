cmake -B build-win \
  -DCMAKE_TOOLCHAIN_FILE=$PWD/mingw-toolchain.cmake \
  -DCMAKE_PREFIX_PATH=$HOME/Documenten/C++/CGGL/install-win \
  -DCMAKE_BUILD_TYPE=Release && cmake --build build-win -j$(nproc)