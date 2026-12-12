# Stalker Multiplayer

## Где что менять

Открывай `StalkerMP.uproject` в Unreal Engine 4.25. Основной проект содержит клиент и сервер. Пути ниже указаны от корня проекта.

- `Source/StalkerMP/` — модуль C++. Начинай с `StalkerMPGameInstance.cpp` для настроек и с `GameModes/` для игровой логики. Общие классы находятся в корне `GameModes/`, специализации в `BR/`, `DM/`, `Test/`, `Lobby/` и `MainMenu/`. `Test` — игровой режим.
- `Content/` — ресурсы Unreal. Проверяй связанные Blueprints в `Content/GameModes/`, `Content/Pawns/` и `Content/UI/` при изменении классов C++. Путь Unreal `/Game/` соответствует `Content/`.
- `Content/Levels/` — меню, лобби, стартовая карта сервера и карты Develop. Вложенный каталог `Content/Levels/StalkerLevels/` — отдельный Git-подмодуль с картами Бар и Затон, материалами, текстурами и звуками. Карты используют классы и Blueprints основного проекта.
- `../Stalker-Multiplayer-Assets/` — отдельный репозиторий исходных материалов и инструментов импорта. Единственный подмодуль в `.gitmodules` — StalkerLevels. Сборка C++ не запускает импорт из Assets.

## Графика и производительность

В [статье автора исходного проекта на Хабре](https://habr.com/ru/articles/598699/) описаны оптимизации Затона в UE 4.25 и эксперимент с UE5 и Nanite. Автор замерял FPS в собранной игре. Для сравнения изменений используй собранный клиент, одинаковые настройки графики, положение и направление камеры, погоду и время суток.

- Если после правок геометрии Затона объекты вдали выглядят иначе или пропадают, проверь переходы между исходными мешами и их упрощёнными представлениями (HLOD). Ресурсы HLOD лежат в `Content/Levels/StalkerLevels/Level_Zaton/HLOD/`.
- При сравнении освещения учитывай, что в `Config/DefaultEngine.ini` автоэкспозиция по умолчанию отключена (`r.DefaultFeature.AutoExposure=False`).

## Исходники и импорт из Assets

Пути в этом разделе указаны от корня [Stalker-Multiplayer-Assets](https://github.com/Stalker-Multiplayer/Stalker-Multiplayer-Assets). Для работы с исходниками клонируй его рядом с основным проектом и выполни в нём `git lfs pull`. В LFS хранятся крупные FBX уровней и анимаций.

- **Геометрия.** `Levels/Bar/`, `Levels/Zaton/` и `Levels/MultiUsage/` содержат исходники локаций. Модели и анимации также есть в `Characters/` и `Items/`. Скрипты `Scripts/blender_*.py` используют Blender. Настройки осей, масштаба и экспорта см. в `Scripts/Blender FBX mesh export rules.txt`.
- **Текстуры.** В `Textures/` уже есть PNG и описания материалов CFG. Для подготовки из исходных THM и DDS скрипт `Scripts/python_parse_and_convert_stalker_textures.py` принимает входной и выходной каталоги, использует пути Windows и вызывает ImageMagick (`magick`). Файлов THM в этой копии нет.
- **Импорт в UE.** `Scripts/unreal_import_textures_and_materials.py` использует Python редактора Unreal. Аргументы по порядку — каталог с CFG и PNG, путь назначения текстур и путь назначения материалов. К двум последним скрипт сам добавляет `/Game/`. Перед массовым импортом проверь на одном материале выбор родителя. Скрипт ищет его в `/Game/Base/Instances/`, а в текущем проекте экземпляры лежат в `/Game/BaseMaterials/StalkerMaterials/Instances/`.
- **Погода.** В `Weather/` лежат наборы неба и текстовые параметры. См. `Weather/Convert rules.txt` и `Scripts/gimp_stalker_cubemap_plugin.py` для кубических карт. Скрипт `Scripts/python_parse_and_convert_stalker_weather.py` принимает файл и префикс, печатает результат со ссылками на `/Game/Levels/Weather/SkyTextures/`. Эти ресурсы находятся в основном проекте.
- **Другие ресурсы.** Звуки находятся в `Audio/`, графика интерфейса — в `UI/` и `Backgrounds/`.

## Сборка и запуск

- Цели UnrealBuildTool в `Source/*.Target.cs` — `StalkerMP` (игра), `StalkerMPEditor` (редактор), `StalkerMPServer` (выделенный сервер). Зависимости модуля перечислены в `Source/StalkerMP/StalkerMP.Build.cs`. Для VS Code запусти `GenerateVSCode.bat`. Он создаёт локальный `StalkerMP.code-workspace` и конфигурацию IntelliSense.
- В `StalkerMP.uproject` включены OnlineSubsystemSteam, PythonScriptPlugin и EditorScriptingUtilities. В `Config/DefaultEngine.ini` выбран Steam с `SteamDevAppId=480`. Там же заданы GameInstance, стартовые карты клиента и сервера.
- Для одиночной проверки запусти `StartLocal.bat Bar`. Вместо Bar можно указать Zaton или Develop. Карта откроется в режиме Test без Steam. Сначала управляешь наблюдателем. Подлети к земле и нажми **P**, чтобы выбрать персонажа. См. [README.md](README.md).
- Для сетевой проверки на Windows запускай `StartClient.bat` и один из `StartServer_BR.bat`, `StartServer_DM.bat`, `StartServer_Test.bat` из корня проекта. Им нужен `UE4Editor.exe` в PATH. Серверные скрипты используют `-server`, порт 7778 и QueryPort 27017.
- `GameFiles/ConfigExamples/` содержит образцы. Проверь фактический путь настроек перед запуском. В `StalkerMPGameInstance.h` значение `SaveDirectory` по умолчанию равно `../../Config`. Параметр `-ServerConfig` задаёт имя файла, по умолчанию `Server.cfg`.
- `GameModes/ServerStartLevel/ServerStartLevelGameMode.cpp` читает `Maps` и `GameMode`, открывает первую карту и формирует путь к Blueprint режима. В примерах BR использует Zaton, DM — Bar, Test — Develop, Zaton и Bar.
- Если матч не начинается с одним клиентом, проверь порог в активном конфиге. В примерах `Server_BR.cfg` и `Server_DM.cfg` заданы `BR_MinPlayersToStart=2` и `DM_MinPlayersToStart=2` соответственно. Инструкция со `StartServer.bat` и портом 27016 в статье относится к старой сборке.

## Git и проверка изменений

Для свежей копии с установленным Git LFS выполни из корня проекта

```sh
git submodule update --init --recursive
git lfs pull
git -C Content/Levels/StalkerLevels lfs pull
```

Подмодуль обычно находится в состоянии detached HEAD на закреплённом коммите. Перед правкой карт создай ветку внутри подмодуля. При публикации сначала сделай коммит уровней доступным в их репозитории, затем обнови ссылку в основном проекте. Изменения в Assets веди отдельно.

- Для проверки рабочей копии используй `git status --short`, `git submodule status` и `git -C Content/Levels/StalkerLevels status --short`. После загрузки ресурсов выполняй `git lfs fsck` отдельно в каждом затронутом репозитории.
- Редактируй `.umap` и `.uasset` через Unreal Editor. После изменений C++ собери соответствующую цель. Для проверки карты открой её в редакторе и проверь загрузку с нужным режимом на сервере и клиенте. Если UE недоступен, укажи, какие проверки остались невыполненными.
