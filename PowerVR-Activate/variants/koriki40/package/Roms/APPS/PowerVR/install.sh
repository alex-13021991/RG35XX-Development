#!/system/bin/sh
set -eu
. /mnt/mmc/Roms/APPS/PowerVR/common.sh
exec > "$PKG/install.log" 2>&1
echo 'PowerVR for original RG35XX / GarlicOS 1.4.9, v0.4'
[ "$($BB id -u)" = 0 ] || fail 'Root required'
$BB grep -aq 'actions,gs705a' /proc/device-tree/compatible || fail 'Wrong device; NOT for Plus/H/SP/2024'
$BB grep -aq '1.4.9' /mnt/mmc/CFW/main || fail 'GarlicOS 1.4.9 not detected'
$BB grep -q '^Linux version 3.10.37 ' /proc/version || fail 'Unexpected kernel'
(cd "$PKG" && $BB sha256sum -c PAYLOAD-SHA256SUMS) || fail 'Package checksum failed'
if [ -f "$DEST/INSTALLED" ] && $BB grep -q "v0.4" "$DEST/INSTALLED"; then echo "Already installed v0.4; backup preserved."; exit 0; fi
if [ -e "$HOOK" ]; then
 $BB grep -q "PowerVR-GarlicOS-1.4.9 managed autostart" "$HOOK" || fail "Unknown autostart hook"
 [ -f "$DEST/INSTALLED" ] || fail "Autostart without installed marker"
fi
free_kb=$($BB df -k /mnt/mmc | $BB tail -1 | $BB awk '{print $4}')
[ "$free_kb" -ge 65536 ] || fail 'Need 64 MiB free on TF1 game partition'
$BB mkdir /mnt/mmc/CFW/.powervr-install-lock || fail 'Install lock exists'
writing=0
cleanup() {
 rc=$?
 trap - EXIT HUP INT TERM
 if [ "$rc" -ne 0 ] && [ "$writing" = 1 ]; then
  echo 'Install failed: restoring original boot files.'
  if copy_originals; then
   [ ! -f "$HOOK" ] || $BB rm "$HOOK"
   [ ! -f "$DEST/INSTALLED" ] || $BB rm "$DEST/INSTALLED"
   echo 'Boot files restored; no reboot performed.'
  else echo 'RECOVERY REQUIRED: restore files from CFW/PowerVR-backup/boot using card reader.'; fi
 fi
 if [ -d /mnt/mmc/CFW/.powervr-install-lock ]; then $BB rmdir /mnt/mmc/CFW/.powervr-install-lock; fi
 exit "$rc"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
if [ -e "$BACKUP" ]; then
 verify_backup
else
 for f in /misc/uImage /misc/kernel.dtb /misc/modules/gpio_keys_polled.ko /misc/modules/atc260x_cap_gauge.ko; do [ -s "$f" ] || fail "Missing original $f"; done
 $BB mkdir -p "$BACKUP/boot"
 $BB cp /misc/uImage /misc/kernel.dtb /misc/modules/gpio_keys_polled.ko /misc/modules/atc260x_cap_gauge.ko "$BACKUP/boot/"
 $BB cat /proc/version > "$BACKUP/original-kernel.txt"
 (cd "$BACKUP" && $BB sha256sum boot/* > SHA256SUMS)
 echo 'PowerVR-GarlicOS-1.4.9 backup v1' > "$BACKUP/READY"
 $BB sync
 verify_backup
fi
$BB chmod 755 "$PKG/payload/tools/fdt-enable"
"$PKG/payload/tools/fdt-enable" "$BACKUP/boot/kernel.dtb" "$PKG/kernel-gpu.dtb"
$BB mkdir -p "$DEST/runtime" "$DEST/modules" "$DEST/logs"
$BB tar xzf "$PKG/payload/runtime.tar.gz" -C "$DEST/runtime"
$BB cp "$PKG/payload/modules/drm.ko" "$PKG/payload/modules/pvrsrvkm.ko" "$DEST/modules/"
$BB cp "$PKG/start.sh" "$DEST/start.sh"
$BB cp "$PKG/payload/tools/audio-test" "$DEST/audio-test"
$BB chmod 755 "$DEST/audio-test"
$BB chmod 755 "$DEST/runtime/ld-linux-armhf.so.3" "$DEST/runtime/pvrsrvctl" "$DEST/runtime/gles-probe"
# Only growth is required: never store an extra kernel on the small boot partition.
old_size=$($BB wc -c < /misc/uImage)
new_size=$($BB wc -c < "$PKG/payload/boot/uImage")
boot_free=$($BB df -k /misc | $BB tail -1 | $BB awk '{print $4}')
[ $((boot_free * 1024 + old_size - new_size)) -ge 131072 ] || fail 'Insufficient boot partition space'
$BB mount -o remount,rw /misc
writing=1
$BB cp "$PKG/payload/boot/uImage" /misc/uImage
$BB cp "$PKG/kernel-gpu.dtb" /misc/kernel.dtb
$BB cp "$BACKUP/boot/gpio_keys_polled.ko" /misc/modules/gpio_keys_polled.ko
$BB cp "$BACKUP/boot/atc260x_cap_gauge.ko" /misc/modules/atc260x_cap_gauge.ko
$BB sync
$BB cmp "$PKG/payload/boot/uImage" /misc/uImage
$BB cmp "$PKG/kernel-gpu.dtb" /misc/kernel.dtb
$BB cmp "$BACKUP/boot/gpio_keys_polled.ko" /misc/modules/gpio_keys_polled.ko
$BB cmp "$BACKUP/boot/atc260x_cap_gauge.ko" /misc/modules/atc260x_cap_gauge.ko
$BB mkdir -p /mnt/mmc/CFW/autostart
$BB cp "$PKG/autostart.sh" "$HOOK"
echo 'PowerVR-GarlicOS-1.4.9 v0.4' > "$DEST/INSTALLED"
$BB sync
writing=0
echo 'Installed. Kernel changes take effect after reboot. Backup: CFW/PowerVR-backup.'
if [ "${1:-}" != --no-reboot ]; then
 $BB rmdir /mnt/mmc/CFW/.powervr-install-lock
 trap - EXIT HUP INT TERM
 $BB sync
 $BB reboot -f
fi
