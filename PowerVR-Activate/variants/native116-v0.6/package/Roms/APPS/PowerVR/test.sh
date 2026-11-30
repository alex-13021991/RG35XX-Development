#!/system/bin/sh
set -eu
. /mnt/mmc/Roms/APPS/PowerVR/common.sh
[ -f "$DEST/INSTALLED" ] || fail 'PowerVR patch is not installed'
/system/bin/sh "$DEST/start.sh"
exec > "$DEST/logs/gles-test.log" 2>&1
"$DEST/runtime/ld-linux-armhf.so.3" --library-path "$DEST/runtime" "$DEST/runtime/gles-probe"
echo 'GLES TEST PASS'
