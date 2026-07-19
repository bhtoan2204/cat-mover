ARG BUILD_IMAGE=docker.io/library/ubuntu:22.04
ARG RUNTIME_IMAGE=docker.io/library/ubuntu:22.04
ARG USE_CUDA=OFF

# ── Build stage ───────────────────────────────────────────────────────────────
FROM ${BUILD_IMAGE} AS builder

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    qt6-base-dev \
    libgl1-mesa-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt main.cpp ./
COPY src/        ./src/
COPY tests/      ./tests/
COPY resources/  ./resources/
COPY nyan-cat.gif ./

ARG USE_CUDA
RUN cmake -B build -S . \
        -DCMAKE_BUILD_TYPE=Release \
        -DUSE_CUDA=${USE_CUDA} \
    && cmake --build build --parallel "$(nproc)" \
    && ctest --test-dir build --output-on-failure

# ── Runtime stage ─────────────────────────────────────────────────────────────
FROM ${RUNTIME_IMAGE}

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    libqt6widgets6 \
    libqt6gui6 \
    libqt6core6 \
    qt6-qpa-plugins \
    libgl1-mesa-glx \
    libglib2.0-0 \
    libxcb-icccm4 \
    libxcb-image0 \
    libxcb-keysyms1 \
    libxcb-randr0 \
    libxcb-render-util0 \
    libxcb-xinerama0 \
    libxcb-xinput0 \
    libxcb-xkb1 \
    libxkbcommon-x11-0 \
    && rm -rf /var/lib/apt/lists/* \
    && mkdir -p /tmp/runtime-root \
    && chmod 0700 /tmp/runtime-root

WORKDIR /app
COPY --from=builder /src/build/DesktopCat ./

ENV DISPLAY=:0
ENV XDG_RUNTIME_DIR=/tmp/runtime-root
ENV QT_QPA_PLATFORM=xcb
CMD ["./DesktopCat"]
