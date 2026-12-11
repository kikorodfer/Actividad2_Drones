// Pruebas: geometría y B&B (eps=0) contra enumeración exhaustiva.
#include <cstdio>
#include <numeric>
#include "../exact_bb/branch_and_bound.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALLO línea %d: %s\n", __LINE__, #c); ++failures; } } while (0)

int main() {
    CHECK(segmentsIntersect({0, 0}, {4, 4}, {0, 4}, {4, 0}));
    CHECK(!segmentsIntersect({0, 0}, {1, 1}, {2, 2}, {3, 3}));   // colineales disjuntos
    CHECK(segmentsIntersect({0, 0}, {2, 2}, {2, 2}, {3, 0}));    // contacto en vértice
    const Polygon sq{{0, 0}, {4, 0}, {4, 4}, {0, 4}};
    CHECK(pointInPolygon({2, 2}, sq));
    CHECK(!pointInPolygon({5, 2}, sq));
    CHECK(segmentBlocked({1, 1}, {3, 3}, {sq}));                 // totalmente interior

    const Instance I = loadInstance("tests/tiny.json");
    const Decoder D(I, 0.0);
    Archive brute(0.0), bb(0.0);
    std::vector<int> p(I.n);
    std::iota(p.begin(), p.end(), 1);
    do {
        for (const auto& l : D.evaluate(p)) brute.add(l.f, p);
    } while (std::next_permutation(p.begin(), p.end()));
    BranchAndBound solver(D, bb);
    solver.run(120);
    CHECK(!solver.timedOut);
    CHECK(!brute.all().empty());
    auto contains = [](const Archive& a, const Objectives& f) {
        for (const auto& s : a.all())
            if (covers(s.f, f, 1e-6)) return true;
        return false;
    };
    for (const auto& s : brute.all()) CHECK(contains(bb, s.f));
    for (const auto& s : bb.all()) CHECK(contains(brute, s.f));
    std::printf("frontera exhaustiva=%zu, B&B=%zu, fallos=%d\n", brute.all().size(), bb.all().size(), failures);
    return failures ? 1 : 0;
}
