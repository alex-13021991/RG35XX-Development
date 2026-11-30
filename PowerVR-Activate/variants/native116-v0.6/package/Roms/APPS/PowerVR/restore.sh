#!/system/bin/sh
set -eu
. /mnt/mmc/Roms/APPS/PowerVR/check-system.sh
. /mnt/mmc/Roms/APPS/PowerVR/common.sh
verify_backup
[ ! -f "$HOOK" ] || $BB grep -q 'PowerVR-GarlicOS-1.4.9 managed autostart' "$HOOK" || fail 'Unexpected autostart'
$BB mount -o remount,rw /misc
restore_dtb
[ ! -f "$HOOK" ] || $BB rm "$HOOK"
# Remove only our own isolated installation. Never remove the stock backup here.
case "$DEST" in /mnt/mmc/CFW/PowerVR) ;; *) fail 'Invalid private runtime directory';;esac
[ ! -d "$DEST" ] || $BB rm -rf "$DEST"
$BB sync
echo 'PowerVR removed; original DTB restored; stock backup retained for recovery.'
if [ "${1:-}" != --no-reboot ];then $BB reboot -f;fi
