from pathlib import Path
import zipfile, shutil
root=Path('/mnt/d/Temp/RG35XX/Out/Jazz2-PowerVR')
stage=Path('/home/alex/RG35XX/Work/jazz2-powervr/package')
licenses=stage/'Licenses'
licenses.mkdir(exist_ok=True)
shutil.copy2('/home/alex/RG35XX/Work/jazz2-powervr/engine/LICENSE',licenses/'Jazz2-LICENSE')
shutil.copytree('/home/alex/RG35XX/Anbernic-RG35XX/Jazz2_RG35XX/LICENSES',licenses/'Jazz2-dependencies',dirs_exist_ok=True)
shutil.copytree('/home/alex/RG35XX/RG35XX-Development/PowerVR-Activate/licenses',licenses/'PowerVR-runtime',dirs_exist_ok=True)
readme='''Jazz² Resurrection 3.7.0 — PowerVR, оригинальная RG35XX (2022)

Требуется GarlicOS 1.4.9, native116 и установленный PowerVR-Activate v0.5.
Этот архив не устанавливает драйвер и не меняет ядро.

Установка: распакуйте папку Roms в корень карты с портами. В меню PORTS
появится Jazz Jackrabbit 2 PowerVR. Положите ранее сконвертированную папку
Content из GOG Jazz Jackrabbit 2 в Roms/PORTS/Jazz Jackrabbit 2 PowerVR/.
Если рядом уже установлен обычный порт Jazz Jackrabbit 2, его Content
будет использован автоматически. Игровых данных в архиве нет.

Сохранения и журналы отдельные: Saves и Logs внутри папки PowerVR.
Проверка на реальной приставке 29.11.2026: Dungeon Dilemma, около 29.9 FPS
при ограничении 30 FPS, максимальный RSS 48068 КиБ, штатный выход (код 0).
Это короткая проверка одного уровня; длительное прохождение не проверялось.

Рендеринг GLES2 в pbuffer 320x240, чтение glReadPixels и масштабирование
в framebuffer 640x480. Дополнительные фильтры масштабирования отключены:
компиляция ResizeCleanEdge на SGX544 занимала около 54 секунд.
Полноэкранный pbuffer 640x480 в предыдущей проверке давал около 12 FPS.
Для диагностики можно задать JAZZ2_PVR_SURFACE=640x480 перед launch.sh.

Сборка: GCC 12 arm-linux-gnueabihf, glibc/hard-float, cortex-a9/neon.
Прежний Miyoo GCC 7.3/uClibc для этой конфигурации не подходит.
SDL 2.0.8, OpenAL Soft 1.18.1, libopenmpt 0.5.34 пересобраны;
EGL/GLES2 и glibc взяты из PowerVR-Activate/binaries/native116/runtime.
Происхождение и SHA256 библиотек: runtime-manifest.json в отдельном архиве
материалов сборки. Рабочие скрипты привязаны к текущим локальным путям;
они не являются универсальным установщиком окружения.

Исходные проекты:
https://github.com/alex-13021991/Anbernic-RG35XX
https://github.com/alex-13021991/RG35XX-Development/tree/main/PowerVR-Activate
Публикация на GitHub для этой сборки не выполнялась.
'''
(stage/'README-RU.txt').write_text(readme,encoding='utf-8')
with zipfile.ZipFile(root/'Jazz2-PowerVR-RG35XX.zip','w',zipfile.ZIP_DEFLATED,6) as z:
    for p in stage.rglob('*'):
        if p.is_file(): z.write(p,p.relative_to(stage))
work=Path('/home/alex/RG35XX/Work/jazz2-powervr')
with zipfile.ZipFile(root/'Jazz2-PowerVR-build-materials.zip','w',zipfile.ZIP_DEFLATED,6) as z:
    for p in (root/'workflow').glob('*'):
        if p.is_file(): z.write(p,'workflow/'+p.name)
    for name in ['runtime-manifest.json','hardware-native320.log','hardware-profile.log','PowerVR-gameplay-320.png']:
        z.write(root/name,name)
    for p in (work/'engine').rglob('*'):
        if p.is_file(): z.write(p,Path('engine')/p.relative_to(work/'engine'))
    z.writestr('README-RU.txt',readme)
print('Created game archive and separate engine/build materials archive')
