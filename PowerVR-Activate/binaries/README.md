# Готовые бинарники PowerVR: происхождение, версии, компиляторы и ABI

Комплект для **оригинальной RG35XX / GarlicOS 1.4.9 / родного ядра #116** вынесен отдельно от ZIP. Это те же байты, что в испытанном установщике v0.5; пересборки драйверов/библиотек при переносе сюда не было.

- [modules](native116/modules/) — hdmi_compat.ko, drm.ko, pvrsrvkm.ko.
- [runtime](native116/runtime/) — EGL/GLES, Services, USC/GLSL, WSEGL, приватные glibc/loader/libgcc и диагностические программы.
- [COMPILERS.md](COMPILERS.md) — компиляторы **каждого файла**, с уровнем достоверности и группировкой побайтовых копий.
- [ELF-MANIFEST.json](ELF-MANIFEST.json) — размер, SHA256, Build ID, SONAME, DT_NEEDED, ARM ABI, module info, compiler strings, DWARF producer/флаги и сопоставление с первоисточником.
- [ELF-REPORTS.txt](ELF-REPORTS.txt) — исходный вывод readelf для каждой уникальной копии ELF.
- [SHA256SUMS](SHA256SUMS) — контроль целостности этой папки.

## Сводная подноготная

| Компонент | Версия / происхождение | GCC и основание |
|---|---|---|
| hdmi_compat.ko | Наша версия 0.1, initializer Linux 3.10 | **Miyoo GCC 7.3.0 / Buildroot 2018.02.9**: прямая .comment, DWARF и журнал сборки |
| drm.ko | Неизменённый модуль Koriki rootfs, DRM API 1.1.0 | **Linaro GCC 4.9.4, 2017.01**: прямая .comment и DWARF |
| pvrsrvkm.ko | Linux PVR DDK **1.14@3625561**, Koriki rootfs | **Linaro GCC 4.9.4, 2017.01**: прямая .comment и DWARF |
| EGL, GLES1/2, IMGegl, USC/GLSL, pvr2d, WSEGL | Бинарники DDK 1.14@3625561 из Koriki | Прямой строки нет. Машинный .text совпал с эталонами Cubieboard6 с **Linaro GCC 4.9.3, 2015.01**; косвенное свидетельство, не полная идентичность ELF |
| libsrv_um, libsrv_init | Services DDK 1.14@3625561 из Koriki | Прямой строки нет. .text совпал с эталонами с **Linaro GCC 4.7.3, 2013.04** |
| pvrsrvctl, services_test, sgx_init_test | Инициализация и диагностика из Koriki | .text совпал с эталонами с **Linaro GCC 4.9.3, 2015.01**; прямой строки в поставляемых ELF нет |
| libc.so.6 | **glibc 2.37 (Buildroot)**, Koriki | Прямой встроенный баннер **Compiled by GNU CC version 11.4.0** |
| ld-linux-armhf.so.3 | **ld.so 2.37 (Buildroot)** из того же runtime | Отдельная версия GCC не установлена; переносить сведения от libc автоматически нельзя |
| libm, libpthread, librt, libdl, libgcc_s | Приватный runtime Koriki; точные версии символов и хеши в JSON | Компилятор в поставляемых ELF не установлен; не угадывается по именам ABI-символов |
| libdrm.so.2 | Cubieboard6, исходный файл libdrm.so.2.4.0 | Прямая .comment: **Linaro GCC 4.7.3, 2013.04**. Суффикс файла 2.4.0 не доказывает конкретный upstream-релиз libdrm |
| gles-probe | Наш pbuffer-тест 640×480 | **Miyoo GCC 7.3.0**, прямая .comment; исходник в основном пакете |

DDK **1.14@3625561** — версия интерфейса/драйверного комплекта, не GCC. Разные компиляторы у компонентов сами по себе не означают несовместимость: важны ARM ABI, интерфейсы ядра и согласованность UM/KM DDK. Данный комплект проверен на реальном #116.

## Откуда взяты файлы

Исходный выпуск: [Koriki 1.0.2 update 20231220](https://github.com/rg35xx-cfw/Koriki/releases/tag/koriki_rg35xx_v1.0.2_update). DRM и Linux PVR взяты **из ext4 boot/batocera**, не из старых Android-модулей boot-каталога modules:

- /lib/modules/3.10.37/kernel/drivers/gpu/drm/drm.ko;
- /lib/modules/3.10.37/kernel/drivers/gpu/pvr/eurasia_km_linux/pvrsrvkm.ko.

DDK-библиотеки — /usr/lib/*.so.1.14.3625561, libc/loader — /lib, утилиты — /usr/local/bin того же rootfs. libdrm.so.2 взят из Cubieboard6; его Git blob и SHA256 — в [components.json](../metadata/components.json). Подробная история — [provenance](../docs/02-provenance.md).

Имена libEGL.so, libEGL.so.1 и libEGL.so.1.14.3625561 здесь обычные одинаковые файлы, как в испытанном пакете, а не symlink. Все имена сохранены для загрузчика; паспорт объединяет одинаковые хеши, не удаляя копии.

## Как определялись GCC и остальные данные

Прямые признаки: .comment, DW_AT_producer и явный compiler banner. DWARF, где сохранён, даёт также флаги компиляции. .comment может содержать строки разных объектных файлов и не доказывает, что весь бинарник собран одним GCC.

У stripped-библиотек прямых строк нет. Для них отдельно проверено побайтовое совпадение .text с исходными ELF из фиксированного commit Cubieboard6. Полный SHF_ALLOC-образ различается; список отличающихся секций есть в JSON. Это косвенное свидетельство происхождения кода. В таблице компиляторов такой GCC явно указан как версия **эталона**, не как прямой результат чтения поставляемого ELF.

GCC_3.5/GCC_7.0.0 — имена версий ABI, не версия компилятора файла. GLIBC_2.4 — требование к версии символа, а не фактический релиз libc. Время сборки по файловой дате не угадывается: у ELF нет универсального достоверного build timestamp.

```sh
readelf -h -A -d -n FILE
readelf -p .comment FILE
readelf --debug-dump=info FILE
strings FILE
```

Повторный аудит:

```sh
cd ~/RG35XX/RG35XX-Development/PowerVR-Activate
python3 scripts/audit-binaries.py
```

Эталонные ELF скачиваются по фиксированному commit в ~/RG35XX/Work/PowerVR-binary-audit; каждый проверяется по SHA256 и Git blob. Кэш можно изменить через POWERVR_AUDIT_WORK. Скрипт обновляет отчёты; после намеренного изменения содержимого нужно обновить и SHA256SUMS.

## Совместимость и применение

Модули предназначены для проверенного **Linux 3.10.37 #116**; vermagic: 3.10.37 SMP preempt mod_unload ARMv7 p2v8. Порядок: hdmi_compat → drm → pvrsrvkm. На #40 compat не нужен и конфликтует с уже имеющимся экспортом. Совпадение vermagic на иной системе не гарантирует ABI.

Runtime — **ARM ELF32 little-endian, glibc/hard-float**. Нельзя смешивать его в одном процессе с uClibc/softfp-библиотеками обычных портов GarlicOS или глобально заменять им /usr/lib. Совместимые программы запускаются через приватный ld-linux-armhf.so.3 с --library-path собственного runtime.

Само копирование этих файлов на чистую карту не включает GPU в DTB. Для установки предназначен [патч v0.5](../docs/03-native116.md). Папка бинарников — комплект для разработчика, не полный SDK: здесь нет полного набора заголовков, static archives и исходников проприетарных библиотек.

[Лицензии](../licenses/) · [пояснения по лицензиям](../docs/07-licenses.md) · [границы проверки, включая HDMI/fb1 и отсутствие полноценного LCD/игрового benchmark](../docs/06-validation.md).
