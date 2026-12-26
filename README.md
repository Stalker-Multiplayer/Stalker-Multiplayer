# StalkerMP на Windows · Unreal Engine 5.9

[Замысел игры](DESIGN.md) · [Устройство проекта](ARCHITECTURE.md) · [Фаза 2 (выполнена)](PHASE2.md) · [Фаза 3: системные взаимодействия](PHASE3.md)

## Первый запуск

1. Установи Unreal Engine 5.9 с поддержкой Win64, инструменты C++ x64 для Visual Studio, Windows SDK и Git LFS. Для сборки редактора выбери также отдельный компонент **.NET Framework 4.8.1 SDK** в Visual Studio Installer. Проверена сборка с Build Tools 2026, MSVC 14.52 и SDK 10.0.26100. Для игры нужны DX12 и Shader Model 6.
2. Из корня проекта выполни `git lfs pull`. Карты Develop и Затон входят в основной репозиторий. Для запуска игры отдельный репозиторий Assets не нужен.
3. Открой `StalkerMP.uproject` в JetBrains Rider. Выбери `Development Editor | Win64`, закрой Unreal Editor перед полной сборкой и выполни **Build Solution**. Это цель `StalkerMPEditor Win64 Development`.
4. В списке Run/Debug выбери **Zone Develop** и нажми Run. При первом запуске движку потребуется время на компиляцию шейдеров. [Конфигурации запуска и отладка](#rider) описаны ниже.

Примеры PowerShell ниже выполняются из корня проекта. Если Windows запрещает запуск скриптов, для этих команд открой сеанс `powershell.exe -NoProfile -ExecutionPolicy Bypass`. Конфигурации Rider уже передают эти параметры своему процессу PowerShell.

Для локального сервера через `UnrealEditor.exe -server` достаточно редактора из Epic Games Launcher. Для отдельной цели `StalkerMPServer` нужна [сборка движка из исходников](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-dedicated-servers-in-unreal-engine).

## Упаковка игры для Windows

После сборки редактора запусти **Package Win64** в Rider или `Tools\PackageGame.ps1` в PowerShell. Собранный клиент Win64 Development будет в `Saved/StagedBuilds/Windows`. Скрипт передаёт только клиентскому cook профиль `Config/Custom/WindowsGame/DefaultDeviceProfiles.ini`, который исключает данные для построения навигации. Обычный cook без этого профиля сохраняет их. Для отдельного сервера используй обычный cook.

Затон сохраняет 9 секторных подуровней; устаревшие UE4 HLOD-акторы удалены, а в `Config/DefaultEngine.ini` заданы `r.DistanceCullToSphereEdge=0` и `r.HLOD.MaximumLevel=0`. При изменениях графики проверь лестницу и проходы «Скадовска», а также переходы между секторами.

**На будущее.** К World Partition стоит вернуться, если загрузка всего Затона станет ограничением по памяти. На тестовой копии с радиусом 160 м рабочий набор на панораме снизился с 2150 до 1696 МиБ. Перед заменой карты нужно проверить видимость вдали, инициализацию лута и работу сервера при нуле игроков и при двух игроках в разных секторах.

## Бенчмарк Затона

Запусти **Benchmark Zaton** в Rider. Команда упакует игру, трижды пройдёт маршрут и запишет таблицы, кадры и профили в `Saved/ZatonBenchmark/`. Для быстрого повтора на том же пакете используй `Tools\ZatonBenchmark\Run.ps1 -SkipPackage -Runs 1`. Сравнивай новые результаты с [начальными замерами UE5 по методике v2](Tools/ZatonBenchmark/README.md).

## Что можно пересобрать

- `DerivedDataCache/` в корне проекта хранит подготовленные данные UE5, включая шейдеры. Вложенным каталогом `Zen/` управляет локальный сервер Zen. Путь задают `Config/DefaultEngine.ini` и `Config/DefaultEditorSettings.ini`. В Git кэш не попадает. После свежего клонирования его заполнение может занять несколько минут. Сохраняй каталог при обычной очистке проекта.
- `Intermediate/Build/` содержит временные файлы компиляции C++, в том числе объектные файлы и предкомпилированные заголовки. Они ускоряют следующую сборку. Перед очисткой закрой редактор. Чтобы заново собрать модуль редактора, собери цель `Development Editor | Win64` в Rider.
- `Saved/StagedBuilds/Windows/` нужен для запуска упакованной игры и повторных замеров с `-SkipPackage`. Локальная игра, сетевая проверка и просмотр карт используют `UnrealEditor.exe`. После удаления пакета запусти **Package Win64** или **Benchmark Zaton** без `-SkipPackage`.
- `Saved/ZatonBenchmark/` содержит данные конкретных запусков. Значимые результаты перенеси в [историю замеров](Tools/ZatonBenchmark/README.md) перед удалением серии. В соседних каталогах `Saved/` могут быть локальные настройки и автосохранения.

## Локальный сервер и клиент

На обеих картах работает Zone. Игрок сразу появляется персонажем. Без аргументов открывается Develop с площадкой заранее разложенных предметов и меню разработчика по **P**.

| Конфигурация Rider | Develop | Затон |
| --- | --- | --- |
| Один клиент | `Zone Develop` | `Zone Zaton` |
| Два клиента | `Zone Develop (2 Clients)` | `Zone Zaton (2 Clients)` |
| Автоматическая проверка | `Gauntlet Develop` | `Gauntlet Zaton` |
| Просмотр карты без сервера | `Preview Develop` | `Preview Zaton` |

Для дополнительных параметров открой **Run → Edit Configurations** и продублируй нужную конфигурацию. В поле Script options укажи, например, `Develop 2 -NoDevTools -windowed -ResX=1280 -ResY=720`. В PowerShell из корня проекта тот же запуск выполняет `.\Tools\Launch\StartLocal.ps1 Develop 2 -NoDevTools -windowed -ResX=1280 -ResY=720`. Сессия работает без Steam, параметры UE получают оба клиента.

Скрипт копирует `GameFiles/ConfigExamples/Server_Zone.cfg`, подставляет карту и ждёт готовности мира. Порт определяется по журналу сервера после смены карты. Если 7778 занят, движок может выбрать следующий свободный порт. В окне Run появятся адрес и путь к отдельным журналам сервера и клиентов в `Saved/Logs/Local-*/`.

Для штатного завершения закрой окна игры. После закрытия последнего клиентского окна скрипт остановит свой сервер и вернёт управление. Для длительной работы мира без клиентов запускай сервер отдельно.

В Zone сервер один раз размещает добычу при загрузке уровня. Время и погода меняются даже без игроков. `Zone_DayLengthMinutes` задаёт продолжительность суток в реальных минутах от 1 до 1440. По умолчанию это 240 минут. После остановки сервера состояние мира теряется. Управляемый выброс (`ZoneBlowoutComponent`) доступен на полигоне и через меню **P**; эвакуация и сохранение добычи — в плане ([PHASE3.md](PHASE3.md)).

Для раздельного запуска со Steam используй **Zone Server** и **Zone Client**. Сервер запрашивает порты 7778 и 27017, читает первую карту из `Maps` в `GameFiles/ConfigExamples/Server_Zone.cfg`. Для своего каталога добавь `-SettingsDir=...` в Script options копии конфигурации. Фактический путь к конфигу ищи по `LogStalkerSettings`. Клиент открывает главное меню. Для прямого подключения без Steam добавь серверу `-NoSteam`, а клиенту укажи адрес и `-NoSteam` (например, `Client 127.0.0.1:7778 -NoSteam`). Проверь порт после перехода сервера на игровую карту.

## Dev Tools

В локальной игре нажми **P**, чтобы переключиться на свободную камеру, появиться персонажем у камеры, изменить время или выбрать погоду. Изменения мира видны всем игрокам этой сессии. Для возврата персонажем подлети к ровной площадке.

`Tools/Launch/StartLocal.ps1` передаёт серверу флаг `-DevTools`, если не указан `-NoDevTools`. Отдельно запущенный сервер по умолчанию оставляет меню отключённым. Доступ выдаётся только клиентам с адреса `127.0.0.1` в сборках без Shipping.

## Автоматическая сетевая проверка

После сборки редактора выбери **Gauntlet Develop** или **Gauntlet Zaton** в Rider. Из PowerShell доступны те же сценарии.

```powershell
.\Tools\Tests\TestMultiplayer.ps1
.\Tools\Tests\TestMultiplayer.ps1 -Map Zaton
```

[Сценарий Zone](Tools/Tests/Gauntlet/Zone.cs) использует [Gauntlet](https://dev.epicgames.com/documentation/en-us/unreal-engine/running-gauntlet-tests-in-unreal-engine) через `RunUAT RunUnreal -build=editor`. AutomationTool собирает C#-модуль и запускает выделенный сервер и двух клиентов без графики и Steam. Сервер читает копию конфига с суточным циклом в одну минуту. До первого входа тест проверяет лут и смену прогноза. Затем он по очереди подключает клиентов, проверяет число игроков, материал карты из нужного подуровня и фактическую смену интервалов погоды на всех трёх процессах.

Запрашиваются порты 17778 и 37017. После смены карты тест берёт фактический порт из журнала. Настройки ролей изолированы в `Saved/Gauntlet/Zone-*/`, журналы находятся в подкаталоге `Logs/`. При ошибке команда возвращает ненулевой код. Время ожидания каждого этапа можно увеличить параметром `-TimeoutSeconds 300`.

Для проверки подключения во время запуска добавь `-EarlyJoin`. В этом сценарии первый клиент подключается после показа слоёв, пока сервер ещё не разместил лут. Тест сверяет, что в Zone после готовности попал именно ожидавший контроллер и что оба игрока вошли по одному разу. Ожидание включается только тестовым флагом в сборках с `WITH_DEV_AUTOMATION_TESTS`. Сравнение нагрузки через `-ProfileSeconds` использует обычный запуск.

### Проверка изменений архитектуры

Закрой редактор и запусти из корня проекта в Windows PowerShell. Каждый этап должен завершиться успешно. Для отчёта выбирай новый каталог.

```powershell
. .\Tools\FindUE59.ps1
$project = "$PWD\StalkerMP.uproject"
$editor = "$env:UE59_ROOT\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$report = "$PWD\Saved\Automation-$(Get-Date -Format yyyyMMdd-HHmmss)"
& "$env:UE59_ROOT\Engine\Build\BatchFiles\Build.bat" StalkerMPEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE) { throw "Editor build failed" }
& $editor $project -run=CompileAllBlueprints -IgnoreFolder=/Engine -unattended -NoSteam -NullRHI
if ($LASTEXITCODE) { throw "Blueprint compilation failed" }
& $editor $project "-ExecCmds=Automation RunTests StalkerMP" "-TestExit=Automation Test Queue Empty" "-ReportExportPath=$report" -unattended -NoSteam -NullRHI -NoSound
if ($LASTEXITCODE) { throw "Automation failed" }
$result = Get-Content -Raw -LiteralPath "$report\index.json" -ErrorAction Stop | ConvertFrom-Json
$result.tests | Format-Table fullTestPath, state
if (-not $result.tests -or ($result.tests | Where-Object { $_.state -ne 'Success' })) { throw "Check Automation report" }
.\Tools\Tests\TestMultiplayer.ps1
if ($LASTEXITCODE) { throw "Develop failed" }
.\Tools\Tests\TestMultiplayer.ps1 -Map Zaton
if ($LASTEXITCODE) { throw "Zaton failed" }
.\Tools\Tests\TestMultiplayer.ps1 -EarlyJoin
if ($LASTEXITCODE) { throw "Early join failed" }
```

Сверь состав отчёта с [тестами проекта](Source/StalkerMP/Tests). Проверь в журнале компиляции загрузку Blueprint из `/Game`, включая ZoneGameModeBP, PlayerCharacterBP, PlayerCharacterUIBP, InventoryUIBP, WeatherActorBP и меню. Повтори [ручные проверки](ARCHITECTURE.md#checks) с графикой. Для сборки игры и выделенного сервера используй соответствующие цели `StalkerMP` и `StalkerMPServer` на установке движка с поддержкой этих целей.

### Проверка здоровья через GAS

После сборки редактора запусти группу `StalkerMP.Health` в окне Automation редактора. Для запуска из PowerShell в корне проекта выполни

```powershell
. .\Tools\FindUE59.ps1
& "$env:UE59_ROOT\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\StalkerMP.uproject" "-ExecCmds=Automation RunTests StalkerMP.Health" "-TestExit=Automation Test Queue Empty" "-ReportExportPath=$PWD\Saved\HealthReport" -unattended -NoSteam -NullRHI -NoSound
```

- Группа `StalkerMP.Health.InstantEffects` проверяет точность, ограничения HP, контекст эффекта и единственный переход к смерти. Каждый сценарий получает отдельный мир через `FActorTestSpawner`.
- [Сетевой тест](Source/StalkerMP/Tests/HealthNetworkTest.cpp) использует [CQTest](https://dev.epicgames.com/documentation/unreal-engine/cqtest-test-framework-for-unreal-engine?lang=en-US) и создаёт временную карту PIE с выделенным сервером и двумя клиентами. Он проверяет доступность HP только владельцу, отмену бинта при потере управления, повторный Possess того же тела, один контейнер и репликацию смерти обоим клиентам.

В `Saved/HealthReport/index.json` проверь, что все ожидаемые тесты присутствуют и имеют статус `Success`. Для проверки инициализации предметов замени фильтр `StalkerMP.Health` на `StalkerMP.Items.BeforeBeginPlay`, для всех тестов проекта — на `StalkerMP`. Загрузку Zone в отдельных процессах проверяй через Gauntlet на обеих картах. Для визуальной проверки HUD используй `Zone Develop (2 Clients)`.

### Сравнение нагрузки до и после перехода

Для обеих версий собери редактор в Rider на одной машине и один раз прогрей карту. Пример для отдельной копии проекта под той же версией UE в соседней папке `StalkerMP-before`. Обе команды запускаются из текущего проекта.

```powershell
.\Tools\Tests\TestMultiplayer.ps1 -Map Develop -ProfileSeconds 60 -ProjectRoot "..\StalkerMP-before"
.\Tools\Tests\TestMultiplayer.ps1 -Map Develop -ProfileSeconds 60
```

Замер начинается после общего прогноза при двух неподвижных клиентах. В `Saved/Gauntlet/Zone-*/` каждой копии сохраняются `Server.csv` с памятью процесса и накопленным временем CPU и `Server.utrace` с каналами кадра, CPU, журнала и сети. Сравни одинаковые интервалы по `ServerUptimeSeconds`, исключая запуск и загрузку. В Unreal Insights проверь время кадра сервера и объём передачи на каждое подключение. Повтори прогоны, учитывая различия погоды и лута. Этот замер оценивает простой с двумя игроками. Нагруженный сценарий с применением эффектов требует отдельного сравнения.

## Быстрый просмотр карты и графики без сервера

Запусти **Preview Develop** или **Preview Zaton**. Откроется свободная камера без сервера, Steam и меню разработчика. Игровые механики проверяй через **Zone Develop** или **Zone Zaton**. При первом запуске или смене графического API движок может долго компилировать шейдеры.

## Управление

| Клавиша | Действие по умолчанию |
| --- | --- |
| WASD | Движение |
| Left Alt (удерживать) | Медленная ходьба или замедление камеры наблюдателя |
| Left Ctrl | Приседание (или спуск наблюдателя) |
| Left Shift | Спринт (или ускорение наблюдателя) |
| E | Взаимодействие / подбор предмета |
| F | Включить или выключить налобный фонарь |
| Tab | Инвентарь |
| M | Карта |
| 6 | Болт |
| P | Меню разработчика в локальной игре с Dev Tools |

У каждого персонажа при появлении есть выключенный налобный фонарь. Он светит по направлению взгляда, не занимает места в инвентаре и гаснет при смерти или переходе в режим наблюдателя. Другие игроки видят свет на поверхностях и свечение у головы. Основную и дополнительную клавиши можно изменить в **Controls → Misc → Toggle flashlight**. Чтобы убрать привязку, выбери ту же клавишу ещё раз.

Сборка для Windows использует DX12 и шейдеры SM6. При проблемах запуска проверь строки `LogRHI` и `LogD3D12RHI` в `Saved/Logs/`.

В уже запущенной игре можно открыть консоль клавишей **~** и ввести

```text
open /Game/Levels/StalkerLevels/Level_Zaton/Zaton
```

Для просмотра в редакторе открой `Content/Levels/StalkerLevels/Level_Zaton/Zaton.umap`. Подуровень `Zaton_BR` загружается из кода Zone. Для обычной прогулки сохранять изменения карты не нужно.

## Ограничение FPS и вертикальная синхронизация

В настройках графики прокрути раздел **Advanced** до строки **Show FPS**. Ниже можно выбрать **FPS Limit** (30, 60, 90, 120, 144, 165, 240 или Unlimited) и включить **VSync**. Изменения применяются сразу и сохраняются в `GameUserSettings.ini` (`UStalkerGameUserSettings`). По умолчанию в игре нет ограничения FPS (`FPSLimit=0`), вертикальная синхронизация выключена.

В главном меню частота ограничена 60 FPS даже при выборе Unlimited. Если выбрать 30 FPS, этот лимит действует и там. При загрузке игровой карты восстанавливается выбранный лимит.

## Rider

Открывай `StalkerMP.uproject` напрямую. Для запуска и отладки самого редактора используй конфигурацию, которую Rider создаёт при открытии проекта. Остальные конфигурации лежат в [.run](.run/).

- **Zone Server**, **Zone Client** и оба **Preview** запускают отдельную роль через [StartRole.ps1](Tools/Launch/StartRole.ps1). Дополнительные параметры UE можно дописать в поле Script options копии конфигурации.
- **Zone Develop**, **Zone Zaton** и варианты с двумя клиентами запускают [локальную сессию](Tools/Launch/StartLocal.ps1). Для отладки C++ в уже работающем процессе используй **Run → Attach to Process** и выбери `UnrealEditor.exe` по PID из окна Run; для остановки в C++ при старте передай аргументы в локальную конфигурацию `StalkerMP` в Rider.
- Все конфигурации в [.run](.run/) используют встроенный плагин Shell Script и Windows PowerShell 5.1. После изменений C++ собери редактор перед их запуском. Скрипты ищут UE 5.9 по `UE59_ROOT` или реестру. При нестандартной установке укажи переменную окружения, например `UE59_ROOT=D:\Games\UE_5.9`.

Для сборки редактора из PowerShell без IDE используй штатный скрипт движка.

```powershell
. .\Tools\FindUE59.ps1
& "$env:UE59_ROOT\Engine\Build\BatchFiles\Build.bat" StalkerMPEditor Win64 Development "-Project=$PWD\StalkerMP.uproject" -WaitMutex
```

## Unreal MCP и Codex

В редакторе и Development доступны инструменты агентов. Для подключения к собранному Development-клиенту запусти его с `-ModelContextProtocolStartServer`. Если порт 8000 занят редактором, добавь `-ModelContextProtocolPort=8001` и укажи этот порт в клиенте MCP.

Для Shipping цели игры и выделенного сервера отключают `ModelContextProtocol`, `AllToolsets` и `AIAssistant`. Конфигурация **Package Win64** собирает Development.

Конфигурация Unreal MCP задаётся на уровне пользователя и намеренно не хранится в этом репозитории. Если инструмент доступен, проверь наборы через `list_toolsets`, уточни параметры через `describe_tools` и вызывай операции через `call_tool`. При отсутствии MCP используй сохранённые ресурсы, [rust-uasset](https://github.com/tera8m4/rust-uasset/releases/tag/v0.5.0) и штатные команды UE из раздела проверки.
