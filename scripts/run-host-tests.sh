#!/usr/bin/env bash
# Build + run Firefly (or all) host tests inside the portapack-dev container.
# Usage: scripts/run-host-tests.sh [ctest-regex]   (default: firefly_test)
set -euo pipefail
REGEX="${1:-firefly_test}"
REPO="$(cd "$(dirname "$0")/.." && pwd)"
docker run --rm --platform linux/amd64 -e VERSION_STRING=v2.4.0 \
  -v "${REPO}:/havoc" --entrypoint bash portapack-dev -c "
    set -e
    cd /havoc/build
    cmake .. >/dev/null
    make ${REGEX} -j8
    ctest -R ${REGEX} --output-on-failure
  "
