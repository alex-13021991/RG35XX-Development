#!/system/bin/sh
export PATH=/system/bin:/system/xbin:/bin:/usr/bin:/sbin:/usr/sbin
echo '=== system ==='
cat /proc/version
cat /sys/class/graphics/fb0/virtual_size
cat /sys/class/graphics/fb0/bits_per_pixel
echo '=== game directories ==='
ls -d /mnt/mmc/Roms/PORTS/*Jazz* /mnt/SDCARD/Roms/PORTS/*Jazz* 2>/dev/null
echo '=== device files ==='
ls -l /dev/dri/card0 /dev/fb0 /dev/graphics/fb0 /dev/snd/* /dev/input/* 2>/dev/null
echo '=== commands ==='
command -v busybox
command -v pidof
command -v timeout
echo '=== audio ==='
cat /proc/asound/cards
