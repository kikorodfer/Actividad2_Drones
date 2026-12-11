// Carga de la instancia .json y construcción del multigrafo dirigido de tramos.
#pragma once
#include <fstream>
#include <limits>
#include <queue>
#include <sstream>
#include "json.hpp"
#include "../geo_heuristic/geometry.hpp"

struct Circle { Point c; double radius, level; };   // zona sensible
struct Path { double d, r, e; };                    // distancia, riesgo, batería

constexpr double BASE_RISK = 0.05;                  // riesgo por unidad de longitud
constexpr double INF = std::numeric_limits<double>::infinity();

struct Instance {
    std::vector<Point> nodes;                       // 0 = hub, 1..n destinos, resto estaciones
    int n = 0;
    double battery = 0;
    Point wind;
    std::vector<Polygon> noFly;
    std::vector<Circle> sensitive;
    std::vector<std::vector<std::vector<Path>>> graph;  // graph[u][v] = caminos alternativos

    // Riesgo = base*longitud + nivel*cuerda dentro de cada círculo (analítico).
    double segmentRisk(Point a, Point b) const {
        const double len = dist(a, b);
        if (len < GEO_EPS) return 0;
        double risk = BASE_RISK * len;
        for (const auto& z : sensitive) {
            const double dx = b.x - a.x, dy = b.y - a.y, fx = a.x - z.c.x, fy = a.y - z.c.y;
            const double A = dx * dx + dy * dy, B = 2 * (fx * dx + fy * dy);
            const double C = fx * fx + fy * fy - z.radius * z.radius, disc = B * B - 4 * A * C;
            if (disc <= 0) continue;
            const double t0 = std::max(0.0, (-B - std::sqrt(disc)) / (2 * A));
            const double t1 = std::min(1.0, (-B + std::sqrt(disc)) / (2 * A));
            if (t1 > t0) risk += z.level * (t1 - t0) * len;
        }
        return risk;
    }
    // Consumo asimétrico: el viento a favor ahorra batería (grafo dirigido).
    double segmentEnergy(Point a, Point b) const {
        return dist(a, b) - (wind.x * (b.x - a.x) + wind.y * (b.y - a.y));
    }

    void buildGraph() {
        // Visibilidad: nodos + esquinas de no-fly + anillos alrededor de zonas sensibles.
        std::vector<Point> v = nodes;
        auto addWaypoint = [&](Point p) {
            for (const auto& z : noFly)
                if (pointInPolygon(p, z)) return;
            v.push_back(p);
        };
        for (const auto& z : noFly) {               // se asumen polígonos convexos
            Point c;
            for (auto p : z) { c.x += p.x / z.size(); c.y += p.y / z.size(); }
            for (auto p : z) {
                const double len = dist(c, p);
                addWaypoint({p.x + (p.x - c.x) / len * 0.5, p.y + (p.y - c.y) / len * 0.5});
            }
        }
        const double PI = std::acos(-1.0);
        for (const auto& s : sensitive)
            for (int i = 0; i < 8; ++i) {
                const double ang = PI * i / 4, rr = s.radius * 1.1;
                addWaypoint({s.c.x + rr * std::cos(ang), s.c.y + rr * std::sin(ang)});
            }

        const int V = static_cast<int>(v.size()), T = static_cast<int>(nodes.size());
        std::vector<std::vector<std::pair<int, Path>>> adj(V);
        for (int i = 0; i < V; ++i)
            for (int j = 0; j < V; ++j)
                if (i != j && !segmentBlocked(v[i], v[j], noFly))
                    adj[i].push_back({j, {dist(v[i], v[j]), segmentRisk(v[i], v[j]),
                                          segmentEnergy(v[i], v[j])}});

        graph.assign(T, std::vector<std::vector<Path>>(T));
        // Dijkstra doble: camino más corto (crit 0) y de menor riesgo (crit 1).
        for (int src = 0; src < T; ++src)
            for (int crit = 0; crit < 2; ++crit) {
                std::vector<double> key(V, INF);
                std::vector<Path> acc(V, {0, 0, 0});
                using QI = std::pair<double, int>;
                std::priority_queue<QI, std::vector<QI>, std::greater<QI>> q;
                key[src] = 0;
                q.push({0, src});
                while (!q.empty()) {
                    const auto [k, u] = q.top();
                    q.pop();
                    if (k > key[u]) continue;
                    for (const auto& [w, e] : adj[u]) {
                        const double nk = k + (crit == 0 ? e.d : e.r);
                        if (nk < key[w]) {
                            key[w] = nk;
                            acc[w] = {acc[u].d + e.d, acc[u].r + e.r, acc[u].e + e.e};
                            q.push({nk, w});
                        }
                    }
                }
                for (int dst = 0; dst < T; ++dst) {
                    if (dst == src || key[dst] == INF) continue;
                    auto& opts = graph[src][dst];
                    // El segundo camino solo se guarda si reduce el riesgo de forma apreciable.
                    if (opts.empty() || acc[dst].r < opts[0].r - 0.5) opts.push_back(acc[dst]);
                }
            }
    }
};

inline Instance loadInstance(const std::string& file) {
    std::ifstream in(file);
    if (!in) throw std::runtime_error("No se puede abrir " + file);
    std::stringstream ss;
    ss << in.rdbuf();
    const std::string text = ss.str();
    const Json j = JsonParser(text).parse();

    Instance I;
    auto pt = [](const Json& a) { return Point{a.arr.at(0).num, a.arr.at(1).num}; };
    I.battery = j.at("battery").num;
    I.wind = pt(j.at("wind"));
    I.nodes.push_back(pt(j.at("hub")));
    for (const auto& p : j.at("destinations").arr) I.nodes.push_back(pt(p));
    I.n = static_cast<int>(j.at("destinations").arr.size());
    for (const auto& p : j.at("stations").arr) I.nodes.push_back(pt(p));
    if (I.n < 1 || I.n > 57) throw std::runtime_error("Se admiten entre 1 y 57 destinos");
    for (const auto& z : j.at("no_fly").arr) {
        Polygon poly;
        for (const auto& p : z.arr) poly.push_back(pt(p));
        if (poly.size() < 3) throw std::runtime_error("Polígono con menos de 3 vértices");
        I.noFly.push_back(poly);
    }
    for (const auto& z : j.at("sensitive").arr)
        I.sensitive.push_back({pt(z.at("center")), z.at("radius").num, z.at("level").num});
    for (const auto& p : I.nodes)
        for (const auto& z : I.noFly)
            if (pointInPolygon(p, z)) throw std::runtime_error("Nodo dentro de una zona no-fly");
    I.buildGraph();
    // Pesos explícitos opcionales: sustituyen a los calculados si el tramo es factible.
    if (j.has("edges"))
        for (const auto& e : j.at("edges").arr) {
            auto& opts = I.graph.at(static_cast<size_t>(e.at("from").num))
                             .at(static_cast<size_t>(e.at("to").num));
            if (!opts.empty())
                opts = {{e.at("distance").num, e.at("risk").num, e.at("energy").num}};
        }
    return I;
}
