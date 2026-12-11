// Decodificador: dado un orden de visita, elige caminos y recargas mediante
// programación dinámica de etiquetas no dominadas.
#pragma once
#include <algorithm>
#include "instance.hpp"
#include "pareto.hpp"

struct Label { Objectives f; double batt; };            // coste acumulado y batería restante
struct Option { double d, r, first, second; int k; };   // first: consumo antes de recargar

class Decoder {
public:
    const Instance& I;
    const double eps;
    std::vector<std::vector<std::vector<Option>>> opt;  // opciones entre hub/destinos

    Decoder(const Instance& inst, double e) : I(inst), eps(e) {
        const int m = I.n + 1, T = static_cast<int>(I.nodes.size());
        opt.assign(m, std::vector<std::vector<Option>>(m));
        for (int u = 0; u < m; ++u)
            for (int v = 0; v < m; ++v) {
                if (u == v) continue;
                std::vector<Option> all;
                for (const auto& p : I.graph[u][v]) all.push_back({p.d, p.r, p.e, 0, 0});
                for (int s = m; s < T; ++s)             // como máximo una estación por tramo
                    for (const auto& a : I.graph[u][s])
                        for (const auto& b : I.graph[s][v])
                            all.push_back({a.d + b.d, a.r + b.r, a.e, b.e, 1});
                // Ordenadas por distancia; se descartan las dominadas.
                std::sort(all.begin(), all.end(), [](const Option& a, const Option& b) {
                    return a.d != b.d ? a.d < b.d : a.r < b.r;
                });
                for (const auto& x : all) {
                    if (x.first > I.battery || x.second > I.battery) continue;
                    bool dom = false;
                    for (const auto& y : opt[u][v])
                        dom = dom || (y.r <= x.r && y.k <= x.k && y.first <= x.first &&
                                      y.second <= x.second);
                    if (!dom) opt[u][v].push_back(x);
                }
            }
    }

    static void insert(std::vector<Label>& set, const Label& x, double eps) {
        for (const auto& y : set)
            if (covers(y.f, x.f, eps) && y.batt >= x.batt - eps) return;
        set.erase(std::remove_if(set.begin(), set.end(),
                                 [&](const Label& y) {
                                     return covers(x.f, y.f, 0) && x.batt >= y.batt;
                                 }),
                  set.end());
        set.push_back(x);
    }

    // Extiende todas las etiquetas con el tramo u -> v.
    void extend(const std::vector<Label>& from, int u, int v, std::vector<Label>& to) const {
        to.clear();
        for (const auto& l : from)
            for (const auto& o : opt[u][v]) {
                if (o.first > l.batt) continue;
                const double left = o.k ? I.battery - o.second : l.batt - o.first;
                insert(to, {{l.f.d + o.d, l.f.r + o.r, l.f.k + o.k}, left}, eps);
            }
    }

    // Frontera del circuito hub -> order -> hub (vacía si no es factible).
    std::vector<Label> evaluate(const std::vector<int>& order) const {
        std::vector<Label> cur{{{}, I.battery}}, next;
        int last = 0;
        for (int v : order) {
            extend(cur, last, v, next);
            cur.swap(next);
            if (cur.empty()) return cur;
            last = v;
        }
        extend(cur, last, 0, next);
        return next;
    }
};
