#include "sim/world_sim.hpp"

#include <algorithm>
#include <cmath>

namespace dharani::sim {

WorldSim::WorldSim(SimConfig config)
    : config_(config) {
    resources_.anna   = 250.0;
    resources_.kashta = 200.0;
    resources_.loha   = 100.0;
    resources_.mudra  = 150.0;
    resources_.jala   = 500.0;
}

int WorldSim::step(double frame_delta_sec) {
    if (frame_delta_sec <= 0.0) {
        return 0;
    }
    accumulator_ += frame_delta_sec;
    int ticks = 0;
    constexpr double kEps = 1e-12;
    while (accumulator_ + kEps >= SimConfig::kFixedDt) {
        accumulator_ = std::max(0.0, accumulator_ - SimConfig::kFixedDt);
        fixed_tick();
        ++ticks;
    }
    return ticks;
}

void WorldSim::fixed_tick() {
    update_weather_and_jala(SimConfig::kFixedDt);
    update_morale_states();
    ++tick_count_;
}

void WorldSim::update_weather_and_jala(double dt) {
    weather_.season_timer_sec += dt;
    if (weather_.season_length_sec > 0.0 && weather_.season_timer_sec >= weather_.season_length_sec) {
        weather_.season_timer_sec -= weather_.season_length_sec;
        weather_.season = (weather_.season == Season::Varsha) ? Season::Grishma : Season::Varsha;
    }

    if (weather_.season == Season::Varsha) {
        const double rain = std::clamp(weather_.monsoon_intensity, 0.0, 1.0);
        const double net_rate = (config_.varsha_refill_per_sec * rain) - config_.base_jala_consumption;
        resources_.jala = std::clamp(resources_.jala + net_rate * dt, 0.0, config_.max_jala);
    } else {
        const double heat = std::clamp(weather_.drought_heat, 0.0, 1.0);
        const double drain = config_.grishma_drain_per_sec * (0.5 + heat) + config_.base_jala_consumption;
        resources_.jala = std::clamp(resources_.jala - drain * dt, 0.0, config_.max_jala);
    }
}

void WorldSim::update_morale_states() {
    for (SquadState& s : squads_) {
        if (!s.alive) continue;
        s.morale = std::clamp(s.morale, 0.0, 100.0);
        s.routing = (s.morale <= config_.rout_morale_threshold);
    }
}

ResourcePool WorldSim::epoch_cost(Epoch target) noexcept {
    switch (target) {
        case Epoch::Vasti:     return {0.0, 0.0, 0.0, 0.0, 0.0};
        case Epoch::Shreni:    return {200.0, 150.0, 50.0, 100.0, 100.0};
        case Epoch::Durga:     return {500.0, 350.0, 250.0, 300.0, 250.0};
        case Epoch::Digvijaya: return {1000.0, 700.0, 650.0, 800.0, 400.0};
    }
    return {};
}

bool WorldSim::try_advance_epoch() {
    if (epoch_ == Epoch::Digvijaya) {
        return false;
    }
    const auto next = static_cast<Epoch>(static_cast<std::uint8_t>(epoch_) + 1U);
    const ResourcePool cost = epoch_cost(next);
    if (!resources_.can_afford(cost)) {
        return false;
    }
    resources_.spend(cost);
    epoch_ = next;
    return true;
}

bool WorldSim::is_river_ford_blocked() const noexcept {
    return weather_.season == Season::Varsha &&
           weather_.monsoon_intensity >= weather_.ford_block_thresh;
}

double WorldSim::effective_move_speed(UnitClass cls) const noexcept {
    const UnitBaseStats stats = default_unit_stats(cls);
    if (weather_.season == Season::Varsha) {
        const double rain = std::clamp(weather_.monsoon_intensity, 0.0, 1.0);
        return stats.move_speed * (1.0 - stats.mud_penalty * rain);
    }
    return stats.move_speed;
}

double WorldSim::baan_dampen_multiplier() const noexcept {
    if (weather_.season != Season::Varsha) {
        return 1.0;
    }
    const double rain = std::clamp(weather_.monsoon_intensity, 0.0, 1.0);
    return std::max(0.25, 1.0 - config_.baan_rain_dampen_max * rain);
}

double WorldSim::counter_multiplier(UnitClass attacker, UnitClass defender) noexcept {
    // Core triangle:
    //   Padati (spearmen) > Ashva (cavalry)
    //   Ashva (cavalry)   > Dhanur (archers) & Baan (rocketeers)
    //   Dhanur (archers)  > Padati (infantry)
    // Heavy & special:
    //   Gaja (elephant)   > Padati, Ashva; vulnerable to Dhanur & Baan
    //   Baan (rocket)     > Gaja, Padati
    if (attacker == UnitClass::Padati && defender == UnitClass::Ashva) return 1.5;
    if (attacker == UnitClass::Ashva && (defender == UnitClass::Dhanur || defender == UnitClass::Baan)) return 1.6;
    if (attacker == UnitClass::Dhanur && defender == UnitClass::Padati) return 1.35;
    if (attacker == UnitClass::Dhanur && defender == UnitClass::Gaja) return 1.35;
    if (attacker == UnitClass::Gaja && (defender == UnitClass::Padati || defender == UnitClass::Ashva)) return 1.5;
    if (attacker == UnitClass::Baan && defender == UnitClass::Gaja) return 1.65;
    if (attacker == UnitClass::Baan && defender == UnitClass::Padati) return 1.3;

    // Reverse disadvantaged matchups
    if (attacker == UnitClass::Ashva && defender == UnitClass::Padati) return 0.7;
    if (attacker == UnitClass::Padati && defender == UnitClass::Dhanur) return 0.85;
    if (attacker == UnitClass::Dhanur && defender == UnitClass::Ashva) return 0.7;
    return 1.0;
}

double WorldSim::compute_attack_damage(
    const SquadState& attacker,
    const SquadState& defender
) const noexcept {
    if (!attacker.alive || !defender.alive) {
        return 0.0;
    }
    const UnitBaseStats stats = default_unit_stats(attacker.unit_class);
    double dmg = stats.base_damage * counter_multiplier(attacker.unit_class, defender.unit_class);

    // Baan iron-cased rockets are dampened during Varsha monsoon rain
    if (stats.rain_dampened) {
        dmg *= baan_dampen_multiplier();
    }

    // Morale scales combat effectiveness; routing squads deal heavily reduced damage
    const double morale_factor = attacker.routing
        ? 0.45
        : (0.75 + 0.35 * (std::clamp(attacker.morale, 0.0, 100.0) / 100.0));
    dmg *= morale_factor;

    return std::max(0.0, dmg);
}

double WorldSim::apply_attack(std::uint32_t attacker_id, std::uint32_t defender_id) {
    const SquadState* attacker = find_squad(attacker_id);
    SquadState* defender = find_squad(defender_id);
    if (!attacker || !defender || !attacker->alive || !defender->alive) {
        return 0.0;
    }
    const double dmg = compute_attack_damage(*attacker, *defender);
    defender->hp = std::max(0.0, defender->hp - dmg);
    defender->morale = std::clamp(defender->morale - (dmg * 0.15), 0.0, 100.0);
    if (defender->hp <= 0.0) {
        defender->alive = false;
        defender->morale = 0.0;
        defender->routing = true;
    } else if (defender->morale <= config_.rout_morale_threshold) {
        defender->routing = true;
    }
    return dmg;
}

std::uint32_t WorldSim::spawn_squad(
    std::uint8_t faction_id,
    UnitClass unit_class,
    double pos_x,
    double pos_y
) {
    const UnitBaseStats stats = default_unit_stats(unit_class);
    SquadState s{};
    s.id         = next_squad_id_++;
    s.faction_id = faction_id;
    s.unit_class = unit_class;
    s.hp         = stats.max_hp;
    s.max_hp     = stats.max_hp;
    s.morale     = 100.0;
    s.pos_x      = pos_x;
    s.pos_y      = pos_y;
    s.routing    = false;
    s.alive      = true;
    squads_.push_back(s);
    return s.id;
}

SquadState* WorldSim::find_squad(std::uint32_t id) noexcept {
    for (SquadState& s : squads_) {
        if (s.id == id) return &s;
    }
    return nullptr;
}

const SquadState* WorldSim::find_squad(std::uint32_t id) const noexcept {
    for (const SquadState& s : squads_) {
        if (s.id == id) return &s;
    }
    return nullptr;
}

SquadVisualDensity WorldSim::visual_density_for(
    UnitClass unit_class,
    QualityTier tier
) noexcept {
    return SquadVisualDensity::compute(unit_class, tier);
}

void WorldSim::apply_rally_horn(std::uint8_t faction_id) {
    for (SquadState& s : squads_) {
        if (s.alive && s.faction_id == faction_id) {
            s.morale = std::clamp(s.morale + config_.rally_morale_bonus, 0.0, 100.0);
            s.routing = (s.morale <= config_.rout_morale_threshold);
        }
    }
}

void WorldSim::resolve_senapati_duel(std::uint32_t winner_squad_id, std::uint32_t loser_squad_id) {
    SquadState* winner = find_squad(winner_squad_id);
    SquadState* loser = find_squad(loser_squad_id);
    if (!winner || !loser) {
        return;
    }

    const std::uint8_t win_faction = winner->faction_id;
    const std::uint8_t lose_faction = loser->faction_id;

    loser->hp = 0.0;
    loser->alive = false;
    loser->morale = 0.0;
    loser->routing = true;

    for (SquadState& s : squads_) {
        if (!s.alive) continue;
        if (s.faction_id == win_faction) {
            s.morale = std::clamp(s.morale + config_.duel_win_morale_surge, 0.0, 100.0);
            s.routing = (s.morale <= config_.rout_morale_threshold);
        } else if (s.faction_id == lose_faction) {
            s.morale = std::clamp(s.morale - config_.duel_loss_morale_shock, 0.0, 100.0);
            s.routing = (s.morale <= config_.rout_morale_threshold);
        }
    }
}

std::uint32_t WorldSim::add_settlement(
    std::uint8_t owner_faction_id,
    double pos_x,
    double pos_y,
    double initial_score
) {
    SettlementState st{};
    st.id = next_settlement_id_++;
    st.owner_faction_id = owner_faction_id;
    st.pos_x = pos_x;
    st.pos_y = pos_y;
    st.dharma_danda.score = std::clamp(initial_score, -100.0, 100.0);
    evaluate_settlement_status(st, owner_faction_id);
    settlements_.push_back(st);
    return st.id;
}

SettlementState* WorldSim::find_settlement(std::uint32_t id) noexcept {
    for (SettlementState& st : settlements_) {
        if (st.id == id) return &st;
    }
    return nullptr;
}

const SettlementState* WorldSim::find_settlement(std::uint32_t id) const noexcept {
    for (const SettlementState& st : settlements_) {
        if (st.id == id) return &st;
    }
    return nullptr;
}

void WorldSim::adjust_dharma_danda(
    std::uint32_t settlement_id,
    double delta,
    std::uint8_t flip_to_faction_id
) {
    SettlementState* st = find_settlement(settlement_id);
    if (!st) return;
    st->dharma_danda.score = std::clamp(st->dharma_danda.score + delta, -100.0, 100.0);
    evaluate_settlement_status(*st, flip_to_faction_id);
}

void WorldSim::evaluate_settlement_status(SettlementState& settlement, std::uint8_t flip_to_faction_id) {
    DharmaDandaState& dd = settlement.dharma_danda;
    if (dd.score <= dd.flip_threshold) {
        dd.status = SettlementStatus::Flipped;
        settlement.revolting = true;
        if (flip_to_faction_id != settlement.owner_faction_id) {
            settlement.owner_faction_id = flip_to_faction_id;
            dd.score = 10.0; // Stabilize slightly under new banner
            dd.status = SettlementStatus::Loyal;
            settlement.revolting = false;
        }
    } else if (dd.score <= dd.revolt_threshold) {
        dd.status = SettlementStatus::Revolt;
        settlement.revolting = true;
    } else if (dd.score <= dd.unrest_threshold) {
        dd.status = SettlementStatus::Unrest;
        settlement.revolting = false;
    } else {
        dd.status = SettlementStatus::Loyal;
        settlement.revolting = false;
    }
}

} // namespace dharani::sim
