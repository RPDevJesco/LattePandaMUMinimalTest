FROM ubuntu:24.04

RUN apt-get update && apt-get install -y \
    make \
    gcc \
    binutils \
    gnu-efi \
    mtools \
    util-linux \
    python3 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src