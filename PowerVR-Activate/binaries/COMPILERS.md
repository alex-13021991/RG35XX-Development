# Компиляторы: что удалось установить по самим файлам

Проверен каждый готовый ELF; одинаковые побайтовые копии сведены в одну строку. Исходные строки, producer/флаги, Build ID, ABI и зависимости — в [ELF-MANIFEST.json](ELF-MANIFEST.json), полный вывод readelf — в [ELF-REPORTS.txt](ELF-REPORTS.txt).

**Прямое свидетельство:** `.comment` с GCC или встроенный баннер `Compiled by GNU CC version`. `.comment` может содержать данные нескольких объектных файлов; это не гарантия, что каждая строка кода собрана ровно одним компилятором. `DW_AT_producer`, где сохранился, дополнительно содержит настройки компиляции.

**Косвенное свидетельство:** в части PowerVR ELF комментарий удалён, но машинный раздел `.text` побайтово совпал с исходным файлом Cubieboard6, где GCC указан. Полный загружаемый образ SHF_ALLOC не совпал; различающиеся секции перечислены в JSON. Это свидетельство происхождения машинного кода, а не прямое указание компилятора всех частей поставляемого ELF и не доказательство полной идентичности сборок. В таблице GCC таких файлов явно помечен как версия **эталона**.

**Не определён:** если прямых данных и подходящего совпадения нет, версия не угадывается. `GCC_3.5`, `GCC_7.0.0` и подобные имена — версии экспортируемого ABI, не указание, каким GCC собран файл. Аналогично `GLIBC_2.4` не означает glibc 2.4.

| Файлы с одинаковыми байтами | Найденный компилятор | Основание |
|---|---|---|
| `modules/drm.ko` | GCC: (Linaro GCC 4.9-2017.01) 4.9.4 | Прямые строки ELF/баннер |
| `modules/hdmi_compat.ko` | GCC: (Buildroot 2018.02.9) 7.3.0 | Прямые строки ELF/баннер |
| `modules/pvrsrvkm.ko` | GCC: (Linaro GCC 4.9-2017.01) 4.9.4 | Прямые строки ELF/баннер |
| `runtime/gles-probe` | GCC: (Buildroot 2018.02.9) 7.3.0 | Прямые строки ELF/баннер |
| `runtime/ld-linux-armhf.so.3` | Не определён | В ELF нет подтверждающей строки; версии GCC_* не считаются версией компилятора |
| `runtime/libEGL.so`<br>`runtime/libEGL.so.1`<br>`runtime/libEGL.so.1.14.3625561` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libGLES_CM.so`<br>`runtime/libGLES_CM.so.1`<br>`runtime/libGLES_CM.so.1.14.3625561`<br>`runtime/libGLESv1_CM.so`<br>`runtime/libGLESv1_CM.so.1` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libGLESv2.so`<br>`runtime/libGLESv2.so.1`<br>`runtime/libGLESv2.so.1.14.3625561`<br>`runtime/libGLESv2.so.2` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libIMGegl.so`<br>`runtime/libIMGegl.so.1`<br>`runtime/libIMGegl.so.1.14.3625561` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libc.so.6` | Compiled by GNU CC version 11.4.0. | Прямые строки ELF/баннер |
| `runtime/libdl.so.2` | Не определён | В ELF нет подтверждающей строки; версии GCC_* не считаются версией компилятора |
| `runtime/libdrm.so.2` | GCC: (crosstool-NG linaro-1.13.1-4.7-2013.04-20130415 - Linaro GCC 2013.04) 4.7.3 20130328 (prerelease) | Прямые строки ELF/баннер |
| `runtime/libgcc_s.so.1` | Не определён | В ELF нет подтверждающей строки; версии GCC_* не считаются версией компилятора |
| `runtime/libglslcompiler.so`<br>`runtime/libglslcompiler.so.1`<br>`runtime/libglslcompiler.so.1.14.3625561` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libm.so.6` | Не определён | В ELF нет подтверждающей строки; версии GCC_* не считаются версией компилятора |
| `runtime/libpthread.so.0` | Не определён | В ELF нет подтверждающей строки; версии GCC_* не считаются версией компилятора |
| `runtime/libpvr2d.so`<br>`runtime/libpvr2d.so.1`<br>`runtime/libpvr2d.so.1.14.3625561` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libpvrPVR2D_BLITWSEGL.so`<br>`runtime/libpvrPVR2D_BLITWSEGL.so.1`<br>`runtime/libpvrPVR2D_BLITWSEGL.so.1.14.3625561` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libpvrPVR2D_DRIWSEGL.so`<br>`runtime/libpvrPVR2D_DRIWSEGL.so.1`<br>`runtime/libpvrPVR2D_DRIWSEGL.so.1.14.3625561` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libpvrPVR2D_FLIPWSEGL.so`<br>`runtime/libpvrPVR2D_FLIPWSEGL.so.1`<br>`runtime/libpvrPVR2D_FLIPWSEGL.so.1.14.3625561` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libpvrPVR2D_FRONTWSEGL.so`<br>`runtime/libpvrPVR2D_FRONTWSEGL.so.1`<br>`runtime/libpvrPVR2D_FRONTWSEGL.so.1.14.3625561` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libpvrPVR2D_LINUXFBWSEGL.so`<br>`runtime/libpvrPVR2D_LINUXFBWSEGL.so.1`<br>`runtime/libpvrPVR2D_LINUXFBWSEGL.so.1.14.3625561` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/librt.so.1` | Не определён | В ELF нет подтверждающей строки; версии GCC_* не считаются версией компилятора |
| `runtime/libsrv_init.so`<br>`runtime/libsrv_init.so.1`<br>`runtime/libsrv_init.so.1.14.3625561` | В эталоне: GCC: (crosstool-NG linaro-1.13.1-4.7-2013.04-20130415 - Linaro GCC 2013.04) 4.7.3 20130328 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libsrv_um.so`<br>`runtime/libsrv_um.so.1`<br>`runtime/libsrv_um.so.1.14.3625561` | В эталоне: GCC: (crosstool-NG linaro-1.13.1-4.7-2013.04-20130415 - Linaro GCC 2013.04) 4.7.3 20130328 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/libusc.so`<br>`runtime/libusc.so.1`<br>`runtime/libusc.so.1.14.3625561` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/pvrsrvctl` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/services_test` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |
| `runtime/sgx_init_test` | В эталоне: GCC: (Linaro GCC 4.9-2015.01-3) 4.9.3 20150113 (prerelease) | Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет |

Исходные эталоны для косвенного сопоставления: [Cubieboard6 GPU drivers](https://github.com/rg35xx-cfw/cubieboard6_ubuntu_gpu_drivers/tree/989041df5c242b4d114ab796d1a8f9504822a7af), commit `989041df5c242b4d114ab796d1a8f9504822a7af`. Для каждого совпадения JSON содержит путь, Git blob SHA1 и SHA256 эталона. В отличие от runtime, эталонные ELF повторно в эту папку не добавлялись.
