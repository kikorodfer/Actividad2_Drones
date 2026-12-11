// Simulated annealing multiarranque: refina las soluciones geométricas.
#pragma once
#include <random>
#include "../geo_heuristic/heuristic.hpp"

inline void simulatedAnnealing(const Decoder& D, Archive& A, unsigned seed, int iterations) {
    std::mt19937 rng(seed);
    const auto seeds = geoHeuristic(D, A);
    const Scale s = makeScale(D);
    const int n = D.I.n;
    if (n < 2) return;
    std::uniform_real_distribution<double> unit(0, 1);
    std::uniform_int_distribution<int> pos(0, n - 1), move(0, 2);
    const double T0 = 0.01, T1 = 1e-4, cooling = std::pow(T1 / T0, 1.0 / iterations);

    for (size_t i = 0; i < seeds.size(); ++i)
        for (const double wk : {0.002, 0.05}) {          // peso de las recargas
            const double w = i / 10.0;
            double T = T0;
            auto cur = seeds[i];
            double curCost = scoreOrder(D, cur, w, wk, s, A);
            for (int it = 0; it < iterations; ++it, T *= cooling) {
                const int a = pos(rng), b = pos(rng);
                if (a == b) continue;
                auto cand = cur;
                switch (move(rng)) {
                    case 0: std::swap(cand[a], cand[b]); break;
                    case 1:
                        std::reverse(cand.begin() + std::min(a, b), cand.begin() + std::max(a, b) + 1);
                        break;
                    default: {                           // recolocación (or-opt)
                        const int v = cand[a];
                        cand.erase(cand.begin() + a);
                        cand.insert(cand.begin() + b, v);
                    }
                }
                const double c = scoreOrder(D, cand, w, wk, s, A);
                // Metropolis (minimización): se empeora con probabilidad exp(-delta/T).
                if (c < curCost || unit(rng) < std::exp((curCost - c) / T)) {
                    cur.swap(cand);
                    curCost = c;
                }
            }
        }
}
