FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
 build-essential git wget curl ca-certificates autoconf automake libtool libtool-bin gperf bison flex texinfo help2man \
 gawk libncurses-dev python3 python3-dev python3-venv python3-pip bc cpio unzip rsync file xz-utils bzip2 patch libssl-dev libelf-dev \
 device-tree-compiler cmake ninja-build meson ccache libusb-1.0-0 mtd-utils kmod
# Same uid/gid as the host user, so that build output is not owned by somebody else
ARG UID=1000
ARG GID=1000
RUN userdel -r ubuntu; groupadd -g $GID builder && useradd -m -u $UID -g $GID builder
USER builder
