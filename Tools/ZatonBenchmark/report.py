"""Summarize packaged Zaton benchmark runs using the standard library."""
import csv
import json
import math
import re
import struct
import sys
from pathlib import Path
from statistics import median


VERSION = "v2"
SCENES = {"panorama": 5, "flight": 12, "interior": 5}
COUNTERS = ("FrameTime", "GameThreadTime", "RenderThreadTime", "GPUTime",
            "PhysicalUsedMB", "RHI/DrawCalls", "View/PosX", "View/PosY", "View/PosZ")


def profile(path, scene):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        rows = csv.reader(stream)
        header = next(rows, [])
        indices = [header.index(key) for key in COUNTERS]
        samples = []
        for row in rows:
            # UE repeats the (potentially extended) header, followed by metadata.
            if row and row[0] in ("EVENTS", "[HasHeaderRowAtEnd]"):
                break
            if not row:
                continue
            sample = [float(row[i]) for i in indices]
            if not all(math.isfinite(v) for v in sample):
                raise ValueError(f"{path}: non-finite sample")
            if sample[0] > 0:
                samples.append(sample)
    if not samples:
        raise ValueError(f"{path}: empty profile")
    columns = dict(zip(COUNTERS, zip(*samples)))
    frames = sorted(columns["FrameTime"])
    duration = sum(frames) / 1000
    seconds = SCENES[scene]
    if not math.isclose(duration, seconds, abs_tol=0.15):
        raise ValueError(f"{path}: expected {seconds}s, got {duration:.3f}s")
    xyz = [columns[f"View/Pos{axis}"] for axis in "XYZ"]
    if scene == "flight":
        start = (0, 0, 9000)
        end = (42000, 11250, 4400)
        if any(abs(col[0] - a) > 350 or abs(col[-1] - b) > 350
               for col, a, b in zip(xyz, start, end)):
            raise ValueError(f"{path}: flight endpoints differ")
    else:
        expected = (0, 0, 9000) if scene == "panorama" else (11193, -18150, 10)
        if any(abs(median(col) - target) > 1 for col, target in zip(xyz, expected)):
            raise ValueError(f"{path}: camera position differs")
    return dict(fps=len(frames) / duration, p50_ms=median(frames),
                p95_ms=frames[math.ceil(len(frames) * .95) - 1],
                p99_ms=frames[math.ceil(len(frames) * .99) - 1],
                worst_ms=frames[-1], frames=len(frames),
                over_60fps_budget=sum(ms > 1000 / 60 for ms in frames),
                game_ms=median(columns["GameThreadTime"]),
                render_ms=median(columns["RenderThreadTime"]),
                gpu_ms=median(columns["GPUTime"]),
                ram_MiB=median(columns["PhysicalUsedMB"]),
                draws=median(columns["RHI/DrawCalls"]))


def analyze(directory):
    log = (directory / "run.log").read_text(encoding="utf-8-sig", errors="replace")
    shots = re.findall(r"ZatonBenchmark shot=(\d+) time=43200 weather=clear\b", log)
    if (shots != ["17", "32", "45"] or log.count("Zone ready ") != 1
            or f"ZatonBenchmark {VERSION} finished" not in log or "-FixedSeed" not in log):
        raise ValueError(f"{directory}: wrong version, incomplete benchmark or wrong weather")
    if re.search(r": Error:|Ensure condition failed|missing usage flag|Failed to compile Material", log, re.I):
        raise ValueError(f"{directory}: check run.log for engine or material errors")
    for key, value in {"r.ScreenPercentage": 100, "r.VSync": 0, "t.MaxFPS": 0,
                       "r.AntiAliasingMethod": 1, "r.DefaultFeature.AutoExposure": 0,
                       "r.Nanite": 0}.items():
        matches = re.findall(re.escape(key) + r' = "([^"]+)"', log)
        if not matches or float(matches[-1]) != value:
            raise ValueError(f"{directory}: expected {key}={value}")
    profiles = sorted(directory.rglob("Profile*.csv"))
    images = sorted(directory.rglob("ScreenShot*.png"))
    if len(profiles) != 3 or len(images) != 3:
        raise ValueError(f"{directory}: expected three CSV profiles and three PNG screenshots")
    process = json.loads((directory / "process.json").read_text(encoding="ascii"))
    vram = process["PeakVRAMBytes"]
    for scene, csv_file, png in zip(SCENES, profiles, images):
        with png.open("rb") as stream:
            if struct.unpack(">II", stream.read(24)[16:24]) != (1920, 1080):
                raise ValueError(f"{png}: expected 1920x1080")
        data = profile(csv_file, scene)
        data["peak_ram_MiB"] = process["PeakRAMBytes"] / 2**20
        data["peak_vram_MiB"] = vram / 2**20 if vram else None
        yield dict(version=VERSION, run=directory.name, scene=scene, **data,
                   screenshot=png.relative_to(directory.parent).as_posix())


def write_table(path, rows):
    with path.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        for row in rows:
            writer.writerow({k: round(v, 3) if isinstance(v, float) else v for k, v in row.items()})


def write_markdown(folder, rows, summary):
    log = (folder / rows[0]["run"] / "run.log").read_text(encoding="utf-8-sig", errors="replace")
    hardware = re.findall(r'Metadata set : (?:cpu|gpu|gpudriver)="([^"]+)"', log)
    build = re.search(r"LogInit: Build: (.+)", log)
    lines = [f"# Zaton {rows[0]['version']} · {folder.name}", "", build[1] if build else "",
             " · ".join(dict.fromkeys(hardware)), "",
             "| Scene | Runs | FPS (min–max) | p50 / p95 / p99 (ms) | Game / Render / GPU (ms) | RAM (MiB) | Worst (ms) | > 16.67 ms / frames |",
             "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"]
    for row in summary:
        lines.append(("| {scene} | {runs} | {fps:.1f} ({min_fps:.1f}–{max_fps:.1f}) "
                      "| {p50_ms:.3f} / {p95_ms:.3f} / {p99_ms:.3f} "
                      "| {game_ms:.3f} / {render_ms:.3f} / {gpu_ms:.3f} | {ram_MiB:.0f} "
                      "| {worst_ms:.3f} | {over_60fps_budget} / {frames} |").format(**row))
    lines.extend(["", "[Individual runs](runs.csv) · [Summary](summary.csv)", ""])
    for row in rows:
        lines.append("- [{run} · {scene}]({screenshot})".format(**row))
    (folder / "summary.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


def report(folder):
    runs = sorted(folder.glob("run-*"))
    if not runs:
        raise ValueError(f"No runs under {folder}")
    rows = [row for run in runs for row in analyze(run)]
    summary = []
    print(f"{VERSION} {len(runs)} run(s)    FPS    p50 ms   p95 ms   p99 ms    RAM MiB")
    for scene in SCENES:
        group = [row for row in rows if row["scene"] == scene]
        result = dict(version=VERSION, scene=scene, runs=len(group),
                      min_fps=min(row["fps"] for row in group), max_fps=max(row["fps"] for row in group))
        for key in group[0]:
            if key not in ("version", "scene", "run", "screenshot"):
                values = [row[key] for row in group]
                if key in ("frames", "over_60fps_budget"):
                    result[key] = sum(values)
                elif key == "worst_ms":
                    result[key] = max(values)
                else:
                    result[key] = median(values) if None not in values else None
        summary.append(result)
        print("{scene:10} {fps:6.1f} {p50_ms:8.3f} {p95_ms:8.3f} {p99_ms:8.3f} {ram_MiB:10.0f}".format(**result))
    write_table(folder / "runs.csv", rows)
    write_table(folder / "summary.csv", summary)
    write_markdown(folder, rows, summary)
    print(folder / "summary.md")


if __name__ == "__main__":
    try:
        report(Path(sys.argv[1]))
    except (OSError, IndexError, ValueError, KeyError, csv.Error, struct.error) as exc:
        sys.exit(f"Cannot summarize benchmark: {exc}")
