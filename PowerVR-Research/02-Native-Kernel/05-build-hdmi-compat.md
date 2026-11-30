# Сборка hdmi_compat.ko в WSL Ubuntu 24.04

## Что делает модуль

Исходник: [hdmi_compat.c](../sources/hdmi_compat/hdmi_compat.c). Реализация взята из `drivers/video/hdmi.c` исследованного дерева Linux 3.10.37: `memset(frame, 0, sizeof(*frame))`, тип AVI, версия 2, длина 13, возврат 0. Экспорт — обычный `EXPORT_SYMBOL(hdmi_avi_infoframe_init)`.

Это не пустая заглушка и не обход проверки DDK. Структура в данной ARM-сборке имеет размер 72 байта. При загрузке frame заполняется 0xA5, вызывается initializer, затем сравниваются все байты с ожидаемым результатом. Ошибка самопроверки возвращает `-EINVAL`.

Модуль не задаёт видеорежим, не управляет питанием GPU и не является драйвером HDMI. Он предоставляет одну функцию, которую требует DRM.

## Зафиксированные исходники

Репозиторий S500: commit `81cc77b59250341b9abe90ed4188cde7b7aa1eeb`. Метаданные и SHA256 — [kernel-source.json](../metadata/kernel-source.json). Фиксированный архив и исходный архив ветки проверены по содержимому файлов: деревья совпали.

Это доступное совместимое дерево BSP, **не опубликованные Anbernic точные исходники #116**. Сам модуль проверен реальным загрузчиком #116. Такой результат не равен доказательству полной ABI-совместимости любых модулей этого дерева.

## Автоматическая сборка

Все действия выполнять в WSL. SDK остаётся по заданному пути:

```sh
cd ~/RG35XX/RG35XX-Development/PowerVR-Activate
bash scripts/build-hdmi-compat.sh
```

Сценарий скачивает фиксированный архив с проверкой SHA256, распаковывает его и собирает только в `~/RG35XX/Work/PowerVR-Activate-build`. Репозиторий и оригинальный SDK не изменяет. Для повторного использования уже скачанного архива можно положить `kernel-source.tar.gz` в этот рабочий каталог.

Переопределения:

```sh
SDK="$HOME/RG35XX/RG35XX-SDK/miyoo-gcc-7.3.0" \
WORK="$HOME/RG35XX/Work/PowerVR-Activate-build" \
bash scripts/build-hdmi-compat.sh
```

Нужны Python 3, make, host C compiler и готовый Miyoo SDK. При нехватке зависимостей устанавливать их в Ubuntu, не в Windows. Основной cross compiler — Miyoo GCC 7.3.0.

## Последовательность Kbuild

1. `ARCH=arm`, `CROSS_COMPILE=.../bin/arm-linux-`.
2. `rg35xx_atm7039_defconfig`.
3. В **рабочей** копии создать `include/linux/compiler-gcc7.h` из `compiler-gcc4.h`: старое дерево не знает GCC 7.
4. `HOSTCFLAGS=-fcommon`: старый DTC иначе получает повторное определение `yylloc` с современным host GCC.
5. `modules_prepare`, затем `make ... M=<рабочий каталог модуля> modules`.

Это изменения инфраструктуры сборки, не патчи аппаратного поведения ядра. Само ядро не собирается и не устанавливается.

Ожидаемый vermagic: `3.10.37 SMP preempt mod_unload ARMv7 p2v8`.

`Module.symvers` в открытом дереве отсутствовал; Kbuild выдаёт предупреждение. `CONFIG_MODVERSIONS` выключен в использованной конфигурации. Отсутствие CRC не заменяли принудительной загрузкой: обычный `insmod` на #116 успешно разрешил зависимости.

## Проверка результата

Сценарий сохраняет логи и ELF-отчёт. Дополнительно:

```sh
SDK="$HOME/RG35XX/RG35XX-SDK/miyoo-gcc-7.3.0"
"$SDK/bin/arm-linux-readelf" -Ws ~/RG35XX/Work/PowerVR-Activate-build/module/hdmi_compat.ko
"$SDK/bin/arm-linux-objdump" -d ~/RG35XX/Work/PowerVR-Activate-build/module/hdmi_compat.ko
```

Побайтовое совпадение всего `.ko` не обещается: debug-информация содержит пути сборки. Проверка сравнивает машинный `.text` с эталоном отдельно и фиксирует хеш получившегося файла.

## Загрузка на приставке

Только на поддерживаемом #116 с подготовленным GPU DTB и согласованным runtime:

```sh
insmod hdmi_compat.ko
insmod drm.ko
insmod pvrsrvkm.ko
```

Для воспроизводимой установки предпочтителен v0.5, а не ручное копирование. На #40 функция уже экспортирована ядром; модуль там не нужен. Не использовать `insmod -f` и не отключать проверки версий/символов.
