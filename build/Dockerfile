# Debian bullseye x86_64 cross-compiling to arm64: glibc 2.31 / OpenSSL 1.1, compatible with both tg5040 and h700.
FROM debian:bullseye
RUN dpkg --add-architecture arm64 \
 && printf '%s\n' "deb http://archive.debian.org/debian bullseye main" \
      "deb http://archive.debian.org/debian bullseye-updates main" \
      "deb http://archive.debian.org/debian-security bullseye-security main" > /etc/apt/sources.list \
 && apt-get -o Acquire::Check-Valid-Until=false update \
 && apt-get install -y --no-install-recommends \
      gcc-aarch64-linux-gnu g++-aarch64-linux-gnu make pkg-config git ca-certificates file xz-utils \
      qemu-user ffmpeg \
      libssl-dev:arm64 zlib1g-dev:arm64 libsdl2-dev:arm64 libsdl2-ttf-dev:arm64 libsdl2-image-dev:arm64 \
      libfreetype-dev:arm64 libpng-dev:arm64 libjpeg-dev:arm64 libbrotli-dev:arm64 libwebp-dev:arm64 libtiff-dev:arm64 libzstd-dev:arm64 \
 && git config --global --add safe.directory '*'
ENV PKG_CONFIG_LIBDIR=/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig
