#!/usr/bin/env sh
set -eu

root_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
pattern="$(printf '%s|%s|%s|%s' 'MC''GG' 'Magic'' Chess' 'Go'' Go' 'mc''gg')"

if grep -R -n -E "$pattern" \
    "$root_dir" \
    --exclude-dir=.git \
    --exclude-dir=build \
    --exclude-dir=cmake-build-debug \
    --exclude-dir=cmake-build-release \
    --exclude-dir=third_party \
    --exclude='check-no-project-leaks.sh'; then
    echo "Project-specific reference found in standalone module." >&2
    exit 1
fi

echo "No project-specific references found."
