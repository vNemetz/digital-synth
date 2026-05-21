FROM balenalib/raspberrypi3-debian:bookworm-build

RUN apt-get update && apt-get install -y \
    cmake \
    pkg-config \
    libasound2-dev \
    libjack-jackd2-dev \
    libx11-dev \
    libxext-dev \
    libxinerama-dev \
    libxrandr-dev \
    libxcursor-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libfreetype6-dev \
    libfontconfig1-dev \
    libcurl4-openssl-dev \
    libwebkit2gtk-4.1-dev \
    libgtk-3-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace