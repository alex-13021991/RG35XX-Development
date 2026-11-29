#!/system/bin/sh
# Read-only preflight: intentionally no log creation, mkdir, mount or writes.
BB=/system/bin/busybox
wrong_system() { echo "Неподдерживаемая система. Нужны оригинальная RG35XX, GarlicOS 1.4.9 и родное ядро #116. Ничего не изменено." >&2; exit 1; }
[ "$($BB id -u)" = 0 ] || wrong_system
$BB grep -aq 'actions,gs705a' /proc/device-tree/compatible || wrong_system
$BB grep -aq '1.4.9' /mnt/mmc/CFW/main || wrong_system
[ -f /mnt/mmc/CFW/rootfs.img ] && [ -f /cfw/lib/libuClibc-1.0.28.so ] || wrong_system
$BB grep -q '^Linux version 3.10.37 .*#116 SMP PREEMPT Thu Apr 6 20:31:58 CEST 2023' /proc/version || wrong_system
kernel_hash=$($BB sha256sum /misc/uImage) || wrong_system
[ "${kernel_hash%% *}" = 1942cdac2445802d39415f7abbe50a70952fc0f350c99cc2f6878464183e8e8f ] || wrong_system
