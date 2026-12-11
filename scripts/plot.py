#!/usr/bin/env python3
"""Genera las gráficas en results/figures (requiere matplotlib)."""
import csv, glob, json, os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

NAMES = {"bb": "B&B", "geo": "Geométrica", "sa": "Sim. Ann."}
STYLE = {"bb": ("#1f77b4", "o"), "geo": ("#ff7f0e", "s"), "sa": ("#2ca02c", "^")}
os.makedirs("results/figures", exist_ok=True)
rows = [r for f in glob.glob("results/summary_n*.csv") for r in csv.DictReader(open(f))]
rows.sort(key=lambda r: int(r["n"]))
sizes = sorted({int(r["n"]) for r in rows})


def save(name):
    plt.tight_layout()
    plt.savefig(f"results/figures/{name}.png", dpi=180)
    plt.close()


def lines(ax, key, label, log=False, err=None):
    for a in NAMES:
        sel = [r for r in rows if r["algo"] == a]
        ax.errorbar([int(r["n"]) for r in sel], [float(r[key]) for r in sel],
                    yerr=[float(r[err]) for r in sel] if err else None,
                    label=NAMES[a], color=STYLE[a][0], marker=STYLE[a][1], capsize=3)
    if log:
        ax.set_yscale("log")
    ax.set_xticks(sizes)
    ax.set_xlabel("N (destinos)")
    ax.set_title(label, fontsize=10)
    ax.grid(alpha=.3)


fig, ax = plt.subplots(figsize=(6.5, 2.7))
lines(ax, "cpu_s", "Tiempo medio de CPU (s), escala logarítmica", log=True)
ax.legend(fontsize=8)
save("tiempo")
fig, axes = plt.subplots(1, 2, figsize=(7, 2.8))
lines(axes[0], "hv", "Hipervolumen normalizado", err="hv_std")
lines(axes[1], "diversity", "Diversidad (distancia media)")
axes[0].legend(fontsize=8)
save("calidad")

fig, axes = plt.subplots(2, 2, figsize=(7, 5))
for ax, n in zip(axes.flat, sizes):
    for a in NAMES:
        with open(f"results/raw/n{n}_{a}_1.json") as f:
            front = json.load(f)["front"]
        ax.scatter([s["d"] for s in front], [s["r"] for s in front], s=9, alpha=.6,
                   color=STYLE[a][0], marker=STYLE[a][1], label=NAMES[a])
    ax.set_title(f"N={n}", fontsize=10)
    ax.set_xlabel("distancia")
    ax.set_ylabel("riesgo")
axes.flat[0].legend(fontsize=8)
save("frontera")

plt.figure(figsize=(6.5, 2.7))
with open(f"results/raw/n{sizes[-1]}_sa_1.json") as f:
    front = json.load(f)["front"]
for k in sorted({s["k"] for s in front}):
    sel = [s for s in front if s["k"] == k]
    plt.scatter([s["d"] for s in sel], [s["r"] for s in sel], s=14, label=f"{k} recargas")
plt.xlabel("distancia")
plt.ylabel("riesgo")
plt.legend(fontsize=8)
save("recargas")
