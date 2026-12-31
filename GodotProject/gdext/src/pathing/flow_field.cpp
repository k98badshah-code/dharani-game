#include "pathing/flow_field.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <queue>

namespace dharani::pathing {

namespace {

struct QueueNode {
    std::uint32_t cost = 0;
    int           x    = 0;
    int           y    = 0;

    bool operator>(const QueueNode& other) const noexcept {
        if (cost != other.cost) return cost > other.cost;
        if (y != other.y) return y > other.y;
        return x > other.x;
    }
};

constexpr std::array<GridCoord, 4> kCardinalDirs{{
    { 1,  0},
    {-1,  0},
    { 0,  1},
    { 0, -1}
}};

} // namespace

FlowField::FlowField(int width, int height)
    : width_(std::max(0, width)),
      height_(std::max(0, height)),
      terrain_(static_cast<std::size_t>(width_ * height_), TerrainType::Plain),
      integration_(static_cast<std::size_t>(width_ * height_), kUnreachable),
      flow_(static_cast<std::size_t>(width_ * height_), FlowVec{0.0f, 0.0f}) {}

bool FlowField::in_bounds(int x, int y) const noexcept {
    return x >= 0 && y >= 0 && x < width_ && y < height_;
}

void FlowField::set_terrain(int x, int y, TerrainType type) {
    if (!in_bounds(x, y)) return;
    terrain_[static_cast<std::size_t>(idx(x, y))] = type;
}

TerrainType FlowField::terrain(int x, int y) const noexcept {
    if (!in_bounds(x, y)) return TerrainType::Blocked;
    return terrain_[static_cast<std::size_t>(idx(x, y))];
}

std::uint32_t FlowField::cell_cost(
    int x,
    int y,
    double monsoon_intensity,
    double ford_block_threshold
) const noexcept {
    if (!in_bounds(x, y)) return kUnreachable;
    const double clamped_rain = std::clamp(monsoon_intensity, 0.0, 1.0);
    switch (terrain(x, y)) {
        case TerrainType::Road:
            return 1U;
        case TerrainType::Plain:
            return clamped_rain > 0.5 ? 3U : 2U;
        case TerrainType::Mud: {
            const double extra = clamped_rain * 3.0;
            return static_cast<std::uint32_t>(3.0 + extra + 0.5);
        }
        case TerrainType::RiverFord:
            if (clamped_rain >= ford_block_threshold) {
                return kUnreachable;
            }
            return clamped_rain >= 0.4 ? 5U : 3U;
        case TerrainType::Blocked:
            return kUnreachable;
    }
    return kUnreachable;
}

void FlowField::compute(
    GridCoord goal,
    double monsoon_intensity,
    double ford_block_threshold
) {
    compute(std::vector<GridCoord>{goal}, monsoon_intensity, ford_block_threshold);
}

void FlowField::compute(
    const std::vector<GridCoord>& goals,
    double monsoon_intensity,
    double ford_block_threshold
) {
    std::fill(integration_.begin(), integration_.end(), kUnreachable);
    std::fill(flow_.begin(), flow_.end(), FlowVec{0.0f, 0.0f});

    std::priority_queue<QueueNode, std::vector<QueueNode>, std::greater<QueueNode>> pq;

    for (const GridCoord& g : goals) {
        if (!in_bounds(g.x, g.y)) continue;
        if (cell_cost(g.x, g.y, monsoon_intensity, ford_block_threshold) == kUnreachable) {
            continue;
        }
        const auto index = static_cast<std::size_t>(idx(g.x, g.y));
        if (integration_[index] != 0U) {
            integration_[index] = 0U;
            pq.push(QueueNode{0U, g.x, g.y});
        }
    }

    while (!pq.empty()) {
        const QueueNode cur = pq.top();
        pq.pop();

        const auto cur_idx = static_cast<std::size_t>(idx(cur.x, cur.y));
        if (cur.cost > integration_[cur_idx]) continue;

        for (const GridCoord& d : kCardinalDirs) {
            const int nx = cur.x + d.x;
            const int ny = cur.y + d.y;
            if (!in_bounds(nx, ny)) continue;

            const std::uint32_t step_cost = cell_cost(nx, ny, monsoon_intensity, ford_block_threshold);
            if (step_cost == kUnreachable) continue;

            const std::uint32_t new_cost = cur.cost + step_cost;
            const auto n_idx = static_cast<std::size_t>(idx(nx, ny));
            if (new_cost < integration_[n_idx]) {
                integration_[n_idx] = new_cost;
                pq.push(QueueNode{new_cost, nx, ny});
            }
        }
    }

    // Build normalized flow vectors pointing to the lowest-cost reachable cardinal neighbor.
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const auto c_idx = static_cast<std::size_t>(idx(x, y));
            const std::uint32_t self_dist = integration_[c_idx];
            if (self_dist == kUnreachable || self_dist == 0U) {
                continue;
            }

            std::uint32_t best_dist = self_dist;
            int best_dx = 0;
            int best_dy = 0;

            for (const GridCoord& d : kCardinalDirs) {
                const int nx = x + d.x;
                const int ny = y + d.y;
                if (!in_bounds(nx, ny)) continue;
                const std::uint32_t nd = integration_[static_cast<std::size_t>(idx(nx, ny))];
                if (nd < best_dist) {
                    best_dist = nd;
                    best_dx = d.x;
                    best_dy = d.y;
                }
            }

            if (best_dx != 0 || best_dy != 0) {
                const float len = std::sqrt(static_cast<float>(best_dx * best_dx + best_dy * best_dy));
                flow_[c_idx] = FlowVec{
                    static_cast<float>(best_dx) / len,
                    static_cast<float>(best_dy) / len
                };
            }
        }
    }
}

std::uint32_t FlowField::distance_cost(int x, int y) const noexcept {
    if (!in_bounds(x, y)) return kUnreachable;
    return integration_[static_cast<std::size_t>(idx(x, y))];
}

bool FlowField::is_reachable(int x, int y) const noexcept {
    return distance_cost(x, y) != kUnreachable;
}

FlowVec FlowField::direction(int x, int y) const noexcept {
    if (!in_bounds(x, y)) return FlowVec{0.0f, 0.0f};
    return flow_[static_cast<std::size_t>(idx(x, y))];
}

std::vector<GridCoord> FlowField::trace_path(GridCoord start, int max_steps) const {
    std::vector<GridCoord> path;
    if (!in_bounds(start.x, start.y) || !is_reachable(start.x, start.y)) {
        return path;
    }

    GridCoord cur = start;
    path.push_back(cur);

    for (int step = 0; step < max_steps; ++step) {
        if (distance_cost(cur.x, cur.y) == 0U) {
            break;
        }
        const FlowVec dir = direction(cur.x, cur.y);
        if (dir.dx == 0.0f && dir.dy == 0.0f) {
            break;
        }
        const int nx = cur.x + static_cast<int>(std::lround(dir.dx));
        const int ny = cur.y + static_cast<int>(std::lround(dir.dy));
        if (!in_bounds(nx, ny) || distance_cost(nx, ny) >= distance_cost(cur.x, cur.y)) {
            break;
        }
        cur = GridCoord{nx, ny};
        path.push_back(cur);
    }
    return path;
}

} // namespace dharani::pathing
