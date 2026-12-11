#!/usr/bin/env python3
"""Ejecuta las réplicas y calcula métricas. Uso: experiments.py [N ...] [--time S]"""
import argparse, csv, json, math, os, statistics, subprocess

ALGOS = ("bb", "geo", "sa")
REPLICAS = 5


def hv2d(points, ref):
    area, best_y = 0.0, ref[1]
    for x, y in sorted(points):
        if x < ref[0] and y < best_y:
            area += (ref[0] - x) * (best_y - y)
            best_y = y
    return area


def hypervolume(points, ref=(1.1, 1.1, 1.1)):
    """Hipervolumen 3D por rebanadas sobre el tercer objetivo (minimización)."""
    levels = sorted({p[2] for p in points if p[2] < ref[2]}) + [ref[2]]
    return sum(hv2d([p[:2] for p in points if p[2] <= z], ref) * (nxt - z)
               for z, nxt in zip(levels, levels[1:]))


def diversity(points):
    """Distancia euclídea media entre pares (objetivos normalizados)."""
    pairs = [math.dist(a, b) for i, a in enumerate(points) for b in points[i + 1:]]
    return sum(pairs) / len(pairs) if pairs else 0.0


def dominates(q, p):
    return q != p and all(x <= y for x, y in zip(q, p))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("sizes", nargs="*", type=int, default=[10, 15, 20, 25])
    ap.add_argument("--time", type=float, default=30, help="límite de B&B (s)")
    ap.add_argument("--resume", action="store_true", help="reutiliza ejecuciones ya guardadas")
    args = ap.parse_args()
    os.makedirs("results/raw", exist_ok=True)
    for n in args.sizes:
        runs = {}
        for algo in ALGOS:
            runs[algo] = []
            for rep in range(1, REPLICAS + 1):
                out = f"results/raw/n{n}_{algo}_{rep}.json"
                if not (args.resume and os.path.exists(out)):
                    subprocess.run(["./drones", f"instances/n{n}.json", "--algo", algo, "--seed", str(rep),
                                    "--time", str(args.time), "--out", out], check=True)
                with open(out) as f:
                    runs[algo].append(json.load(f))
        # Normalización común: extremos de la frontera conjunta de la instancia.
        union = {(s["d"], s["r"], s["k"]) for a in runs.values() for run in a for s in run["front"]}
        reference = [p for p in union if not any(dominates(q, p) for q in union)]
        lo = [min(p[i] for p in reference) for i in range(3)]
        hi = [max(p[i] for p in reference) for i in range(3)]
        rows = []
        for algo, reps in runs.items():
            fronts = [[tuple((s[key] - lo[i]) / ((hi[i] - lo[i]) or 1) for i, key in enumerate("drk"))
                       for s in run["front"]] for run in reps]
            hvs = [hypervolume(f) for f in fronts]
            rows.append({
                "n": n, "algo": algo,
                "cpu_s": statistics.mean(r["cpu_s"] for r in reps),
                "cpu_std": statistics.stdev(r["cpu_s"] for r in reps),
                "peak_mb": max(r["peak_kb"] for r in reps) / 1024,
                "hv": statistics.mean(hvs), "hv_std": statistics.stdev(hvs),
                "diversity": statistics.mean(diversity(f) for f in fronts),
                "size": statistics.mean(len(f) for f in fronts),
                "min_d": min(s["d"] for r in reps for s in r["front"]),
                "min_r": min(s["r"] for r in reps for s in r["front"]),
                "min_k": min(s["k"] for r in reps for s in r["front"]),
                "complete": all(r["complete"] for r in reps) if algo == "bb" else "",
            })
        with open(f"results/summary_n{n}.csv", "w", newline="") as f:
            w = csv.DictWriter(f, fieldnames=rows[0].keys())
            w.writeheader()
            w.writerows(rows)


if __name__ == "__main__":
    main()
