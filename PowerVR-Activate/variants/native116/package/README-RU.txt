PowerVR v0.5 — только GarlicOS 1.4.9 с РОДНЫМ ядром #116
Для оригинальной Anbernic RG35XX. Не Plus/H/SP/2024.

СТРОГАЯ ПРОВЕРКА ДО ЛЮБЫХ ИЗМЕНЕНИЙ
Установщик проверяет оригинальную платформу gs705a, GarlicOS 1.4.9,
наличие среды uClibc, запущенное ядро 3.10.37 #116 и точный SHA256 uImage:
1942cdac2445802d39415f7abbe50a70952fc0f350c99cc2f6878464183e8e8f
Это проверенный образ #116. Другие сборки, даже с похожим именем, отклоняются.
Если проверка не прошла: сообщение «Неподдерживаемая система», код ошибки 1.
До успешной проверки не создаются даже install.log, резервная копия и lock;
не выполняются монтирование, загрузка модулей, копирование и перезагрузка.
Сообщение выводится в stderr запускающего терминала; графического окна нет.

ЯДРО НЕ МЕНЯЕТСЯ
В архиве нет uImage. Установщик и восстановление не записывают ядро,
загрузчик или родные модули кнопок/батареи. Переход с Koriki #40 автоматически
не выполняется: на нём установщик откажет. Для установки сначала нужна
исходная GarlicOS 1.4.9 с родным #116.

ЧТО УСТАНАВЛИВАЕТСЯ
В собственном DTB меняется только status GPU: disabled -> okay.
Аудио- и LED-alias, требовавшиеся для Koriki #40, не добавляются.
Отдельно ставятся hdmi_compat.ko -> drm.ko -> pvrsrvkm.ko и приватный
runtime DDK 1.14@3625561 (glibc/hard-float), автозапуск и тесты.
hdmi_compat содержит стандартную реализацию hdmi_avi_infoframe_init
с самопроверкой. drm.ko и pvrsrvkm.ko не модифицированы.
Системные библиотеки GarlicOS и настройки RetroArch не заменяются.
Старые игры автоматически использовать GPU не начинают.

УСТАНОВКА
1. Распаковать архив в корень игрового FAT-раздела TF1, объединив Roms.
2. APPS -> PowerVR Install. После успеха — автоматическая перезагрузка.
3. APPS -> PowerVR Test. Журнал CFW/PowerVR/logs/gles-test.log.
   Ожидаются PowerVR SGX 544MP, GL_error=0x0 и GLES TEST PASS.
4. APPS -> PowerVR Audio Test проигрывает короткий тихий сигнал.
Нужно 64 МиБ свободного места на игровом разделе. Не отключать питание
при записи DTB. Рекомендуется тестовая карта: полная совместимость GPU,
HDMI и suspend пока не подтверждена.

ОТКАТ
APPS -> PowerVR Restore. Восстанавливается только исходный DTB,
удаляется собственный автозапуск, затем выполняется перезагрузка.
Копия DTB: CFW/PowerVR-stock-backup/kernel.dtb. Ядро не трогается.
Если есть проверенная первоначальная копия от v0.1-v0.4, из неё берётся
оригинальный DTB; иначе сохраняется текущий DTB до установки.
При недоступном меню скопировать backup kernel.dtb в первый загрузочный
FAT-раздел карты и удалить CFW/autostart/00-powervr.sh на игровом разделе.

ADB (во внешней системной среде)
/system/bin/sh /mnt/mmc/Roms/APPS/PowerVR/check-system.sh
/system/bin/sh /mnt/mmc/Roms/APPS/PowerVR/install.sh
/system/bin/sh /mnt/mmc/Roms/APPS/PowerVR/test.sh
/system/bin/sh /mnt/mmc/Roms/APPS/PowerVR/restore.sh
install/restore поддерживают --no-reboot для диагностики.
При отказе системы ошибку удобно видеть из ADB: APPS не показывает терминал.

ФАЙЛЫ
CFW/PowerVR/logs/start.log — hdmi_compat/DRM/GPU и проверки Gamepad/Audio.
Roms/APPS/PowerVR/install.log — установка после успешного preflight.
CFW/PowerVR/INSTALLED — версия установленного пакета.
CFW/PowerVR/runtime/gles-triangle.ppm — внеэкранный результат GLES-теста.
PowerVR Test не выводит треугольник на LCD.

РАЗРАБОТКА И ЛИЦЕНЗИИ
Тулчейн: Miyoo GCC 7.3.0. Исходники и рецепты в sources/.
Драйверы/библиотеки: Koriki 1.0.2 update 20231220 для RG35XX ORIGINAL:
https://github.com/rg35xx-cfw/Koriki/releases/tag/koriki_rg35xx_v1.0.2_update
Исходники ядра/hdmi_avi_infoframe_init:
https://github.com/rg35xx-cfw/s500_kernel/tree/rg35xx
Библиотеки PowerVR проприетарные, условия в licenses/.
hdmi_compat — Dual MIT/GPL, libfdt — BSD-2-Clause, DRM/PVR — GPL,
glibc — LGPL, libgcc — GPL с Runtime Library Exception, libdrm — MIT.
Приватный glibc/hard-float runtime нельзя смешивать в одном процессе
с обычными uClibc/softfp-библиотеками портов GarlicOS.

ГРАНИЦЫ ПРОВЕРКИ
Подтверждены загрузка модулей на родном #116, DDK, EGL/GLES, шейдеры,
чтение пикселей и повторные запуски. HDMI не проверен: GPU-драйвер сообщает
Unknown FB format для fb1. Это экспериментальный установщик, не гарантия
полной совместимости всех функций. Подробности — VALIDATION-RU.txt.
