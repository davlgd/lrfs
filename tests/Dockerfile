# Ordinary tools, used only as witnesses by the tests, never by the chain.
FROM debian:trixie-slim@sha256:faa19aad47c2bab02ff384beff2e98af8a452d6a089015a639b502e123d48979
RUN apt-get update \
  && apt-get install -y --no-install-recommends bzip2 ca-certificates \
    g++ gcc libc6-dev make nasm perl python3 xxd \
  && rm -rf /var/lib/apt/lists/*
