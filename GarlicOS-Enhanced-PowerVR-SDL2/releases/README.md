# PowerVR Test Packages

Precompiled hardware tests for the original
Anbernic RG35XX (2022).

## Requirements

- Original Anbernic RG35XX (2022).
- GarlicOS Enhanced 1.4.9-0.4.
- Enabled PowerVR support.
- PowerVR DDK 1.14@3625561.
- Installed /usr/sbin/powervr-run launcher.

These packages are not intended for stock GarlicOS,
RG35XX Plus, RG35XX 2024 or other H700 devices.

## Installation

1. Download the desired ZIP archive.
2. Extract it to the root of the first SD card's
   ROMS/DATA partition.
3. Merge the CFW and Roms directories.
4. Insert the SD card into the console.
5. Open APPS and launch the desired test.

Existing test files with the same names may be replaced.

## Available tests

### PowerVR Direct Test

- PowerVR EGL Test
- PowerVR VSync Test
- PowerVR Motion Test

Direct EGL and OpenGL ES 2.0 rendering,
FLIPWSEGL and OWL hardware VSync.

### SDL2 PowerVR Test

- SDL2 PowerVR Motion Test

Experimental SDL2 2.28.4 with a native PowerVR
video backend.

Hardware test result:

908 frames / 15.011 seconds = 60.49 FPS.

The system SDL2 library and RetroArch are not modified.

## Logs

Test logs are saved in the respective CFW test directories.

---

# Тестовые приложения PowerVR

Готовые тесты для оригинальной Anbernic RG35XX (2022)
с прошивкой GarlicOS Enhanced 1.4.9-0.4.

## Установка

1. Скачайте необходимый ZIP-архив.
2. Распакуйте его в корень раздела ROMS/DATA
   первой карты памяти.
3. Объедините каталоги CFW и Roms.
4. Установите карту памяти в приставку.
5. Запустите необходимый тест из раздела APPS.

Одноимённые файлы ранее установленных тестов
могут быть заменены.

## Назначение тестов

PowerVR EGL Test — проверка прямого EGL-вывода.

PowerVR VSync Test — проверка аппаратной синхронизации.

PowerVR Motion Test — проверка движения и вывода
изображения непосредственно через PowerVR.

SDL2 PowerVR Motion Test — проверка новой библиотеки
SDL2 с собственным видеодрайвером PowerVR.

Результат аппаратного испытания SDL2: 60,49 FPS.

Штатная SDL2 и RetroArch не изменяются.

Журналы сохраняются в соответствующих каталогах CFW.

## SDL2 PowerVR Test r2

Includes Motion Test and Sprite Test.

Sprite Test: 64, 256, 512 and 1024
alpha-blended sprites using hardware OpenGL ES 2.0.

1024 sprites: 60.46 FPS / 61915 sprites per second.

The SDL2 library is unchanged.

Добавлен тест аппаратной отрисовки спрайтов.
При 1024 спрайтах достигнуто 60,46 FPS.
Версия библиотеки SDL2 не изменена.

## SDL2 PowerVR Test r3

Includes Motion, Sprite and FBO Tests.

FBO Test verifies hardware render targets and
multipass rendering using two 640x480 textures.

Results with 256 sprites:

- 1 intermediate pass: 60.15 FPS
- 2 intermediate passes: 60.47 FPS
- 4 intermediate passes: 60.46 FPS
- 8 intermediate passes: 44.50 FPS

The SDL2 library is unchanged.

Добавлен тест многопроходного аппаратного
рендеринга с использованием FBO.

## Release 0.1.0

- Runtime: private SDL2 library for native ports.
- SDK: library, headers and relocatable pkg-config file.
- Test: complete installable hardware test package.

Previous development archives remain available.

Target firmware: GarlicOS Enhanced 1.4.9-0.4.
