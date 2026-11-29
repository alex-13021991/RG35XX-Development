#!/system/bin/sh
set -eu
. /mnt/mmc/Roms/APPS/PowerVR/common.sh
exec > "$PKG/restore.log" 2>&1
verify_backup
$BB mount -o remount,rw /misc
copy_originals
if [ -f "$HOOK" ]; then
 $BB grep -q 'PowerVR-GarlicOS-1.4.9 managed autostart' "$HOOK" || fail 'Unexpected autostart; boot files already restored'
 $BB rm "$HOOK"
fi
[ ! -f "$DEST/INSTALLED" ] || $BB rm "$DEST/INSTALLED"
$BB sync
echo 'Original boot files restored and verified. Backup and logs retained.'
if [ "${1:-}" != --no-reboot ]; then $BB reboot -f; fi
