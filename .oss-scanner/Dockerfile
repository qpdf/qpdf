FROM debian:stable
ENV DEBIAN_FRONTEND=noninteractive
RUN rm -f /etc/apt/apt.conf.d/docker-clean; \
    echo 'Binary::apt::APT::Keep-Downloaded-Packages "true";' > /etc/apt/apt.conf.d/keep-cache
RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt,sharing=locked \
    apt update && apt-get --no-install-recommends install -y \
    build-essential clang libclang-rt-dev pkg-config cmake ninja-build zsh \
    zlib1g-dev libjpeg-dev libgnutls28-dev libssl-dev
COPY . /src
WORKDIR /src

ENV QPDF_SKIP_COMPLETION_TESTS=1
RUN cmake --preset debug -DSHOW_FAILED_TEST_OUTPUT=ON -G Ninja
RUN cmake --build cmake-build-debug -j$(nproc)
# A test failure shouldn't keep the scanner from using the image. CI overrides this.
ARG ALLOW_TEST_FAILURES=1
RUN (cd cmake-build-debug; ctest --verbose) || [ "$ALLOW_TEST_FAILURES" = 1 ]
