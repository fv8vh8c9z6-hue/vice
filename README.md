# GTA VI Interface Rework — нативный порт (C++17, x64 .asi)

Порт мода `ViceInterface.dll` (SHVDN3 + LemonUI) на чистый Script Hook V SDK. Без .NET, WinForms, GDI+, WMI, LemonUI.

## Сборка
1. Visual Studio 2022 (v143; для 2019 поменяйте `PlatformToolset` на v142), открыть `ViceInterfaceASI.sln`.
2. Конфигурация **Release | x64** → Build. SDK (`sdk/inc`, `sdk/lib/ScriptHookV.lib`) уже лежит в проекте.
3. Результат `bin/Release/ViceInterface.asi` + `ViceInterface.ini` положить в папку игры (рядом с ScriptHookV.dll / в `scripts`, как у вашего загрузчика .asi).
4. Основные текстуры берутся из `vivisionhud` (dlc/rpf из оригинального .oiv). Папку `ViceInterface/` с PNG (61 шт., из Vice Interface V2) положите рядом с `.asi`: если иконки нет в паке, рисуется PNG через `createTexture/drawTexture` Script Hook V (сердце, молния, щит, кольца денег, звезда, значки розыска, купюры). Не проверено в игре.

## Архитектура
| Файл | Назначение |
|---|---|
| main.cpp | DllMain, `scriptRegister`, `keyboardHandlerRegister`, цикл `scriptTick(); scriptWait(0)` |
| script.cpp/.h | хост модулей: порядок Update/Draw как в оригинале, прячет штатный HUD, оверлей (MenuKey), F9 отладка |
| config.cpp/.h | read-only парсер ini (fopen/fread, статические буферы). Запись/переименование файлов нигде не используется |
| nat.h | типизированные обёртки `invoke<>()` по хэшам нативов |
| gfx.cpp/.h | слой отрисовки: DRAW_SPRITE/DRAW_RECT/текст, якоря, safe zone, бюджет команд, кэш размеров текстур |
| state.cpp/.h | снимок состояния игры за кадр |
| hud / money / wanted / minimap / vehicle / navigation / fuel / radio / weapons / interaction / notify / glyphs | модули интерфейса |

Без динамической памяти в цикле: статические массивы, `snprintf` в стек, `steady_clock` для dt.

## Замены
- GDI+ маски → спрайты `vivisionhud` + полосы DRAW_RECT.
- WMI DualSense/DualShock → ключ ini `[Input] GamepadIcons=Xbox|PlayStation` (Auto = Xbox).
- Меню LemonUI → read-only оверлей (MenuKey), Enter перечитывает ini. Настройки правятся только в ini.
- `Money` хранится в `ViceInterface.state` обычным `fopen("wb")`, без MoveFileEx/.tmp.

## Что проверено, а что нет
- Все 15 исходников проходят `g++ -std=c++17 -Wall -Wextra -fsyntax-only` против вашего SDK (с заглушкой windows.h). Сборка в MSVC и запуск в игре **не выполнялись**.
- `scripts/check_natives.py`: 172 из 174 хэшей совпали с `natives.h` вашего SDK; ещё часть — с оригинальной DLL. Не найдены в SDK (по памяти, SDK 2016 года старый): `GET_MAKE_NAME_FROM_VEHICLE_MODEL 0xF7AF4F159FF99F97`, `IS_BIGMAP_ACTIVE 0xFFF65C63AB8F4C47`. Если ломается — проверьте их первыми.
- `stopPlayerSwitch` использует хэш из оригинальной DLL (0xAD5FDF34B81BFE79).
- Не перенесены: магазины/Shops, инвентарь, смартфон, кастомная миникарта (в оригинале завязаны на GDI+/LemonUI).
- При выгрузке DLL нативы не вызываются: если мод выгрузить посреди открытого колеса оружия/радио, time scale и blur могут остаться — перезапуск игры/сценария решает.

- Сравнение с Vice Interface V2: DLL и ini байт-в-байт те же, что я разбирал. В V2 есть модуль Shops (магазины 24/7, покупки по E) — он не портирован.
