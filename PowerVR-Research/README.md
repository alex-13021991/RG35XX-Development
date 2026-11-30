# Исследования PowerVR на оригинальной RG35XX

Материалы 28–30 ноября 2026. Неудачные эксперименты сохранены как история, не как инструкция по установке. Актуальная установка — Native116 v0.6, актуальный SDK — 0.2.0.

- [01-GPU-Activation](01-GPU-Activation/) — Активация SGX544 и история вариантов; исходные материалы в PowerVR-Activate.
- [02-Native-Kernel](02-Native-Kernel/) — Родное ядро #116, hdmi_compat и доказательства совместимости.
- [03-LCD-Backend](03-LCD-Backend/) — Прямой LCD Backend, Window Surface и OWL VSync.
- [04-Benchmarks](04-Benchmarks/) — CPU/offscreen/readback/FLIP/BLIT/FRONT/LINUXFB: CSV, JSON, методика и журналы.
- [05-SDL2](05-SDL2/) — Отдельная SDL2, текстуры, geometry, target, управление, звук, volume/MENU/rumble.
- [06-gl4es](06-gl4es/) — Desktop OpenGL через GLES2: ошибки resolver/отложенного flush и итоговые 2D/3D тесты.
- [07-Runtime](07-Runtime/) — ABI, time32, общий Runtime, установка и целостность.
- [08-Game-Tests](08-Game-Tests/) — Историческая экспериментальная Jazz2: медленный readback, стартовые шейдеры и журналы. Новых сборок игры нет.

Исходные данные начальной активации и #116 не дублируются: [PowerVR-Activate/evidence](../PowerVR-Activate/evidence/), [sources](../PowerVR-Activate/sources/), [происхождение](../PowerVR-Activate/docs/02-provenance.md). Игровые данные, снимки оригинального DTB и приватные резервные копии не включены.
