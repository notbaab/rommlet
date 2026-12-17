# syntax=docker/dockerfile:1
# check=skip=FromPlatformFlagConstDisallowed
#
# Builds Rommlet in a container the same way CI does (.github/workflows/build.yml)
# and exports the results. Run it through scripts/docker-build.sh, or directly:
#
#   docker buildx build -f scripts/build.Dockerfile --output type=local,dest=out .
#
# Targets:
#   artifacts (default)  out/rommlet.3dsx and out/rommlet.cia
#   formatted            source/ after `make format` with CI's clang-format

# bannertool and makerom are linux x86_64 binaries, so pin amd64.
# On an arm64 host (e.g. Apple Silicon) this runs under emulation.
FROM --platform=linux/amd64 devkitpro/devkitarm:latest AS toolchain

RUN apt-get update \
    && apt-get install -y --no-install-recommends clang-format librsvg2-bin wget unzip \
    && rm -rf /var/lib/apt/lists/*

RUN mkdir -p /tmp/3ds-tools && cd /tmp/3ds-tools \
    && wget -q https://github.com/Epicpkmn11/bannertool/releases/download/v1.2.2/bannertool.zip \
    && unzip -q bannertool.zip \
    && install -m 0755 linux-x86_64/bannertool /usr/local/bin/bannertool \
    && wget -q https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.18.4/makerom-v0.18.4-ubuntu_x86_64.zip \
    && unzip -q makerom-v0.18.4-ubuntu_x86_64.zip \
    && install -m 0755 makerom /usr/local/bin/makerom \
    && cd / && rm -rf /tmp/3ds-tools

# The Makefile names its outputs after this directory, so it must be "rommlet".
WORKDIR /rommlet

FROM toolchain AS build
COPY . .
RUN make EXTRA_CFLAGS=-Werror && make cia

FROM toolchain AS format
COPY . .
RUN make format

FROM scratch AS formatted
COPY --from=format /rommlet/source /source

FROM scratch AS artifacts
COPY --from=build /rommlet/build/output/rommlet.3dsx /rommlet/build/output/rommlet.cia /
