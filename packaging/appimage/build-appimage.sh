#!/usr/bin/env bash
set -euo pipefail

root=$(realpath "$(dirname "$0")/../..")
work=${WORK_DIR:-$root/build-appimage}
tools=$work/tools
appdir=$work/AppDir
qmake=${QMAKE:-qmake6}
qt_plugins=$("$qmake" -query QT_INSTALL_PLUGINS)

fetch() {
    if [[ ! -x $tools/$1 ]]; then
        curl -fL --create-dirs -o "$tools/$1" "$2"
        chmod +x "$tools/$1"
    fi
}

fetch linuxdeploy-x86_64.AppImage https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage
fetch linuxdeploy-plugin-qt-x86_64.AppImage https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage

cmake -B "$work/build" -S "$root" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=OFF
cmake --build "$work/build"
rm -rf "$appdir"
DESTDIR=$appdir cmake --install "$work/build"

# linuxdeploy links the SVG as the AppDir-root icon, and appimagetool only
# derives .DirIcon from a PNG there, so file managers and the AppImage catalog
# would find none.
dir_icon=usr/share/icons/hicolor/256x256/apps/com.someblocks.d2rloader.png
[[ -f $appdir/$dir_icon ]]
ln -s "$dir_icon" "$appdir/.DirIcon"

# Loaded by name at runtime, so linuxdeploy-plugin-qt does not find them.
runtime_plugins=(
    kf6/kirigami/platform/org.kde.desktop.so
    kiconthemes6/iconengines/KIconEnginePlugin.so
    styles/breeze6.so
)
for plugin in "${runtime_plugins[@]}"; do
    install -Dm755 "$qt_plugins/$plugin" "$appdir/usr/plugins/$plugin"
done

# QQuickStyle::setStyle() picks the style by name, so no QML file imports it.
mkdir -p "$work/qml-imports"
printf 'import QtQuick\nimport org.kde.desktop\nItem {}\n' >"$work/qml-imports/Style.qml"

# The notifyrc and the icons are looked up through XDG_DATA_DIRS.
mkdir -p "$appdir/apprun-hooks"
cat >"$appdir/apprun-hooks/xdg-data-dirs.sh" <<'EOF'
export XDG_DATA_DIRS="$APPDIR/usr/share:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
EOF

# The program is started through the bundled loader in usr/glibc, which is the
# executable of the process, so Qt takes that directory as the application
# directory and never reads usr/bin/qt.conf. Without it nothing under
# usr/plugins is found and QGuiApplication aborts on the missing platform
# plugin, so the paths qt.conf would have set are exported here.
cat >"$appdir/apprun-hooks/qt-paths.sh" <<'EOF'
export QT_PLUGIN_PATH="$APPDIR/usr/plugins${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"
export QML_IMPORT_PATH="$APPDIR/usr/qml${QML_IMPORT_PATH:+:$QML_IMPORT_PATH}"
export QML2_IMPORT_PATH="$APPDIR/usr/qml${QML2_IMPORT_PATH:+:$QML2_IMPORT_PATH}"
EOF

# KDEPlasmaPlatformTheme6.so is not bundled, so Qt falls back to its own
# built-in "kde" theme, which has no file dialog helper and leaves the file and
# folder dialogs as the plain Qt Quick ones. The portal theme keeps that theme
# as its base and routes only the dialogs through xdg-desktop-portal, which is
# the desktop's own file picker. Without a portal the helper comes out null and
# Qt falls back to the Qt Quick dialog as before.
cat >"$appdir/apprun-hooks/platform-theme.sh" <<'EOF'
export QT_QPA_PLATFORMTHEME="${QT_QPA_PLATFORMTHEME:-xdgdesktopportal}"
EOF

# linuxdeploy-plugin-qt copies every plugin of a module and gives up on one
# whose optional dependency is not installed (kimageformats' jxr plugin), so it
# is pointed at a copy of the plugin directory without those.
plugins=$work/qt-plugins
rm -rf "$plugins"
while IFS= read -r -d '' plugin; do
    if ! ldd "$plugin" | grep -q 'not found'; then
        install -Dm755 "$plugin" "$plugins/${plugin#"$qt_plugins"/}"
    fi
done < <(find "$qt_plugins" -name '*.so' -print0)

cat >"$work/qmake" <<EOF
#!/bin/sh
"$(command -v "$qmake")" "\$@" | sed 's|^QT_INSTALL_PLUGINS:.*|QT_INSTALL_PLUGINS:$plugins|'
EOF
chmod +x "$work/qmake"

# Everything here is built against the C library of the build system, which is
# newer than the one of most systems the AppImage runs on, so the C library,
# its loader and the C++ runtime are bundled and the program is started
# through that loader. They stay out of usr/lib, where linuxdeploy rewrites the
# RUNPATH of every ELF file, which the loader and libc.so.6 do not survive.
binary=$appdir/usr/bin/d2rloader
resolve() {
    ldd "$binary" | awk -v lib="$1" '$1 == lib { print $3 }'
}
glibc=$appdir/usr/glibc
loader=$(ldd "$binary" | awk '$1 ~ /\/ld-linux/ { print $1 }')
libc_dir=$(dirname "$(resolve libc.so.6)")
glibc_libs=(
    libanl.so.1
    libc.so.6
    libdl.so.2
    libm.so.6
    libmvec.so.1
    libnss_compat.so.2
    libnss_db.so.2
    libnss_dns.so.2
    libnss_files.so.2
    libnss_hesiod.so.2
    libpthread.so.0
    libresolv.so.2
    librt.so.1
    libutil.so.1
)
install -Dm755 "$loader" "$glibc/$(basename "$loader")"
for lib in "${glibc_libs[@]}"; do
    install -Dm755 "$libc_dir/$lib" "$glibc/$lib"
done
for lib in libstdc++.so.6 libgcc_s.so.1; do
    install -Dm755 "$(resolve "$lib")" "$glibc/$lib"
done
# The kernel names a process after the file it executed, which would be the
# loader in process lists and system monitors.
ln -s "$(basename "$loader")" "$glibc/d2rloader"

# linuxdeploy leaves libwayland-client to the host, but KGuiAddons needs
# wl_display_create_queue_with_name from 1.23 and is bound at load time, so the
# program would not start on Ubuntu 24.04 (1.22) or older, X11 included.
install -Dm755 "$(resolve libwayland-client.so.0)" "$appdir/usr/lib/libwayland-client.so.0"

# --library-path instead of LD_LIBRARY_PATH keeps the bundled C library out of
# the environment of the games and other programs the loader starts.
cat >"$work/AppRun" <<'EOF'
#!/bin/sh
appdir=$(dirname "$(readlink -f "$0")")
exec "$appdir/usr/glibc/d2rloader" --library-path "$appdir/usr/glibc" "$appdir/usr/bin/d2rloader" "$@"
EOF
chmod +x "$work/AppRun"

version=$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=//p' "$work/build/CMakeCache.txt")

export APPIMAGE_EXTRACT_AND_RUN=1
# The strip bundled with linuxdeploy cannot handle .relr.dyn sections.
export NO_STRIP=1
export QMAKE=$work/qmake
export QML_SOURCES_PATHS="$root/src:$work/qml-imports"
export QML_MODULES_PATHS="$work/build/src"
export EXTRA_QT_MODULES="svg;waylandcompositor"
export EXTRA_PLATFORM_PLUGINS="libqwayland.so"
export LINUXDEPLOY_OUTPUT_VERSION=$version
export LDAI_OUTPUT="$work/D2RLoader-$version-x86_64.AppImage"
# Lets AppImageUpdate fetch only the changed blocks of the next release. The
# glob has to match the asset name the release carries, and the .zsync written
# next to the AppImage has to be uploaded alongside it.
export LDAI_UPDATE_INFORMATION="gh-releases-zsync|sh4nks|d2rloader|latest|D2RLoader-*x86_64.AppImage.zsync"

"$tools/linuxdeploy-x86_64.AppImage" \
    --appdir "$appdir" \
    --desktop-file "$appdir/usr/share/applications/com.someblocks.d2rloader.desktop" \
    --custom-apprun "$work/AppRun" \
    --deploy-deps-only "$appdir/usr/plugins/kf6" \
    --deploy-deps-only "$appdir/usr/plugins/kiconthemes6" \
    --deploy-deps-only "$appdir/usr/plugins/styles" \
    --plugin qt \
    --output appimage

# appimagetool writes the .zsync relative to the working directory instead of
# next to LDAI_OUTPUT, so it is moved to sit beside the AppImage. Failing here
# beats a release whose update information points at a missing .zsync.
mv "$(basename "$LDAI_OUTPUT").zsync" "$LDAI_OUTPUT.zsync"

echo "$LDAI_OUTPUT"
echo "$LDAI_OUTPUT.zsync"
