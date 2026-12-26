# Stalker Multiplayer

Сначала используй стандартные инструменты, рекомендации Epic Games и устоявшиеся практики индустрии. Отклоняйся от них только при подтверждённом ограничении. Зафиксируй версию UE, воспроизводимый сценарий, ожидание, результат и журнал или замер, по которому можно повторить проверку.

Текущее устройство описано в [ARCHITECTURE.md](ARCHITECTURE.md), направление игры — в [DESIGN.md](DESIGN.md). [PHASE2.md](PHASE2.md) (выполнена) и [PHASE3.md](PHASE3.md) описывают поэтапные планы прототипов и системных взаимодействий. После изменений нескольких систем пройди [проверку сборки, Blueprint, Automation и Gauntlet](README.md#проверка-изменений-архитектуры).

## Где что менять

Открывай `StalkerMP.uproject` в Unreal Engine 5.9. Основной проект содержит клиент и сервер. Пути ниже указаны от корня проекта.

- `Source/StalkerMP/` — модуль C++. Серверный конфиг в `StalkerMPGameInstance.cpp`, клиентские настройки в `Settings/StalkerGameUserSettings.*`, ввод в `Input/StalkerInputConfig.*`, способности GAS в `Abilities/`, общие классы в `GameModes/`, единственный игровой режим в `GameModes/Zone/`, главное меню в `GameModes/MainMenu/`. Акторы и виджеты карты и точек интереса находятся в `UI/Map/`. Меню разработчика и сетевые команды находятся в `DevTools/`.
- `Content/` — ресурсы Unreal. Проверяй связанные Blueprints в `Content/GameModes/`, `Content/Pawns/` и `Content/UI/` при изменении классов C++. Путь Unreal `/Game/` соответствует `Content/`.
- `Content/Levels/` — меню, стартовая карта сервера и карты Develop. Вложенный каталог `Content/Levels/StalkerLevels/` — часть основного репозитория с картой Затон, материалами, текстурами и звуками. Карты используют классы и Blueprints основного проекта.
- `../Stalker-Multiplayer-Assets/` — отдельный репозиторий исходных материалов и инструментов импорта. Сборка C++ не запускает импорт из Assets.

## Архитектура предметов и экипировки

Ориентир для развития инвентаря — [Inventory and Equipment в Lyra](https://dev.epicgames.com/documentation/en-us/unreal-engine/lyra-inventory-and-equipment-in-unreal-engine). Полный переход с живых `AActor`-предметов на `UPrimaryDataAsset` + сериализуемый `FStalkerItemInstance` запланирован **совместно с эвакуацией и сохранением лута** (Шаг 4 [PHASE3.md](PHASE3.md)), чтобы не писать промежуточный сериализатор. Применяй принципы постепенно, с учётом UE 5.9 и существующих Blueprint.

- Разделяй описание типа предмета, изменяемое состояние экземпляра и его представление в мире или на персонаже. При смене экипировки сохраняй состояние самого предмета.
- Инвентарь отвечает за владение и хранение. Экипировка отвечает за поведение активного предмета и его отображение. Локальные эффекты обновляй в контексте управляющего персонажа.
- У каждого значения должен быть один источник. Вычисляемые характеристики бери из конфигурации. Учитывай, что на клиенте ссылки на предмет, владельца и компоненты могут стать доступны в разное время.

## Чтение Blueprint и карт

`unreal-mcp` (`http://127.0.0.1:8000/mcp`) поднимается автоматически при запуске `UnrealEditor.exe` с `StalkerMP.uproject`. Если в задаче полезен `unreal-mcp` (визуальная отладка сцены/вьюпорта, работа с UMG, Niagara, материалами, PCG, картой), запусти редактор с `StalkerMP.uproject` (путь к UE 5.9 берётся через `Tools/FindUE59.ps1`) и используй MCP. Конфигурация MCP задаётся на уровне пользователя и в этот репозиторий не входит. Через `list_toolsets` найди доступные наборы, через `describe_tools` уточни параметры и вызови нужную операцию через `call_tool`. Перед изменением ресурса проверь, какой проект открыт в подключённом редакторе.

- При правках только `.cpp` редактор закрывать не нужно — применяй изменения через **Live Coding** (`LiveCodingToolset` в `unreal-mcp` или `Ctrl+Alt+F11`).
- Полная пересборка `StalkerMPEditor` через UBT (требует закрытия `UnrealEditor.exe`, так как Windows блокирует `UnrealEditor-StalkerMP.dll`) нужна только при изменениях `.h` (`UPROPERTY`/`UFUNCTION`, новые классы, изменение наследования), `.Build.cs` или `.uproject`. После такой пересборки редактор можно запустить обратно.

Для чтения сохранённых `.uasset` и `.umap` без запуска редактора используй [rust-uasset v0.5.0](https://github.com/tera8m4/rust-uasset/releases/tag/v0.5.0). В PowerShell из корня проекта выполни

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\InstallUAssetReader.ps1
.\Saved\Tools\uasset.exe Content/UI/GameMenu/VideoSettingsUIBP.uasset
.\Saved\Tools\uasset.exe --nodes Content/Hazards/ZoneRadiationVolumeBP.uasset
.\Saved\Tools\uasset.exe --summary Content/Levels/DevelopLevel/Develop.umap
```

Установщик для Windows x64 проверяет SHA-256 архива и программы. Если нужная версия уже в `Saved/Tools/`, проверка проходит без сети. После очистки `Saved/` повтори установку. В Git программа не попадает.

- Для Blueprint начни с обычного вывода. Посмотри значения по умолчанию, дерево компонентов или виджетов и псевдокод. Для проверки связей узлов используй `--nodes`, для обработки скриптом — `--json`.
- Для больших карт начни с `--summary` и проверяй нужные подуровни отдельно. Полный вывод можно фильтровать через `Select-String`.
- Псевдокод восстанавливается из сохранённого графа. Даже при коде возврата 0 отдельные данные могут быть помечены как `undecoded`, например `Map_StepSounds` в `PlayerCharacterAnimationBP`. Если от них зависит правка, сверь значения в UE 5.9 через редактор или его Python API. Изменяй ресурсы только через Unreal Editor.

После изменения связей C++ с UMG одной сборки редактора мало. Для проверки Blueprint передай `UnrealEditor-Cmd.exe` полный путь к `StalkerMP.uproject` и параметры `-run=CompileAllBlueprints -IgnoreFolder=/Engine -unattended -NoSteam -NullRHI`. Фильтр исключает примеры движка. Отдельно проверь загрузку Blueprint из /Game.

## Изменения меню настроек

- Дерево из `.uasset` показывает только сохранённую разметку. Часть строк создаётся при открытии игры. Прежде чем добавлять «отсутствующий» элемент в UMG, проверь экран в запущенном клиенте. При перестановке строк сохраняй имена и типы контейнеров с `BindWidget` и перекомпилируй связанные Widget Blueprint.
- Открытие меню не должно перезаписывать настройки игрока. Для проверки поменяй вторую клавишу, открой меню повторно и перезапусти клиент. Проверь также снятие привязки повторным выбором. Если менял управление движением, проверь и наблюдателя — он делит с персонажем контекст `IMC_Movement`.

## Графика и производительность

- Рабочие кэши UE5 находятся в `DerivedDataCache/` проекта, включая `DerivedDataCache/Zen/`. При очистке результатов сборки сохраняй их. Фактические пути видны в журнале UE в строках `LogDerivedDataCache` и `LogZenServiceInstance`.
- Для сравнения производительности запускай `Tools/ZatonBenchmark/Run.ps1`. [Методика и история](Tools/ZatonBenchmark/README.md) лежат рядом со скриптами. При изменении маршрута или окон замера заведи новую версию сравнения. Профили, снимки и локальные отчёты хранятся в `Saved/ZatonBenchmark/`.

В [статье автора исходного проекта на Хабре](https://habr.com/ru/articles/598699/) описаны оптимизации Затона в UE4 и эксперимент с UE5 и Nanite. Автор замерял FPS в собранной игре. Для сравнения изменений используй собранный клиент, одинаковые настройки графики, положение и направление камеры, погоду и время суток.

- Существующие 9 секторных подуровней Затона сохранены; 115 устаревших UE4 `ALODActor` и 25 неиспользуемых HLOD `.uasset` удалены, в `Config/DefaultEngine.ini` заданы `r.DistanceCullToSphereEdge=0`, `r.HLOD.MaximumLevel=0` и `r.AllowStaticLighting=False`. При изменении дальности отсечения проверь переходы между секторами и проходы внутри «Скадовска». World Partition отложен до отдельной проверки.
- При сравнении освещения учитывай, что в `Config/DefaultEngine.ini` включены нативный UE 5.9 рендер (TSR, Lumen GI/Reflections) и автоэкспозиция (`r.DefaultFeature.AutoExposure=True`). Подробности и бэклог профилирования — в [Docs/UE5_Visual_Overhaul_Plan.md](Docs/UE5_Visual_Overhaul_Plan.md).

## Исходники и импорт из Assets

Пути в этом разделе указаны от корня [Stalker-Multiplayer-Assets](https://github.com/Stalker-Multiplayer/Stalker-Multiplayer-Assets). Для работы с исходниками клонируй его рядом с основным проектом и выполни в нём `git lfs pull`. В LFS хранятся крупные FBX уровней и анимаций.

- **Геометрия.** `Levels/Bar/`, `Levels/Zaton/` и `Levels/MultiUsage/` содержат исходники локаций. Модели и анимации также есть в `Characters/` и `Items/`. Скрипты `Scripts/blender_*.py` используют Blender. Настройки осей, масштаба и экспорта см. в `Scripts/Blender FBX mesh export rules.txt`.
- **Текстуры.** В `Textures/` уже есть PNG и описания материалов CFG. Для подготовки из исходных THM и DDS скрипт `Scripts/python_parse_and_convert_stalker_textures.py` принимает входной и выходной каталоги, использует пути Windows и вызывает ImageMagick (`magick`). Файлов THM в этой копии нет.
- **Импорт в UE.** `Scripts/unreal_import_textures_and_materials.py` использует Python редактора Unreal. Аргументы по порядку — каталог с CFG и PNG, путь назначения текстур и путь назначения материалов. К двум последним скрипт сам добавляет `/Game/`. Перед массовым импортом проверь на одном материале выбор родителя. Скрипт проверяет родительские материалы в `/Game/BaseMaterials/StalkerMaterials/Instances/` до начала импорта.
- **Погода.** В `Weather/` лежат наборы неба и текстовые параметры. См. `Weather/Convert rules.txt` и `Scripts/gimp_stalker_cubemap_plugin.py` для кубических карт. Скрипт `Scripts/python_parse_and_convert_stalker_weather.py` принимает файл и префикс, печатает результат со ссылками на `/Game/Levels/Weather/SkyTextures/`. Эти ресурсы находятся в основном проекте.
- **Другие ресурсы.** Звуки находятся в `Audio/`, графика интерфейса — в `UI/` и `Backgrounds/`.
- **Сопоставление ресурсов из копии ЗП (`CoP_EE/`).** Не подбирай `.ogf`, `.dds`, `.ogg`, `.omf` и тайминги по именам файлов. Сначала проверяй точный граф ссылок `LTX -> XML -> OGF -> DDS/OMF -> OGG` через `Scripts/index_cop_ee_catalog.py` (`--section` / `--search`) по инструкции `Scripts/COP_EE_DISCOVERY.md`. При импорте звуков в UE всегда назначай `SoundClassObject = /Game/Audio/GameSoundClass`, соответствующий `AttenuationSettings` для 3D и headroom при конвертации `.ogg -> .wav`.

## Сборка и запуск

- Цели UnrealBuildTool в `Source/*.Target.cs` — `StalkerMP` (игра), `StalkerMPEditor` (редактор), `StalkerMPServer` (выделенный сервер). Зависимости модуля перечислены в `Source/StalkerMP/StalkerMP.Build.cs`. Для сборки редактора на Windows выбери `Development Editor | Win64` в Rider или используй [команду UBT](README.md#rider). В Rider открывай `StalkerMP.uproject` напрямую.
- Для упаковки клиента Win64 Development используй `Tools/PackageGame.ps1`. Профиль `Config/Custom/WindowsGame/DefaultDeviceProfiles.ini` исключает NavCollision только при этом cook. Серверу оставь штатный профиль. В UE 5.9 cook сервера и игры запрашивает одно и то же имя ini-платформы Windows.
- В `StalkerMP.uproject` включены `OnlineSubsystemSteam`, `SocketSubsystemSteamIP`, `EnhancedInput`, `CommonUI`, `GameplayAbilities`, `StateTree`, `GameplayStateTree`, `PythonScriptPlugin` и `EditorScriptingUtilities`; плагин `Cascade` отключён (все VFX работают на Niagara). В `Config/DefaultEngine.ini` выбран Steam с `SteamDevAppId=480`, включены `net.IsPushModelEnabled=1` и `bUseAudioStreamCaching=True`, заданы GameInstance и стартовые карты клиента и сервера. Сессиями управляет `Online/StalkerSessionSubsystem`. В `Config/DefaultInput.ini` заданы классы Enhanced Input и `bEnableUserSettings=True`. `Input/StalkerInputConfig` (`Content/Input/DA_StalkerInputConfig`) хранит Mapping Contexts (`IMC_Core`, `IMC_Movement`, `IMC_Character`, `IMC_Spectator`, `IMC_DevTools`) и Input Actions, а пользовательские бинды хранятся в `UEnhancedInputUserSettings`. Клиентские настройки (графика, звук, HUD, чувствительность) хранятся в `Settings/StalkerGameUserSettings` (`GameUserSettings.ini`).
- Проверяй игровые механики на выделенном сервере минимум с одним клиентом. `Tools/Launch/StartLocal.ps1` открывает Develop, `Tools/Launch/StartLocal.ps1 Zaton 2` — Затон с двумя клиентами. Обе карты запускают Zone. **P** открывает Dev Tools. Для обычной игры без меню добавь `-NoDevTools`. Новые инструменты должны вызывать штатные системы мира с проверкой разрешений на сервере.
- `Tools/Launch/StartLocal.ps1` ждёт загрузки игрового подуровня и определяет порт после смены карты. Закрой все клиентские окна запуска для остановки его сервера. Для проверки репликации с двумя клиентами без изменения локальных конфигов см. [Gauntlet](README.md#автоматическая-сетевая-проверка).
- Standalone оставлен для просмотра карты и графики через `Preview Develop` и `Preview Zaton` в Rider. Поддержку геймплея в Standalone не предусматриваем.
- Для раздельного запуска и отладки используй `Zone Server` и `Zone Client` в Rider. Сервер запрашивает порт 7778 и QueryPort 27017. [Конфигурации Rider](.run/) для локальной сессии с одним или двумя клиентами вызывают PowerShell. Скрипты находят движок через `Tools/FindUE59.ps1` (переменная `UE59_ROOT` или реестр).
- `GameFiles/ConfigExamples/` содержит образцы. Проверь фактический путь настроек перед запуском. В `StalkerMPGameInstance.h` значение `SaveDirectory` по умолчанию равно `../../Config`. Параметр `-ServerConfig` задаёт имя файла, по умолчанию `Server.cfg`.
- `GameModes/ServerStartLevel/ServerStartLevelGameMode.cpp` читает `Maps` и `GameMode`, открывает первую карту и формирует путь к Blueprint режима. В `Server_Zone.cfg` выбрана карта Zaton.
- Подуровни `Develop_BR` и `Zaton_BR` сохраняют расстановку лута и точек интереса на карте (старые BR-выбросы удалены). Zone загружает их через `GetGameplayLayer()`. На Develop дополнительно загружается площадка `Develop_Test`. Исторические имена `Test` у ресурсов карты не означают отдельный режим. Проверяй Zone командой `Tools/Tests/TestMultiplayer.ps1 -Map Zaton`.

## Автоматические тесты

- Тесты проекта лежат в `Source/StalkerMP/Tests/` и запускаются через [Unreal Automation](README.md#проверка-здоровья-через-gas). Для игровых объектов и сетевых сценариев в PIE используется [CQTest](https://dev.epicgames.com/documentation/unreal-engine/cqtest-test-framework-for-unreal-engine?lang=en-US).
- Zone в отдельных процессах проверяет [сценарий Gauntlet](Tools/Tests/Gauntlet/Zone.cs) ([устройство](ARCHITECTURE.md#test-tools)).
- Выбирай объём проверки по масштабу изменений, не гоняя весь набор на каждую мелкую правку:
  - **Локальная правка C++:** сборка `StalkerMPEditor` (или Live Coding при правке только `.cpp`), узкая группа тестов затронутой подсистемы (например, `StalkerMP.Health`) и при необходимости быстрая проверка в `Zone Develop`.
  - **Изменение `UPROPERTY` / `UFUNCTION` / UMG / компонентов:** добавить `CompileAllBlueprints -IgnoreFolder=/Engine` (или проверку затронутых BP в редакторе).
  - **Крупный рефакторинг, правки `ZoneGameMode` / стриминга / погоды / входа, обновление UE или чекпоинт перед большим коммитом:** полная цепочка (`CompileAllBlueprints`, все тесты `StalkerMP` и `TestMultiplayer.ps1` для Develop, Zaton и `-EarlyJoin`).

## Git и проверка изменений

Для свежей копии с установленным Git LFS выполни из корня проекта

```sh
git lfs pull
```

Карты и связанные изменения кода можно коммитить вместе. Изменения исходников и скриптов в Assets веди отдельно.

- Для проверки рабочей копии используй `git status --short` и `git lfs status`. После загрузки ресурсов выполняй `git lfs fsck` отдельно в каждом затронутом репозитории.
- Редактируй `.umap` и `.uasset` через Unreal Editor. После изменений C++ собери соответствующую цель. Для проверки карты открой её в редакторе и проверь загрузку с нужным режимом на сервере и клиенте. Если UE недоступен, укажи, какие проверки остались невыполненными.
