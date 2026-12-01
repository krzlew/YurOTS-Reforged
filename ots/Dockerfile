# syntax=docker/dockerfile:1

FROM debian:trixie AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build pkg-config \
        liblua5.4-dev libxml2-dev libmariadb-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CMakeLists.txt ./
COPY source ./source
ARG CMAKE_BUILD_TYPE=RelWithDebInfo
ARG YUROTS_MYSQL=ON
RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE} -DYUROTS_MYSQL=${YUROTS_MYSQL} \
    && cmake --build build

FROM debian:trixie-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
        liblua5.4-0 libxml2 libmariadb3 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --home-dir /srv/ots --shell /usr/sbin/nologin ots
WORKDIR /srv/ots
COPY --from=build /src/build/yurots /usr/local/bin/yurots
COPY --chown=ots:ots config.lua ./
COPY --chown=ots:ots data ./data
USER ots
EXPOSE 7171
# saves (players, accounts, houses, guilds) are written under data/; mount a volume there to keep them
VOLUME ["/srv/ots/data"]
ENTRYPOINT ["yurots"]
