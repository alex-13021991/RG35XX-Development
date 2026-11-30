#!/system/bin/sh
set -eu
. /mnt/mmc/Roms/APPS/PowerVR/check-system.sh
. /mnt/mmc/Roms/APPS/PowerVR/common.sh
exec > "$PKG/install.log" 2>&1
echo 'PowerVR native GarlicOS #116 installer v0.6'
(cd "$PKG"; $BB sha256sum -c PAYLOAD-SHA256SUMS) || fail 'Package checksum failed'
if [ -f "$DEST/INSTALLED" ];then
 if $BB grep -q '^PowerVR-GarlicOS-1.4.9 native116 v0.6$' "$DEST/INSTALLED";then
  /system/bin/sh "$DEST/verify.sh"
  echo 'Already installed v0.6; integrity verified; no changes';exit 0
 fi
 fail 'Remove the older PowerVR patch first. This installer does not migrate it.'
fi
[ ! -e "$HOOK" ] || fail 'Remove the previous PowerVR autostart first'
[ ! -e "$DEST" ] || fail 'Remove the previous private PowerVR directory first'
free_kb=$($BB df -k /mnt/mmc | $BB tail -1 | $BB awk '{print $4}')
[ "$free_kb" -ge 98304 ] || fail 'Need 96 MiB free on TF1'
$BB mkdir /mnt/mmc/CFW/.powervr-install-lock || fail 'Install lock exists'
writing=0
cleanup(){
 rc=$?;trap - EXIT HUP INT TERM
 if [ "$rc" -ne 0 ];then
  if [ "$writing" = 1 ];then restore_dtb || echo 'Restore original DTB with a card reader';fi
  [ ! -f "$HOOK" ] || $BB rm "$HOOK"
  [ ! -d "$DEST" ] || $BB rm -rf "$DEST"
 fi
 $BB rmdir /mnt/mmc/CFW/.powervr-install-lock || true
 exit "$rc"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
if [ -e "$BACKUP" ];then verify_backup;else
 $BB mkdir -p "$BACKUP"
 $BB cp /misc/kernel.dtb "$BACKUP/kernel.dtb"
 (cd "$BACKUP"; $BB sha256sum kernel.dtb > SHA256SUMS)
 echo 'PowerVR native116 DTB backup v1' > "$BACKUP/READY"
 $BB sync;verify_backup
fi
$BB chmod 755 "$PKG/payload/tools/fdt-enable"
"$PKG/payload/tools/fdt-enable" /misc/kernel.dtb "$PKG/kernel-gpu.dtb"
$BB mkdir -p "$DEST"
$BB gzip -dc "$PKG/payload/installation.tar.gz" | $BB tar xf - -C "$DEST"
(cd "$DEST"; $BB sha256sum -c COMPONENTS-SHA256SUMS) || fail 'Installed files checksum failed'
$BB mount -o remount,rw /misc
writing=1
$BB cp "$PKG/kernel-gpu.dtb" /misc/kernel.dtb
$BB sync;$BB cmp "$PKG/kernel-gpu.dtb" /misc/kernel.dtb
$BB mkdir -p /mnt/mmc/CFW/autostart
$BB cp "$PKG/autostart.sh" "$HOOK"
echo 'PowerVR-GarlicOS-1.4.9 native116 v0.6' > "$DEST/INSTALLED"
$BB sync
writing=0
echo 'Installed v0.6. Native kernel and stock libraries unchanged. GPU starts after 5 seconds.'
if [ "${1:-}" != --no-reboot ];then
 $BB rmdir /mnt/mmc/CFW/.powervr-install-lock
 trap - EXIT HUP INT TERM
 $BB reboot -f
fi
