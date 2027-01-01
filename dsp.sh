#!/bin/sh
set -eu
mkdir -p build
archs="${QENNEL_ARCHS:-arm64 x86_64}"
set --
for arch in $archs; do
  obj="build/Preview-$arch.o"
  cc -target "$arch-apple-macosx13.0" -O2 -fwrapv -DOP1_HOST -Idsp -r Preview.c dsp/plugins/*/*_src_*.c dsp/plugins/reactor/reactor.c -o "$obj"
  set -- "$@" "$obj"
done
if [ "$#" -eq 1 ]; then
  cp -f "$1" build/Preview.o
else
  lipo -create "$@" -output build/Preview.o
fi
