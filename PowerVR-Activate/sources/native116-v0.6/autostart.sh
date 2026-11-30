#!/bin/sh
# PowerVR-GarlicOS-1.4.9 managed autostart native116 v0.6
(
 /bin/busybox sleep 5
 /bin/busybox chroot /proc/1/root /system/bin/sh /mnt/mmc/CFW/PowerVR/start.sh
) </dev/null >/dev/null 2>&1 &
exit 0
