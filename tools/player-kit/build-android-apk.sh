#!/bin/bash
# Builds the Android APK that recompiles the player's own disc on the phone:
# the game's runtime and the recompiler cross-built for Android (ARM64), zig's
# compiler for ARM64 Linux to compile the generated code there, and the app
# (tools/player-kit/android) that runs them (DeviceBuild.java).
#
#   build-android-apk.sh <version> <output folder>
#
# Writes <PACKAGE>-<version>-android.apk (release, signed when QILIN_KEYSTORE
# is set) and <PACKAGE>-<version>-android-selftest.apk (debug: CI's emulator
# check, LauncherActivity's qilin.selftest extra) to the output folder.
#
# Environment:
#   ANDROID_HOME   the Android SDK, with build-tools 35.0.0 and platform 35
#   ANDROID_NDK    NDK r29 (29.0.14206865), the one the runtime is built with
#   DEVICE_ZIG     zig 0.17.1's executable for aarch64 Linux (checked by package-android.py)
#   ZSTD_LICENSE   zstd v1.5.7's LICENSE file (for LICENSES/libchdr)
#   QILIN_KEYSTORE, QILIN_KEYSTORE_PASSWORD, QILIN_KEY_ALIAS, QILIN_KEY_PASSWORD
#                  the release key (app/build.gradle); unset, the release APK is unsigned
set -euo pipefail
[ $# = 2 ] || { echo "usage: $0 <version> <output folder>" >&2; exit 2; }
version=$1; out=$(mkdir -p "$2" && cd "$2" && pwd)
root=$(cd "$(dirname "$0")/../.." && pwd)
here=$root/tools/player-kit
build=${QILIN_ANDROID_BUILD:-$root/build-android}

# This project's part: the archive of the runtime and the programs the APK carries.
game=wheeler
kit_targets="wheeler_kit qilin"

. "$here/games.sh"
case $version in
    *[!0-9.]*|"") code=1 ;;  # a development build
    *) IFS=. read -r major minor patch <<< "$version"
       code=$(( major * 1000000 + minor * 1000 + ${patch:-0} )) ;;
esac

cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-33 -DANDROID_STL=c++_static \
    -DQILIN_PLAYER_KIT=ON -DQILIN_WERROR=ON
# shellcheck disable=SC2086
cmake --build "$build" --target $kit_targets --parallel "$(nproc)"

stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
add_licences "$stage/licences" "$build" "$root"
python3 "$here/package-android.py" "$build" --sdl "$build/_deps/sdl3-src" --licenses "$stage/licences" \
    --ndk "$ANDROID_NDK" --device-zig "$DEVICE_ZIG" --output "$stage/project"
project=$stage/project
cp "$build/_deps/sdl3-src/android-project/gradlew" "$project/"
chmod +x "$project/gradlew"
(cd "$project" && ./gradlew --no-daemon --max-workers 2 -PqilinVersion="$version" -PqilinVersionCode="$code" \
    -PqilinNdk="$ANDROID_NDK" assembleRelease assembleDebug)

apks=$project/app/build/outputs/apk
release=$apks/release/app-release.apk
[ -f "$release" ] || release=$apks/release/app-release-unsigned.apk
cp "$release" "$out/$PACKAGE-$version-android.apk"
cp "$apks/debug/app-debug.apk" "$out/$PACKAGE-$version-android-selftest.apk"
"$ANDROID_HOME/build-tools/35.0.0/zipalign" -c -P 16 4 "$out/$PACKAGE-$version-android.apk"
if [ -n "${QILIN_KEYSTORE:-}" ]; then
    "$ANDROID_HOME/build-tools/35.0.0/apksigner" verify --print-certs "$out/$PACKAGE-$version-android.apk"
fi
ls -l "$out"
