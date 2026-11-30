# PowerVR LCD Backend и Benchmark для оригинальной RG35XX

Самостоятельный C-бэкенд EGL/GLES2 для GarlicOS 1.4.9, ядра #116 и PowerVR-Activate Native116 v0.5. Не зависит от Jazz2, SDL, игрового движка, ввода или звука. Ядро и системные библиотеки не устанавливает и не заменяет.

Рабочий путь: GLES2 → EGL Window Surface → FLIPWSEGL/PVR2D → дисплей. В `pvr_lcd.c` нет `glReadPixels`, mmap framebuffer или программного копирования пикселей. Считывание и копирование присутствуют только в сравнительных режимах benchmark и утилите сохранения экрана до/после теста.

Состав двух архивов:

- `PowerVR-LCD-Benchmark-RG35XX.zip`: готовые ARM-бинарники, приватный runtime, сценарии запуска, документация и лицензии.
- `PowerVR-LCD-SourceKit.zip`: исходники бэкенда/benchmark, скрипты, заголовки и sysroot для сборки, приватный runtime, результаты и сведения о происхождении файлов. Сам компилятор устанавливается отдельно.

## Сборка в WSL

Проверено: Ubuntu 24.04, `arm-linux-gnueabihf-gcc-12`, ARM hard-float, Cortex-A9/NEON. Это другое ABI, чем у обычных uClibc/softfp-портов GarlicOS. Старый Miyoo toolchain сюда не подходит.

```sh
sudo apt update
sudo apt install gcc-12-arm-linux-gnueabihf binutils-arm-linux-gnueabihf python3 unzip
mkdir -p ~/rg35xx-pvr-lcd
cd ~/rg35xx-pvr-lcd
unzip /mnt/d/Temp/RG35XX/Out/PowerVR-LCD/PowerVR-LCD-SourceKit.zip
cd PowerVR-LCD
CC=arm-linux-gnueabihf-gcc-12 bash build.sh
```

Результат: `work/build/libpvr_lcd.a`, `work/package/lcd-bench`, `work/package/fbstate` и `work/package/lib/`. Все заголовки и GPU-библиотеки уже включены. Скрипт не скачивает данные из других репозиториев и не использует каталоги Jazz2.

Для WSL Ubuntu 20.04 можно использовать Ubuntu 24.04 в Docker с тем же компилятором:

```sh
# Docker должен быть установлен и доступен из WSL.
docker run --rm -v "$PWD":/src -w /src ubuntu:24.04 bash -lc \
  'apt-get update && apt-get install -y gcc-12-arm-linux-gnueabihf binutils-arm-linux-gnueabihf python3 && CC=arm-linux-gnueabihf-gcc-12 bash build.sh'
```

Этот Docker-вариант приведён как способ получить одинаковое окружение; в текущем исследовании выполнена нативная сборка в WSL Ubuntu 24.04. Компилятор GCC 9 из Ubuntu 20.04 отдельно не проверялся. Бинарники драйвера закрытые, в комплекте сохранены их лицензии и SHA256; они не пересобираются.

## Запуск через ADB

Приставка должна быть в меню GarlicOS, без запущенной игры. PowerVR v0.5 уже установлен и работает. Разместить содержимое готового архива в отдельном каталоге TF1:

```powershell
adb shell /system/bin/busybox mkdir -p /mnt/mmc/.pvr-lcd-benchmark
adb push .\lcd-bench /mnt/mmc/.pvr-lcd-benchmark/lcd-bench
adb push .\fbstate /mnt/mmc/.pvr-lcd-benchmark/fbstate
adb push .\lib /mnt/mmc/.pvr-lcd-benchmark/
adb push .\run-device.sh /mnt/mmc/.pvr-lcd-benchmark/run-device.sh
adb push .\suite-device.sh /mnt/mmc/.pvr-lcd-benchmark/suite-device.sh
adb shell /system/bin/sh /mnt/mmc/.pvr-lcd-benchmark/run-device.sh window 2 0 10
```

Последняя команда показывает четыре цветные области и движущуюся белую полосу. Параметры: режим, синхронизация, число спрайтов, длительность в секундах.

| Режим | Что выполняется |
|---|---|
| `cpu` | CPU-рисование полупрозрачных спрайтов, преобразование пикселей и запись в framebuffer |
| `offscreen` | EGL pbuffer 640×480, GPU-рисование, `glFinish` каждого кадра, без вывода |
| `readback` | GPU pbuffer, `glReadPixels`, преобразование и запись в framebuffer |
| `window` | EGL Window Surface 640×480, `eglSwapBuffers`, без чтения/CPU-копирования кадра |

Синхронизация: `0` — без ожидания; `1` — только `eglSwapInterval(1)`; `2` — EGL interval 1 и OWL VSync ioctl. Для оконного вывода на исследованном стеке следует использовать **2**. В режимах CPU/readback тестовая утилита не добавляет VSync. Число спрайтов 0 включает контрольный рисунок, 100/1000 — нагрузочную сцену. Максимум 10000 спрайтов и 120 секунд; это ограничение размера/длительности теста, не лимит FPS.

Полная сравнительная серия:

```powershell
adb shell /system/bin/sh /mnt/mmc/.pvr-lcd-benchmark/suite-device.sh
adb pull /mnt/mmc/.pvr-lcd-benchmark/results/suite.log .
adb pull /mnt/mmc/.pvr-lcd-benchmark/results/dmesg-before.txt .
adb pull /mnt/mmc/.pvr-lcd-benchmark/results/dmesg-after.txt .
```

Серия занимает несколько минут. Она сохраняет экран, приостанавливает меню, фиксирует CPU на 1008 МГц, выполняет 43 теста, восстанавливает частоты, режим/смещение framebuffer и меню. Вне замеров экран сохраняется/восстанавливается утилитой `fbstate`; это не часть аппаратного пути кадра. Результаты пишутся только в отдельный каталог теста. При обрыве соединения серия продолжает работу; повторный запуск до её завершения недопустим. После `SUITE_DONE` должен появиться `FBSTATE restore`, а процесс `main` должен выйти из состояния T.

## Подключение к будущим портам

Библиотека `libpvr_lcd.a` имеет C ABI. Пример владения поверхностью:

```c
#include "pvr_lcd.h"
#include <GLES2/gl2.h>

pvr_lcd display;
if (pvr_lcd_open(&display, 1, PVR_LCD_OWL_VSYNC) != 0)
    return 1;
glViewport(0, 0, display.width, display.height);
/* Создать текстуры/шейдеры. Контекст привязан к текущему потоку. */
while (running) {
    update_input_and_game();
    draw_with_gles2();
    if (pvr_lcd_present(&display) != 0)
        break;
}
/* Удалить GL-ресурсы до закрытия контекста. */
pvr_lcd_close(&display);
```

Сборка клиента: те же target/sysroot-флаги из `build.sh`, `-I src`, `libpvr_lcd.a -lEGL -lGLESv2`. Запускать через включённый glibc loader с приватным `--library-path`; пример есть в `run-device.sh`. Не экспортировать LD_LIBRARY_PATH глобально для GarlicOS.

Один процесс/поток владеет одной полноэкранной поверхностью 640×480. Экран нельзя одновременно отдавать игре и меню/RetroArch. Бэкенд сохраняет и восстанавливает параметры и pan-offset framebuffer, но не содержимое пикселей; меню после возврата перерисовывает экран. Wrapper benchmark дополнительно сохраняет пиксели. При SIGKILL cleanup библиотеки не выполняется — внешний wrapper восстанавливает экран. API close предназначен для объекта, прошедшего open.

Это универсальный низкоуровневый компонент и проверенный прототип, **не готовая замена SDL2**. Для SDL-портов нужен общий адаптер SDL video driver; для движков со своим EGL можно использовать библиотеку напрямую. Бинарник uClibc/softfp нельзя просто связать с этим glibc/hard-float runtime: необходима согласованная пересборка. Совместимость Plants vs. Zombies и Secret Maryo Chronicles пока не проверялась.

Полные измерения, ограничения и ссылки на исследованные исходники: `REPORT-RU.md`, `results.csv`, `results.json`, `suite-final.log`.
