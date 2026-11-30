# PowerVR SDK 0.1.0: отчёт о сборке и проверке

Работа выполнена 29–30 ноября 2026 года для оригинальной Anbernic RG35XX (2022), GarlicOS 1.4.9, Linux 3.10.37 #116 и PowerVR-Activate Native116 v0.5. Игровые порты не пересобирались. Результаты предыдущего LCD-исследования использованы без повторного сравнения четырёх WSEGL.

## Результат

Подготовлены самостоятельная библиотека LCD, отдельная SDL2 с драйвером `rg35xx`, gl4es, ALSA, переносимый комплект кросс-компиляции и отдельный общий Runtime. Штатный путь изображения — GLES2 → EGL Window Surface → FLIPWSEGL → LCD. Ни бэкенд, ни обычный SDL/gl4es swap не используют glReadPixels или CPU-копирование готового GPU-кадра в framebuffer.

`glReadPixels` присутствует только в явно выделенных однократных проверках пикселя FBO/render target. Эти проверки не используются для вывода. Программный SDL renderer проверяется как отдельный явно запрошенный fallback; в аппаратных тестах он не допускается.

## Компоненты и решения

**LCD Backend.** Новый непривязанный к играм публичный C API `rg_lcd.h`: отдельное владение EGL display/window и контекстами, настройки 2/3 видеобуферов, RGB565, OWL VSync, сведения о фактическом режиме, восстановление исходного FB mode/pan. API не устанавливает собственные обработчики сигналов: приложение выставляет флаг, затем освобождает ресурсы в обычном потоке. Launcher дополнительно сохраняет только параметры FB, без копирования пикселей, для восстановления после аварийного завершения дочернего процесса.

**SDL2 2.26.5.** Выбрана для первой проверенной версии: есть RenderGeometry (в SDL2 с 2.0.18), GLES2 Renderer, render targets и совместимость SDL2 API; версия близка к исследованным патчам Batocera 2.24.x. Это осознанно зафиксированная версия для воспроизводимости, не заявление об актуальности/безопасности всех позднейших релизов SDL2. Драйвер отдельный, штатная SDL2 GarlicOS не заменяется. Учтены решения `001-add-video-malifb-driver`, `002-pvr-sgx-blob-compatibility`, `003-rework-framebuffer-descriptor-lifetime`: NULL native window, OWL ioctl, сохранение режима и lifetime FB descriptor. Прямое копирование всего mali-fbdev драйвера не потребовалось.

**VSync.** EGL swap interval всегда 0, ожидание задаётся единственным OWL WAITFORVSYNC перед swap. SDL_GL_SetSwapInterval(1/0) включает/отключает OWL-события. glFinish на каждом кадре отсутствует. SDL/gl4es не добавляют отдельный лимит FPS в аппаратных тестах без VSync.

**gl4es 1.1.7, commit 8b1a3da5d2331d0f88b70be25963182d46eed857.** Собрана без изменений upstream-кода: NOX11, NOEGL, DEFAULT_ES=2, NO_INIT_CONSTRUCTOR, режим GL4ES_COMPILE_FOR_USE_IN_SHARED_LIB. ES2-контекст создаёт SDL/LCD Backend; gl4es инициализируется после make-current и корректно закрывается до уничтожения контекста. Desktop-профиль выбирает libGL, ES-профиль — штатную libGLESv2. Для gl4es поддерживается один живой контекст, последовательное пересоздание проверено.

**Среда ABI.** GCC 12 arm-linux-gnueabihf, Cortex-A9/NEON/hard-float, O2. Сохранён O2, на котором пройдены испытания; сравнительное преимущество O3 не измерялось и не заявляется. Фиксированный runtime glibc 2.37 Native116 не менялся; GNU-заголовки glibc 2.37 собраны отдельно. Все новые компоненты явно используют time32/off64. Базовые libstdc++/libgcc GCC 12 взяты из зафиксированных Debian bookworm armhf пакетов, а не пересобирались. Их совместимость подтверждена аудитом и C++17-тестом на устройстве.

## Обнаруженные и исправленные проблемы

1. При первом линковании SDL2 подтянулась host-cross libm с требованием GLIBC_2.38. Автоматический аудит остановил сборку. В sysroot добавлены корректные linker aliases к целевой libm/glibc, host include-пути закрыты. Повторный аудит успешен.
2. Ubuntu 24.04 GCC 12 по умолчанию задаёт `_TIME_BITS=64`. ALSA использовала `__ioctl_time64` и SYNC_PTR request `0xc0884123`, которого нет в #116. Это установлено собственным диагностическим ioctl trace, применённым только к тесту. После пересборки с `_TIME_BITS=32`, `_FILE_OFFSET_BITS=64` звук работает. Диагностический LD_PRELOAD не входит в обычный Runtime/launch.
3. Передача ALSA_CONFIG_PATH с пробелами не решается shell-кавычками. В Android shell также оказался непригоден наследуемый fd9: он не был доступен библиотеке после exec. В итоговом launcher конфигурация копируется в уникальный временный каталог без пробелов и удаляется после выхода. Проверен запуск `/mnt/mmc/PowerVR SDK Test`.
4. Изменение одного `/sys/class/volume/value` не изменяло слышимую громкость. Перечислены ALSA-контролы: `DAC PA Volume` — реальный регулятор, `Dummy ... volume` — отдельные read-only сведения. SDK записывает DAC PA Volume и синхронизирует sysfs. Пользователь подтвердил изменение громкости и выход по MENU.
5. DDK EGL не возвращает часть базовых GLES entry points через eglGetProcAddress. Добавлен fallback dlsym из штатной libGLESv2 при регистрации resolver для gl4es.
6. Первая версия gl4es-теста возвращала GL error 0, но экран оставался чёрным; изображение появлялось при выходе. Эти логи не считаются визуально успешным тестом. Причина — отложенные команды gl4es. SDL-адаптер теперь вызывает её glFlush перед native swap; glFinish не добавлен. После исправления пользователь подтвердил вращающийся прозрачный текстурированный куб.
7. В тесте software renderer переменная окружения выбора драйвера имела приоритет над SDL_SetHint. Тест теперь выбирает software по явному индексу и проверяет имя/флаги. Аппаратные тесты по-прежнему требуют opengles2 + ACCELERATED.

## Испытания на реальной приставке

| Проверка | Подтверждение |
|---|---|
| EGL Window Surface / FLIPWSEGL / RGB565 | Работает, native renderer PowerVR SGX544MP |
| 2 буфера | virtual_height=960, около 60,47 обновления/с с OWL VSync |
| 3 буфера | virtual_height=1440, около 60,67 обновления/с с OWL VSync |
| Raw GLES без VSync | 1434 итерации/с в простой clear-сцене; GL error 0 |
| SDL_CreateWindow и SDL_GL API | ES2 context/make-current/get-proc/swap и переключение interval проверены |
| SDL GLES2 Renderer | opengles2, flags 0xe; около 60,3–60,4 обновления/с с VSync в тестовой сцене |
| Текстуры | RGB565, RGB24, RGBA8888 CreateTexture/UpdateTexture успешны |
| RenderCopy/Ex, Geometry | Масштабирование, вращение, alpha blending, logical 320×240 → 640×480 |
| Render target | SDL_SetRenderTarget успешен, контрольный пиксель 0xff0000ff |
| Явный SDL software fallback | renderer software, flags 0xd, тест прошёл; его FPS не выдаются за ускорение |
| ALSA | Реальное устройство 44100 Гц stereo; слышимый тон подтверждён пользователем |
| Управление | RG35XX Gamepad, 12 кнопок / 6 осей, события кнопок/осей записаны |
| Громкость / MENU | Подтверждены пользователем после исправления mixer control |
| Вибрация | SDL_JoystickHasRumble=1, три вызова SDL_JoystickRumble успешны; физическая вибрация подтверждена пользователем, после теста отправлен stop |
| Каталог с пробелами | Полный SDL-тест, включая открытие звука, прошёл |
| SIGTERM | Цикл завершился с signal=1, FB и меню восстановлены |
| Восстановление FB | RGB32 восстанавливается после нормального закрытия и намеренного EGL config failure |
| C++17 | vector/string, исключения, filesystem прошли на приставке; time_t=4, off_t=8 |
| gl4es 2D | immediate mode, vertex arrays, VBO, текстуры, alpha, матрицы; GL error 0 |
| gl4es 3D | Текстурированный вращающийся куб, depth=24, lighting; визуально подтверждён после flush-исправления |
| gl4es FBO + depth | Complete, контрольный пиксель 0,0,255,255 |
| Повторное создание GL-контекста | CONTEXT_RECREATE_PASS после явного shutdown/reinit gl4es |

Raw GLES и gl4es-сцены различаются по нагрузке. Эти цифры не предназначены для сравнения скорости двух библиотек или прогноза FPS конкретной игры. Частота с VSync — число ожиданий/итераций; независимый счётчик уникальных кадров физического LCD по-прежнему не получен.

## Пределы OpenGL-совместимости

Фактически сообщается `GL_VERSION=2.1 gl4es wrapper 1.1.7`, `GL_RENDERER=GL4ES using PowerVR SGX 544MP`; независимый вызов штатной GLES glGetString подтверждает PowerVR SGX544MP. Mesa/OSMesa/software GL не используются.

Отдельно проверены перечисленные fixed-function/2D/3D функции, FBO, текстуры и буферы. Это **не сертификация полной OpenGL 2.1** и не проверка всех рекламируемых расширений. Точные строки extensions сохранены в gl4es-логах. Geometry shaders, современные core profiles, многоконтекстные desktop-приложения, все варианты GLSL, сжатые форматы и все ARB/EXT расширения не аттестованы.

## Воспроизводимость и структура

SDK содержит переносимые compiler wrappers, pkg-config, CMake toolchain, Makefile/CMake-примеры и `scripts/build.py`. Полная пересборка ALSA, LCD/device, SDL2 и gl4es выполнена из вложенных архивов в отдельном `release/PowerVR-SDK/build`; загрузки исходников из других репозиториев для этого не было. Итоговый ABI-аудит успешен. Компилятор и host build tools устанавливаются отдельно.

Аудитор проверяет ARM EABI/hard-float, little-endian ELF32, closure зависимостей, отсутствие неизвестных RPATH/путей DT_NEEDED и наличие каждой требуемой версии символов у фактически выбранного провайдера. Legacy vendor-файлы распознаются по SHA256; их неизменённые RPATH и старые header flags отражаются как оговорённые предупреждения, не игнорирование произвольных ошибок.

Runtime содержит только новые общие SDL/gl4es/ALSA/native библиотеки, GCC12 C++/unwind runtime и маленький guard параметров FB. GPU/glibc/loader берутся из Native116. Установка версионированная и не перезаписывает отличающийся существующий комплект.

Именно пересобранные из вложенных исходников библиотеки установлены и проверены как общий Runtime на приставке. Пример запущен из `/mnt/mmc/PowerVR SDK Common Demo` без папки собственных графических библиотек. Получено 60,353 обновления/с, SDL_TEST_PASS, PowerVR renderer, все три формата текстур/render target и ALSA работают. Повторная установка успешно проверила контрольные суммы и сообщила, что совпадающий runtime уже установлен. Логи: `shared-runtime-test.log`, `runtime-install.log`, `runtime-idempotent.log`, `rumble-physical.log`.

SDL2_image/mixer/ttf и их PNG/JPEG/zlib/FreeType/Ogg/Vorbis/OpenAL зависимости рассмотрены, но не включены без потребителя. Для конкретного порта они должны стать отдельным профилем с теми же ABI-проверками. Их поддержка не заявляется.

## Ссылки и происхождение

- [SDL2 2.26.5, официальный архив](https://www.libsdl.org/release/SDL2-2.26.5.tar.gz).
- [SDL_RenderGeometry, официальный SDL2 API](https://wiki.libsdl.org/SDL2/SDL_RenderGeometry).
- [ALSA lib 1.2.8, официальный архив](https://www.alsa-project.org/files/pub/lib/alsa-lib-1.2.8.tar.bz2).
- [GNU glibc 2.37](https://ftp.gnu.org/gnu/glibc/glibc-2.37.tar.xz).
- [gl4es, зафиксированный commit](https://github.com/ptitSeb/gl4es/tree/8b1a3da5d2331d0f88b70be25963182d46eed857).
- [Патчи SDL2 Batocera RG35XX](https://github.com/rg35xx-cfw/batocera.linux/tree/8ed45f2a329963e19a772bb2fef359313c36361e/board/batocera/actions/rg35xx/patches/sdl2).
- [MiaUI fifostress](https://github.com/miaui-cfw/MiaUI-GPU-RG35XX/tree/777af5dfa0fcc9f05da4e81719cafb7866a0c9d8/src/fifostress).
- [Происхождение Native116 runtime](https://github.com/alex-13021991/RG35XX-Development/tree/main/PowerVR-Activate/docs/02-provenance.md).

Исходные рабочие сборки игр сохранены; к пересборке Jazz2, PvZ или SMC не приступали. Публикация SDK на GitHub в рамках этой работы не выполнялась.
