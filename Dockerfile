# ---- інструменти й бібліотеки (база для hub-dev) ----
FROM ubuntu:24.04 AS dev
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build pkg-config gdb git ca-certificates \
        libpq-dev libpaho-mqtt-dev libpaho-mqttpp-dev nlohmann-json3-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src

# ---- збірка ----
FROM dev AS build
COPY . .
RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build

# ---- запуск ----
FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends \
        libpq5 libpaho-mqtt1.3 libpaho-mqttpp3-1 \
    && rm -rf /var/lib/apt/lists/*
COPY --from=build /src/build/hub /usr/local/bin/hub
CMD ["hub"]