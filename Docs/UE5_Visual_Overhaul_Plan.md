# План обновления графики Затона на нативном UE 5.9

## Цель и философия

Не портировать X-Ray рендер 1-в-1 и не «чинить» устаревшие UE4-костыли.
**Зов Припяти (и CoP EE)** используется только как источник арт-дирекшена, планировки локаций, силуэтов, цветовой палитры погоды/выброса, базовых текстур и звуков.
**Небо, свет, отражения, сглаживание, материалы земли/воды и растительность** строятся нативно на возможностях **Unreal Engine 5.9**.

---

## Жёсткие ограничения (что НЕ делать)

1. **Не чинить `SkyMesh` с 512×512 кубмапами** и не пытаться импортировать BC7 sky DDS из CoP EE.
2. **Не включать `Nanite` глобально** и **не мигрировать на `World Partition`** на первых этапах — это не даст визуального прорыва на низкополигональных мешах 2009 года, но сломает/усложнит 9 подуровней и 25 HLOD.
3. **Не менять `r.DistanceCullToSphereEdge=0`** и не пересобирать HLOD без отдельной необходимости.
4. **Не хардкодить `-graphicsadapter=0`** в `Tools/ZatonBenchmark/Run.ps1` и не оставлять в `Tools/` одноразовые Python-скрипты с абсолютными путями.
5. **Не ломать сетевую репликацию погоды** (`AWeatherActor::Forecast`, `WeatherTimeline`, `ZoneGameMode`, `Zaton_BR`).
6. Все текстовые и markdown-файлы записывать строго в **UTF-8**.
7. Идти **строго по этапам**: не переходить к Этапу 2, пока не пройден и не подтверждён скриншотами и тестами Этап 1.

---

## Шаг 0. Подготовка рабочей копии

1. Убедиться, что Unreal Editor закрыт (иначе git не сможет перезаписать `.umap` / `.uasset`).
2. Откатить экспериментальные правки карты и скайбокса:
   ```powershell
   git checkout -- Content/Levels/StalkerLevels/Level_Zaton/Zaton.umap Content/Levels/StalkerLevels/Level_Zaton/Zaton_BuiltData.uasset Content/Levels/Weather/WeatherActorBP.uasset
   ```
3. Проверить 21 обновлённую текстуру в `Content/Levels/StalkerLevels/Textures/detail/detail_*.uasset`:
   - убедиться, что среди них нет линейных карт (normal/bump/mask), которым `sRGB=True` сломал бы отображение;
   - если все 21 — diffuse/detail albedo, их можно оставить.
4. Базовая точка для сравнения скриншотов и FPS: `Saved/ZatonBenchmark/20261215-011805-15120` (panorama / flight / interior).

---

## Этап 1. Нативное небо, атмосфера, свет и постпроцесс UE 5.9 (главный приоритет)

Этот этап даёт ~70% всего визуального скачка без переделки контента карты.

### 1.1. Конфигурация рендера (`Config/DefaultEngine.ini` и `Config/DefaultScalability.ini`)

В `Config/DefaultEngine.ini` (`[/Script/Engine.RendererSettings]`):
- `r.AntiAliasingMethod=4` — переключиться с FXAA (`1`) на **TSR** (`4`), чтобы убрать алиасинг и «кашу» на листве, кустах и проводах.
- `r.DynamicGlobalIlluminationMethod=1` — включить **Lumen GI** (масштабируется через `DefaultScalability.ini`).
- `r.ReflectionMethod=1` — включить **Lumen Reflections** (масштабируется через `DefaultScalability.ini`).
- `r.DefaultFeature.AutoExposure=True` — включить адаптацию экспозиции (с узким, контролируемым диапазоном в `PostProcessVolume`).
- `r.GenerateMeshDistanceFields=True` — уже включён, сохранить (нужен для Lumen Software Ray Tracing и DFAO).
- `r.Shadow.Virtual.Enable=0` и `r.Nanite.ProjectEnabled=False` — **оставить выключенными** на Этапе 1 (CSM + Distance Field Shadows уже работают и не просаживают производительность на non-Nanite листве; VSM проверять отдельно позже).

В `Config/DefaultScalability.ini`:
- **Убрать** устаревшее `ShowFlag.ScreenSpaceReflections 0` из `[EffectsQuality@2]`, `[EffectsQuality@3]`, `[EffectsQuality@Cine]`.
- Добавить секции UE5 `[GlobalIlluminationQuality@0..3]` и `[ReflectionQuality@0..3]`:
  - `@0` (Low): `r.DynamicGlobalIlluminationMethod=0`, `r.ReflectionMethod=0`, `r.VolumetricCloud=0`, `r.VolumetricFog=0`.
  - `@1` (Medium): `r.DynamicGlobalIlluminationMethod=0`, `r.ReflectionMethod=2` (SSR), `r.VolumetricCloud=0`, `r.VolumetricFog=0`.
  - `@2` (High): `r.DynamicGlobalIlluminationMethod=1`, `r.ReflectionMethod=1`, `r.Lumen.HardwareRayTracing=0`, `r.VolumetricCloud=1`, `r.VolumetricFog=1`.
  - `@3` (Epic) / `@Cine`: полный Lumen Software Ray Tracing + Volumetric Clouds + Volumetric Fog.
- Проверить `[TextureQuality@2]` и `@3`: на High/Epic не должно быть искусственного замыливания через `r.Streaming.MipBias=1` / `r.MipMapLODBias=1`.

### 1.2. Перевод `AWeatherActor` на UE 5.9 Atmosphere

Файлы: `Source/StalkerMP/Levels/WeatherActor.h`, `Source/StalkerMP/Levels/WeatherActor.cpp`, `Content/Levels/Weather/WeatherActorBP.uasset`.

**Не ломать:**
- структуру `FWeatherTimeOfDayData`, `FWeatherForecast`, `Weathers` и `SpecialWeathers` в `WeatherActorBP` (существующие таблицы погоды остаются источником расписания, углов солнца, цветов, влажности, ветра и дождя);
- серверную репликацию и `WeatherTimeline`.

**Что сделать:**
1. Добавить в `AWeatherActor` стандартные компоненты UE5:
   - `USkyAtmosphereComponent* SkyAtmosphere`
   - `UVolumetricCloudComponent* VolumetricCloud`
2. Для `VolumetricCloud` использовать копию стандартного материала движка (`/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst` -> `/Game/Levels/Weather/M_StalkerVolumetricCloud` или MI от него) с управляемыми параметрами покрытия/плотности/цвета/ветра. Не писать тяжёлый кастомный raymarcher с нуля.
3. Настроить `SunLight` (`UDirectionalLightComponent`):
   - `SetAtmosphereSunLight(true)`, `SetAtmosphereSunLightIndex(0)`.
   - `bCastCloudShadows = true` (для живых теней от облаков на Затоне).
   - Добавить аккуратный маппинг интенсивности/цвета из старых UE4-значений (`SunLightIntensity` ~ 2.0) в физическую шкалу `SkyAtmosphere` (ориентир: ~6–10 lux в ясный полдень, мягкое снижение на рассвете/закате и при пасмурной погоде, аккуратный лунный свет ночью).
4. Настроить `SkyLight` (`USkyLightComponent`):
   - `bRealTimeCapture = true`, `SourceType = ESkyLightSourceType::SLS_CapturedScene`.
   - `CastShadows = true` (для корректного затенения интерьеров).
   - Нормализовать `SkyLightIntensity` под `bRealTimeCapture` (ориентир: `0.6–1.2`, без пересвета от старых значений `20.0` из `WeatherTypes.h`!).
5. Отключить старый `SkyMesh` при активной UE5-атмосфере (`SetVisibility(false)`, `SetHiddenInGame(true)`). Можно оставить `UPROPERTY(EditDefaultsOnly) bool bUseLegacySkyMesh = false;` для быстрого отката/сравнения.
6. Настроить `ExponentialHeightFog`:
   - Включить `bEnableVolumetricFog = true` (масштабируется по качеству).
   - Согласовать плотность и цвет тумана с `SkyAtmosphere` Aerial Perspective, чтобы дальние холмы и горизонт растворялись естественно, а не превращались в плоскую бежевую стену.
   - При дожде/тумане (`drizzle`, `rainy`, `thunder`, `light_fog`, `heavy_fog`) увеличивать плотность облаков и тумана, снижать прямой свет солнца.
   - При выбросе (`blowout*`) плавно смещать `SkyAtmosphere` (tint/scattering), цвет облаков и тумана в характерную багрово-оранжевую палитру выброса ЗП.

### 1.3. `PostProcessVolume` и горизонт на `Zaton.umap`

1. Настроить на `Zaton.umap` один `Unbound PostProcessVolume`:
   - **Auto Exposure:** `Histogram`, узкий диапазон `MinEV100` / `MaxEV100` (ориентир `0.0`..`3.5`, подобрать по скриншотам так, чтобы в 12:00 на улице не было пересвета, а интерьер «Скадовска» был объёмным и читаемым без чёрного потолка).
   - **Color Grading:** сдержанная сталкерская палитра (лёгкая десатурация `~0.88–0.92`, без «кислотного UE-дефолта»).
   - **Bloom:** мягкий, сдержанный (`0.3–0.5`).
   - **Ambient Occlusion / Lumen:** стандартные настройки UE 5.9 без агрессивных артефактов.
2. **Горизонт:** после включения `SkyAtmosphere` + `ExponentialHeightFog` проверить панорамный скриншот (`ScreenShot00000.png`). Если с высокой камеры всё ещё виден обрыв карты в пустоту ниже линии горизонта, добавить простой статичный **horizon skirt** (низкополигональное кольцо дальнего рельефа вокруг границ Затона, `NoCollision`, `CastShadow=false`), плавно уходящее в туман.

### 1.4. Приёмка Этапа 1 (обязательно перед любыми дальнейшими шагами)

1. Сборка `StalkerMPEditor` — 0 ошибок.
2. `UnrealEditor-Cmd.exe StalkerMP.uproject -run=CompileAllBlueprints -IgnoreFolder=/Engine -unattended -NoSteam -NullRHI` — 0 ошибок, 0 failed loads.
3. `Tools/Tests/TestMultiplayer.ps1 -Map Zaton` — `Passed` (сервер + клиенты, репликация погоды и загрузка `Zaton_BR`).
4. `Tools/ZatonBenchmark/Run.ps1` — прогнать бенчмарк, сравнить все 3 скриншота (`panorama`, `flight`, `interior`) с baseline `Saved/ZatonBenchmark/20261215-011805-15120`:
   - нет бежевой полосы и швов на горизонте;
   - интерьер «Скадовска» имеет мягкий отражённый свет (Lumen GI), потолок не провален в абсолютную черноту;
   - листва и провода чистые (TSR вместо FXAA);
   - FPS и p95 зафиксированы в отчёте, нет неконтролируемого падения памяти/производительности.

---

## Этап 2. Мастер-материалы и вода (после ревью Этапа 1)

Почти вся карта использует всего 3 мастер-материала в `Content/BaseMaterials/StalkerMaterials/`:
1. **`StalkerTerrainMaterial`:**
   - оставить `terrain_zaton_mask` как карту весов биомов (трава / грязь / песок / асфальт / болото);
   - собрать полноценные UE5 PBR-слои (Albedo + Normal + Roughness) с **Distance Blend** и **World-Aligned Macro Variation** (чёткая земля вблизи, отсутствие мыла и тайлинга вдали — решает проблему `terrain_zaton` 2048×2048 без поиска несуществующего HD-файла в CoP EE).
2. **`StalkerMaterial`:**
   - откалибровать Roughness / Specular под PBR (убрать картонно-плоский вид и резкие пятна);
   - добавить тонкую world-aligned макро-вариацию грязи/цвета;
   - доработать реакцию на `Wetness` из `WorldMaterialParameters` (потемнение альбедо и снижение roughness в дождь, красиво работающее с Lumen Reflections).
3. **Вода Затона:**
   - перевести реку и болота Затона на стандартный UE5 **Single Layer Water** (мутное поглощение глубины, преломление, рябь от ветра, отражения Lumen/SSR).

---

## Этап 3. Растительность, локальный свет в POI и Niagara (после ревью Этапа 2)

1. **Растительность:** заменить 5–8 ключевых видов деревьев/кустов 2009 года (берёза, сосна, ольха, сухостой, куст, камыш) на современные UE5-ассеты с Subsurface Scattering и ветром (WPO с отключением на дальних LOD).
2. **Процедурная трава и камыш:** настроить Foliage / PCG по маске `terrain_zaton_mask` для болот и полей Затона.
3. **Точечный свет в POI:** расставить тёплые источники света внутри «Скадовска», Шевченко, Лесничества и др. (тёплый интерьер на фоне холодной Зоны + Volumetric Fog).
4. **Дождь на Niagara:** заменить устаревший `UParticleSystemComponent` (Cascade) в `AWeatherActor` на Niagara.
5. **Точечный Nanite / VSM:** рассматривать только после появления новых высокополигональных ассетов и отдельного профилирования `stat gpu`.

---

## Рабочий процесс для AI-агентов в UE 5.9 (Live `unreal-mcp`)

В UE 5.9.0 (`CL 61469031`) встроены и используются нативные плагины `ModelContextProtocol` + `AllToolsets` (MCP-сервер `unreal-mcp` на `http://127.0.0.1:8000/mcp`).

1. **Для всех визуальных правок, материалов, света, карт, PCG и Niagara — держать `StalkerMP.uproject` открытым в UE 5.9 и работать через `unreal-mcp`:**
   - Перед любыми изменениями проверить открытый проект (`StalkerMP`) и нужную карту (`/Game/Levels/StalkerLevels/Level_Zaton/Zaton`).
   - **`SceneCaptureToolset.SceneCaptureToolset.CaptureEditorViewport`** — основной инструмент визуальной проверки. Делает скриншоты с любой заданной позы (`captureTransform`) за **~0.3–1 сек** прямо из вьюпорта (без cook, pak и перезапуска игры).
   - **`EditorToolset`** — работа со сценой, акторами, светом, материалами и уровнями с живым контролем результата.
   - **`PCGToolset`** — сборка и настройка PCG-графов (`PCG_ZatonGrassAndReeds`).
   - **`NiagaraToolsets`** — нативная настройка стека и пользовательских параметров Niagara (`NS_StalkerRain`).
   - **`LiveCodingToolset`** — компиляция правок `.cpp` без закрытия Unreal Editor и без разрыва MCP-соединения. Закрывать редактор нужно только при изменении `.h` (`UPROPERTY`/`UFUNCTION`), `.Build.cs` или `Config/DefaultEngine.ini` (`r.AllowStaticLighting`).
   - **`PerfToolset`** — профилирование GPU, памяти и `stat` в открытом редакторе.
2. **От чего отказались в повседневных итерациях:**
   - Не писать одноразовые headless Python-скрипты (`UnrealEditor-Cmd.exe -ExecutePythonScript`) для правок материалов, света, Niagara и PCG — использовать нативные тулсеты `unreal-mcp`.
   - Не гонять `Tools/ZatonBenchmark/Run.ps1` (или `PackageGame.ps1` + `QuickShot.ps1`) на каждую мелкую визуальную правку. `Tools/ZatonBenchmark/Run.ps1` использовать **только на приёмке крупных этапов** для официального замера FPS / p95 / RAM в собранном клиенте.
   - `Tools/ZatonBenchmark/QuickShot.ps1` (с флагами `-BuildGame`, `-VisualShot`, `-Weather <type>`) оставлен как быстрый (~50 сек) способ проверить packaged-рендер, погоду и `BeginPlay`-атмосферу без полного 3-прогонного бенчмарка.

---

## Текущий статус (что уже выполнено в `master`)

Базовый ориентир (baseline, UE4-картинка): `Saved/ZatonBenchmark/20261215-011805-15120` (389–448 FPS, FXAA, без GI/отражений/AutoExposure).

- **Этап 1 (`44db9a8f`) — ГОТОВО:**
  - `Config/DefaultEngine.ini` + `Config/DefaultScalability.ini`: TSR (`r.AntiAliasingMethod=4`), Lumen Software RT GI & Reflections, `AutoExposure` (`ExtendDefaultLuminanceRange=True`), `r.SupportSkyAtmosphereAffectsHeightFog=True`, штатное масштабирование UE 5.9 (`r.Lumen.DiffuseIndirect.Allow`, `r.VolumetricCloud`, `TextureQuality@2 MipBias=0`, удалены `ShowFlag.ScreenSpaceReflections 0`). Nanite и VSM выключены, `r.DistanceCullToSphereEdge=0` сохранён.
  - `AWeatherActor` (`WeatherActor.h/.cpp`): нативный `USkyAtmosphereComponent` (создаётся в `BeginPlay`), `UVolumetricCloudComponent`, `SkyLight` (`bRealTimeCapture=true`, `CastShadows=true`, `MinOcclusion=0.2`), `ExponentialHeightFog` с `VolumetricFog`, `AtmospherePostProcess` (`Histogram`, EV100 `-2.0..3.0`, `LumenSkylightLeaking=0.08`, `LumenFullSkylightLeakingDistance=600`, `LumenDiffuseColorBoost=1.25`). Старый `SkyMesh` скрыт по умолчанию.
  - `VideoSettings.h` + `BasePlayerController.cpp`: TSR по умолчанию (маппинг `2 -> 4`, меню настроек не сломано).
- **DevTools-меню на `P` (`6a63bd3`) — ГОТОВО:**
  - Новая расширяемая C++ Slate-панель (`DevToolsPanel.h/.cpp`, `DevToolsComponent.h/.cpp`): живой статус (время, погода, выброс), пресеты времени (`05:30 / 09:00 / 12:00 / 17:30 / 20:30 / 00:00`, `+15m/+1h/+3h/+6h`, слайдеры), переключение погоды в 1 клик, выброс, респавн. `TestMenuUIBP` сохранён и компилируется без ошибок.
- **Этап 2 (`2016741`, `1a70a359`) — ГОТОВО (~145–152 FPS, p95 ~7.3–7.5 ms):**
  - `StalkerTerrainMaterial.uasset`: Distance Blend (1500–8000 см), World-Aligned Macro Variation, матовый PBR Roughness (`0.78–0.92`) и `Wetness` (затемнение + снижение roughness до `0.22`).
  - `StalkerMaterial.uasset`: World-Aligned Macro Variation (`0.90..1.08`), roughness breakup (`±0.06`), реакция на `Wetness`.
  - Вода Затона (`M_PondScum_Cheaper` + `water_water_Mat`, `water_ryaska1_Mat`, `water_ryska_Mat`): переведена на нативный UE 5.9 `Single Layer Water` (`BLEND_Opaque`, `MSM_SingleLayerWater`, анимированная рябь от `WindIntensity`, тёмная мутная палитра болот).
- **Этап 3.1–3.4 (`0dc22b9b`, `606e955c` + текущий коммит) — ГОТОВО:**
  - Починен провал пасмурной/дождливой/туманной погоды в чёрную ночь днём; дефолтный пул сокращён до 5 отлаженных типов (`clear,partly,cloudy,rainy,heavy_fog` + `blowout*`).
  - `StalkerFoliageMaterial` и `StalkerFoliageMaterial_Simple`: тёплый `Subsurface Scattering`, world-space вариация, реакция на `Wetness` и плавное отключение ветрового WPO на дистанции.
  - Тёплый локальный свет (2900K, `Lumens`, белый `LightColor`) в «Скадовске» (7 ламп), «Шевченко» (4) и на Лесопилке (4) в папке `Lighting/POI_Lights` на `Zaton.umap`.
  - Создан и настроен через `NiagaraToolsets` нативный дождь `/Game/Levels/Weather/NS_StalkerRain` (`User.RainSpawnRate`, `User.RainVelocity`, `User.RainColor`, вертикальные капли `-2200`).
  - Создан базовый PCG-граф `/Game/Levels/StalkerLevels/PCG/PCG_ZatonGrassAndReeds` (камыш `trees_kamysh_0`, cull `3500–8500`) и доведена тёмная мутная вода в `M_PondScum_Cheaper`.
  - В `QuickShot.ps1` / `ZatonBenchmark.cpp` добавлены ракурсы `-VisualShot` (панорама, «Скадовск» у воды, просторный главный зал «Скадовска») и `-Weather <type>`.

---

## Следующие шаги (для продолжения работы)

1. **Убрать статическое освещение глобально (`r.AllowStaticLighting=False`):**
   - Добавить `r.AllowStaticLighting=False` в `Config/DefaultEngine.ini` (`[/Script/Engine.RendererSettings]`) — уберёт красную надпись `LIGHTING NEEDS TO BE REBUILT (2,010 objects)` на `Zaton`, `Develop` и в меню, сократит пермутации шейдеров и освободит VRAM от старых UE4-лайтмапов.
   - После этого можно вернуть `USkyAtmosphereComponent` прямо в конструктор `AWeatherActor` (без краша `MapBuildData.cpp:972`), чтобы нативное небо с облаками было видно и в самом вьюпорте Unreal Editor, а не только в Play/PIE.
2. **Разобраться со 115 старыми HLOD на Затоне (`HLOD CLUSTERS NEED TO BE REBUILT`):**
   - Выбрать по замеру `Tools/ZatonBenchmark/Run.ps1`: либо один раз пересобрать HLOD в UE 5.9 после окончания правок геометрии/растительности, либо проверить отключение устаревших UE4 HLOD на современном железе.
3. **Окончательно убрать серую полосу горизонта на панораме `(0, 0, 9000)`:**
   - В открытом редакторе (или PIE с активным `SkyAtmosphere`) выяснить точный источник светло-серой полосы ниже линии горизонта (фон/fog/высота `HorizonSkirt_Zaton`) и закрыть её.
4. **Масштабировать процедурную 3D-траву и камыш по всему Затону (`PCG_ZatonGrassAndReeds`):**
   - Подключить плотную 3D-траву на холмах/полях и камыш вдоль берегов болот по маске `terrain_zaton_mask` / высоте берега с жёсткими cull-дистанциями и без теней на мелкой траве; проверить нагрузку через `PerfToolset`.
5. **Точечная замена 5–8 базовых моделей деревьев/кустов 2009 года:**
   - Заменить самые заметные старые кроны-карточки (берёза, сосна, тополь, сухостой, куст) на объёмные UE5-меши.
6. **Финальная приёмка всего визуального апдейта:**
   - Полная цепочка по `AGENTS.md`: `CompileAllBlueprints -IgnoreFolder=/Engine`, все тесты `StalkerMP`, `TestMultiplayer.ps1 -Map Zaton` (и `Develop` + `-EarlyJoin`), и один финальный официальный `Tools/ZatonBenchmark/Run.ps1` (3 прогона) для сравнения FPS / p95 / RAM с baseline `20261215-011805-15120`.
