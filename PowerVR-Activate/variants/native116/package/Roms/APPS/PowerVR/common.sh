#!/system/bin/sh
BB=/system/bin/busybox
PKG=/mnt/mmc/Roms/APPS/PowerVR
DEST=/mnt/mmc/CFW/PowerVR
BACKUP=/mnt/mmc/CFW/PowerVR-stock-backup
HOOK=/mnt/mmc/CFW/autostart/00-powervr.sh
fail() { echo "ERROR: $*" >&2; exit 1; }
verify_backup() { [ -f "$BACKUP/READY" ] || fail "No complete DTB backup"; (cd "$BACKUP" && $BB sha256sum -c SHA256SUMS) || fail "Backup checksum failed"; }
restore_dtb() {
 $BB cp "$BACKUP/kernel.dtb" /misc/kernel.dtb &&
 $BB sync && $BB cmp "$BACKUP/kernel.dtb" /misc/kernel.dtb
}
