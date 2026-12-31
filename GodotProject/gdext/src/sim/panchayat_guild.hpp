#pragma once

#include "sim/dharani_types.hpp"

#include <cstdint>

namespace dharani::sim {

enum class GuildType : std::uint8_t {
    Agrarian = 0, // Boosts Anna (grain)
    Timber   = 1, // Boosts Kashta (timber)
    Artisan  = 2, // Boosts Loha (iron/steel)
    Caravan  = 3  // Boosts Mudra (treasury)
};

struct GuildAllocation {
    std::uint32_t agrarian_workers = 0;
    std::uint32_t timber_workers   = 0;
    std::uint32_t artisan_workers  = 0;
    std::uint32_t caravan_workers  = 0;

    // Number of adjacent synergistic districts (e.g., Baoli near Agrarian, Foundry near Artisan)
    std::uint32_t agrarian_adjacency = 0;
    std::uint32_t timber_adjacency   = 0;
    std::uint32_t artisan_adjacency  = 0;
    std::uint32_t caravan_adjacency  = 0;

    [[nodiscard]] std::uint32_t total_workers() const noexcept {
        return agrarian_workers + timber_workers + artisan_workers + caravan_workers;
    }
};

class PanchayatGuild {
public:
    explicit PanchayatGuild(std::uint32_t max_workers = 40);

    bool assign_worker(GuildType guild, std::uint32_t count = 1) noexcept;
    void set_adjacency_bonus(GuildType guild, std::uint32_t adjacent_districts) noexcept;

    [[nodiscard]] const GuildAllocation& allocation() const noexcept { return allocation_; }
    [[nodiscard]] std::uint32_t max_workers() const noexcept { return max_workers_; }
    [[nodiscard]] std::uint32_t available_workers() const noexcept;

    // Computes per-second ResourcePool yield given base rates and adjacency bonuses (+15% per adjacent district, capped at +60%).
    [[nodiscard]] ResourcePool compute_yield_per_sec() const noexcept;

    // Applies dt seconds of guild production directly to a ResourcePool.
    void tick_production(ResourcePool& pool, double dt, double max_jala) const noexcept;

private:
    std::uint32_t   max_workers_ = 40;
    GuildAllocation allocation_{};
};

} // namespace dharani::sim
