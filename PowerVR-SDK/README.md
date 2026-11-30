# PowerVR SDK 0.2.0 для Native116 v0.6

GCC12 arm-linux-gnueabihf, Cortex-A9/NEON, glibc 2.37 hard-float, time32/off64. Готовые порты используют общий CFW/PowerVR/runtime из Native116 v0.6; не включают копии SDL2/gl4es/EGL/GLES.

- [Документация разработчика](docs/DEVELOPER-RU.md)
- [Исходники LCD/device](sources/lcd-backend/) · [патч SDL2](patches/)
- [Сборка / ABI-аудит / launcher](scripts/)
- [CMake toolchain](cmake/rg35xx-powervr.cmake) · [примеры](examples/)
- [Полный переносимый SDK в частях](kits/): архив превышает лимит одного обычного Git-файла. Обычный clone/скачивание репозитория включает обе части. `python3 scripts/unpack-kit.py /path/to/output` проверяет суммы, собирает ZIP и распаковывает SDK. Полный ZIP также прикреплён к релизу Native116 v0.6.

Библиотеки проверены на реальной приставке. Публичная версия gl4es сообщает OpenGL 2.1, но полная совместимость со всем desktop OpenGL не заявляется. Рабочие игровые порты в этой задаче не пересобирались.
