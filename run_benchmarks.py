#!/usr/bin/env python3
"""Build (optionally), run every bench_* executable and write the results.

    python3 run_benchmarks.py --build            # configure + build + run
    python3 run_benchmarks.py                    # run already-built binaries
    python3 run_benchmarks.py --build --smoke    # CI: quick run, check results only

For each Lua version it writes, under results/:
    lua-<ver>.json   merged Google Benchmark output (all repetitions + aggregates)
    lua-<ver>.svg    bar chart of the median time per call
and results/RESULTS.md with one table per Lua version.
Standard library only.
"""
import argparse
import json
import platform
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
RESULTS = ROOT / "results"
LUA_VERSIONS = ["5.4.9", "5.5.1"]


def cpu_name():
    try:
        if platform.system() == "Darwin":
            return subprocess.run(["sysctl", "-n", "machdep.cpu.brand_string"],
                                  capture_output=True, text=True).stdout.strip()
        for line in Path("/proc/cpuinfo").read_text().splitlines():
            if line.startswith("model name"):
                return line.split(":", 1)[1].strip()
    except OSError:
        pass
    return platform.machine()


def build(ver):
    bdir = ROOT / ".build" / f"lua-{ver}"
    subprocess.run(["cmake", "-S", str(ROOT), "-B", str(bdir), "-G", "Ninja",
                    "-DCMAKE_BUILD_TYPE=Release", f"-DLUA_VERSION={ver}"], check=True)
    # -k 0: report every failing file, not just the first one.
    subprocess.run(["cmake", "--build", str(bdir), "--", "-k", "0"], check=True)


def run(ver, repetitions, min_time):
    bdir = ROOT / ".build" / f"lua-{ver}" / "bin"
    suffix = ".exe" if sys.platform == "win32" else ""
    exes = sorted(p for p in bdir.glob("bench_*") if p.is_file() and p.suffix == suffix)
    if not exes:
        sys.exit(f"no benchmarks in {bdir}; run with --build")
    merged = None
    for exe in exes:
        print(f"[lua {ver}] {exe.name}", flush=True)
        out = subprocess.run(
            [str(exe), "--benchmark_format=json",
             f"--benchmark_repetitions={repetitions}",
             f"--benchmark_min_time={min_time}s",
             "--benchmark_enable_random_interleaving=true"],
            check=True, capture_output=True, text=True).stdout
        data = json.loads(out)
        if merged is None:
            merged = data
        else:
            merged["benchmarks"].extend(data["benchmarks"])
    return merged


def medians(data):
    """{binding: {variant: (median_ns, stddev_ns)}}"""
    agg = {}
    for b in data["benchmarks"]:
        if b.get("run_type") != "aggregate":
            continue
        binding, variant = b["run_name"].split("/", 1)
        assert b["time_unit"] == "ns", b["time_unit"]
        slot = agg.setdefault(binding, {}).setdefault(variant, {})
        slot[b["aggregate_name"]] = b["cpu_time"]
    return {k: {v: (s["median"], s.get("stddev", 0.0)) for v, s in vs.items()}
            for k, vs in agg.items()}


def order(table):
    """Fastest cached first; bindings with no cached variant go last."""
    return sorted(table, key=lambda k: table[k].get("cached", table[k].get("lookup"))[0])


def svg_chart(ver, table, ctx):
    names = order(table)
    variants = [("cached", "#2f6fdf"), ("lookup", "#e3873b")]
    bar_h, gap, left, right, top = 14, 12, 190, 80, 64
    group_h = bar_h * 2 + gap
    vmax = max(t for vs in table.values() for t, _ in vs.values())
    width = 820
    plot_w = width - left - right
    height = top + group_h * len(names) + 40
    scale = plot_w / vmax
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" '
         f'font-family="-apple-system,Segoe UI,Helvetica,Arial,sans-serif" font-size="12">',
         f'<rect width="{width}" height="{height}" fill="#fff"/>',
         f'<text x="{left}" y="22" font-size="15" font-weight="600">C++ → Lua → C++ call, Lua {ver}'
         f' — median ns per call (lower is better)</text>',
         f'<text x="{left}" y="40" fill="#555">{ctx}</text>']
    lx = left
    for v, c in variants:
        o.append(f'<rect x="{lx}" y="48" width="10" height="10" fill="{c}"/>'
                 f'<text x="{lx + 14}" y="57">{v}</text>')
        lx += 80
    # grid
    step = 10 if vmax > 60 else 5
    t = 0
    while t <= vmax:
        x = left + t * scale
        o.append(f'<line x1="{x:.1f}" y1="{top - 4}" x2="{x:.1f}" y2="{height - 30}" stroke="#eee"/>'
                 f'<text x="{x:.1f}" y="{height - 16}" text-anchor="middle" fill="#777">{t}</text>')
        t += step
    for i, name in enumerate(names):
        y0 = top + i * group_h
        o.append(f'<text x="{left - 8}" y="{y0 + bar_h + 4}" text-anchor="end">{name}</text>')
        for j, (v, c) in enumerate(variants):
            if v not in table[name]:
                continue
            med, _ = table[name][v]
            y = y0 + j * bar_h
            w = med * scale
            o.append(f'<rect x="{left}" y="{y}" width="{w:.1f}" height="{bar_h - 2}" fill="{c}"/>'
                     f'<text x="{left + w + 4:.1f}" y="{y + bar_h - 4}" fill="#333">{med:.1f}</text>')
    o.append("</svg>")
    return "\n".join(o)


def md_table(ver, table, base):
    lines = [f"### Lua {ver}", "",
             "| binding | cached ns/call | lookup ns/call | cached vs plain C |",
             "|---|---:|---:|---:|"]
    for name in order(table):
        vs = table[name]
        c = vs.get("cached")
        l = vs.get("lookup")
        rel = f"{c[0] / base:.2f}x" if c else "–"
        lines.append(f"| {name} | {f'{c[0]:.1f} ± {c[1]:.1f}' if c else '–'} | "
                     f"{f'{l[0]:.1f} ± {l[1]:.1f}' if l else '–'} | {rel} |")
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--build", action="store_true", help="configure and build first")
    ap.add_argument("--lua", nargs="*", default=LUA_VERSIONS)
    ap.add_argument("--repetitions", type=int, default=10)
    ap.add_argument("--min-time", type=float, default=0.2)
    ap.add_argument("--smoke", action="store_true",
                    help="one short repetition per benchmark; fail if any benchmark "
                         "reported an error; do not touch results/")
    args = ap.parse_args()

    if args.smoke:
        failed = []
        for ver in args.lua:
            if args.build:
                build(ver)
            data = run(ver, 1, 0.01)
            for b in data["benchmarks"]:
                status = "FAIL " + b.get("error_message", "") if b.get("error_occurred") else "ok"
                print(f"  lua {ver}  {b['name']:<36} {b['cpu_time']:8.1f} ns  {status}")
                if b.get("error_occurred"):
                    failed.append(f"lua {ver} {b['name']}")
        if failed:
            sys.exit("benchmarks reported errors:\n  " + "\n  ".join(failed))
        print("smoke run passed")
        return

    RESULTS.mkdir(exist_ok=True)
    sections = []
    host = None
    for ver in args.lua:
        if args.build:
            build(ver)
        data = run(ver, args.repetitions, args.min_time)
        (RESULTS / f"lua-{ver}.json").write_text(json.dumps(data, indent=1))
        c = data["context"]
        host = (f"{cpu_name()}, {c['num_cpus']} CPUs, {platform.system()} "
                f"{platform.release()}, {c['library_build_type']} Google Benchmark, "
                f"{args.repetitions} repetitions")
        table = medians(data)
        (RESULTS / f"lua-{ver}.svg").write_text(svg_chart(ver, table, host))
        sections.append(md_table(ver, table, table["plain_c"]["cached"][0]))

    md = ["# Results", "",
          "Generated by `run_benchmarks.py`. Median CPU time per call ± standard "
          "deviation across repetitions.", "", f"Host: {host}.", ""]
    for s, ver in zip(sections, args.lua):
        md += [f"![Lua {ver}](lua-{ver}.svg)", "", s, ""]
    (RESULTS / "RESULTS.md").write_text("\n".join(md))
    print("\n\n".join(sections))


if __name__ == "__main__":
    main()
