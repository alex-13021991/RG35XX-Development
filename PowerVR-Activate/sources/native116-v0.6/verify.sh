#!/system/bin/sh
set -eu
BB=/system/bin/busybox
BASE=/mnt/mmc/CFW/PowerVR
[ -f "$BASE/INSTALLED" ] || { echo 'PowerVR is not installed';exit 1; }
(cd "$BASE"; $BB sha256sum -c COMPONENTS-SHA256SUMS)
echo 'PowerVR native116 v0.6 integrity OK'
