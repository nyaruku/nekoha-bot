FROM docker.io/library/rust:1-slim-trixie AS rosu

WORKDIR /src/libs
COPY libs/rosu-pp ./rosu-pp
COPY libs/rosu-pp-ffi ./rosu-pp-ffi
RUN cargo build --release \
    --manifest-path rosu-pp-ffi/Cargo.toml \
    --config 'patch.crates-io.rosu-pp.path="rosu-pp"'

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
COPY --from=rosu /src/libs/rosu-pp-ffi/target/release/librosu_pp_ffi.a libs/rosu-pp-ffi/target/release/

RUN --mount=type=cache,id=nekoha-bot-build,target=/src/out \
    bash release.sh configure \
    && bash release.sh build \
    && cp out/build/x86-release-linux/src/nekoha-bot /nekoha-bot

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
COPY --from=builder /nekoha-bot .
COPY emotes ./emotes

CMD ["./nekoha-bot"]