#!/usr/bin/env bash
# Cross-compiles Copy Verifier for Windows 11 (x86_64) from Linux and builds:
#   - dist/copy-verifier-<version>-win64/ (portable directory)
#   - dist/copy-verifier-<version>-win64.zip (portable archive)
#   - dist/copy-verifier-<version>-win64-setup.exe (NSIS installer)
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="$(sed -n 's/^ *VERSION \([0-9][0-9.]*\).*/\1/p' "${ROOT}/CMakeLists.txt" | head -n1)"
VERSION="${VERSION:-2.0.0}"

BUILD_DIR="${ROOT}/build-windows"
DIST_ROOT="${ROOT}/dist"
DIST_NAME="copy-verifier-${VERSION}-win64"
DIST_DIR="${DIST_ROOT}/${DIST_NAME}"
ZIP_OUT="${DIST_ROOT}/${DIST_NAME}.zip"
SETUP_OUT="${DIST_ROOT}/${DIST_NAME}-setup.exe"
MINGW_ROOT="/usr/x86_64-w64-mingw32/sys-root/mingw"

log() { printf '\n==> %s\n' "$*"; }

log "Cross-compiling for Windows x86_64 (version ${VERSION})"
cmake -S "${ROOT}" -B "${BUILD_DIR}" \
    -DCMAKE_TOOLCHAIN_FILE="${ROOT}/packaging/mingw-qt6.toolchain.cmake" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCOPY_VERIFIER_DEPLOY_QT=OFF \
    -DBUILD_TESTING=OFF
cmake --build "${BUILD_DIR}" -j"$(nproc)"

log "Deploying executable, DLLs, plugins and QML modules to ${DIST_DIR}"
rm -rf "${DIST_DIR}"
python3 "${ROOT}/packaging/deploy-windows.py" \
    --exe "${BUILD_DIR}/copy-verifier.exe" \
    --mingw-bin "${MINGW_ROOT}/bin" \
    --mingw-qml "${MINGW_ROOT}/lib/qt6/qml" \
    --mingw-plugins "${MINGW_ROOT}/lib/qt6/plugins" \
    --dest "${DIST_DIR}"
cp "${ROOT}/assets/icons/app.ico" "${DIST_DIR}/copy-verifier.ico"

log "Creating portable ZIP archive"
rm -f "${ZIP_OUT}"
python3 - <<PY
import shutil
shutil.make_archive("${DIST_ROOT}/${DIST_NAME}", "zip", root_dir="${DIST_ROOT}", base_dir="${DIST_NAME}")
PY

log "Preparing NSIS"
if command -v makensis >/dev/null 2>&1; then
    MAKENSIS="$(command -v makensis)"
    if [[ -f /usr/share/nsis/Stubs/zlib-x86-unicode ]]; then
        unset NSISDIR
    else
        # Fedora's system NSIS ships only amd64-unicode stubs/plugins; create a
        # local symlink shim so makensis finds the default x86-unicode names.
        NSIS_SHIM="${BUILD_DIR}/nsis-shim"
        rm -rf "${NSIS_SHIM}"
        mkdir -p "${NSIS_SHIM}/Stubs" "${NSIS_SHIM}/Plugins"
        for item in /usr/share/nsis/*; do
            base="$(basename "${item}")"
            if [[ "${base}" != "Stubs" && "${base}" != "Plugins" ]]; then
                ln -sfn "${item}" "${NSIS_SHIM}/${base}"
            fi
        done
        for stub in /usr/share/nsis/Stubs/*; do
            ln -sfn "${stub}" "${NSIS_SHIM}/Stubs/$(basename "${stub}")"
        done
        ln -sfn /usr/share/nsis/Stubs/zlib-amd64-unicode "${NSIS_SHIM}/Stubs/zlib-x86-unicode"
        ln -sfn /usr/share/nsis/Stubs/lzma_solid-amd64-unicode "${NSIS_SHIM}/Stubs/lzma_solid-x86-unicode"
        ln -sfn /usr/share/nsis/Plugins/amd64-unicode "${NSIS_SHIM}/Plugins/amd64-unicode"
        ln -sfn /usr/share/nsis/Plugins/amd64-unicode "${NSIS_SHIM}/Plugins/x86-unicode"
        export NSISDIR="${NSIS_SHIM}"
    fi
else
    TOOLS="${BUILD_DIR}/nsis-tools"
    if [[ ! -x "${TOOLS}/usr/bin/makensis" ]]; then
        mkdir -p "${TOOLS}"
        (cd "${TOOLS}" && dnf download --destdir . mingw-nsis-base mingw64-nsis)
        (cd "${TOOLS}" && for rpm in ./*.rpm; do rpm2cpio "${rpm}" | cpio -idm; done)
        ln -sfn zlib-amd64-unicode "${TOOLS}/usr/share/nsis/Stubs/zlib-x86-unicode"
        ln -sfn lzma_solid-amd64-unicode "${TOOLS}/usr/share/nsis/Stubs/lzma_solid-x86-unicode"
        ln -sfn amd64-unicode "${TOOLS}/usr/share/nsis/Plugins/x86-unicode"
    fi
    MAKENSIS="${TOOLS}/usr/bin/makensis"
    export NSISDIR="${TOOLS}/usr/share/nsis"
fi

log "Generating NSIS installer"
"${MAKENSIS}" \
    -DAPP_VERSION="${VERSION}" \
    -DSOURCE_DIR="${DIST_DIR}" \
    "${ROOT}/installer/copy-verifier.nsi" | tail -10

ls -lh "${ZIP_OUT}" "${SETUP_OUT}"
printf '\nDone: %s\n' "${SETUP_OUT}"
