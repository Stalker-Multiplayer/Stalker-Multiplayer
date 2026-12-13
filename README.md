# StalkerMP на Windows · Unreal Engine 4.25

## Локальный сервер и клиент

Для разработки геймплея и сетевой проверки собери `StalkerMPEditor` и запусти `StartLocalDev.bat`. Скрипт поднимет выделенный сервер в режиме Test и через три секунды откроет клиент с подключением к `127.0.0.1:7778`. Оба процесса работают без Steam. Для другого режима укажи `DM` или `BR`. Дополнительные параметры получает только клиент, например `StartLocalDev.bat DM -windowed -ResX=1280 -ResY=720`.

Перед запуском проверь, что в каталоге настроек сервера (`SaveDirectory`, по умолчанию `../../Config` относительно рабочего каталога UE) есть `Server_Test.cfg`, `Server_DM.cfg` или `Server_BR.cfg` для выбранного режима. Образцы лежат в `GameFiles/ConfigExamples/`. В них DM и BR ждут двух игроков. Если сервер ещё загружал карту при подключении, после загрузки введи в консоли клиента `open 127.0.0.1:7778`.

Для раздельного запуска используй `StartServer_Test.bat`, `StartServer_DM.bat` или `StartServer_BR.bat` и `StartClient.bat`. Они передают дополнительные параметры UE и сохраняют настройки Steam проекта. Все скрипты запуска ищут движок через `FindUE425.bat` по переменной `UE425_ROOT` или в реестре.

## Быстрый просмотр карты и графики без сервера

После сборки `StalkerMPEditor` запусти `StartLocal.bat Bar` в корне проекта. Без аргументов откроется Бар. Для других карт используй `StartLocal.bat Zaton` или `StartLocal.bat Develop`. Все три карты запускаются в режиме Test в отдельном игровом окне. Steam и отдельный сервер для этого запуска не нужны. При первом запуске или смене графического API движок может долго компилировать шейдеры.

При старте ты управляешь свободной камерой. Подлети к земле над ровной площадкой. Нажми **P** и выбери возрождение за персонажа. В Test персонаж появится на месте камеры. Через то же меню можно вернуться в режим наблюдателя, изменить погоду и время суток.

| Клавиша | Действие по умолчанию |
| --- | --- |
| WASD | Движение |
| Left Alt (удерживать) | Медленная ходьба или замедление камеры наблюдателя |
| Left Ctrl | Приседание |
| Left Shift | Спринт |
| P | Меню Test |

По умолчанию используется DX12. Если при запуске возникнет проблема с графикой, попробуй из PowerShell в корне проекта `./StartLocal.bat Bar -vulkan`. Это переключит API на один запуск. Логи находятся в `Saved/Logs/`.

В уже запущенной игре можно открыть консоль клавишей **~** и ввести

```text
open /Game/Levels/StalkerLevels/Level_Bar/Bar?game=/Game/GameModes/Test/Logic/TestGameModeBP.TestGameModeBP_C
```

Для просмотра в редакторе открой `Content/Levels/StalkerLevels/Level_Bar/Bar.umap`. Подуровень `Bar_Test` загружается из кода режима Test. Для обычной прогулки сохранять изменения карты не нужно.

## Сборка и отладка в VS Code

1. Установи Git LFS и выполни `git lfs pull` из корня проекта. Карты Бар и Затон входят в основной репозиторий. Для запуска игры отдельный репозиторий Assets не нужен. Понадобятся UE 4.25, MSVC из Build Tools 2019 и Windows 10 SDK.
2. Запусти `GenerateVSCode.bat`. Скрипты ищут UE 4.25 в реестре. Для другой установки задай переменную среды `UE425_ROOT` с путём к каталогу, содержащему `Engine`.
3. Открой созданный `StalkerMP.code-workspace` в VS Code и установи расширения Microsoft C/C++ и C#.
4. Закрой редактор Unreal перед пересборкой модуля. В VS Code нажми **Ctrl+Shift+B** и выбери **StalkerMPEditor Win64 Development Build**. Для запуска редактора под отладчиком выбери **StalkerMPEditor (Development)** и нажми **F5**.

После смены пути к движку или добавления модулей повтори генерацию. Файлы `.vscode/` и `StalkerMP.code-workspace` создаются локально. Скрипт вызывает UnrealBuildTool с `-VSCode` и подключает для IntelliSense заголовок `Definitions.StalkerMP.h`, который появляется при сборке редактора.

В Unreal Editor выбери **Edit → Editor Preferences → General → Source Code → Source Code Editor → Visual Studio Code**, чтобы открывать исходники в VS Code. [Инструкция Epic по VS Code](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-code-for-unreal-engine) описывает общий порядок для современных версий движка.
