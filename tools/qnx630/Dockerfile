# 32-bit x86 Linux for the QNX 6.3.0 SP3 Linux-host tools (ELF i386). On Apple Silicon Docker runs it under
# QEMU. The toolchain is not in the image: build.sh mounts it (extract_qnx630.py) at /opt/qnx630.
FROM i386/debian:bookworm-slim
RUN apt-get update \
 && apt-get install -y --no-install-recommends python3 patch make git ca-certificates \
 && rm -rf /var/lib/apt/lists/*
ENV QNX_HOST=/opt/qnx630/host/linux/x86 \
    QNX_TARGET=/opt/qnx630/target/qnx6 \
    PATH=/opt/qnx630/host/linux/x86/usr/bin:$PATH
WORKDIR /src
