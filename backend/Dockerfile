# Multi-stage Dockerfile for PAWVIA C++17 REST API Backend
# Build context: repository root (PAWVIA/)
#   docker build -f backend/Dockerfile -t pawvia-backend .

FROM ubuntu:24.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    ninja-build \
    libsqlite3-dev \
    libssl-dev \
    nlohmann-json3-dev \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY backend/ ./backend/
COPY database/ ./database/

RUN cmake -S backend -B backend/build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    && cmake --build backend/build --target pawvia_server pawvia_tests \
    && ctest --test-dir backend/build --output-on-failure

FROM ubuntu:24.04 AS runtime

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    libsqlite3-0 \
    libssl3t64 \
    libstdc++6 \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=builder /app/backend/build/pawvia_server /app/pawvia_server
COPY --from=builder /app/database /app/database
COPY --from=builder /app/backend/public /app/public

RUN mkdir -p /data/backups

ENV PORT=8080
ENV PAWVIA_DB_PATH=/data/pawvia.db
ENV PAWVIA_BACKUP_DIR=/data/backups
ENV PAWVIA_LOG_FILE=/data/pawvia_api.log
ENV PAWVIA_ALLOWED_ORIGIN=*

EXPOSE 8080

CMD ["/app/pawvia_server"]
