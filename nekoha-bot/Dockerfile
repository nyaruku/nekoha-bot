FROM debian:trixie-slim AS builder

ADD --checksum=sha256:bb3ed4431c9d8e443e95765c6131a7376e4de3058854805d84e88a3e08fee0df \
    https://github.com/brainboxdotcc/DPP/releases/download/v10.1.7/libdpp-10.1.7-linux-x64.deb /libdpp.deb

RUN apt-get update && apt-get install -y --no-install-recommends \
    /libdpp.deb \
    cmake \
    ninja-build \
    g++ \
    gcc \
    libpq-dev \
    libcurl4-openssl-dev \
    libssl-dev \
    zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY . .

RUN cmake -S . -B build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_CXX_COMPILER=g++ \
    && CMAKE_BUILD_PARALLEL_LEVEL="$(nproc)" cmake --build build

FROM debian:trixie-slim

COPY --from=builder /libdpp.deb /libdpp.deb

RUN apt-get update && apt-get install -y --no-install-recommends \
    /libdpp.deb \
    libstdc++6 \
    libpq5 \
    libcurl4t64 \
    libssl3t64 \
    zlib1g \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/* /libdpp.deb

WORKDIR /app
COPY --from=builder /src/build/src/nekoha-bot .

CMD ["./nekoha-bot"]