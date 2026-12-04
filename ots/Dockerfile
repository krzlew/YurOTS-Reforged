# syntax=docker/dockerfile:1

FROM debian:trixie AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build pkg-config \
        liblua5.4-dev libxml2-dev libmariadb-dev libssl-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CMakeLists.txt ./
COPY source ./source
ARG CMAKE_BUILD_TYPE=RelWithDebInfo
ARG YUROTS_MYSQL=ON
ARG YUROTS_SANITIZE=OFF
ARG YUROTS_WERROR=OFF
RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE} -DYUROTS_MYSQL=${YUROTS_MYSQL} -DYUROTS_WERROR=${YUROTS_WERROR} \
        -DYUROTS_SANITIZE=${YUROTS_SANITIZE} \
    && cmake --build build

FROM debian:trixie-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
        liblua5.4-0 libxml2 libmariadb3 libssl3t64 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --home-dir /srv/ots --shell /usr/sbin/nologin ots
WORKDIR /srv/ots
COPY --from=build /src/build/yurots /usr/local/bin/yurots
COPY docker-entrypoint.sh /usr/local/bin/
COPY config.lua ./
COPY data ./data
# an empty database gets this schema on the first start
COPY sql ./sql
# state the server writes moves to seed/ (first-start copy) and is linked from state/
RUN mkdir -p seed state \
    && for path in players accounts vip houses houseitems.xml guilds.xml queue.xml; do \
           mv "data/$path" "seed/$path" && ln -s "../state/$path" "data/$path"; \
       done \
    && ln -s state/report.log report.log \
    && chown -R ots:ots state \
    && chown ots:ots /srv/ots
USER ots
EXPOSE 7171
# players, accounts, houses, guilds (and report.log) are saved here
VOLUME ["/srv/ots/state"]
ENTRYPOINT ["docker-entrypoint.sh"]
