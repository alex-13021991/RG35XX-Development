#!/system/bin/sh
set -eu
BB=/system/bin/busybox
BASE=/mnt/mmc/CFW/PowerVR
/system/bin/sh "$BASE/verify.sh" > "$BASE/logs/integrity-test.log"
/system/bin/sh "$BASE/run-app.sh" "$BASE/tests/sdl-check" renderer 5 1
$BB cp "$BASE/tests/Logs/log.txt" "$BASE/logs/sdl-test.log"
/system/bin/sh "$BASE/run-app.sh" "$BASE/tests/gl4es-check" 3d 5
$BB cp "$BASE/tests/Logs/log.txt" "$BASE/logs/gl4es-test.log"
/system/bin/sh "$BASE/run-app.sh" "$BASE/tests/cxx-check"
$BB cp "$BASE/tests/Logs/log.txt" "$BASE/logs/cxx-test.log"
echo 'All native116 v0.6 runtime tests completed'
