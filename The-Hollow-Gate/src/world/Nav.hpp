#pragma once
// 8-way A* pathfinding on the 8px navigation grid with no corner cutting,
// BFS nearest-reachable fallback (max 6 cells), and line-of-sight string-pulling.
// Templated so both the Frontier Map and Dungeon Floors share the same pathfinder.

#include "core/Types.hpp"
#include <queue>

namespace hg {

struct NavRoute {
    std::vector<Vector2> waypoints;
    bool active = false;
    Vector2 markerPos{};
    float markerTimer = 0.0f;
    bool markerBlocked = false;

    void clear() {
        waypoints.clear();
        active = false;
    }
};

namespace nav {

template <typename MapLike>
inline bool cellWalkable(const MapLike& map, int cx, int cy) {
    if (map.isSolidCell(cx, cy)) return false;
    Vector2 center{cx * NAV_CELL + NAV_CELL * 0.5f, cy * NAV_CELL + NAV_CELL * 0.5f};
    return !map.circleBlocked(center, 3.6f);
}

template <typename MapLike>
inline bool lineOfSight(const MapLike& map, Vector2 a, Vector2 b) {
    float d = dist(a, b);
    int steps = std::max(1, int(std::ceil(d / 3.0f)));
    for (int i = 0; i <= steps; ++i) {
        float t = float(i) / float(steps);
        Vector2 p{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
        if (map.circleBlocked(p, 3.8f)) return false;
    }
    return true;
}

template <typename MapLike>
inline bool findNearestWalkable(const MapLike& map, int sx, int sy, int maxRadius, int& outX, int& outY) {
    if (cellWalkable(map, sx, sy)) {
        outX = sx; outY = sy; return true;
    }
    std::vector<uint8_t> vis((maxRadius * 2 + 1) * (maxRadius * 2 + 1), 0);
    auto idx = [&](int x, int y) { return (y - sy + maxRadius) * (maxRadius * 2 + 1) + (x - sx + maxRadius); };
    std::queue<std::pair<int, int>> q;
    q.push({sx, sy});
    if (sx >= 0 && sy >= 0) vis[idx(sx, sy)] = 1;

    static constexpr int dx8[] = {1, -1, 0, 0, 1, 1, -1, -1};
    static constexpr int dy8[] = {0, 0, 1, -1, 1, -1, 1, -1};
    while (!q.empty()) {
        auto [cx, cy] = q.front(); q.pop();
        for (int k = 0; k < 8; ++k) {
            int nx = cx + dx8[k], ny = cy + dy8[k];
            if (std::abs(nx - sx) > maxRadius || std::abs(ny - sy) > maxRadius || !map.inBoundsCell(nx, ny)) continue;
            int id = idx(nx, ny);
            if (vis[id]) continue;
            vis[id] = 1;
            if (cellWalkable(map, nx, ny)) { outX = nx; outY = ny; return true; }
            q.push({nx, ny});
        }
    }
    return false;
}

template <typename MapLike>
inline bool computePath(const MapLike& map, Vector2 startWorld, Vector2 goalWorld,
                        std::vector<Vector2>& outPoints, Vector2& outActualGoal) {
    outPoints.clear();
    const int gw = map.gridW();
    const int gh = map.gridH();
    int sx = std::clamp(int(std::floor(startWorld.x / NAV_CELL)), 0, gw - 1);
    int sy = std::clamp(int(std::floor(startWorld.y / NAV_CELL)), 0, gh - 1);
    int gx = std::clamp(int(std::floor(goalWorld.x / NAV_CELL)), 0, gw - 1);
    int gy = std::clamp(int(std::floor(goalWorld.y / NAV_CELL)), 0, gh - 1);

    if (!cellWalkable(map, sx, sy) && !findNearestWalkable(map, sx, sy, 2, sx, sy)) return false;

    bool goalWasSnapped = false;
    if (!cellWalkable(map, gx, gy)) {
        if (!findNearestWalkable(map, gx, gy, 6, gx, gy)) return false;
        goalWasSnapped = true;
    }

    outActualGoal = goalWasSnapped
        ? Vector2{gx * NAV_CELL + NAV_CELL * 0.5f, gy * NAV_CELL + NAV_CELL * 0.5f}
        : (map.circleBlocked(goalWorld, 3.8f)
            ? Vector2{gx * NAV_CELL + NAV_CELL * 0.5f, gy * NAV_CELL + NAV_CELL * 0.5f}
            : goalWorld);

    if (sx == gx && sy == gy) { outPoints.push_back(outActualGoal); return true; }

    const int total = gw * gh;
    std::vector<float> gScore(total, 1e9f);
    std::vector<int> parent(total, -1);
    std::vector<uint8_t> closed(total, 0);

    struct Node { int idx; float f; bool operator>(const Node& o) const { return f > o.f; } };
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;

    auto heuristic = [&](int x, int y) {
        float dx = float(std::abs(x - gx)), dy = float(std::abs(y - gy));
        return (dx + dy) + (1.41421356f - 2.0f) * std::min(dx, dy);
    };

    int startIdx = sy * gw + sx, goalIdx = gy * gw + gx;
    gScore[startIdx] = 0.0f;
    open.push({startIdx, heuristic(sx, sy)});

    static constexpr int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
    bool found = false;
    while (!open.empty()) {
        Node cur = open.top(); open.pop();
        if (closed[cur.idx]) continue;
        closed[cur.idx] = 1;
        if (cur.idx == goalIdx) { found = true; break; }
        int cx = cur.idx % gw, cy = cur.idx / gw;
        for (int k = 0; k < 8; ++k) {
            int nx = cx + dirs[k][0], ny = cy + dirs[k][1];
            if (!map.inBoundsCell(nx, ny) || !cellWalkable(map, nx, ny)) continue;
            if (k >= 4 && (!cellWalkable(map, cx + dirs[k][0], cy) || !cellWalkable(map, cx, cy + dirs[k][1]))) continue;
            int nIdx = ny * gw + nx;
            if (closed[nIdx]) continue;
            float candG = gScore[cur.idx] + ((k < 4) ? 1.0f : 1.41421356f);
            if (candG < gScore[nIdx]) {
                gScore[nIdx] = candG;
                parent[nIdx] = cur.idx;
                open.push({nIdx, candG + heuristic(nx, ny)});
            }
        }
    }
    if (!found) return false;

    std::vector<Vector2> raw;
    for (int cur = goalIdx; cur != -1 && cur != startIdx; cur = parent[cur]) {
        if (cur == goalIdx) raw.push_back(outActualGoal);
        else raw.push_back({(cur % gw) * NAV_CELL + NAV_CELL * 0.5f, (cur / gw) * NAV_CELL + NAV_CELL * 0.5f});
    }
    std::reverse(raw.begin(), raw.end());

    Vector2 anchor = startWorld;
    size_t i = 0;
    while (i < raw.size()) {
        size_t furthest = i;
        for (size_t j = raw.size(); j > i + 1; --j) {
            if (lineOfSight(map, anchor, raw[j - 1])) { furthest = j - 1; break; }
        }
        outPoints.push_back(raw[furthest]);
        anchor = raw[furthest];
        i = furthest + 1;
    }
    return !outPoints.empty();
}

} // namespace nav
} // namespace hg
