#!/system/bin/sh
set -eu
. /mnt/mmc/Roms/APPS/PowerVR/check-system.sh
. /mnt/mmc/Roms/APPS/PowerVR/common.sh
exec > "$PKG/restore.log" 2>&1
verify_backup
if [ -f "$HOOK" ]; then $BB grep -q 'PowerVR-GarlicOS-1.4.9 managed autostart' "$HOOK" || fail 'Unexpected autostart'; fi
$BB mount -o remount,rw /misc
restore_dtb
[ ! -f "$HOOK" ] || $BB rm "$HOOK"
[ ! -f "$DEST/INSTALLED" ] || $BB rm "$DEST/INSTALLED"
$BB sync
echo 'Original DTB restored. Native kernel and hardware modules untouched.'
if [ "${1:-}" != --no-reboot ]; then $BB reboot -f; fi
