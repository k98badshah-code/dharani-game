#pragma once

#include <cstdint>
#include <limits>
#include <vector>

namespace dharani::pathing {

enum class TerrainType : std::uint8_t {
    Road      = 0, // Fast dry road (cost 1)
    Plain     = 1, // Normal ground (cost 2)
    Mud       = 2, // Heavy ground, worse in Varsha (cost 3..6)
    RiverFord = 3, // Passable in dry/light rain, BLOCKED in peak Varsha monsoon
    Blocked   = 4  // Impassable cliff/wall/deep river
};

struct FlowVec {
    float dx = 0.0f;
    float dy = 0.0f;
};

struct GridCoord {
    int x = 0;
    int y = 0;

    [[nodiscard]] bool operator==(const GridCoord& other) const noexcept {
        return x == other.x && y == other.y;
    }
};

class FlowField {
public:
    static constexpr std::uint32_t kUnreachable = std::numeric_limits<std::uint32_t>::max();

    FlowField(int width, int height);

    [[nodiscard]] int width() const noexcept { return width_; }
    [[nodiscard]] int height() const noexcept { return height_; }
    [[nodiscard]] bool in_bounds(int x, int y) const noexcept;

    void set_terrain(int x, int y, TerrainType type);
    [[nodiscard]] TerrainType terrain(int x, int y) const noexcept;

    // Effective traversal cost given current monsoon state.
    // Returns kUnreachable if cell is Blocked or a RiverFord flooded by peak Varsha.
    [[nodiscard]] std::uint32_t cell_cost(int x, int y, double monsoon_intensity, double ford_block_threshold) const noexcept;

    // Runs deterministic Dijkstra integration from one or more goal cells, then builds normalized flow vectors.
    void compute(const std::vector<GridCoord>& goals, double monsoon_intensity, double ford_block_threshold);
    void compute(GridCoord goal, double monsoon_intensity, double ford_block_threshold);

    [[nodiscard]] std::uint32_t distance_cost(int x, int y) const noexcept;
    [[nodiscard]] bool is_reachable(int x, int y) const noexcept;
    [[nodiscard]] FlowVec direction(int x, int y) const noexcept;

    // Traces a cell-to-cell path following the computed flow field up to max_steps.
    [[nodiscard]] std::vector<GridCoord> trace_path(GridCoord start, int max_steps = 512) const;

private:
    [[nodiscard]] int idx(int x, int y) const noexcept { return y * width_ + x; }

    int width_  = 0;
    int height_ = 0;
    std::vector<TerrainType>   terrain_;
    std::vector<std::uint32_t> integration_;
    std::vector<FlowVec>       flow_;
};

} // namespace dharani::pathing
