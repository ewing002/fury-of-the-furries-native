#!/bin/sh
# Builds libSDL2.so + libmain.so (the port) for Android, 3 ABIs -> app/jniLibs/<abi>
#   NDK=<ndk folder>  SDL2_SRC=<SDL2 source folder>  [ABIS="arm64-v8a armeabi-v7a x86_64"]
set -e
cd "$(dirname "$0")"
NDK=${NDK:-/c/Android/ndk/27.2.12479018}
SDL2_SRC=${SDL2_SRC:-/d/ai/workdir/tristan/SDL2}
ABIS=${ABIS:-"arm64-v8a armeabi-v7a x86_64"}
for abi in $ABIS; do
  b=build-android/$abi
  cmake -S . -B $b -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
    -DANDROID_ABI=$abi -DANDROID_PLATFORM=android-21 -DANDROID_STL=c++_static -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DSDL2_SRC=$SDL2_SRC > /dev/null
  cmake --build $b
  mkdir -p app/jniLibs/$abi
  cp $b/libmain.so app/jniLibs/$abi/
  cp $(find $b -name libSDL2.so | head -1) app/jniLibs/$abi/
  $NDK/toolchains/llvm/prebuilt/windows-x86_64/bin/llvm-strip.exe --strip-unneeded app/jniLibs/$abi/*.so
  echo "$abi done"
done
