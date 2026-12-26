# Архитектура StalkerMP на UE 5.9

**Один игровой режим Zone, один модуль, выделенный сервер.** Сервер готовит мир до входа первого игрока и продолжает вести его после выхода последнего. Приложение, мир, соединение, тело и предмет имеют разные сроки жизни. У каждого значения есть один авторитетный владелец, а интерфейс и локальные эффекты умеют восстановиться при смене тела или позднем подключении.

[Сборка](#build) · [Владение](#owners) · [Основные цепочки](#flows) · [Здоровье (GAS)](#gas) · [Предметы](#items) · [Время, ввод и сеть](#world) · [Ориентиры развития](#next) · [Тестирование](#test-tools) · [Проверки](#checks)

<a id="build"></a>
## 1. Сборка и границы модуля в UE 5.9

- **Целевая версия:** Unreal Engine 5.9 ([StalkerMP.uproject](StalkerMP.uproject), цели [StalkerMP](Source/StalkerMP.Target.cs), [StalkerMPEditor](Source/StalkerMPEditor.Target.cs), [StalkerMPServer](Source/StalkerMPServer.Target.cs) с `BuildSettingsVersion.V8` и `EngineIncludeOrderVersion.Unreal5_9`). Скрипт [FindUE59.ps1](Tools/FindUE59.ps1) находит движок по `UE59_ROOT` или реестру.
- **Зависимости** ([StalkerMP.Build.cs](Source/StalkerMP/StalkerMP.Build.cs)):
  - Runtime: `Core`, `CoreUObject`, `Engine`, `NetCore`, `PhysicsCore`, `Niagara`, `UMG`, `CommonUI`, `InputCore`, `EnhancedInput`, `OnlineSubsystem*`, `GameplayAbilities`, `GameplayTags`, `GameplayTasks`, `AIModule`, `NavigationSystem`, `StateTreeModule`, `GameplayStateTreeModule`.
  - Editor-only (`Target.bBuildEditor`): `CQTest`, `UnrealEd`, `IrisCore`.
  - В Shipping-целях игры и сервера отключаются `ModelContextProtocol`, `AllToolsets` и `AIAssistant`.
- **Выбор решений:** сначала использовать штатные механизмы UE 5.9 и рекомендации Epic Games. Отступать от них только при подтверждённом ограничении конкретной версии движка.

<a id="owners"></a>
## 2. Владение и время жизни

| Срок жизни | Авторитетный владелец | Что получают остальные |
|---|---|---|
| Приложение и смена карт | [StalkerMPGameInstance](Source/StalkerMP/StalkerMPGameInstance.cpp) (серверные конфиги, разовый импорт `.cfg`), [StalkerGameUserSettings](Source/StalkerMP/Settings/StalkerGameUserSettings.cpp) (клиентские настройки в `GameUserSettings.ini`), [StalkerSessionSubsystem](Source/StalkerMP/Online/StalkerSessionSubsystem.cpp) (онлайн-сессия) | Изменения настроек через делегаты `UStalkerGameUserSettings`; состояние поиска через `UStalkerSessionSubsystem` |
| Серверный мир | [ZoneGameMode](Source/StalkerMP/GameModes/Zone/Logic/ZoneGameMode.cpp) (загрузка слоёв, запуск мира, допуск игроков) | [BaseGameState](Source/StalkerMP/GameModes/BaseGameState.cpp) реплицирует `ReadyGameplayLayer` и ведёт `PlayerArray` |
| Сутки и погода | [WeatherActor](Source/StalkerMP/Levels/WeatherActor.cpp) | Реплицируемая структура `FWeatherForecast` (ключи, время начала, длительность) |
| Соединение игрока | [BasePlayerController](Source/StalkerMP/GameModes/BasePlayerController.cpp) (ввод, меню, привязка текущего Pawn) | Локальный HUD и уведомления. [DevToolsComponent](Source/StalkerMP/DevTools/DevToolsComponent.cpp) выдаётся сервером |
| Физическое тело | [PlayerCharacter](Source/StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.cpp) (движение, ASC, здоровье, инвентарь, экипировка) | Владельцу — HP и раскладка инвентаря; остальным релевантным — `IsDead` и видимая экипировка |
| Экземпляр предмета | [BaseItem](Source/StalkerMP/Items/BaseItem.cpp) (состояние экземпляра), [InventoryComponent](Source/StalkerMP/Items/InventoryComponent.cpp) (операции размещения) | Актор предмета, состав контейнера и виджеты инвентаря у владельца |

**Правило репликации и UI:** при привязке к объекту нужно подписаться на конкретный экземпляр и сразу прочитать его текущее состояние; при отвязке — снять подписки, таймеры и локальные эффекты. Порядок прихода реплицируемых ссылок (`OnPossessedPawnChanged`, `OnRep_Controller`, `PawnClientRestart`, `GameState`) не фиксирован, поэтому состояние нельзя строить только на разовых событиях.

<a id="flows"></a>
## 3. Основные цепочки

### 3.1. Старт сервера, вход и смена тела
1. [ServerStartLevelGameMode](Source/StalkerMP/GameModes/ServerStartLevel/ServerStartLevelGameMode.cpp) открывает первую карту из конфигурации сервера (`Server_Zone.cfg`).
2. [ZoneGameMode](Source/StalkerMP/GameModes/Zone/Logic/ZoneGameMode.cpp) загружает игровой подуровень `<карта>_BR` (на Develop также `Develop_Test`), подписывается на `OnLevelShown` и на следующем тике вызывает `StartWorld`.
3. `StartWorld` проверяет `BaseGameState`, `BaseLevelDataActor` игрового слоя, единственный `WeatherActor`, спавнеры и регионы, запускает суточный цикл, один раз спавнит лут, выставляет `ReadyGameplayLayer`, публикует сессию и впускает ожидающих игроков из `PendingPlayers`.
4. На клиенте [BaseGameState](Source/StalkerMP/GameModes/BaseGameState.cpp) связывает видимость готового подуровня с [BaseLevelDataActor](Source/StalkerMP/DataClasses/BaseLevelDataActor.cpp), откуда карта и миникарта берут материал карты.
5. [BasePlayerController](Source/StalkerMP/GameModes/BasePlayerController.cpp) и [PlayerCharacter](Source/StalkerMP/Pawns/PlayerCharacter/PlayerCharacter.cpp) сверяют пару `GetPawn()` / `GetController()`, снимают старый HUD и эффекты перед привязкой нового тела. Выход последнего игрока не останавливает таймер мира.
6. [DevToolsComponent](Source/StalkerMP/DevTools/DevToolsComponent.cpp) проверяет права на сервере (выделенный сервер, локальное подключение `127.0.0.1`, флаг `-DevTools`, не Shipping).

### 3.2. Урон, лечение и смерть
- Вся логика изменения HP на сервере проходит через [UHealthComponent](Source/StalkerMP/Health/HealthComponent.cpp) → мгновенные эффекты GAS → [UZoneHealthSet](Source/StalkerMP/Health/ZoneHealthSet.cpp).
- Оружие (`ABaseWeaponItem::Server_OnHit_Implementation`) и урон падения (`APlayerCharacter::Landed`) вызывают `UHealthComponent::TryApplyDamage` напрямую с тегами `Damage.Type.Bullet` / `Damage.Type.Fall`; `AMedicineItem::AfterUse` вызывает `TryHeal`. Реакции на полученный урон (эффект боли у игрока, `UAISense_Damage` и звук боли у NPC) подписаны на серверный делегат `UHealthComponent::OnDamageApplied`.
- При длительном лечении (`BandageItem`, `FirstAidKitItem`) сервер активирует GAS-способность [UZoneGameplayAbility_UseConsumable](Source/StalkerMP/Abilities/ZoneGameplayAbility_UseConsumable.cpp) (`UAbilityTask_WaitDelay`, тег `State.UsingItem`). Спринт (`State.Sprinting`), потеря управления, смерть (`State.Dead`) или смена `InventoryRevision` (через `OnContentsChanged`, включая потерю и возврат предмета) отменяют способность событийно, без поллинга в `Tick()`.
- При первом переходе HP к `0` на сервере срабатывает `OnOutOfHealth` → `APlayerCharacter::Die`: выставляется `IsDead` и тег `State.Dead`, отменяются активные способности, один раз спавнится [ADeadBodyBackpack](Source/StalkerMP/Items/DeadBodyBackpack.cpp) и переносится инвентарь. `OnRep_IsDead` восстанавливает состояние тела у поздних клиентов; звук смерти уходит через `Unreliable` multicast.

<a id="gas"></a>
## 4. Здоровье и Gameplay Ability System

На `APlayerCharacter` используется штатный `UAbilitySystemComponent` (без кастомного подкласса ASC) для здоровья, опасностей и серверных действий игрока:

- **Состав на Pawn (`OwnerActor = AvatarActor = Pawn`):** штатный `UAbilitySystemComponent` (`Mixed` у игрока, `Minimal` у NPC), [UZoneHealthSet](Source/StalkerMP/Health/ZoneHealthSet.h) (`Health`, `MaxHealth`, `Radiation`, `RadiationResistance`, мета-атрибуты `Damage`, `Healing`) и [UHealthComponent](Source/StalkerMP/Health/HealthComponent.h) без `Tick` и собственной репликации.
- **Способности (`Abilities/`):** на сервере в `PostInitializeComponents` выдаются [UZoneGameplayAbility_UseConsumable](Source/StalkerMP/Abilities/ZoneGameplayAbility_UseConsumable.h) (`Ability.UseConsumable`) и [UZoneGameplayAbility_ThrowBolt](Source/StalkerMP/Abilities/ZoneGameplayAbility_ThrowBolt.h) (`Ability.ThrowBolt`) с блокировкой/отменой по тегам `State.Dead`, `State.Sprinting`, `State.UsingItem`.
- **Инициализация:** компоненты создаются как default subobjects в конструкторе. В `PostInitializeComponents` (на сервере) `InitializeHealth` задаёт `MaxHealth` и `Health`. При смене контроллера используется `RefreshAbilityActorInfo`, без повторного `InitAbilityActorInfo` и без сброса HP.
- **Эффекты и теги:** [UZoneDamageEffect и UZoneHealEffect](Source/StalkerMP/Health/ZoneHealthEffects.cpp) — два мгновенных `UGameplayEffect` с `SetByCaller` (`Data.Damage`, `Data.Healing`). `UZoneHealthSet` принимает стандартные и периодические `GameplayEffect`. Общие теги вынесены в [ZoneGameplayTags](Source/StalkerMP/GameplayTags/ZoneGameplayTags.h) (включая `Damage.Type.Bullet` / `Damage.Type.Fall`, `Hazard.*`, `State.*`, `Ability.*`). `UHealthComponent` отклоняет повторный вход, мёртвое тело и неположительные/нечисловые значения и возвращает фактическую дельту.
- **Репликация:** `Health` и `MaxHealth` реплицируются с `COND_OwnerOnly` и `REPNOTIFY_Always`; `IsDead` — всем релевантным клиентам. Виджет [PlayerCharacterUI](Source/StalkerMP/Pawns/PlayerCharacter/PlayerCharacterUI.cpp) защищён от деления на ноль и округляет положительный остаток `< 1` вверх до `1`, а при `IsDead` персонаж возвращает `0`.
- **Нюансы UE 5.9:** `GetAbilitySystemGlobals` сам инициализирует глобальные данные; у успешно применённого `Instant` GE `FActiveGameplayEffectHandle::IsValid()` возвращает `false` (проверять `WasSuccessfullyApplied()` и фактическую дельту); `showdebug abilitysystem` требует `AHUD`, а в Zone `HUDClass = None`.

<a id="items"></a>
## 5. Предметы и инвентарь

Ориентир — [Inventory and Equipment в Lyra](https://dev.epicgames.com/documentation/en-us/unreal-engine/lyra-inventory-and-equipment-in-unreal-engine). Полный переход с `AActor`-предметов на `UPrimaryDataAsset` + лёгкий `FStalkerItemInstance` запланирован **совместно с эвакуацией и сохранением лута** (Шаг 4 [PHASE3.md](PHASE3.md)), чтобы не писать промежуточный сериализатор:

- **Хранение и дельта-репликация:** [FInventoryContents](Source/StalkerMP/Items/InventoryContents.h) объединяет сетку рюкзака и переносимые слоты (`Armor`, `Weapon1`, `Weapon2`). В [UInventoryComponent](Source/StalkerMP/Items/InventoryComponent.cpp) и [ADeadBodyBackpack](Source/StalkerMP/Items/DeadBodyBackpack.cpp) рюкзак реплицируется напрямую через **`FFastArraySerializer` (`FBackpackEntryList`)** с **Push Model** (`DOREPLIFETIME_WITH_PARAMS_FAST` + `MARK_PROPERTY_DIRTY_FROM_NAME`). Постоянный третий слот (`WeaponSlot3Item`) принадлежит телу и не попадает в добычу.
- **Серверные операции:** [UInventoryComponent](Source/StalkerMP/Items/InventoryComponent.cpp) принимает клиентские запросы (`Server_PickupItem`, `Server_MoveItem`, `Server_DropItem`), проверяет состояние тела, дистанцию, тип слота и сетку. `TryPlace` работает на копии раскладки, поэтому при отказе состояние не портится. `TryPickup` возвращает число реально перенесённых единиц и корректно обрабатывает частичные стеки.
- **Владение и репликация:** `ABaseItem::SetHolder` обновляет `Owner` (пустой на земле, персонаж в рюкзаке, контейнер после смерти). Раскладка игрока реплицируется владельцу (`COND_OwnerOnly`), содержимое контейнера смерти — релевантным клиентам. `AFirearmWeaponItem::Ammo` реплицируется с `COND_OwnerOnly` и `Push Model`.
- **Использование и UI:** `FItemUseState` на `APlayerCharacter` реплицирует время старта, длительность и звук текущего длительного действия из `UZoneGameplayAbility_UseConsumable`. [UInventoryUI](Source/StalkerMP/Items/HUD/InventoryUI.cpp) перечитывает доступные источники по изменениям инвентаря, открытого контейнера и предметов рядом.

<a id="world"></a>
## 6. Погода, ввод, баллистика, анимации и сеть

- **Погода, VFX и аудио:** [WeatherTimeline](Source/StalkerMP/Levels/WeatherTimeline.cpp) и [WeatherTypes.h](Source/StalkerMP/Levels/WeatherTypes.h) строят монотонную шкалу секунд с переходом через полночь. Сервер и клиенты вычисляют текущий интервал и `WeatherLerpValue` по компактному реплицируемому `FWeatherForecast` (с Push Model) и `GetServerWorldTimeSeconds()`. Все VFX (дождь, вспышки оружия, Электра, импакты) работают на **Niagara** — плагин `Cascade` отключён. Включён `bUseAudioStreamCaching=True`, звуки выброса предзагружаются асинхронно через `FStreamableManager`.
- **Баллистика и импакты:** [ABulletProjectile](Source/StalkerMP/Items/BulletProjectile.cpp) (`UProjectileMovementComponent`, `bInitialVelocityInLocalSpace = false`) и [UStalkerImpactFXConfig](Source/StalkerMP/Items/ImpactFXConfig.cpp) (`Content/Items/Weapons/VFX/DA_ImpactFXConfig`) мапят все 37 физических поверхностей на 7 лёгких Niagara-систем, звуки попаданий (`Content/Audio/Impacts/`) и декали (`Content/Items/Weapons/Decals/`).
- **Движение и анимации:** [UStalkerCharacterMovementComponent](Source/StalkerMP/Pawns/PlayerCharacter/StalkerCharacterMovementComponent.cpp) пакует 4 флага запросов (`Walk`, `Sprint`, `Forward`, `Aim`) в `FSavedMove_Character::FLAG_Custom_0..3`, не объединяет ходы с разными флагами и восстанавливает текущий ввод после серверной коррекции. Все 5 `UAnimInstance` разделяют сбор POD-снимка в `NativeUpdateAnimation` и вычисления на worker-потоках в `NativeThreadSafeUpdateAnimation`; динамические монтажи кэшируются через [FDynamicMontageCache](Source/StalkerMP/Pawns/DynamicMontageCache.h).
- **Сеть и Push Model:** в `Config/DefaultEngine.ini` включён `net.IsPushModelEnabled=1`; редко меняющиеся реплицируемые свойства (`BaseGameState`, `WeatherActor`, `ZoneBlowoutComponent`, `ZoneYardActor`, `ZoneHazardVolume`, `ZoneReactiveAnomaly`, `BaseItem`, `BaseStackableItem`, `FirearmWeaponItem`, `InventoryComponent`, `DeadBodyBackpack`) используют `DOREPLIFETIME_WITH_PARAMS_FAST` + `MARK_PROPERTY_DIRTY_FROM_NAME`. Косметические мультикасты (выстрелы, импакты, звуки, гром, смерть) переведены на `Unreliable`.
- **Ввод, UI и настройки:** [StalkerInputConfig](Source/StalkerMP/Input/StalkerInputConfig.h) (`Content/Input/DA_StalkerInputConfig`) объединяет Enhanced Input Mapping Contexts (`IMC_Core`, `IMC_Movement`, `IMC_Character`, `IMC_Spectator`, `IMC_DevTools`) и Input Actions, а пользовательские бинды (Primary + Secondary) хранятся в `UEnhancedInputUserSettings` (открытие меню не перезаписывает конфиг; при первом запуске выполняется разовый импорт из `Controls.cfg`). [StalkerGameUserSettings](Source/StalkerMP/Settings/StalkerGameUserSettings.h) хранит настройки графики, звука, интерфейса и чувствительности мыши в `GameUserSettings.ini`. Переключение игрового и UI-ввода идёт через `UCommonUIActionRouterBase::SetActiveUIInputConfig()`.
- **Онлайн-сессия:** [UStalkerSessionSubsystem](Source/StalkerMP/Online/StalkerSessionSubsystem.cpp) (`UGameInstanceSubsystem`) изолирует работу с `IOnlineSession` (публикация, поиск, отмена, подключение) в пределах своего `GameInstance`.

<a id="next"></a>
## 7. Ориентиры развития (без преждевременных абстракций)

- **Реализованные подсистемы Фаз 2–3 (`Develop_Prototype`):**
  - `Hazards/` ([ZoneHazardVolume](Source/StalkerMP/Hazards/ZoneHazardVolume.cpp), [ZoneReactiveAnomaly](Source/StalkerMP/Hazards/ZoneReactiveAnomaly.cpp), [ZoneBoltActor](Source/StalkerMP/Hazards/ZoneBoltActor.cpp), [ZoneHazardEffects](Source/StalkerMP/Hazards/ZoneHazardEffects.cpp), [ZoneHazardNavigation](Source/StalkerMP/Hazards/ZoneHazardNavigation.cpp)) — накопление радиации с расчётом `RadiationResistance` через `UGameplayEffectExecutionCalculation`, лучевая болезнь с естественным спадом, антирад (`AMedicineItem::RadiationRemoval`), пассивный `GameplayEffect` экипированной брони (`AArmorItem`), реактивные аномалии (`Ready → Triggered → Cooldown`) с разрядкой болтом (`ThrowBolt`, клавиша `6`) и `NavArea`/`NavigationQueryFilter` для обхода опасных зон.
  - `NPC/` ([ZoneNPCCharacter](Source/StalkerMP/NPC/ZoneNPCCharacter.cpp), [ZoneNPCController](Source/StalkerMP/NPC/ZoneNPCController.cpp), [ZoneNPCStateTreeTasks](Source/StalkerMP/NPC/ZoneNPCStateTreeTasks.cpp), [ZoneShelterActor](Source/StalkerMP/NPC/ZoneShelterActor.cpp)) — серверный NPC с GAS-здоровьем, `UAIPerceptionComponent` (Sight/Hearing/Damage со стимулами от выстрелов, разрядки аномалий и урона), `UStateTreeAIComponent` + C++ условиями/задачами (`Выброс > Угроза > Покой`) и укрытием со слотами.
  - `WorldEvents/` ([ZoneBlowoutComponent](Source/StalkerMP/WorldEvents/ZoneBlowoutComponent.cpp), [ZoneYardActor](Source/StalkerMP/WorldEvents/ZoneYardActor.cpp)) — управляемый выброс с репликацией фаз, переключением вариантов двора (включая реактивные аномалии) и наложением спецпогоды `blowout_day` / `blowout_night` через `WeatherActor`.
- **Дальнейшее развитие:** наполнение мира контентом и ассетами (в т.ч. импорт из исходников), перенос систем на Затон, оффлайн-симуляция стай, эвакуация и сохранение добычи **совместно с Lyra-разделением инвентаря** (`UPrimaryDataAsset` + `FStalkerItemInstance`, отложенный Шаг 4 в [PHASE3.md](PHASE3.md)).
- **Новые абстракции и оптимизации** (`IInteractable`, реплицируемые подобъекты предметов, `SmartObjects`, `Mass Entity`, World Partition) вводить только по конкретной задаче или после замера узкого места. Завершённый план первого прототипа — в [PHASE2.md](PHASE2.md).

<a id="test-tools"></a>
## 8. Инструменты тестирования

- **Unreal Automation и CQTest** (`Source/StalkerMP/Tests/`, 51 тест): `bForceIncludeTestsFolder = true`, код ограничен `WITH_DEV_AUTOMATION_TESTS` (сетевые PIE-тесты CQTest — дополнительно `WITH_EDITOR`).
  - Локальные проверки: `HealthTest`, `AbilityTest`, `InventoryTest`, `ItemInitializationTest`, `BallisticsTest`, `AnimationTest`, `CharacterMovementTest`, `ControlBindingTest`, `VideoSettingsTest`, `WeatherTimelineTest`, `HazardTest`, `NPCTest`, `WorldEventsTest`.
  - Сетевые PIE-тесты (выделенный сервер + 2 клиента): [HealthNetworkTest.cpp](Source/StalkerMP/Tests/HealthNetworkTest.cpp) и [InventoryNetworkTest.cpp](Source/StalkerMP/Tests/InventoryNetworkTest.cpp).
- **Gauntlet** ([Tools/Tests/Gauntlet/Zone.cs](Tools/Tests/Gauntlet/Zone.cs), запуск через [TestMultiplayer.ps1](Tools/Tests/TestMultiplayer.ps1)): поднимает выделенный сервер и двух клиентов в отдельных процессах (`RunUnreal -build=editor`). Проверяет загрузку подуровня, один `Zone ready` с лутом при нуле игроков, смену прогноза до входа, последовательное подключение двух клиентов, `PlayerArray`, материал карты и продвижение интервалов погоды.
  - `-EarlyJoin` проверяет вход первого клиента во время запуска мира (флаг `-ZoneTestEarlyJoin` под `WITH_DEV_AUTOMATION_TESTS`).
  - `-ProfileSeconds N` снимает `Server.csv` и `Server.utrace` для Unreal Insights.

<a id="checks"></a>
## 9. Проверки после изменений

Полная автоматическая цепочка (`Build.bat StalkerMPEditor` → `CompileAllBlueprints` → `Automation RunTests StalkerMP` → `TestMultiplayer.ps1` на Develop, Zaton и `-EarlyJoin`) приведена в [README.md](README.md#проверка-изменений-архитектуры).

Ручные проверки с графикой, которые не покрываются автоматикой:

1. **Blueprint после сборки C++:** открыть `PlayerCharacterBP` (унаследованный `CharMoveComp` имеет класс `UStalkerCharacterMovementComponent`, настройки движения на месте) и `PlayerCharacterUIBP` (`ProgressBar_LongAction` и привязки без ошибок).
2. **Лечение и урон (`Zone Develop`):** урон падения, бинт/аптечка, отмена лечения спринтом (в т.ч. при старте на бегу с сетевой задержкой), попытка лечения при полном HP.
3. **Смена тела, UI и инвентарь (`Zone Develop (2 Clients)`):**
   - переключение персонаж ↔ наблюдатель через **P** с открытым инвентарём и включённым фонарём (гаснет старый свет, не дублируется HUD, сбрасывается зум);
   - одновременный подбор одной вещи, перенос/выброс, смерть владельца и лутание `DeadBodyBackpack` вторым игроком.
4. **Погода и права (`Zone Develop` / `-NoDevTools`):** перевод времени через полночь в **P** (с длительностью 0 и 1 с), отказ в Dev Tools при запуске с `-NoDevTools`.
5. **Ввод и меню:** смена второй клавиши в настройках, снятие привязки повторным выбором, перезапуск клиента (открытие меню не сбрасывает бинды); поиск/отмена/подключение в главном меню.
