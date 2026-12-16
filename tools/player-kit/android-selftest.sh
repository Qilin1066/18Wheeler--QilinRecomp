#!/bin/bash
# Runs the APK's on-device toolchain check (DeviceBuild.selfTest) on the
# connected device or emulator and fails unless it passes.
#   android-selftest.sh <the -android-selftest.apk>
set -euo pipefail
adb install -r "$1"
pkg=$(adb shell pm list packages | tr -d '\r' | sed -n 's/^package://p' | grep '\.device$' | head -1)
activity=$(adb shell cmd package resolve-activity --brief -c android.intent.category.LAUNCHER "$pkg" | tr -d '\r' | tail -1)
echo "Self-test of $pkg ($activity)"
adb shell am start -n "$activity" --ez qilin.selftest true
log=
for _ in $(seq 1 360); do
    sleep 10
    log=$(adb shell run-as "$pkg" cat files/device-build.log 2>/dev/null | tr -d '\r' || true)
    grep -q 'SELFTEST ' <<< "$log" && break
done
echo "$log"
grep -q 'SELFTEST OK' <<< "$log"
