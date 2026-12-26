# Архитектура StalkerMP (UE 5.9)

**Один игровой режим Zone, один модуль, выделенный сервер.** Сервер готовит мир до входа первого игрока и продолжает вести его после выхода последнего. У каждого значения есть один авторитетный владелец, а интерфейс и локальные эффекты обязаны уметь восстановиться при смене тела или позднем подключении.

[Владение](#owners) · [Инварианты и нюансы UE 5.9](#invariants) · [Контракты подсистем](#subsystems) · [Тестирование](#test-tools) · [Ручные проверки](#checks)

<a id="owners"></a>
## 1. Владение и время жизни

| Срок жизни | Авторитетный владелец | Что получают остальные |
|---|---|---|
| Приложение и настройки | [StalkerMPGameInstance](Source/StalkerMP/StalkerMPGameInstance.cpp) (серверный `Server.cfg`), [StalkerGameUserSettings](Source/StalkerMP/Settings/StalkerGameUserSettings.cpp) (клиентский `GameUserSettings.ini`), [StalkerSessionSubsystem](Source/StalkerMP/Online/StalkerSessionSubsystem.cpp) (онлайн-сессия) | Делегаты `UStalkerGameUserSettings` и `UStalkerSessionSubsystem` |
| Серверный мир | [ZoneGameMode](Source/StalkerMP/GameModes/Zone/Logic/ZoneGameMode.cpp) (загрузка слоёв, запуск мира, допуск игроков) | [BaseGameState](Source/StalkerMP/GameModes/BaseGameState.cpp) реплицирует `ReadyGameplayLayer`, `PlayerArray` и [ZoneBlowoutComponent](Source/StalkerMP/WorldEvents/ZoneBlowoutComponent.cpp) |
| Сутки и погода | [WeatherActor](Source/StalkerMP/Levels/WeatherActor.cpp) | Компактный `FWeatherForecast` (Push Model) + `GetServerWorldTimeSeconds()` |
| Соединение игрока | [BasePlayerController](Source/StalkerMP/GameModes/BasePlayerController.cpp) (Enhanced Input контексты, CommonUI `ActionRouter`, привязка Pawn) | Локальный HUD и уведомления; [DevToolsComponent](Source/StalkerMP/DevTools/DevToolsComponent.cpp) выдаётся сервером |
| Физическое тело | [PlayerCharacter](Source/StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.cpp) (движение, ASC, здоровье, способности, инвентарь) | Владельцу (`COND_OwnerOnly`) — HP, `Ammo`, раскладка инвентаря (`FFastArraySerializer`); остальным — `IsDead` и видимая экипировка |
| Предмет | [BaseItem](Source/StalkerMP/Items/BaseItem.cpp) (состояние экземпляра), [InventoryComponent](Source/StalkerMP/Items/InventoryComponent.cpp) (операции сетки) | `Owner`: пустой на земле, персонаж в рюкзаке, [DeadBodyBackpack](Source/StalkerMP/Items/DeadBodyBackpack.cpp) после смерти |

<a id="invariants"></a>
## 2. Инварианты и неочевидные нюансы UE 5.9

- **Порядок репликации не фиксирован:** `OnPossessedPawnChanged`, `OnRep_Controller`, `PawnClientRestart`, `GameState` могут приходить в любом порядке. При привязке UI/эффектов всегда подписывайся на экземпляр и сразу читай его текущее состояние; при отвязке — снимай подписки, таймеры и локальные эффекты.
- **GAS в UE 5.9:**
  - `OwnerActor = AvatarActor = Pawn` (`Mixed` у игрока, `Minimal` у NPC). При смене контроллера использовать `RefreshAbilityActorInfo`, не `InitAbilityActorInfo` (чтобы не сбрасывать HP).
  - `GetAbilitySystemGlobals` сам инициализирует глобальные данные; у успешно применённого `Instant` GE `FActiveGameplayEffectHandle::IsValid()` возвращает `false` — проверять `WasSuccessfullyApplied()` и фактическую дельту.
  - `showdebug abilitysystem` требует `AHUD`, а в Zone `HUDClass = None`.
  - Вся логика урона/лечения на сервере идёт через [UHealthComponent](Source/StalkerMP/Health/HealthComponent.cpp) с тегами из [ZoneGameplayTags](Source/StalkerMP/GameplayTags/ZoneGameplayTags.h) (`Damage.Type.*`, `Hazard.*`, `State.*`, `Ability.*`). Реакции на урон подписаны на `UHealthComponent::OnDamageApplied`.
- **Push Model и `FFastArraySerializer`:** в `Config/DefaultEngine.ini` включён `net.IsPushModelEnabled=1`. При любом изменении push-based свойства на сервере обязательно вызывать `MARK_PROPERTY_DIRTY_FROM_NAME(...)`. В `UInventoryComponent` и `ADeadBodyBackpack` `FBackpackEntryList` обязан оставаться top-level реплицируемым свойством, иначе `NetDeltaSerialize` не запустится.
- **Баллистика (`ABulletProjectile`):** при `SpawnActorDeferred` с заданием мировой `Velocity` до `FinishSpawning` обязательно держать `bInitialVelocityInLocalSpace = false`, иначе `UProjectileMovementComponent::InitializeComponent()` повернёт вектор скорости повторно.
- **Клиентские `AItemSpawner`:** `bNetLoadOnClient` у `AItemSpawner` намеренно оставлен включённым, т.к. `BRSpawnZonePOIActor::BeginPlay()` считает спавнеры на клиенте для подсказок на карте Затона.
- **Террейн (`ATerrainPhysMaterialData`):** `TerrainPhysMaterialDataBP` рисует маску в `ReceiveBeginPlay`, поэтому кэширование пикселей остаётся ленивым при первом обращении (а зелёный канал делится по `GreenThreshold`).
- **Сетевые мультикасты и анимации:** транзиентные косметические RPC (выстрелы, импакты, звуки, гром, смерть) должны быть `Unreliable`. Все `UAnimInstance` собирают POD-снимок в `NativeUpdateAnimation` и считают производные в `NativeThreadSafeUpdateAnimation`; динамические монтажи кэшируются через [FDynamicMontageCache](Source/StalkerMP/Pawns/DynamicMontageCache.h).

<a id="subsystems"></a>
## 3. Ключевые контракты подсистем

- **Запуск мира:** `ServerStartLevelGameMode` → `ZoneGameMode` грузит подуровень `<карта>_BR` (на Develop также `Develop_Test`) → `StartWorld` проверяет `BaseGameState`, `BaseLevelDataActor`, единственный `WeatherActor`, спавнеры/регионы, один раз спавнит лут, выставляет `ReadyGameplayLayer` и впускает `PendingPlayers`. Выход последнего игрока не останавливает таймер мира.
- **Ввод и настройки:** [StalkerInputConfig](Source/StalkerMP/Input/StalkerInputConfig.h) (`Content/Input/DA_StalkerInputConfig`) объединяет `IMC_Core`, `IMC_Movement` (общий для персонажа и наблюдателя), `IMC_Character`, `IMC_Spectator`, `IMC_DevTools`; пользовательские бинды хранятся в `UEnhancedInputUserSettings`. Клиентские настройки (видео, звук, HUD, сенса) хранятся в [StalkerGameUserSettings](Source/StalkerMP/Settings/StalkerGameUserSettings.h) (`GameUserSettings.ini`). Переключение игрового и UI-ввода идёт через `UCommonUIActionRouterBase::SetActiveUIInputConfig()`.
- **Предметы (ориентир Lyra):** сейчас инвентарь хранит ссылки на `AActor` поверх `FFastArraySerializer`. Полный переход на `UPrimaryDataAsset` + сериализуемый `FStalkerItemInstance` (`UInventoryComponent` → `UActorComponent`) отложен до задачи эвакуации и схрона ([DESIGN.md](DESIGN.md#план-развития-открытые-задачи)), чтобы не писать временный сериализатор.
- **Новые абстракции** (`IInteractable`, `SmartObjects`, `Mass Entity`, World Partition) вводить только под конкретную задачу или после замера узкого места.

<a id="test-tools"></a>
## 4. Инструменты тестирования

- **Unreal Automation и CQTest** (`Source/StalkerMP/Tests/`): `bForceIncludeTestsFolder = true`, код под `WITH_DEV_AUTOMATION_TESTS` (сетевые PIE-тесты CQTest — дополнительно `WITH_EDITOR`).
- **Gauntlet** ([Tools/Tests/Gauntlet/Zone.cs](Tools/Tests/Gauntlet/Zone.cs), запуск через [TestMultiplayer.ps1](Tools/Tests/TestMultiplayer.ps1)): проверяет выделенный сервер + 2 клиента в отдельных процессах (`Develop`, `Zaton`, `-EarlyJoin`, `-ProfileSeconds N`).

<a id="checks"></a>
## 5. Ручные проверки (не покрываются автоматикой)

Полная автоматическая цепочка приведена в [README.md](README.md#проверка-изменений-архитектуры). Ручные проверки с графикой:

1. **Стрельба, лечение и болт (`Zone Develop`):** точность попаданий в центр прицела по разным поверхностям (Niagara-импакты, декали, звуки), урон по NPC, урон падения, бинт/аптечка и их отмена спринтом, разрядка аномалии болтом (`6`).
2. **Смена тела, UI и инвентарь (`Zone Develop (2 Clients)`):**
   - переключение персонаж ↔ наблюдатель через **P** с открытым инвентарём и фонарём (гаснет свет, не дублируется HUD, сбрасывается зум);
   - одновременный подбор, перенос/выброс, смерть и лутание `DeadBodyBackpack` вторым игроком.
3. **Погода, карта и права (`Zone Zaton` / `-NoDevTools`):** перевод времени через полночь в **P**, отображение маркеров локаций на карте **M**, отказ в Dev Tools при `-NoDevTools`.
4. **Ввод и меню:** смена второй клавиши, снятие привязки повторным выбором, перезапуск клиента (открытие меню не сбрасывает бинды); поиск/подключение в главном меню; работа наблюдателя после переназначения движения.
