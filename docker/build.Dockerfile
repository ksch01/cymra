FROM gcc:14

ARG CMAKE_VERSION=4.0.0

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
        curl \
        ninja-build \
        ca-certificates && \
    rm -rf /var/lib/apt/lists/*

RUN curl -fsSL \
    "https://github.com/Kitware/CMake/releases/download/v${CMAKE_VERSION}/cmake-${CMAKE_VERSION}-linux-x86_64.tar.gz" \
    -o /tmp/cmake.tar.gz && \
    tar -xzf /tmp/cmake.tar.gz \
        --strip-components=1 \
        -C /usr/local && \
    rm /tmp/cmake.tar.gz

WORKDIR /workspace

CMD ["bash"]