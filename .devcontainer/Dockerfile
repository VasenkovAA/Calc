ARG UBUNTU_VERSION=22.04

FROM mcr.microsoft.com/devcontainers/base:ubuntu-${UBUNTU_VERSION}

ARG GCC_VERSION=12

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    gcc-${GCC_VERSION} \
    g++-${GCC_VERSION} \
    cmake \
    ninja-build \
    make \
    gdb \
    valgrind \
    build-essential \
    pkg-config \
    git \
    && apt-get autoremove -y \
    && apt-get clean \
    && rm -rf /var/lib/apt/lists/*

RUN update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-${GCC_VERSION} 100 \
    && update-alternatives --install /usr/bin/g++ g++ /usr/bin/g++-${GCC_VERSION} 100

ENV CC=gcc
ENV CXX=g++

# Папка внутри контейнера, куда будет копироваться код
WORKDIR /app

# ---- Блок для "продакшен"-использования ----
# При обычной docker-сборке код копируем в образ и сразу собираем сервер
COPY . .
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build --target echo_server

EXPOSE 8080

# При обычном docker run контейнер будет стартовать как HTTP Echo Server
CMD ["./build/echo_server"]