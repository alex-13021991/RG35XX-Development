#!/bin/sh
set -eu
BB=/bin/busybox
APP=$(cd "$("$BB" dirname "$0")";pwd)
if [ ! -x /mnt/mmc/CFW/PowerVR/run-app.sh ];then
 echo 'Установите PowerVR-Activate Native116 v0.6.' >&2
 exit 2
fi
"$BB" chroot /proc/1/root /system/bin/sh /mnt/mmc/CFW/PowerVR/run-app.sh "$APP/game" "$@"
