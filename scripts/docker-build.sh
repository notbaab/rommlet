#!/bin/sh
# Build Rommlet in Docker, the same way CI does. No local devkitPro needed.
#
#   scripts/docker-build.sh                build out/rommlet.3dsx and out/rommlet.cia
#   scripts/docker-build.sh format         run `make format` with CI's clang-format version
#   scripts/docker-build.sh send [3ds-ip]  send out/rommlet.3dsx to the Homebrew Launcher
#                                          (press Y on the 3DS first) with 3dslink
#
# Uses the current Docker context. To build on another one (e.g. a remote builder):
#
#   DOCKER_CONTEXT=builder scripts/docker-build.sh
#
# `send` runs 3dslink in a container with host networking, so the Docker host must be
# on the same network as the 3DS. Without an IP, 3dslink looks for the 3DS by broadcast.
# The address can be pasted as the Homebrew Launcher shows it (ip:port): 3dslink always
# uses port 17491, so the port is dropped. A failed connection is retried a few times,
# since the 3DS's Wi-Fi can miss the first try.

set -eu

cd "$(dirname "$0")/.."
DOCKERFILE=scripts/build.Dockerfile

case "${1:-build}" in
build)
    docker buildx build -f "$DOCKERFILE" --output type=local,dest=out .
    ls -l out/rommlet.3dsx out/rommlet.cia
    ;;
format)
    tmp=$(mktemp -d)
    trap 'rm -rf "$tmp"' EXIT
    docker buildx build -f "$DOCKERFILE" --target formatted --output "type=local,dest=$tmp" .
    changed=0
    for f in $(cd "$tmp" && find source -type f); do
        if ! cmp -s "$tmp/$f" "$f"; then
            cp "$tmp/$f" "$f"
            echo "formatted $f"
            changed=$((changed + 1))
        fi
    done
    echo "$changed file(s) changed"
    ;;
send)
    if [ ! -f out/rommlet.3dsx ]; then
        echo "out/rommlet.3dsx not found; run a build first" >&2
        exit 1
    fi
    if [ -n "${2:-}" ]; then
        addr=${2%%:*} # drop a pasted ":port"
        port=${2#"$addr"}
        port=${port#:}
        if [ -n "$port" ] && [ "$port" != 17491 ]; then
            echo "warning: 3dslink always uses port 17491; ignoring :$port" >&2
        fi
        set -- -a "$addr"
    else
        set --
    fi
    attempts=3
    n=1
    while :; do
        # The file goes in over stdin, so this also works with a remote Docker context.
        if out=$(docker run --rm -i --network host devkitpro/devkitarm:latest \
            sh -c 'cat >/tmp/rommlet.3dsx && exec /opt/devkitpro/tools/bin/3dslink "$@" /tmp/rommlet.3dsx' sh "$@" \
            <out/rommlet.3dsx 2>&1); then
            printf '%s\n' "$out"
            break
        fi
        printf '%s\n' "$out"
        case "$out" in
        *"Connection to"*"failed"*)
            if [ "$n" -lt "$attempts" ]; then
                n=$((n + 1))
                echo "Retrying in 2 s (attempt $n of $attempts)..." >&2
                sleep 2
                continue
            fi
            echo "Can't reach the 3DS. Is the Homebrew Launcher waiting for 3dslink (press Y), and is the IP right?" >&2
            ;;
        esac
        exit 1
    done
    ;;
*)
    echo "usage: $0 [build|format|send [3ds-ip]]" >&2
    exit 2
    ;;
esac
