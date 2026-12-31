#include "sim/panchayat_guild.hpp"

#include <algorithm>

namespace dharani::sim {

namespace {

constexpr double kBaseAnnaPerWorker   = 2.2;
constexpr double kBaseKashtaPerWorker = 1.8;
constexpr double kBaseLohaPerWorker   = 1.2;
constexpr double kBaseMudraPerWorker  = 1.5;

[[nodiscard]] double adjacency_multiplier(std::uint32_t adjacent_count) noexcept {
    const double bonus = std::min(0.60, static_cast<double>(adjacent_count) * 0.15);
    return 1.0 + bonus;
}

} // namespace

PanchayatGuild::PanchayatGuild(std::uint32_t max_workers)
    : max_workers_(max_workers) {}

bool PanchayatGuild::assign_worker(GuildType guild, std::uint32_t count) noexcept {
    if (count == 0) {
        return true;
    }
    if (count > available_workers()) {
        return false;
    }
    switch (guild) {
        case GuildType::Agrarian: allocation_.agrarian_workers += count; break;
        case GuildType::Timber:   allocation_.timber_workers   += count; break;
        case GuildType::Artisan:  allocation_.artisan_workers  += count; break;
        case GuildType::Caravan:  allocation_.caravan_workers  += count; break;
    }
    return true;
}

void PanchayatGuild::set_adjacency_bonus(GuildType guild, std::uint32_t adjacent_districts) noexcept {
    switch (guild) {
        case GuildType::Agrarian: allocation_.agrarian_adjacency = adjacent_districts; break;
        case GuildType::Timber:   allocation_.timber_adjacency   = adjacent_districts; break;
        case GuildType::Artisan:  allocation_.artisan_adjacency  = adjacent_districts; break;
        case GuildType::Caravan:  allocation_.caravan_adjacency  = adjacent_districts; break;
    }
}

std::uint32_t PanchayatGuild::available_workers() const noexcept {
    const std::uint32_t used = allocation_.total_workers();
    return used >= max_workers_ ? 0U : (max_workers_ - used);
}

ResourcePool PanchayatGuild::compute_yield_per_sec() const noexcept {
    ResourcePool y{};
    y.anna = static_cast<double>(allocation_.agrarian_workers) *
             kBaseAnnaPerWorker * adjacency_multiplier(allocation_.agrarian_adjacency);
    y.kashta = static_cast<double>(allocation_.timber_workers) *
               kBaseKashtaPerWorker * adjacency_multiplier(allocation_.timber_adjacency);
    y.loha = static_cast<double>(allocation_.artisan_workers) *
             kBaseLohaPerWorker * adjacency_multiplier(allocation_.artisan_adjacency);
    y.mudra = static_cast<double>(allocation_.caravan_workers) *
              kBaseMudraPerWorker * adjacency_multiplier(allocation_.caravan_adjacency);
    y.jala = 0.0;
    return y;
}

void PanchayatGuild::tick_production(ResourcePool& pool, double dt, double max_jala) const noexcept {
    if (dt <= 0.0) {
        return;
    }
    const ResourcePool rate = compute_yield_per_sec();
    pool.add({rate.anna * dt, rate.kashta * dt, rate.loha * dt, rate.mudra * dt, 0.0}, max_jala);
}

} // namespace dharani::sim
