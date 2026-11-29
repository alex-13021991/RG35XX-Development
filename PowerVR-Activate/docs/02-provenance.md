# Происхождение и состав

## Первичные источники

- [Koriki 1.0.2 update 20231220](https://github.com/rg35xx-cfw/Koriki/releases/tag/koriki_rg35xx_v1.0.2_update), файл `RG35XX_Koriki_Batocera_1.0.2_update_20231220.zip`.
- [Дерево S500 / ветка rg35xx](https://github.com/rg35xx-cfw/s500_kernel/tree/rg35xx). Для сборки hdmi_compat зафиксирован commit **81cc77b59250341b9abe90ed4188cde7b7aa1eeb**.
- [Cubieboard6 GPU userspace](https://github.com/rg35xx-cfw/cubieboard6_ubuntu_gpu_drivers), ветка `main`, каталог `v2`.
- [Рецепт PowerVR в Batocera](https://github.com/rg35xx-cfw/batocera.linux/blob/rg35xx-wip/package/batocera/gpu/powervr-sgx544-driver/powervr-sgx544-driver.mk).
- [KNULLI: оригинальная RG35XX](https://knulli.org/devices/anbernic/rg35xx/). Таблица ядра 4.9.170 в этой странице не была использована как доказательство версии проверенного образа: его `uImage` и `uname` показали 3.10.37 #40.
- [Tinyhack: Reverse Engineering RG35XX Stock Firmware](https://tinyhack.com/) — контекст исследования стоковой загрузки; источник сведений о закрытой части платформы, не источник наших бинарников.
- [Обсуждение порта SMC на Pandora](https://pyra-handheld.com/boards/threads/secret-maryo-chronicles.74169/) и [SMC](https://github.com/FluXy/SMC) — мотивация поиска gl4es/GLES. Данные игры и библиотеки Pandora в установочные патчи не входят.

## Какие именно файлы использованы

| Компонент | Где взят | Роль |
|---|---|---|
| Родной #116 | Сохранённый `uImage` реальной GarlicOS 1.4.9 | Не входит в v0.5; установщик проверяет SHA256, не пишет ядро |
| Koriki #40 | `uImage` в ZIP Koriki | Входит только в v0.4 |
| DRM | `boot/batocera` → `/lib/modules/3.10.37/kernel/drivers/gpu/drm/drm.ko` | Неизменённый бинарный модуль в обоих вариантах |
| Linux PVR | Тот же rootfs → `/lib/modules/3.10.37/kernel/drivers/gpu/pvr/eurasia_km_linux/pvrsrvkm.ko` | Неизменённый DDK 1.14@3625561, зависит от DRM |
| EGL/GLES, Services, USC/GLSL | Тот же rootfs, `/usr/lib/lib*.so.1.14.3625561` | Приватный согласованный GPU userspace |
| glibc/loader/libgcc | Тот же rootfs, `/lib` | Приватное hard-float окружение для GPU-программ |
| `pvrsrvctl`, `sgx_init_test` | Тот же rootfs, `/usr/local/bin` | Инициализация Services и диагностика |
| `libdrm.so.2` | Cubieboard6 `v2/usr/local/XSGX/lib/libdrm.so.2.4.0` | Пользовательский DRM API; сохранён как SONAME-имя в runtime |
| `hdmi_compat.ko` | Наша сборка из `sources/hdmi_compat` | Стандартный AVI initializer, экспорт отсутствующего символа |
| `fdt-enable` | Наша сборка с libfdt 1.7.0 | Изменяет DTB; исходники/архив dtc находятся в пакетах |
| `gles-probe`, `audio-test` | Наши диагностические программы | Шейдерный pbuffer/readback; короткий ALSA-тест |

В первоначальном поиске `pvrsrvctl` не запускался с неподходящим libgcc из Pandora; его заменили совместимым armhf libgcc, а окончательный runtime собрали из Koriki. Библиотека Pandora в окончательный комплект не входит.

## Не смешивать два ABI

Обычные порты GarlicOS используют uClibc и softfp. Рабочий GPU userspace использует **glibc/hard-float**. Факт использования Miyoo GCC 7.3 не делает эти ABI взаимозаменяемыми. GLES-тест специально собран с hard-float и приватной glibc; DTB/ALSA-утилиты — под uClibc. В одном процессе нельзя просто смешать соответствующие библиотеки.

GPU runtime размещён в `/mnt/mmc/CFW/PowerVR/runtime`; загрузчик запускается с собственным `--library-path`. Он не подменяет глобальные EGL/GLES GarlicOS и не навязывает свой LD_LIBRARY_PATH меню/RetroArch.

## Фиксация исходников и бинарников

`metadata/kernel-source.json` содержит commit и SHA256 архива исходников. Содержимое каждого файла архива фиксированного commit сопоставлено с первоначально использованным архивом ветки — деревья совпали. Архив ядра (~120 МиБ) в Git не положен: сценарий сборки скачивает его в `~/RG35XX/Work` и проверяет SHA256.

`metadata/components.json` содержит SHA256 установщиков, модулей и файлов runtime. Корневой `SHA256SUMS` покрывает весь подготовленный каталог. Установщики и runtime взяты из проверенных локальных артефактов, не пересобирались при подготовке документации.
