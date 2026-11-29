#!/system/bin/sh
set -eu
. /mnt/mmc/Roms/APPS/PowerVR/common.sh
[ -f "$DEST/INSTALLED" ] || fail 'PowerVR not installed'
exec > "$DEST/logs/audio-test.log" 2>&1
$BB chroot /cfw /mnt/mmc/CFW/PowerVR/audio-test
echo 'ALSA TEST PASS'
