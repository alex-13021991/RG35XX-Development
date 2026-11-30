# Соответствие Native116 v0.6

Этот SDK 0.2.0 использует те же проверенные библиотеки, объединённые в единый Runtime Native116 v0.6: CFW/PowerVR/runtime. Отдельный Ports Runtime 0.1.0 больше не устанавливается. Установка — через PowerVR-Activate v0.6. Шаблон scripts/launch.sh вызывает CFW/PowerVR/run-app.sh и проверяет наличие нового установщика. ABI: rg35xx-pvr-hf-time32-v1. Подробная инструкция ниже относится к общему Runtime Native116 v0.6.

# PowerVR SDK 0.2.0 для оригинальной RG35XX

Универсальный SDK для нативных портов: RG35XX (2022), ATM7039S/Cortex-A9/NEON, PowerVR SGX544MP, LCD 640×480, GarlicOS 1.4.9, оригинальное ядро Linux 3.10.37 #116, PowerVR-Activate Native116 v0.5. Это отдельная glibc/hard-float среда. Системные библиотеки GarlicOS, SDL2, меню, RetroArch и готовые игры не заменяются.

Готовый SDK 0.2.0 предназначен для централизованного Runtime из PowerVR-Activate Native116 v0.6.

## Что входит

| Компонент | Версия / назначение |
|---|---|
| librg-lcd | Общий C API EGL/ES2/FLIPWSEGL, RGB565, 2/3 буфера, OWL VSync, восстановление FB |
| librg-device | Аппаратная громкость и мотор оригинальной RG35XX |
| SDL2 | 2.26.5 с отдельным драйвером `rg35xx`, GLES2 Renderer, joystick/ALSA и native rumble |
| gl4es | 1.1.7, commit `8b1a3da5d2331d0f88b70be25963182d46eed857`, GLES2, без X11/GBM |
| ALSA lib | 1.2.8, сборка из исходников для старого kernel ioctl ABI |
| glibc | Фиксированный runtime 2.37 из Native116; заголовки собраны из GNU glibc 2.37 |
| C++ runtime | libstdc++/libgcc GCC 12 из Debian bookworm armhf, проверенные на целевой glibc |

Для всех новых библиотек: GCC 12 `arm-linux-gnueabihf`, `-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -O2`. Miyoo GCC 7.3.0 оставлен для обычных uClibc/softfp-приложений и не используется в SDK. Компилятор в архив не включён.

**Обязательно используйте SDK toolchain или обёртки.** Ubuntu 24.04 по умолчанию добавляет GCC `_TIME_BITS=64`; для ядра #116 SDK явно задаёт `_TIME_BITS=32` и `_FILE_OFFSET_BITS=64`. Иначе ALSA может отправлять неподдерживаемый time64 SYNC_PTR ioctl. Нельзя смешивать time32/time64 структуры через публичные интерфейсы библиотек.

## Установка окружения WSL

Проверенная система сборки — WSL Ubuntu 24.04:

```sh
sudo apt update
sudo apt install gcc-12-arm-linux-gnueabihf g++-12-arm-linux-gnueabihf \
    binutils-arm-linux-gnueabihf cmake ninja-build make pkg-config \
    python3 patch unzip bison gawk
mkdir -p ~/RG35XX-SDK
cd ~/RG35XX-SDK
unzip /mnt/d/Temp/RG35XX/Out/PowerVR-SDK/PowerVR-SDK-0.2.0.zip
cd PowerVR-SDK
```

Для WSL Ubuntu 20.04 используйте отдельный Ubuntu 24.04 дистрибутив WSL или контейнер с GCC 12. Пример для уже настроенного Docker:

```sh
docker run --rm -v "$PWD":/sdk -w /sdk ubuntu:24.04 bash -lc \
 'apt-get update && apt-get install -y gcc-12-arm-linux-gnueabihf g++-12-arm-linux-gnueabihf binutils-arm-linux-gnueabihf cmake ninja-build make pkg-config python3 patch && python3 scripts/build.py'
```

Нативная сборка GCC 12 в WSL Ubuntu 24.04 проверена; Docker и GCC 9 в Ubuntu 20.04 отдельно не тестировались. Для сборки рекомендуется путь в Linux home без пробелов; запуск целевых приложений из каталога с пробелами проверен отдельно.

## Сборка нового порта

### CMake

```sh
cmake -S /path/to/game -B /path/to/game-build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/rg35xx-powervr.cmake" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build /path/to/game-build -j4
```

`find_package(SDL2 CONFIG REQUIRED)` и `SDL2::SDL2` используют SDK SDL2. `FindOpenGL` направлен на gl4es. Для прямого EGL/GLES2 используйте `-lEGL`/`-lGLESv2` с путём `sysroot/usr/lib/arm-linux-gnueabihf`. У старых GPU-библиотек отсутствует SONAME: передача их абсолютного имени линковщику может записать этот путь в DT_NEEDED. При использовании CMake IMPORTED-таргетов EGL/GLES укажите `IMPORTED_NO_SONAME TRUE`. Аудит отвергает абсолютные DT_NEEDED.

### Makefile / прямой компилятор

```sh
source scripts/setup-env.sh
"$CC" source.c -I"$RG35XX_SDK/include/SDL2" -lSDL2 -o game
"$CXX" -std=c++17 source.cpp -I"$RG35XX_SDK/include/SDL2" -lSDL2 -lGL -o game
"$PKG_CONFIG" --cflags --libs sdl2 gl
```

Самостоятельный вызов системного `arm-linux-gnueabihf-gcc` без SDK-флагов может использовать другую glibc/libm или time64. Обёртки закрывают стандартные host include-пути и задают целевой sysroot.

Примеры:

```sh
cmake -S examples -B build-examples -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/rg35xx-powervr.cmake"
cmake --build build-examples -j4
make -C examples -j4
```

В `examples` есть исходники SDL2, прямого GLES, gl4es 2D/3D, C++17, проверки восстановления framebuffer и утилиты сохранения его параметров. ARM-бинарники нельзя запускать как программы x86 WSL; они предназначены для приставки.

## Полная пересборка SDK

```sh
python3 scripts/build.py
```

Скрипт использует включённые архивы ALSA/SDL2/gl4es и патч SDL2, собирает общие библиотеки и выполняет ELF-аудит. Исходники извлекаются в `build/sources`, журналы — в `docs/build-logs`. Сеть для исходников не нужна. Рабочие каталоги Jazz2/первоначального исследования не используются.

Бинарные GPU-библиотеки и согласованная glibc из Native116 не пересобираются и не заменяются. Заголовки glibc 2.37 уже находятся в sysroot; полный GNU-архив включён. C/C++ runtime — часть базового compiler/sysroot-комплекта, взята из зафиксированных Debian-пакетов; сборка самого GCC этим скриптом не выполняется. Происхождение и SHA256 записаны в `docs/sources.json`, `docs/debian-packages.json`, `docs/provenance-base.json`.

## Аудит нового бинарника

```sh
python3 scripts/audit-elf.py /path/to/game \
  --lib /path/to/game-libs --lib "$PWD/lib" --lib "$PWD/runtime/base" \
  --vendor-manifest "$PWD/docs/provenance-base.json" \
  --output game-abi.json
```

Проверяются ELF32 ARM little-endian, EABI5, VFP register calling convention, зависимости и фактическое наличие требуемых GLIBC/GLIBCXX/CXXABI/GCC/ALSA версий в выбранных провайдерах. Неизвестные RPATH/RUNPATH и DT_NEEDED с путями запрещены. Старые vendor-библиотеки допускаются по точному SHA256: у некоторых нет флага hard-float в ELF header, но есть VFP args attribute; их исходные RPATH отдельно записываются как предупреждения. Файлы драйвера не патчатся.

Аудит не заменяет запуск на ядре #116 и не доказывает семантическую совместимость каждой функции. `rg_sdk_abi.h` позволяет дополнительно проверить time_t/off_t при компиляции.

## Установка Runtime Native116 v0.6

Установите [PowerVR-Activate Native116 v0.6](../../PowerVR-Activate/variants/native116-v0.6/). Миграции с v0.5 или отдельного экспериментального Ports Runtime нет: сначала выполнить Restore старого патча. После установки все графические библиотеки находятся в CFW/PowerVR/runtime, общий launcher — CFW/PowerVR/run-app.sh. Шаблон scripts/launch.sh из текущего SDK вызывает этот launcher. Старый отдельный Ports Runtime 0.1.0 больше не нужен.

## Использование графики и устройств

- SDL Renderer: `SDL_CreateRenderer(..., SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC)`; проверяйте `SDL_GetRendererInfo`: ожидаются `opengles2` и ACCELERATED. RGB565/RGB24/RGBA8888, alpha, RenderCopy/Ex, Geometry, logical size и render targets проверены.
- Native GLES: до создания окна задайте SDL_GL_CONTEXT_PROFILE_ES, major 2/minor 0; далее стандартные SDL_GL API.
- Desktop OpenGL: профиль compatibility 2.1 и gl4es `libGL`. Адаптер выбирает библиотеку по профилю; `SDL_VIDEO_GL_DRIVER` может явно переопределить путь. gl4es инициализируется после привязки ES2-контекста. Перед swap выполняется её `glFlush`, **не glFinish**.
- `SDL_GL_SetSwapInterval(1)` включает OWL VSync, `0` выключает. EGL interval выставлен в 0: дополнительного EGL-ожидания не добавляется. В логах около 60,5 обновления/с — не независимый счётчик уникальных кадров LCD.
- Один fullscreen window 640×480. Для gl4es поддерживается один живой контекст с последовательным пересозданием; многоконтекстные/многооконные desktop-приложения требуют отдельной адаптации.
- D-pad/кнопки приходят как SDL joystick events. MENU также даёт Escape; `SDL_RG35XX_MENU_QUIT=1` включает SDL_QUIT. Приложение должно обработать событие и вызвать SDL_Quit.
- `SDL_RG35XX_VOLUME_KEYS=1` включает аппаратные +/−. Управляется реальный ALSA `DAC PA Volume` и синхронизируется sysfs-значение GarlicOS.
- `SDL_JoystickRumble` для `RG35XX Gamepad` использует native motor sysfs; SDL управляет длительностью, при закрытии отправляется 0. Это не универсальный набор force-feedback эффектов SDL_Haptic.
- Явный software fallback SDL проверен. Это CPU-рисование с SDL window surface/texture presentation; его нельзя выдавать за аппаратный Renderer в замерах.

Обработчики сигналов приложения должны только выставлять флаг завершения. EGL/SDL cleanup вызывайте из обычного потока. SIGKILL нельзя обработать внутри процесса; шаблон launcher восстанавливает параметры после завершения дочернего приложения, но не защищает от одновременного SIGKILL самого launcher.

## Дополнительные библиотеки

SDL2_image/SDL2_ttf, PNG/JPEG/zlib/FreeType и SDL2_mixer/OpenAL/Ogg/Vorbis рассмотрены как дополнительные профили. В минимальный runtime они не включены: проверенные примеры их не требуют. Встроенный SDL2 ALSA закрывает базовый звук. Для конкретного порта дополнительные библиотеки следует собрать тем же toolchain и включать только нужные кодеки; неподтверждённые бинарники иных портов использовать нельзя. Поддержка этих дополнений пока не заявляется.

Подробные результаты и ограничения OpenGL: `docs/REPORT-RU.md`. Перечень рекламируемых gl4es расширений в логах не означает, что все они прошли отдельные испытания.
