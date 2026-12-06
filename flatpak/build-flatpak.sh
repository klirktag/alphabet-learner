#!/usr/bin/env bash
# Build the ABC App Flatpak and export a standalone .flatpak bundle.
#
# Usage:
#   ./build-flatpak.sh            build + export flatpak/build/abc-app.flatpak
#   ./build-flatpak.sh install    build + export + install for the current user
#   ./build-flatpak.sh run        build + export + install + launch

set -euo pipefail

DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$DIR"

APP_ID="se.ekirprivat.abcapp"
MANIFEST="$APP_ID.json"
BUILD_DIR="$DIR/build-dir"
REPO_DIR="$DIR/repo"
OUT_DIR="$DIR/build"
BUNDLE="$OUT_DIR/abc-app.flatpak"

echo ">> Building $APP_ID"
flatpak-builder \
    --user \
    --force-clean \
    --default-branch=master \
    --repo="$REPO_DIR" \
    "$BUILD_DIR" \
    "$MANIFEST"

mkdir -p "$OUT_DIR"
echo ">> Exporting bundle $BUNDLE"
flatpak build-bundle "$REPO_DIR" "$BUNDLE" "$APP_ID" master

case "${1:-}" in
    install|run)
        echo ">> Installing $BUNDLE"
        flatpak install --user -y --reinstall "$BUNDLE"
        ;;
esac

case "${1:-}" in
    run)
        echo ">> Launching $APP_ID"
        flatpak run "$APP_ID"
        ;;
esac

echo ">> Done: $BUNDLE"
