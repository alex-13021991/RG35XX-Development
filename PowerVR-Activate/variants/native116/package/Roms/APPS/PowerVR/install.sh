#!/system/bin/sh
set -eu
. /mnt/mmc/Roms/APPS/PowerVR/check-system.sh
. /mnt/mmc/Roms/APPS/PowerVR/common.sh
# Only after read-only system checks may any files be changed.
exec > "$PKG/install.log" 2>&1
echo 'PowerVR native GarlicOS #116 installer v0.5'
(cd "$PKG" && $BB sha256sum -c PAYLOAD-SHA256SUMS) || fail 'Package checksum failed'
if [ -f "$DEST/INSTALLED" ] && $BB grep -q '^PowerVR-GarlicOS-1.4.9 native116 v0.5$' "$DEST/INSTALLED"; then echo 'Already installed v0.5; no changes'; exit 0; fi
if [ -e "$HOOK" ]; then
 $BB grep -q 'PowerVR-GarlicOS-1.4.9 managed autostart' "$HOOK" || fail 'Unknown autostart hook'
 [ -f "$DEST/INSTALLED" ] || fail 'Autostart without installed marker'
fi
free_kb=$($BB df -k /mnt/mmc | $BB tail -1 | $BB awk '{print $4}')
[ "$free_kb" -ge 65536 ] || fail 'Need 64 MiB free on TF1'
$BB mkdir /mnt/mmc/CFW/.powervr-install-lock || fail 'Install lock exists'
writing=0
cleanup() {
 rc=$?
 trap - EXIT HUP INT TERM
 if [ "$rc" -ne 0 ] && [ "$writing" = 1 ]; then
  if restore_dtb; then
   [ ! -f "$HOOK" ] || $BB rm "$HOOK"
   [ ! -f "$DEST/INSTALLED" ] || $BB rm "$DEST/INSTALLED"
   echo 'DTB restored after failure; no reboot performed.'
  else echo 'Restore kernel.dtb from CFW/PowerVR-stock-backup using card reader.'; fi
 fi
 if [ -d /mnt/mmc/CFW/.powervr-install-lock ]; then $BB rmdir /mnt/mmc/CFW/.powervr-install-lock; fi
 exit "$rc"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
if [ -e "$BACKUP" ]; then
 verify_backup
else
 $BB mkdir -p "$BACKUP"
 # Recognize a verified original DTB retained by the earlier experimental patch.
 OLD=/mnt/mmc/CFW/PowerVR-backup
 if [ -f "$OLD/READY" ] && (cd "$OLD" && $BB sha256sum -c SHA256SUMS) && $BB cmp -s "$OLD/boot/uImage" /misc/uImage; then
  $BB cp "$OLD/boot/kernel.dtb" "$BACKUP/kernel.dtb"
 else
  $BB cp /misc/kernel.dtb "$BACKUP/kernel.dtb"
 fi
 (cd "$BACKUP" && $BB sha256sum kernel.dtb > SHA256SUMS)
 echo 'PowerVR native116 DTB backup v1' > "$BACKUP/READY"
 $BB sync
 verify_backup
fi
$BB chmod 755 "$PKG/payload/tools/fdt-enable"
"$PKG/payload/tools/fdt-enable" /misc/kernel.dtb "$PKG/kernel-gpu.dtb"
$BB mkdir -p "$DEST/runtime" "$DEST/modules" "$DEST/logs"
$BB tar xzf "$PKG/payload/runtime.tar.gz" -C "$DEST/runtime"
$BB cp "$PKG/payload/modules/drm.ko" "$PKG/payload/modules/pvrsrvkm.ko" "$PKG/payload/modules/hdmi_compat.ko" "$DEST/modules/"
$BB cp "$PKG/start.sh" "$DEST/start.sh"
$BB cp "$PKG/payload/tools/audio-test" "$DEST/audio-test"
$BB chmod 755 "$DEST/audio-test" "$DEST/runtime/ld-linux-armhf.so.3" "$DEST/runtime/pvrsrvctl" "$DEST/runtime/gles-probe"
$BB mount -o remount,rw /misc
writing=1
$BB cp "$PKG/kernel-gpu.dtb" /misc/kernel.dtb
$BB sync
$BB cmp "$PKG/kernel-gpu.dtb" /misc/kernel.dtb
$BB mkdir -p /mnt/mmc/CFW/autostart
$BB cp "$PKG/autostart.sh" "$HOOK"
echo 'PowerVR-GarlicOS-1.4.9 native116 v0.5' > "$DEST/INSTALLED"
$BB sync
writing=0
echo 'Installed. Native kernel and hardware modules unchanged.'
if [ "${1:-}" != --no-reboot ]; then
 $BB rmdir /mnt/mmc/CFW/.powervr-install-lock
 trap - EXIT HUP INT TERM
 $BB sync
 $BB reboot -f
fi
