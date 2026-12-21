# Обновление графики Затона на нативном UE 5.9 — итоги и бэклог

## Принятые принципы

- **Зов Припяти (и CoP EE)** используется как источник арт-дирекшена, планировки, силуэтов, палитры погоды/выброса, базовых текстур и звуков; рендер (небо, свет, отражения, сглаживание, вода, материалы и процедурная трава) строится нативно на **UE 5.9**.
- `r.DistanceCullToSphereEdge=0`, `r.Nanite.ProjectEnabled=False`, `r.Shadow.Virtual.Enable=0` и 9 секторных подуровней Затона сохранены; `World Partition` отложен.
- Сетевая репликация погоды (`AWeatherActor::Forecast`, `WeatherTimeline`, `ZoneGameMode`, `Zaton_BR`) сохранена.

## Что реализовано (UE 5.9)

- **Рендер и масштабирование (`Config/DefaultEngine.ini`, `Config/DefaultScalability.ini`):**
  - TSR (`r.AntiAliasingMethod=4`), Lumen Software RT GI & Reflections, `AutoExposure` (`ExtendDefaultLuminanceRange=True`), `r.SupportSkyAtmosphereAffectsHeightFog=True`, `r.AllowStaticLighting=False`, `r.HLOD.MaximumLevel=0`.
  - В `VideoSettings.h` / `BasePlayerController.cpp` TSR включён по умолчанию без поломки меню настроек.
- **Атмосфера и погода (`AWeatherActor`):**
  - Нативные `USkyAtmosphereComponent` (создаётся через `EnsureUE5Atmosphere()` в `OnConstruction` и `BeginPlay` — работает во вьюпорте редактора и в игре без краша `MapBuildData.cpp:972`), `UVolumetricCloudComponent`, `SkyLight` (`bRealTimeCapture=true`), `ExponentialHeightFog` с `VolumetricFog`, `AtmospherePostProcess`, дождь на Niagara (`/Game/Levels/Weather/NS_StalkerRain`).
  - Старый `SkyMesh` скрыт по умолчанию (`bUseLegacySkyMesh = false`).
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

## Замеры и приёмка (`20261222-001617-12332`, RX 7900 XTX, 1080p)

- `CompileAllBlueprints -IgnoreFolder=/Engine`: `0 errors, 0 warnings, 0 failed loads`.
- Automation `StalkerMP`: `39/39 passed`.
- Gauntlet `TestMultiplayer.ps1`: `Zaton`, `Develop`, `Develop -EarlyJoin` — все `Passed`.
- Официальный 3-прогонный `Tools/ZatonBenchmark/Run.ps1` vs UE4 baseline (`20261215-011805-15120`):

| Сцена | Baseline FPS | UE 5.9 FPS | Baseline p95 (ms) | UE 5.9 p95 (ms) | Render / GPU (ms) | RAM (MiB) | Worst (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| **panorama** | 368.3 | **151.7** | 3.240 | **7.128** | 6.554 / 5.725 | 2464 | 19.396 |
| **flight** | 420.8 | **151.8** | 2.988 | **7.185** | 6.562 / 5.728 | 2469 | 19.506 |
| **interior** | 369.6 | **156.7** | 3.316 | **6.963** | 6.322 / 5.615 | 2474 | 9.557 |

## Рабочий процесс в UE 5.9 (`unreal-mcp`)

- Для визуальных правок, материалов, света, PCG и Niagara держать `StalkerMP.uproject` открытым в UE 5.9 и работать через `unreal-mcp` (`http://127.0.0.1:8000/mcp`): `SceneCaptureToolset`, `EditorToolset`, `PCGToolset`, `NiagaraToolsets`, `LiveCodingToolset`, `PerfToolset`.
- `Tools/ZatonBenchmark/Run.ps1` запускать только на приёмке крупных этапов; для быстрых проверок packaged-рендера и погоды использовать `Tools/ZatonBenchmark/QuickShot.ps1`.

---

## Бэклог / задачи на будущее

1. **Профилирование производительности и фризов (приоритет):**
   - Прогнать реальную сессию на Затоне под **Unreal Insights** (`-trace=cpu,gpu,frame,bookmark,loadtime`) + `profilegpu` / `stat scenerendering` и разобрать:
     - почему на панораме мы упираемся в **`RenderThread` (`6.55 ms`)** сильнее, чем в `GPU` (`5.73 ms`);
     - источник единичных спайков `worst_ms ~19.4–19.5 ms` (`panorama`/`flight`) и пролагиваний при живом запуске;
     - влияние DX12 PSO-компиляции (проверить предпрогрев PSO-кэша для материалов, `Single Layer Water` и Niagara);
     - частоту обновлений в `AWeatherActor::Tick()` (`SkyLight->bRealTimeCapture`, `MarkRenderStateDirty()`, обновления `LumenScene` / `VolumetricCloud`);
     - рост `DrawCalls` (`1945 -> 2533` после удаления 115 UE4 HLOD) и стриминг 9 подуровней Затона;
     - при необходимости — подбор более лёгкого баланса Lumen / Volumetric Clouds / Volumetric Fog / теней от облаков.
2. **Точечная замена 5–8 базовых деревьев и кустов 2009 года:**
   - Заменить самые заметные кроны-карточки (берёза, сосна, тополь, сухостой, куст) на объёмные UE5-меши после импорта подходящего 3D-пака (Fab/Quixel или собственный экспорт).
3. **Уборка и мелкая полировка:**
   - После финального утверждения геометрии удалить 25 неиспользуемых HLOD `.uasset` (`430.67 МБ`) из `Content/Levels/StalkerLevels/Level_Zaton/HLOD/`.
   - При желании чуть высветлить/потеплить `M_HorizonSkirt_Zaton` под тон дальних холмов на панораме.
