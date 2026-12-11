#!/usr/bin/env python3
"""Genera las instancias (deterministas: semilla fija). Solo biblioteca estándar."""
import json, math, random

HUB = [50, 50]
STATIONS = [[25, 25], [75, 25], [75, 75], [25, 75], [50, 18], [50, 82]]
NO_FLY = [[[32, 56], [44, 54], [42, 68], [34, 66]],
          [[58, 32], [70, 34], [68, 44], [60, 46]],
          [[60, 60], [68, 58], [70, 68], [62, 70]],
          [[14, 40], [22, 38], [24, 52], [16, 54]]]
SENSITIVE = [{"center": [36, 36], "radius": 13, "level": 3.0},
             {"center": [64, 52], "radius": 9, "level": 2.5},
             {"center": [50, 72], "radius": 11, "level": 2.0},
             {"center": [82, 52], "radius": 11, "level": 2.2}]


def near(p, poly, margin=2.0):
    cx = sum(q[0] for q in poly) / len(poly)
    cy = sum(q[1] for q in poly) / len(poly)
    return math.hypot(p[0] - cx, p[1] - cy) < max(math.dist(q, (cx, cy)) for q in poly) + margin


def make(n, seed):
    rng = random.Random(seed)
    dests = []
    while len(dests) < n:
        p = [round(rng.uniform(8, 92), 1), round(rng.uniform(8, 92), 1)]
        if not any(near(p, z) for z in NO_FLY) and all(math.dist(p, q) > 5 for q in dests + [HUB]):
            dests.append(p)
    return {"battery": 150, "wind": [0.15, 0.05], "hub": HUB, "destinations": dests,
            "stations": STATIONS, "no_fly": NO_FLY, "sensitive": SENSITIVE}


if __name__ == "__main__":
    targets = [(f"instances/n{n}.json", n, 2026 + n) for n in (10, 15, 20, 25)]
    for path, n, seed in targets + [("tests/tiny.json", 7, 7)]:
        with open(path, "w") as f:
            json.dump(make(n, seed), f)
