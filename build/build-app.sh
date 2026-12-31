#!/bin/sh
# Builds Tuner (build/out/tuner) against static ffmpeg, OpenSSL 1.1, SDL2_image and SDL2_ttf, using the device's SDL2.
set -e
cd "$(dirname "$0")/.."
[ -d build/out/ffmpeg ] || build/build-ffmpeg.sh
docker build -q -t nextui-iptv-build build >/dev/null
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:/w" -w /w nextui-iptv-build sh -c '
set -e
F=build/out/ffmpeg
L=/usr/lib/aarch64-linux-gnu
aarch64-linux-gnu-gcc -O2 -Wall -Wno-format-truncation -o build/out/tuner \
  src/app.c src/tv.c src/themes.c ui/dot/src/dot.c src/hwdec.c src/logos.c src/channels.c src/sources.c src/net.c src/subs.c src/cc.c src/store.c src/wifi.c src/perf.c src/vendor/cJSON.c \
  -Iui/dot/src -I$F/include $(pkg-config --cflags sdl2) \
  $F/lib/libavformat.a $F/lib/libavcodec.a $F/lib/libswscale.a $F/lib/libswresample.a $F/lib/libavutil.a \
  $(pkg-config --libs sdl2) \
  $L/libSDL2_image.a $L/libSDL2_ttf.a \
  $L/libfreetype.a $L/libpng16.a $L/libbrotlidec.a $L/libbrotlicommon.a \
  $L/libtiff.a $L/libwebp.a $L/libjpeg.a $L/libzstd.a $L/liblzma.a $L/libjbig.a $L/libdeflate.a \
  $L/libssl.a $L/libcrypto.a \
  -lz -lpthread -lm -ldl
aarch64-linux-gnu-strip build/out/tuner
aarch64-linux-gnu-objdump -p build/out/tuner | grep NEEDED | tr -s " " | cut -d" " -f3 | tr "\n" " "; echo
'
