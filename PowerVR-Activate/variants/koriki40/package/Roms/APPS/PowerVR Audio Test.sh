#!/bin/sh
exec /bin/busybox chroot /proc/1/root /system/bin/sh /mnt/mmc/Roms/APPS/PowerVR/audio-test.sh "$@"
