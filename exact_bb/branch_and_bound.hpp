// Ramificación y poda multiobjetivo (DFS) con cotas inferiores y tabla de dominancia.
#pragma once
#include <chrono>
#include <cstdint>
#include <unordered_map>
#include "../common/decoder.hpp"

class BranchAndBound {
    const Decoder& D;
    Archive& archive;
    const int n;
    std::vector<double> minInD, minInR;     // cota: tramo de entrada más barato
    std::vector<int> order;
    std::unordered_map<uint64_t, std::vector<Label>> memo;   // (visitados, último)
    std::chrono::steady_clock::time_point deadline;
    const size_t memoCap;                   // máximo de etiquetas memorizadas
    size_t memoLabels = 0;

    // Descarta etiquetas ya igualadas o mejoradas en este mismo estado.
    void filterByMemo(uint64_t mask, int last, std::vector<Label>& labels) {
        const uint64_t key = mask * 64 + static_cast<uint64_t>(last);
        auto it = memo.find(key);
        if (it == memo.end()) {
            if (memoLabels >= memoCap) return;
            memo.emplace(key, labels);
            memoLabels += labels.size();
            return;
        }
        std::vector<Label> kept;
        for (const auto& l : labels) {
            bool seen = false;
            for (const auto& s : it->second)
                if (covers(s.f, l.f, D.eps) && s.batt >= l.batt - D.eps) { seen = true; break; }
            if (!seen) kept.push_back(l);
        }
        if (memoLabels < memoCap)
            for (const auto& l : kept) {
                const size_t before = it->second.size();
                Decoder::insert(it->second, l, D.eps);
                if (it->second.size() > before) ++memoLabels;
            }
        labels.swap(kept);
    }

    void search(uint64_t mask, int last, const std::vector<Label>& labels, double restD, double restR) {
        if ((++nodes & 255) == 0 && std::chrono::steady_clock::now() > deadline) timedOut = true;
        if (timedOut) return;
        if (static_cast<int>(order.size()) == n) {
            std::vector<Label> closed;
            D.extend(labels, last, 0, closed);
            for (const auto& l : closed) archive.add(l.f, order);
            return;
        }
        std::vector<std::pair<double, int>> children;   // primero el más cercano
        for (int v = 1; v <= n; ++v)
            if (!(mask >> v & 1) && !D.opt[last][v].empty())
                children.push_back({D.opt[last][v][0].d, v});
        std::sort(children.begin(), children.end());

        std::vector<Label> next, alive;
        for (const auto& child : children) {
            const int v = child.second;
            D.extend(labels, last, v, next);
            const double rd = restD - minInD[v], rr = restR - minInR[v];
            alive.clear();
            for (const auto& l : next)                  // poda por cota
                if (!archive.isCovered({l.f.d + rd, l.f.r + rr, l.f.k})) alive.push_back(l);
            const uint64_t m = mask | (1ULL << v);
            if (!alive.empty()) filterByMemo(m, v, alive);
            if (alive.empty()) continue;
            order.push_back(v);
            search(m, v, alive, rd, rr);
            order.pop_back();
            if (timedOut) return;
        }
    }

public:
    long long nodes = 0;
    bool timedOut = false;

    BranchAndBound(const Decoder& d, Archive& a, size_t cap = 3000000)
        : D(d), archive(a), n(d.I.n), minInD(n + 1, INF), minInR(n + 1, INF), memoCap(cap) {
        for (int v = 0; v <= n; ++v)
            for (int u = 0; u <= n; ++u)
                for (const auto& o : D.opt[u][v]) {
                    minInD[v] = std::min(minInD[v], o.d);
                    minInR[v] = std::min(minInR[v], o.r);
                }
    }

    void run(double timeLimit) {
        deadline = std::chrono::steady_clock::now() +
                   std::chrono::microseconds(static_cast<long long>(timeLimit * 1e6));
        double restD = 0, restR = 0;                    // incluye el regreso al hub
        for (int v = 0; v <= n; ++v) { restD += minInD[v]; restR += minInR[v]; }
        search(0, 0, {{{}, D.I.battery}}, restD, restR);
    }
};
