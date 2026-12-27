#!/usr/bin/env bash
# Builds a Linux x86_64 AppImage for Copy Verifier.
# Requires: cmake, ninja/make, g++, Qt 6, curl (if tools not cached), and FUSE
# (or APPIMAGE_EXTRACT_AND_RUN=1).
set -euo pipefail

RAIZ="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP_ID="io.github.diocesishispaniarum7.CopyVerifier"
VERSION="$(sed -n 's/^ *VERSION \([0-9][0-9.]*\).*/\1/p' "$RAIZ/CMakeLists.txt" | head -n1)"
VERSION="${VERSION:-2.0.0}"
TRABAJO="$RAIZ/build-appimage"
APPDIR="$TRABAJO/AppDir"
DIST_DIR="$RAIZ/dist"
SALIDA="$DIST_DIR/copy-verifier-$VERSION-x86_64.AppImage"

if command -v qmake6 >/dev/null 2>&1; then
    QMAKE="$(command -v qmake6)"
else
    QMAKE="$(command -v qmake)"
fi

mkdir -p "$TRABAJO"

echo "==> 1/6 Configuring and building"
cmake -S "$RAIZ" -B "$TRABAJO/build" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DCOPY_VERIFIER_DEPLOY_QT=OFF \
    -DBUILD_TESTING=OFF
cmake --build "$TRABAJO/build" -j"$(nproc)"

echo "==> 2/6 Preparing AppDir"
rm -rf "$APPDIR"
DESTDIR="$APPDIR" cmake --install "$TRABAJO/build"

# Check if AppImage tools are already cached locally in $TRABAJO or sibling cache
TOOL_DIR="${APPIMAGE_TOOLS_DIR:-$TRABAJO}"
obtener_herramienta() {
    local nombre="$1" url="$2"
    local destino="$TRABAJO/$nombre"
    if [[ -x "$destino" ]]; then
        return 0
    fi
    if [[ -x "$TOOL_DIR/$nombre" ]]; then
        cp -f "$TOOL_DIR/$nombre" "$destino"
        chmod +x "$destino"
        return 0
    fi
    echo "    downloading $nombre…"
    curl -fL --retry 3 -o "$destino" "$url"
    chmod +x "$destino"
}

echo "==> 3/6 Ensuring AppImage tools"
export APPIMAGE_EXTRACT_AND_RUN=1
obtener_herramienta "linuxdeploy" \
    "https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage"
obtener_herramienta "linuxdeploy-plugin-qt.AppImage" \
    "https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage"
obtener_herramienta "appimagetool" \
    "https://github.com/AppImage/AppImageKit/releases/download/continuous/appimagetool-x86_64.AppImage"

echo "==> 4/6 Patching Qt plugin strip wrapper"
rm -rf "$TRABAJO/squashfs-root"
(
    cd "$TRABAJO"
    APPIMAGE_EXTRACT_AND_RUN=1 ./linuxdeploy-plugin-qt.AppImage --appimage-extract >/dev/null
)
cat > "$TRABAJO/squashfs-root/usr/bin/strip" <<'WRAPPER'
#!/bin/sh
exec /usr/bin/strip "$@"
WRAPPER
chmod +x "$TRABAJO/squashfs-root/usr/bin/strip"

echo "==> 5/6 Bundling Qt libraries and QML modules"
"$TRABAJO/linuxdeploy" --appdir "$APPDIR" \
    --desktop-file "$APPDIR/usr/share/applications/${APP_ID}.desktop" \
    --icon-file "$APPDIR/usr/share/icons/hicolor/256x256/apps/${APP_ID}.png"

export PATH="$TRABAJO/squashfs-root/usr/bin:$PATH"
export LD_LIBRARY_PATH="$TRABAJO/squashfs-root/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export EXTRA_PLATFORM_PLUGINS="libqoffscreen.so;libqminimal.so"
export QMAKE
"$TRABAJO/squashfs-root/usr/bin/linuxdeploy-plugin-qt" --appdir "$APPDIR"

mkdir -p "$APPDIR/usr/qml"
QML_SRC="$("$QMAKE" -query QT_INSTALL_QML)"
for modulo in QtQuick QtQml QtCore QML Qt; do
    cp -a "$QML_SRC/$modulo" "$APPDIR/usr/qml/"
done

LIBS_SRC="$("$QMAKE" -query QT_INSTALL_LIBS)"
for lib in libQt6QuickDialogs2 libQt6QuickDialogs2QuickImpl libQt6QuickDialogs2Utils; do
    cp -a "$LIBS_SRC/$lib".so.6* "$APPDIR/usr/lib/"
done

"$TRABAJO/linuxdeploy" --appdir "$APPDIR"

echo "==> 6/6 Building AppImage"
mkdir -p "$DIST_DIR"
rm -f "$SALIDA"
ARCH=x86_64 "$TRABAJO/appimagetool" "$APPDIR" "$SALIDA"
chmod +x "$SALIDA"

echo
echo "Done: $SALIDA"
echo "Test: $SALIDA --verificar /path/to/origin /path/to/target"
