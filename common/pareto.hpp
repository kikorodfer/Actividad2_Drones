// Objetivos, dominancia y archivo de Pareto (con épsilon-dominancia).
#pragma once
#include <vector>

struct Objectives { double d = 0, r = 0; int k = 0; };   // distancia, riesgo, recargas
struct Solution { Objectives f; std::vector<int> order; };

// a cubre b: no es peor en ningún objetivo (con holgura eps en d y r).
inline bool covers(const Objectives& a, const Objectives& b, double eps) {
    return a.d <= b.d + eps && a.r <= b.r + eps && a.k <= b.k;
}

class Archive {
    std::vector<Solution> items;
public:
    const double eps;
    explicit Archive(double e) : eps(e) {}
    bool isCovered(const Objectives& f) const {
        for (const auto& s : items)
            if (covers(s.f, f, eps)) return true;
        return false;
    }
    void add(const Objectives& f, const std::vector<int>& order) {
        if (isCovered(f)) return;
        size_t n = 0;
        for (size_t i = 0; i < items.size(); ++i)
            if (!covers(f, items[i].f, 0)) {
                if (n != i) items[n] = std::move(items[i]);
                ++n;
            }
        items.resize(n);
        items.push_back({f, order});
    }
    const std::vector<Solution>& all() const { return items; }
};
