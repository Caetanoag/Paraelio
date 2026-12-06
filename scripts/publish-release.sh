#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 3 || ! $2 =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "Usage: $0 OWNER/REPO RELEASE_TAG ASSET_DIRECTORY" >&2
    exit 2
fi

repository=$1
tag=$2
assets_dir=$3
archive="paraelio-${tag#v}-linux-x86_64.tar.gz"
checksum="$archive.sha256"
manifest=update.json
marker='<!-- paraelio-release-workflow -->'
endpoint="repos/$repository/releases"
source_dir=$(cd -- "$(dirname -- "$0")/.." && pwd)
changelog=${PARAELIO_CHANGELOG:-$source_dir/CHANGELOG.md}
version=${tag#v}

# List drafts as well as published releases. API errors must fail the job.
find_release() {
    gh api --paginate "$endpoint?per_page=100" |
        jq -s --arg tag "$tag" '
            [ .[][] | select(.tag_name == $tag) ]
            | if length > 1 then error("Multiple releases use this tag") else .[0] end
        '
}

release=$(find_release)
if [[ $(jq -r '.draft' <<<"$release") == false ]]; then
    echo "Release $tag is already published."
    exit 0
fi

cd -- "$assets_dir"
if [[ ! -f $archive || ! -f $checksum ]] ||
    [[ $(sha256sum -- "$archive") != "$(<"$checksum")" ]]; then
    echo "Missing release assets or invalid checksum for $tag." >&2
    exit 1
fi

# Derive release notes from the tag's changelog section. Missing or empty
# notes fail before a draft is created, so published releases are never blank.
notes=$(awk -v heading="## [$version]" '
    $0 == heading { found = 1; next }
    found && /^## \[/ { exit }
    found { print }
' "$changelog")
if [[ -z ${notes//[[:space:]]/} ]]; then
    echo "Missing changelog section for $tag in $changelog." >&2
    exit 1
fi
body=$(cat <<EOF
$marker

## What changed

$notes

## Install or update

Download the Linux x86_64 archive and its SHA-256 file from this release, then
verify and extract it. New installations run \`./paraelio-linux/install.sh\`.
To upgrade an existing installation in place, run
\`./paraelio-linux/install.sh --update\`; do not uninstall first. Per-user
desktop installations updated through the in-app updater can also use
**Preferences → Check for updates**.

Paraelio 1.5.3 installations cannot discover this release automatically after
the repository transfer. Use the manual \`--update\` command above; accounts,
settings, history, downloads and cache are preserved.
EOF
)

# Derive the manifest from the exact package validated above.
jq -n --arg version "${tag#v}" \
    --argjson archive_size "$(stat -c %s -- "$archive")" \
    --argjson checksum_size "$(stat -c %s -- "$checksum")" \
    '{schema: 1, version: $version, platform: "linux-x86_64",
      archive_size: $archive_size, checksum_size: $checksum_size}' > "$manifest"

if [[ $release == null ]]; then
    gh release create "$tag" --repo "$repository" --verify-tag --draft \
        --title "Paraelio Music $tag" --notes "$body"
    # GitHub may not list a newly created draft immediately.
    for delay in 0 1 2 4; do
        if (( delay > 0 )); then sleep "$delay"; fi
        release=$(find_release)
        [[ $release == null ]] || break
    done
    if [[ $release == null ]]; then
        echo "New draft for $tag is not visible yet; retry publication." >&2
        exit 1
    fi
fi
if ! jq -e --arg marker "$marker" --arg archive "$archive" --arg checksum "$checksum" --arg manifest "$manifest" '
    .draft == true and (.body | contains($marker))
    and all(.assets[]; .name == $archive or .name == $checksum or .name == $manifest)
' <<<"$release" > /dev/null; then
    echo "Release $tag is not a draft managed by this workflow, or contains unexpected assets." >&2
    exit 1
fi

release_id=$(jq -er '.id' <<<"$release")
# Replace all assets from the same build. A failed upload leaves the release in draft.
gh release upload "$tag" "$archive" "$checksum" "$manifest" --clobber --repo "$repository"
archive_digest=$(sha256sum -- "$archive")
checksum_digest=$(sha256sum -- "$checksum")
manifest_digest=$(sha256sum -- "$manifest")
gh api "$endpoint/$release_id" |
    jq -e --arg archive "$archive" --arg checksum "$checksum" \
        --arg archive_digest "sha256:${archive_digest%% *}" \
        --arg checksum_digest "sha256:${checksum_digest%% *}" \
        --arg manifest "$manifest" --arg manifest_digest "sha256:${manifest_digest%% *}" '
        .draft == true and (.assets | length) == 3 and
        ([.assets[] | select(.state == "uploaded") | {name, digest}] | sort_by(.name))
            == [{name: $archive, digest: $archive_digest}, {name: $checksum, digest: $checksum_digest}, {name: $manifest, digest: $manifest_digest}]
    ' > /dev/null
gh api --method PATCH "$endpoint/$release_id" -F draft=false --jq .html_url
