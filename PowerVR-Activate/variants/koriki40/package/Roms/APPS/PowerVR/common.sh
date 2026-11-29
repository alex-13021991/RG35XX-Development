#!/system/bin/sh
BB=/system/bin/busybox
PKG=/mnt/mmc/Roms/APPS/PowerVR
DEST=/mnt/mmc/CFW/PowerVR
BACKUP=/mnt/mmc/CFW/PowerVR-backup
HOOK=/mnt/mmc/CFW/autostart/00-powervr.sh
fail() { echo "ERROR: $*"; exit 1; }
verify_backup() { [ -f "$BACKUP/READY" ] || fail "No complete backup"; (cd "$BACKUP" && $BB sha256sum -c SHA256SUMS) || fail "Backup checksum failed"; }
copy_originals() {
 $BB cp "$BACKUP/boot/uImage" /misc/uImage &&
 $BB cp "$BACKUP/boot/kernel.dtb" /misc/kernel.dtb &&
 $BB cp "$BACKUP/boot/gpio_keys_polled.ko" /misc/modules/gpio_keys_polled.ko &&
 $BB cp "$BACKUP/boot/atc260x_cap_gauge.ko" /misc/modules/atc260x_cap_gauge.ko &&
 $BB sync &&
 $BB cmp "$BACKUP/boot/uImage" /misc/uImage &&
 $BB cmp "$BACKUP/boot/kernel.dtb" /misc/kernel.dtb &&
 $BB cmp "$BACKUP/boot/gpio_keys_polled.ko" /misc/modules/gpio_keys_polled.ko &&
 $BB cmp "$BACKUP/boot/atc260x_cap_gauge.ko" /misc/modules/atc260x_cap_gauge.ko
}
