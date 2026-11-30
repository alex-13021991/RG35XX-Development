# PowerVR SGX544 на оригинальной RG35XX с GarlicOS 1.4.9

Дата: 28 ноября 2026. Проверка на реальной приставке через ADB.

## Результат

Аппаратный OpenGL ES 2.0 заработал. Создан EGL 1.4 контекст и pbuffer
640x480 RGB565; скомпилированы и слинкованы вершинный и фрагментный шейдеры,
отрисован треугольник с интерполируемыми цветами, выполнены glFinish и glReadPixels.
GL_VENDOR: Imagination Technologies
GL_RENDERER: PowerVR SGX 544MP
GL_VERSION: OpenGL ES 2.0 build 1.14@3625561 (MAIN)
Центральный пиксель RGBA: 66,69,123,255; GL_NO_ERROR; exit status 0.
Результат отрисовки сохранён в SGX544-GLES2-640x480.png.
Это изображение внеэкранного GPU-буфера, а не фотография LCD и не QEMU.

300 простых кадров с glFinish на каждом: 61,825 мс всего, 0,206 мс/кадр;
повтор: 58,609 мс всего, 0,195 мс/кадр. Нет VSync/eglSwapBuffers.
Это узкий функциональный тест, не игровой benchmark и не доказательство 60 FPS SMC.
sgx_init_test: SGX544 revision 10105, один MP-core, ClockSpeed=400000000;
успешны создание памяти, обмен с микрокодом, отображение framebuffer 640x480.

## Почему не работало изначально

1. Родной DTB: /gpu@b0300000/status = disabled.
2. Штатный модуль pvrsrvkm.ko присутствовал, но не загружался.
3. В GarlicOS библиотеки EGL/GLES относятся к Mesa; наличия имён .so недостаточно.
4. Родной модуль — Android DDK 1.12@3052601, character device /dev/pvrsrvkm.
   Найденные Linux-библиотеки — DDK 1.14@3625561, DRM transport.

После включения только GPU-узла в родном DTB и загрузки штатного модуля
родное ядро 3.10.37 #116 сообщило GPU Init success, но это ещё не было GLES.
Диагностическая transport-прослойка позволила получить точную ошибку:
UM-KM DDK Mismatch UM-(3625561) KM-(3052601).
Прослойка использовалась только для диагностики. В рабочем стеке её нет.
DRM-модуль Koriki на родном ядре не загружался:
Unknown symbol hdmi_avi_infoframe_init.

## Согласованный рабочий стек

Использован выпуск Koriki 1.0.2 update 20231220, только для оригинальной RG35XX:
https://github.com/rg35xx-cfw/Koriki/releases/tag/koriki_rg35xx_v1.0.2_update
Загрузочный uImage: Linux 3.10.37 #40, 13 декабря 2023.
Не Linux 4.9: публичная таблица KNULLI не описывает фактическую версию этого образа.
В /misc/modules/pvrsrvkm.ko образа лежит старый Android-модуль;
нужный Linux-модуль найден внутри boot/batocera (ext4 rootfs):
/lib/modules/3.10.37/kernel/drivers/gpu/pvr/eurasia_km_linux/pvrsrvkm.ko.
Его зависимость: /lib/modules/3.10.37/kernel/drivers/gpu/drm/drm.ko.
Модуль: SGX_DDK_Linux_XOrg sgxddk MAIN@3625561.
В ядре после запуска: UM DDK-(3625561) and KM DDK-(3625561) match. [ OK ].
Устройство: /dev/dri/card0.
Библиотеки и glibc взяты из того же Koriki rootfs, libdrm — из набора Cubieboard6.
Системные библиотеки GarlicOS не заменялись. Приватный runtime: /mnt/data/pvr-koriki.

## Что изменено на тестовой карте

/misc/kernel.dtb: изменено только status GPU disabled -> okay утилитой fdtput.
/misc/uImage: ядро Koriki 3.10.37 #40 вместо родного #116.
/misc/modules/gpio_keys_polled.ko и atc260x_cap_gauge.ko: версии из того же
загрузочного комплекта Koriki. Родные файлы сохранены.
GarlicOS rootfs.img и меню не заменялись; процесс main запускается.
ADB и MTP запускаются. Полная проверка кнопок, звука, suspend, HDMI и батареи
после замены ядра пока не проведена. Этот комплект экспериментальный.
Автозагрузка GPU не добавлена: после перезапуска запускать подготовленный скрипт.

## Повторный тест через Windows ADB

C:\ADB\adb.exe shell /system/bin/sh /mnt/data/pvr-koriki/run-gles-test.sh

После теста изображение: /mnt/data/pvr-koriki/gles-triangle.ppm.
Повтор после перезагрузки: успешен, test_rc=0; меню GarlicOS (main) работает.
Сам тест не выводит картинку поверх меню на LCD.

## Возврат исходной системы

C:\ADB\adb.exe shell /system/bin/sh /mnt/data/pvr-recovery/restore-original.sh

Скрипт восстанавливает четыре исходных загрузочных файла, сверяет их и
перезагружает приставку. Данные игр и rootfs не меняет. Скрипт подготовлен,
но не запускался после успешного опыта, чтобы оставить рабочий GPU доступным.
Полная копия исходного /misc есть в архиве evidence/recovery.
Если ADB недоступен, восстановить uImage, kernel.dtb и два модуля из backup/misc
на первом FAT-разделе карты через кардридер.

## Сборка и последствия для портов

Тест собран проверенным Miyoo GCC 7.3.0, -mcpu=cortex-a9 -mfpu=neon.
Для этого конкретного теста использован hard-float ABI и приватный glibc runtime
Koriki. Это не прежний softfp/uClibc ABI GarlicOS. Пользовательские бинарные
PowerVR-библиотеки нельзя просто подложить в обычный uClibc-порт.
В исходнике теста минимальный startup через __libc_start_main; это диагностический
приём, не готовая система сборки игр. Скрипт сборки приложен.
Для SMC следующий этап: согласованный glibc sysroot, SDL/EGL интеграция, gl4es,
CEGUI и остальные зависимости. Переписывание движка на software пока не нужно.
Работоспособность полного SMC и стабильность 60 FPS ещё не проверены.

## Источники

https://github.com/rg35xx-cfw/Koriki/releases/tag/koriki_rg35xx_v1.0.2_update
https://github.com/rg35xx-cfw/cubieboard6_ubuntu_gpu_drivers
https://github.com/rg35xx-cfw/s500_kernel/tree/rg35xx
https://knulli.org/devices/anbernic/rg35xx/

Исходные пользовательские репозитории не изменялись. Публикации на GitHub не было.
