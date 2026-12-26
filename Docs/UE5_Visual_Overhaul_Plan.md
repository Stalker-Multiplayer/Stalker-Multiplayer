# Обновление графики Затона на нативном UE 5.9 — итоги и бэклог

## Принятые принципы

- **Зов Припяти (и CoP EE)** используется как источник арт-дирекшена, планировки, силуэтов, палитры погоды/выброса, базовых текстур и звуков; рендер (небо, свет, отражения, сглаживание, вода, материалы и процедурная трава) строится нативно на **UE 5.9**.
- `r.DistanceCullToSphereEdge=0`, `r.Nanite.ProjectEnabled=False`, `r.Shadow.Virtual.Enable=0` и 9 секторных подуровней Затона сохранены; `World Partition` отложен.
- Сетевая репликация погоды (`AWeatherActor::Forecast`, `WeatherTimeline`, `ZoneGameMode`, `Zaton_BR`) сохранена.

## Что реализовано (UE 5.9)

- **Рендер и масштабирование (`Config/DefaultEngine.ini`, `Config/DefaultScalability.ini`):**
  - TSR (`r.AntiAliasingMethod=4` — штатный дефолт UE 5.9, управляемый из `UStalkerGameUserSettings` без блокировки `SetByProjectSetting`), Lumen Software RT GI & Reflections, `AutoExposure` (`ExtendDefaultLuminanceRange=True`), `r.SupportSkyAtmosphereAffectsHeightFog=True`, `r.AllowStaticLighting=False`, `r.HLOD.MaximumLevel=0`.
  - В `UStalkerGameUserSettings` / `VideoSettingsUI` TSR включён по умолчанию без поломки меню настроек.
- **Атмосфера, погода и VFX (`AWeatherActor`, `DA_ImpactFXConfig`):**
  - Нативные `USkyAtmosphereComponent` (создаётся через `EnsureUE5Atmosphere()` в `OnConstruction` и `BeginPlay` — работает во вьюпорте редактора и в игре без краша `MapBuildData.cpp:972`), `UVolumetricCloudComponent`, `SkyLight` (`bRealTimeCapture=true`), `ExponentialHeightFog` с `VolumetricFog`, `AtmospherePostProcess`, дождь на Niagara (`/Game/Levels/Weather/NS_StalkerRain`).
  - Полностью выпилен `Cascade` (плагин отключён в `StalkerMP.uproject`, удалён `Content/BallisticsVFX/` на ~195 МБ): дождь, вспышки выстрелов (7 стволов), Электра и все 7 групп импактов переведены на лёгкие UE 5.9 Niagara-системы.
  - Дефолтный пул погоды: `clear,partly,cloudy,rainy,heavy_fog` (+ `blowout*`), исправлена дневная яркость пасмурной/дождливой/туманной погоды.
- **Материалы и вода:**
  - `StalkerTerrainMaterial`: Distance Blend (`1500–8000` см), World-Aligned Macro Variation, PBR Roughness (`0.78–0.92`) и `Wetness`.
  - `StalkerMaterial`: макро-вариация, roughness breakup и `Wetness`.
  - `StalkerFoliageMaterial` / `_Simple`: тёплый Subsurface Scattering, world-space вариация, `Wetness` и затухание ветрового WPO на дистанции.
  - Вода Затона (`M_PondScum_Cheaper` и др.): нативный `Single Layer Water` с анимированной рябью от `WindIntensity`.
- **Карта Затон, свет, горизонт, PCG и HLOD:**
  - Тёплое локальное освещение (`2900K`) в «Скадовске» (7), «Шевченко» (4) и на Лесопилке (4) в `Lighting/POI_Lights`.
  - `HorizonSkirt_Zaton` (`/Engine/BasicShapes/Plane` на `Z=-1500`, scale `(20000, 20000, 1)`, `M_HorizonSkirt_Zaton`): закрывает пустоту ниже линии горизонта на панораме `(0, 0, 9000)`.
  - `PCG_ZatonGrassAndReeds`: проекция на Static Mesh террейн (`WorldRayHitQuery`, `Normal.Z >= 0.75`), **4 489** инстансов камыша (`Z: -730..-350`, cull `3500/8500`) и **13 637** инстансов 3D-травы (`Z > -350`, cull `1500/4500`), без теней и коллизий.
  - 115 устаревших UE4 `ALODActor` удалены с 9 секторных подуровней (`0 unbuilt`), благодаря чему дальние лужи перестали подменяться чёрными прокси и рендерятся через `Single Layer Water`.
- **DevTools:** C++ Slate-панель на `P` (`DevToolsPanel`, `DevToolsComponent`) с управлением временем, погодой, выбросом и респавном.

## Замеры и приёмка (`20261223-002749-13396`, RX 7900 XTX, 1080p)

- `CompileAllBlueprints -IgnoreFolder=/Engine`: `0 errors, 0 warnings, 0 failed loads`.
- Официальный 3-прогонный `Tools/ZatonBenchmark/Run.ps1` (до оптимизации `20261222-001617-12332` → после `20261223-002749-13396` vs UE4 baseline `20261215-011805-15120`):

| Сцена | Baseline FPS | UE 5.9 (до) | UE 5.9 (после) | p95 (ms) | Render / GPU (ms) | RAM (MiB) | Worst (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| **panorama** | 368.3 | 151.7 | **220.3** (+45%) | **5.121** | 3.473 / 3.384 | 2234 | 9.223 |
| **flight** | 420.8 | 151.8 | **234.7** (+55%) | **4.991** | 3.131 / 3.304 | 2242 | 9.515 |
| **interior** | 369.6 | 156.7 | **241.5** (+54%) | **4.684** | 2.922 / 3.393 | 2246 | 7.740 |

- Выполненные оптимизации (по трассам Unreal Insights и стандартам UE 5.9):
  - `Config/DefaultScalability.ini` очищен от устаревшего UE4-копипаста (работают штатные пресеты UE 5.9 `BaseScalability.ini`; `r.VolumetricCloud.ShadowMap=0` на High `@2`, `Lumen GI` и облака отключены на Medium `@1`).
  - `Config/DefaultEngine.ini` / `Config/DefaultGame.ini`: включены `r.HZBOcclusion=1`, `r.PSOPrecache.ProxyCreationStrategy=1`, `bShareMaterialShaderCode=True`, `bSharedMaterialNativeLibraries=True`.
  - `BasePlayerController.cpp`: `sg.GlobalIlluminationQuality` и `sg.ReflectionQuality` синхронизируются с `EffectsQuality` (не зависают на Epic `3`).
  - `AWeatherActor` / `WeatherActorBP`: кэширование обновлений атмосферы/света/тумана, оптимизация параметров `VolumetricCloud`, полностью выпилены устаревшие UE4 `SkyMesh`, `SkyCubemap` (`SkyTextures/`, 142 ассета), `BaseSkyMaterial`, `RainParticleSystem` (Cascade) и `RainDepthCaptureComponent2D` / `RainDepthTexture`.

## Рабочий процесс в UE 5.9 (`unreal-mcp`)

- Для визуальных правок, материалов, света, PCG и Niagara держать `StalkerMP.uproject` открытым в UE 5.9 и работать через `unreal-mcp` (`http://127.0.0.1:8000/mcp`): `SceneCaptureToolset`, `EditorToolset`, `PCGToolset`, `NiagaraToolsets`, `LiveCodingToolset`, `PerfToolset`.
- `Tools/ZatonBenchmark/Run.ps1` запускать только на приёмке крупных этапов; для быстрых проверок packaged-рендера и погоды использовать `Tools/ZatonBenchmark/QuickShot.ps1`.

---

## Бэклог / задачи на будущее

1. **Профилирование производительности и фризов:** ✅ базовый разбор и оптимизация выполнены (`151–157 → 220–242 FPS`, 0 кадров > 16.67 мс); при дальнейших правках проверять live-мультиплеер и редизайн экрана настроек графики (отдельные опции для GI / Reflections / Clouds / Scaling).
2. **Точечная замена 5–8 базовых деревьев и кустов 2009 года:**
   - Заменить самые заметные кроны-карточки (берёза, сосна, тополь, сухостой, куст) на объёмные UE5-меши после импорта подходящего 3D-пака (Fab/Quixel или собственный экспорт).
3. **Уборка и мелкая полировка:**
   - ✅ 25 неиспользуемых HLOD `.uasset` (`430.67 МБ`), 7 устаревших static-lighting `*_BuiltData.uasset` (`121.15 МБ`), сторонний `Content/BallisticsVFX/` (`194.78 МБ`) и 5 588 неиспользуемых текстур/материалов ЗП (`3 061 МБ`) удалены — `Content/` уменьшился с `6.04 ГБ` до `2.30 ГБ`.
   - При желании чуть высветлить/потеплить `M_HorizonSkirt_Zaton` под тон дальних холмов на панораме.
