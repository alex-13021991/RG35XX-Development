# Диагностика и восстановление

## Сначала определить вариант

```sh
uname -a
cat /mnt/mmc/CFW/PowerVR/INSTALLED
cat /mnt/mmc/CFW/PowerVR/logs/start.log
cat /proc/modules
cat /proc/asound/cards
```

Внешняя ADB-среда использует `/system/bin/busybox`. Обычный GarlicOS root находится в `/cfw`. APPS запускаются внутри chroot и выходят во внешний корень через `/bin/busybox chroot /proc/1/root`.

## native116 v0.5

`APPS → PowerVR Restore` возвращает только DTB и убирает hook. Исходный DTB — `CFW/PowerVR-stock-backup/kernel.dtb`; ядро и аппаратные модули не записываются.

Если ADB недоступен, вынуть карту, на игровом разделе найти backup, вернуть `kernel.dtb` на первый загрузочный FAT-раздел через кардридер. Удалить `CFW/autostart/00-powervr.sh` на игровом разделе. Не использовать `uImage` из произвольного комплекта.

## koriki40 v0.4

Его restore возвращает четыре исходных файла из `CFW/PowerVR-backup/boot`: `uImage`, `kernel.dtb`, `gpio_keys_polled.ko`, `atc260x_cap_gauge.ko`. При ручном восстановлении первые два идут в корень boot-раздела, последние два — в его `modules`.

Не путать эти два каталога backup. Новый native116 installer не должен мигрировать #40 автоматически.

## Типовые ошибки

| Симптом | Объяснение/проверка |
|---|---|
| v0.5 «Неподдерживаемая система» | Проверить #116, точный SHA uImage и GarlicOS 1.4.9. Не обходить проверку редактированием ожидаемого хеша без нового исследования |
| `hdmi_avi_infoframe_init` unknown | На #116 сначала нужен hdmi_compat; на #40 символ уже есть |
| duplicate symbol hdmi_avi_infoframe_init | Попытка загрузить compat там, где экспорт уже присутствует |
| UM-KM DDK Mismatch | Несогласованные Android/Linux DDK; не отключать проверку |
| Нет Gamepad | Проверить загрузку родного GPIO-модуля и `/proc/bus/input/devices`; ранний Koriki boot-модуль требовал отсутствующий allen_get_cpu_s500 |
| No soundcards на #40 | Ошибка конфигурации кодека, а не настройка RetroArch; проверить alias из v0.3/v0.4 |
| Charging, но нет LED на #40 | Проверить charging GPIO alias из v0.4; не менять токи зарядки ради индикации |
| Включён GPU, FPS старого порта прежний | Программный рендерер не начинает использовать GLES автоматически |

Установщик не обеспечивает защиту от обрыва питания посреди записи DTB/ядра. Поэтому запасная копия и кардридер остаются необходимым способом восстановления тестовой карты.
