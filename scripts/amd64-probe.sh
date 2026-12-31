#!/bin/sh
# Local Docker Desktop only. Explicit pull is a separate operation.
set -eu
image=ubuntu@sha256:152dc042452c496007f07ca9127571cb9c29697f42acbfad72324b2bb2e43c98
if [ "${1:-}" = pull ]; then
    exec docker --context desktop-linux pull --platform linux/amd64 "$image"
fi
exec docker --context desktop-linux run --rm --pull=never --platform linux/amd64 \
    --network=none --read-only --cap-drop=ALL --security-opt=no-new-privileges \
    --user=65534:65534 --cpus=1 --memory=256m --pids-limit=32 "$image" \
    /bin/sh -ec '
        test "$(uname -m)" = x86_64
        test "$(dpkg --print-architecture)" = amd64
        test "$(id -u)" = 65534
        . /etc/os-release
        test "$VERSION_ID" = 18.04
        printf "%s %s %s uid=%s\n" "$PRETTY_NAME" "$(uname -m)" "$(getconf GNU_LIBC_VERSION)" "$(id -u)"
    '
