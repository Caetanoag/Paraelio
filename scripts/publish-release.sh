#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 3 || ! $2 =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "Usage: $0 OWNER/REPO RELEASE_TAG ASSET_DIRECTORY" >&2
    exit 2
fi

repository=$1
tag=$2
assets_dir=$3
archive="quickmusic-${tag#v}-linux-x86_64.tar.gz"
checksum="$archive.sha256"
marker='<!-- quickmusic-release-workflow -->'
endpoint="repos/$repository/releases"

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

if [[ $release == null ]]; then
    gh release create "$tag" --repo "$repository" --verify-tag --draft \
        --title "QuickMusic $tag" --notes "$marker"
    release=$(find_release)
fi
if ! jq -e --arg marker "$marker" --arg archive "$archive" --arg checksum "$checksum" '
    .draft == true and (.body | contains($marker))
    and all(.assets[]; .name == $archive or .name == $checksum)
' <<<"$release" > /dev/null; then
    echo "Release $tag is not a draft managed by this workflow, or contains unexpected assets." >&2
    exit 1
fi

release_id=$(jq -er '.id' <<<"$release")
# Replace both assets as a pair. A failed upload leaves the release in draft.
gh release upload "$tag" "$archive" "$checksum" --clobber --repo "$repository"
archive_digest=$(sha256sum -- "$archive")
checksum_digest=$(sha256sum -- "$checksum")
gh api "$endpoint/$release_id" |
    jq -e --arg archive "$archive" --arg checksum "$checksum" \
        --arg archive_digest "sha256:${archive_digest%% *}" \
        --arg checksum_digest "sha256:${checksum_digest%% *}" '
        .draft == true and (.assets | length) == 2 and
        ([.assets[] | select(.state == "uploaded") | {name, digest}] | sort_by(.name))
            == [{name: $archive, digest: $archive_digest}, {name: $checksum, digest: $checksum_digest}]
    ' > /dev/null
gh api --method PATCH "$endpoint/$release_id" -F draft=false --jq .html_url
