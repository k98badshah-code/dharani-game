#pragma once

#include "sim/dharani_types.hpp"

#include <cstdint>
#include <vector>

namespace dharani::sim {

struct SimConfig {
    static constexpr double kFixedDt = 1.0 / 20.0; // Deterministic 20 Hz simulation tick

    double max_jala               = 1000.0;
    double varsha_refill_per_sec  = 18.0; // Multiplied by monsoon_intensity
    double grishma_drain_per_sec  = 12.0; // Multiplied by (0.5 + drought_heat)
    double base_jala_consumption  = 2.0;  // Per-second baseline settlement usage
    double baan_rain_dampen_max   = 0.55; // Max damage reduction at monsoon_intensity == 1.0
    double rout_morale_threshold  = 20.0;
    double rally_morale_bonus     = 28.0;
    double duel_win_morale_surge  = 24.0;
    double duel_loss_morale_shock = 32.0;
};

class WorldSim {
public:
    explicit WorldSim(SimConfig config = {});

    // Fixed-timestep accumulator advance. Returns number of 20 Hz ticks executed.
    int step(double frame_delta_sec);

    // Executes exactly one deterministic 20 Hz tick.
    void fixed_tick();

    [[nodiscard]] std::uint64_t tick_count() const noexcept { return tick_count_; }
    [[nodiscard]] double sim_time_sec() const noexcept { return static_cast<double>(tick_count_) * SimConfig::kFixedDt; }
    [[nodiscard]] const SimConfig& config() const noexcept { return config_; }

    // Economy & Epoch
    [[nodiscard]] ResourcePool& resources() noexcept { return resources_; }
    [[nodiscard]] const ResourcePool& resources() const noexcept { return resources_; }
    [[nodiscard]] Epoch current_epoch() const noexcept { return epoch_; }
    [[nodiscard]] static ResourcePool epoch_cost(Epoch target) noexcept;
    bool try_advance_epoch();

    // Weather & Jala
    [[nodiscard]] WeatherState& weather() noexcept { return weather_; }
    [[nodiscard]] const WeatherState& weather() const noexcept { return weather_; }
    [[nodiscard]] bool is_river_ford_blocked() const noexcept;
    [[nodiscard]] double effective_move_speed(UnitClass cls) const noexcept;
    [[nodiscard]] double baan_dampen_multiplier() const noexcept;

    // Counter-triangle & combat math (pure, tier-invariant)
    [[nodiscard]] static double counter_multiplier(UnitClass attacker, UnitClass defender) noexcept;
    [[nodiscard]] double compute_attack_damage(
        const SquadState& attacker,
        const SquadState& defender
    ) const noexcept;
    double apply_attack(std::uint32_t attacker_id, std::uint32_t defender_id);

    // Squads
    std::uint32_t spawn_squad(
        std::uint8_t faction_id,
        UnitClass unit_class,
        double pos_x = 0.0,
        double pos_y = 0.0
    );
    [[nodiscard]] SquadState* find_squad(std::uint32_t id) noexcept;
    [[nodiscard]] const SquadState* find_squad(std::uint32_t id) const noexcept;
    [[nodiscard]] const std::vector<SquadState>& squads() const noexcept { return squads_; }

    // Visual scaling query (NEVER mutates simulation state)
    [[nodiscard]] static SquadVisualDensity visual_density_for(
        UnitClass unit_class,
        QualityTier tier
    ) noexcept;

    // Morale & Senapati duel impact
    void apply_rally_horn(std::uint8_t faction_id);
    void resolve_senapati_duel(std::uint32_t winner_squad_id, std::uint32_t loser_squad_id);

    // Settlements & Dharma-Danda
    std::uint32_t add_settlement(std::uint8_t owner_faction_id, double pos_x, double pos_y, double initial_score = 20.0);
    [[nodiscard]] SettlementState* find_settlement(std::uint32_t id) noexcept;
    [[nodiscard]] const SettlementState* find_settlement(std::uint32_t id) const noexcept;
    void adjust_dharma_danda(std::uint32_t settlement_id, double delta, std::uint8_t flip_to_faction_id = 1);

private:
    void update_weather_and_jala(double dt);
    void update_morale_states();
    void evaluate_settlement_status(SettlementState& settlement, std::uint8_t flip_to_faction_id);

    SimConfig                    config_{};
    std::uint64_t                tick_count_         = 0;
    double                       accumulator_        = 0.0;
    ResourcePool                 resources_{};
    Epoch                        epoch_              = Epoch::Vasti;
    WeatherState                 weather_{};
    std::uint32_t                next_squad_id_      = 1;
    std::uint32_t                next_settlement_id_ = 1;
    std::vector<SquadState>      squads_;
    std::vector<SettlementState> settlements_;
};

} // namespace dharani::sim
