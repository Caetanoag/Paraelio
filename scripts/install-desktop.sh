#!/bin/sh
set -eu
umask 077

fail() {
    printf 'error: %s\n' "$1" >&2
    exit 1
}

[ "$#" -le 1 ] || fail "use $0 --help"
if [ "$#" -eq 1 ]; then
    case $1 in
        --help) printf 'Usage: %s [--uninstall | --update]\n' "$0"; exit 0 ;;
        --uninstall | --update) ;;
        *) fail "use $0 --help" ;;
    esac
fi

[ "$(id -u)" -ne 0 ] || fail 'run this installer as a regular user'
case ${XDG_DATA_HOME-} in
    /*) data_dir=$XDG_DATA_HOME ;;
    *) data_dir=${HOME:?HOME is required}/.local/share ;;
esac

install_dir=$data_dir/quickmusic-installation
desktop_entry=$data_dir/applications/quickmusic.desktop
icon_theme=$data_dir/icons/hicolor
icon=$icon_theme/scalable/apps/quickmusic.png

remove_files() {
    if [ "$(readlink -- "$desktop_entry")" = "$install_dir/quickmusic.desktop" ]; then
        rm -- "$desktop_entry"
    fi
    if [ "$(readlink -- "$icon")" = "$install_dir/quickmusic.png" ]; then
        rm -- "$icon"
        touch -- "$icon_theme"
    fi
    rm -f -- "$install_dir/bin/quickmusic" \
        "$install_dir/bin/quickmusic-runtime/muse-backend" \
        "$install_dir/bin/quickmusic-runtime/LICENSE" \
        "$install_dir/LICENSE" "$install_dir/ARTWORK.md" \
        "$install_dir/quickmusic.desktop" "$install_dir/quickmusic.png"
    rm -f -- "$install_dir/build-info.json" "$install_dir/bin/quickmusic-updater"
    for dir in "$install_dir/bin/quickmusic-runtime" "$install_dir/bin"; do
        if [ -d "$dir" ]; then
            rmdir --ignore-fail-on-non-empty -- "$dir"
        fi
    done
    rm -f -- "$install_dir/install.sh"
    rmdir --ignore-fail-on-non-empty -- "$install_dir"
}

if [ "${1-}" = --uninstall ]; then
    if [ ! -e "$install_dir" ] && [ ! -L "$install_dir" ]; then
        printf 'QuickMusic is already uninstalled.\n'
        exit 0
    fi
    [ -f "$install_dir/install.sh" ] && [ ! -L "$install_dir" ] && [ ! -L "$install_dir/install.sh" ] \
        && [ ! -L "$install_dir/bin" ] && [ ! -L "$install_dir/bin/quickmusic-runtime" ] \
        || fail "cannot identify an installation at $install_dir"
    [ ! -L "$install_dir.lock" ] || fail 'invalid installation lock'
    exec 9>> "$install_dir.lock"
    flock -n 9 || fail 'close QuickMusic and any active update before uninstalling'
    remove_files
    printf 'Uninstalled QuickMusic.\n'
    exit 0
fi

archive_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
runtime=$archive_dir/bin/quickmusic-runtime
license_dir=$archive_dir/share/licenses/quickmusic
[ -x "$archive_dir/bin/quickmusic" ] && [ -x "$runtime/muse-backend" ] \
    && [ -s "$license_dir/LICENSE" ] && [ -s "$license_dir/ARTWORK.md" ] \
    && [ -s "$runtime/LICENSE" ] \
    || fail 'extract the complete QuickMusic archive before installing'

if [ "${1-}" = --update ]; then
    [ -x "$archive_dir/bin/quickmusic-updater" ] && [ -f "$archive_dir/build-info.json" ] \
        || fail 'use a complete, verified release archive'
    version=$(QT_QPA_PLATFORM=offscreen "$archive_dir/bin/quickmusic" --version)
    case $version in
        'QuickMusic '*) version=${version#QuickMusic } ;;
        *) fail 'the release archive has an invalid version' ;;
    esac
    exec "$archive_dir/bin/quickmusic-updater" migrate "$archive_dir" "$version"
fi

mkdir -p -- "$data_dir"
mkdir -- "$install_dir" || fail 'installation directory is occupied; uninstall QuickMusic first if installed'
trap 'remove_files' 0
trap 'exit 1' HUP INT TERM
install -D -m 755 -- "$archive_dir/bin/quickmusic" "$install_dir/bin/quickmusic"
install -D -m 755 -- "$runtime/muse-backend" "$install_dir/bin/quickmusic-runtime/muse-backend"
install -m 644 -- "$runtime/LICENSE" "$install_dir/bin/quickmusic-runtime/LICENSE"
install -m 644 -- "$license_dir/LICENSE" "$license_dir/ARTWORK.md" "$install_dir/"
install -m 644 -- "$archive_dir/share/quickmusic/quickmusic.desktop" "$install_dir/quickmusic.desktop"
install -m 644 -- "$archive_dir/share/quickmusic/quickmusic.png" "$install_dir/quickmusic.png"

mkdir -p -- "${desktop_entry%/*}" "${icon%/*}"
ln -sT -- "$install_dir/quickmusic.png" "$icon"
touch -- "$icon_theme"
ln -sT -- "$install_dir/quickmusic.desktop" "$desktop_entry"
install -m 755 -- "$archive_dir/install.sh" "$install_dir/install.sh"
if [ -x "$archive_dir/bin/quickmusic-updater" ] && [ -f "$archive_dir/build-info.json" ]; then
    install -m 755 -- "$archive_dir/bin/quickmusic-updater" "$install_dir/bin/quickmusic-updater"
    install -m 644 -- "$archive_dir/build-info.json" "$install_dir/build-info.json"
fi
trap - 0 HUP INT TERM
printf 'Installed QuickMusic in the application menu.\n'
