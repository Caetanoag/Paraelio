#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 2 || $# -gt 3 ]]; then
    echo "Usage: $0 BACKEND_CHECKOUT OUTPUT_DIRECTORY [RELEASE_TAG]" >&2
    exit 2
fi

if [[ $(uname -sm) != 'Linux x86_64' ]]; then
    echo "Release packaging requires Linux x86_64." >&2
    exit 1
fi

source_dir=$(cd -- "$(dirname -- "$0")/.." && pwd)
backend_dir=$(cd -- "$1" && pwd)
output_dir=$(mkdir -p -- "$2" && cd -- "$2" && pwd)
release_tag=${3:-}
quickmusic_sha=$(git -C "$source_dir" rev-parse HEAD)
backend_sha=$(git -C "$backend_dir" rev-parse HEAD)
work_dir=$(mktemp -d)
trap 'rm -rf -- "$work_dir"' EXIT
stage="$work_dir/quickmusic-linux"

cmake -S "$source_dir" -B "$work_dir/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_BINDIR=bin -DMUSE_BACKEND_DIR="$backend_dir"
cmake --build "$work_dir/build" --parallel 2
cmake --install "$work_dir/build" --prefix "$stage"

app_version=$(QT_QPA_PLATFORM=offscreen "$stage/bin/quickmusic" --version)
backend_version=$("$stage/bin/quickmusic-runtime/muse-backend" --version)
cmp "$source_dir/LICENSE" "$stage/share/licenses/quickmusic/LICENSE"
cmp "$source_dir/ARTWORK.md" "$stage/share/licenses/quickmusic/ARTWORK.md"
cmp "$backend_dir/LICENSE" "$stage/bin/quickmusic-runtime/LICENSE"

if [[ ! $app_version =~ ^QuickMusic\ ([0-9]+\.[0-9]+\.[0-9]+)$ ]]; then
    echo "Unexpected QuickMusic version output." >&2
    exit 1
fi
version=${BASH_REMATCH[1]}
if [[ -n $release_tag && $release_tag != "v$version" ]]; then
    echo "Release tag $release_tag does not match QuickMusic version $version." >&2
    exit 1
fi
if [[ ! $backend_version =~ ^muse-backend,\ version\ ([0-9][a-zA-Z0-9.!+_-]*)$ ]]; then
    echo "Unexpected Muse Backend version output." >&2
    exit 1
fi
backend_version=${BASH_REMATCH[1]}

jq -n --arg app_sha "$quickmusic_sha" --arg app_version "$version" \
    --arg backend_sha "$backend_sha" --arg backend_version "$backend_version" \
    '{quickmusic: {sha: $app_sha, version: $app_version},
      muse_backend: {sha: $backend_sha, version: $backend_version}}' > "$stage/build-info.json"

archive="quickmusic-$version-linux-x86_64.tar.gz"
tar -czf "$output_dir/$archive" -C "$work_dir" quickmusic-linux
(cd -- "$output_dir" && sha256sum "$archive" > "$archive.sha256")
printf 'Packaged QuickMusic %s (%s) with Muse Backend %s (%s).\n' \
    "$version" "$quickmusic_sha" "$backend_version" "$backend_sha"
