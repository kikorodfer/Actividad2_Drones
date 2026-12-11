// Heurística geométrica: caminos por grafo de visibilidad (common/instance.hpp),
// vecino más próximo y barrido angular, y mejora 2-opt acotada para varios pesos.
#pragma once
#include "../common/decoder.hpp"

struct Scale { double d, r; };                      // normalización de objetivos

inline Scale makeScale(const Decoder& D) {
    double d = 0, r = 0;
    int count = 0;
    for (const auto& row : D.opt)
        for (const auto& o : row)
            if (!o.empty()) { d += o[0].d; r += o[0].r; ++count; }
    return {d / count * (D.I.n + 1), r / count * (D.I.n + 1)};
}

inline double scalar(const Objectives& f, double w, const Scale& s, double wk) {
    return w * f.d / s.d + (1 - w) * f.r / s.r + wk * f.k;
}

// Evalúa un orden, archiva sus soluciones y devuelve el mejor coste escalarizado.
inline double scoreOrder(const Decoder& D, const std::vector<int>& order, double w, double wk,
                         const Scale& s, Archive& A) {
    double best = INF;
    for (const auto& l : D.evaluate(order)) {
        A.add(l.f, order);
        best = std::min(best, scalar(l.f, w, s, wk));
    }
    return best;
}

inline std::vector<int> nearestNeighbour(const Decoder& D, double w, const Scale& s) {
    std::vector<int> order;
    std::vector<bool> used(D.I.n + 1, false);
    int last = 0;
    for (int step = 0; step < D.I.n; ++step) {
        int best = 0;
        double bestCost = INF;
        for (int v = 1; v <= D.I.n; ++v) {
            if (used[v]) continue;
            double c = INF;
            for (const auto& o : D.opt[last][v])
                c = std::min(c, scalar({o.d, o.r, o.k}, w, s, 0.02));
            if (best == 0 || c < bestCost) { best = v; bestCost = c; }
        }
        used[best] = true;
        order.push_back(best);
        last = best;
    }
    return order;
}

inline std::vector<int> angularSweep(const Instance& I) {
    std::vector<int> order;
    for (int v = 1; v <= I.n; ++v) order.push_back(v);
    const Point h = I.nodes[0];
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        return std::atan2(I.nodes[a].y - h.y, I.nodes[a].x - h.x) <
               std::atan2(I.nodes[b].y - h.y, I.nodes[b].x - h.x);
    });
    return order;
}

// Devuelve el mejor orden hallado para cada peso (semillas de la metaheurística).
inline std::vector<std::vector<int>> geoHeuristic(const Decoder& D, Archive& A) {
    const Scale s = makeScale(D);
    std::vector<std::vector<int>> result;
    for (int i = 0; i <= 10; ++i) {
        const double w = i / 10.0;
        double bestCost = INF;
        std::vector<int> best;
        for (const auto& cand : {nearestNeighbour(D, w, s), angularSweep(D.I)}) {
            const double c = scoreOrder(D, cand, w, 0.02, s, A);
            if (best.empty() || c < bestCost) { best = cand; bestCost = c; }
        }
        for (int pass = 0; pass < 2; ++pass)            // 2-opt, máximo dos pasadas
            for (int a = 0; a < D.I.n - 1; ++a)
                for (int b = a + 1; b < D.I.n; ++b) {
                    auto cand = best;
                    std::reverse(cand.begin() + a, cand.begin() + b + 1);
                    const double c = scoreOrder(D, cand, w, 0.02, s, A);
                    if (c < bestCost - 1e-12) { best = cand; bestCost = c; }
                }
        result.push_back(best);
    }
    return result;
}
