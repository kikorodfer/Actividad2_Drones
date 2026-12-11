// Primitivas geométricas: orientación, intersección de segmentos, punto en polígono.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

struct Point { double x = 0, y = 0; };
using Polygon = std::vector<Point>;
constexpr double GEO_EPS = 1e-9;

inline double dist(Point a, Point b) { return std::hypot(a.x - b.x, a.y - b.y); }

// Producto vectorial (b-a)x(c-a): >0 giro antihorario, <0 horario, 0 colineales.
inline int orientation(Point a, Point b, Point c) {
    const double v = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    return v > GEO_EPS ? 1 : (v < -GEO_EPS ? -1 : 0);
}

// p, colineal con ab, ¿cae dentro de la caja del segmento?
inline bool onSegment(Point a, Point b, Point p) {
    return p.x >= std::min(a.x, b.x) - GEO_EPS && p.x <= std::max(a.x, b.x) + GEO_EPS &&
           p.y >= std::min(a.y, b.y) - GEO_EPS && p.y <= std::max(a.y, b.y) + GEO_EPS;
}

inline bool segmentsIntersect(Point p1, Point p2, Point p3, Point p4) {
    const int d1 = orientation(p3, p4, p1), d2 = orientation(p3, p4, p2);
    const int d3 = orientation(p1, p2, p3), d4 = orientation(p1, p2, p4);
    if (d1 * d2 < 0 && d3 * d4 < 0) return true;          // cruce propio
    return (d1 == 0 && onSegment(p3, p4, p1)) || (d2 == 0 && onSegment(p3, p4, p2)) ||
           (d3 == 0 && onSegment(p1, p2, p3)) || (d4 == 0 && onSegment(p1, p2, p4));
}

// Lanzamiento de rayo: cruces impares = dentro. El borde cuenta como dentro.
inline bool pointInPolygon(Point q, const Polygon& poly) {
    bool inside = false;
    for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
        const Point a = poly[i], b = poly[j];
        if (orientation(a, b, q) == 0 && onSegment(a, b, q)) return true;
        if ((a.y > q.y) != (b.y > q.y) && q.x < a.x + (b.x - a.x) * (q.y - a.y) / (b.y - a.y))
            inside = !inside;
    }
    return inside;
}

// Bloqueado si toca algún lado de una zona no-fly o queda en su interior.
inline bool segmentBlocked(Point a, Point b, const std::vector<Polygon>& zones) {
    const Point mid{(a.x + b.x) / 2, (a.y + b.y) / 2};
    for (const auto& z : zones) {
        for (size_t i = 0, j = z.size() - 1; i < z.size(); j = i++)
            if (segmentsIntersect(a, b, z[i], z[j])) return true;
        if (pointInPolygon(mid, z)) return true;
    }
    return false;
}
