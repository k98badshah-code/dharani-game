#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>

namespace dharani::sim {

// 4 core economic resources + Jala (water reservoir metric)
struct ResourcePool {
    double anna   = 0.0; // Grain / food
    double kashta = 0.0; // Timber / wood
    double loha   = 0.0; // Iron / steel
    double mudra  = 0.0; // Coin / treasury
    double jala   = 0.0; // Reservoir water level [0, max_jala]

    [[nodiscard]] bool can_afford(const ResourcePool& cost) const noexcept {
        return anna >= cost.anna &&
               kashta >= cost.kashta &&
               loha >= cost.loha &&
               mudra >= cost.mudra &&
               jala >= cost.jala;
    }

    void spend(const ResourcePool& cost) noexcept {
        anna   = std::max(0.0, anna - cost.anna);
        kashta = std::max(0.0, kashta - cost.kashta);
        loha   = std::max(0.0, loha - cost.loha);
        mudra  = std::max(0.0, mudra - cost.mudra);
        jala   = std::max(0.0, jala - cost.jala);
    }

    void add(const ResourcePool& delta, double max_jala) noexcept {
        anna   = std::max(0.0, anna + delta.anna);
        kashta = std::max(0.0, kashta + delta.kashta);
        loha   = std::max(0.0, loha + delta.loha);
        mudra  = std::max(0.0, mudra + delta.mudra);
        jala   = std::clamp(jala + delta.jala, 0.0, max_jala);
    }
};

enum class Epoch : std::uint8_t {
    Vasti     = 0,
    Shreni    = 1,
    Durga     = 2,
    Digvijaya = 3
};

[[nodiscard]] constexpr std::string_view epoch_name(Epoch e) noexcept {
    switch (e) {
        case Epoch::Vasti:     return "Vasti";
        case Epoch::Shreni:    return "Shreni";
        case Epoch::Durga:     return "Durga";
        case Epoch::Digvijaya: return "Digvijaya";
    }
    return "Vasti";
}

// Primary simulation seasons: Varsha, Grishma (optional Sharad, Hemanta parity with monsoon_curves.json)
enum class Season : std::uint8_t {
    Varsha  = 0, // Monsoon season (heavy rain, mud, ford flooding, Jala refill)
    Grishma = 1  // Dry summer season (heat, drought drain, dry ground)
};

[[nodiscard]] constexpr std::string_view season_name(Season s) noexcept {
    switch (s) {
        case Season::Varsha:  return "Varsha";
        case Season::Grishma: return "Grishma";
    }
    return "Varsha";
}

enum class QualityTier : std::uint8_t {
    PhoneLow  = 0,
    PhoneMid  = 1,
    PhoneHigh = 2,
    PcLow     = 3,
    PcMid     = 4,
    PcHigh    = 5
};

[[nodiscard]] constexpr std::string_view quality_tier_name(QualityTier t) noexcept {
    switch (t) {
        case QualityTier::PhoneLow:  return "phone_low";
        case QualityTier::PhoneMid:  return "phone_mid";
        case QualityTier::PhoneHigh: return "phone_high";
        case QualityTier::PcLow:     return "pc_low";
        case QualityTier::PcMid:     return "pc_mid";
        case QualityTier::PcHigh:    return "pc_high";
    }
    return "pc_mid";
}

enum class UnitClass : std::uint8_t {
    Padati   = 0, // Infantry / spearmen (beats Ashva)
    Ashva    = 1, // Cavalry (beats Dhanur)
    Dhanur   = 2, // Archers (beats Padati)
    Gaja     = 3, // War Elephants (heavy shock, beats Padati & fortifications)
    Baan     = 4, // Mysorean-style iron-cased rocketeers (dampened by Varsha rain)
    Senapati = 5  // Hero commander (duels drive morale swings)
};

struct UnitBaseStats {
    double max_hp         = 100.0;
    double base_damage    = 10.0;
    double attack_range   = 1.5;
    double move_speed     = 3.0;
    double mud_penalty    = 0.25; // Fraction lost at peak Varsha monsoon
    bool   rain_dampened  = false;
    double base_visual_soldiers = 12.0; // Reference density at PcHigh
};

[[nodiscard]] constexpr UnitBaseStats default_unit_stats(UnitClass cls) noexcept {
    switch (cls) {
        case UnitClass::Padati:
            return {120.0, 11.0, 1.5, 3.0, 0.20, false, 16.0};
        case UnitClass::Ashva:
            return {105.0, 14.0, 1.8, 5.2, 0.45, false, 8.0};
        case UnitClass::Dhanur:
            return {80.0,  10.0, 12.0, 3.1, 0.18, false, 12.0};
        case UnitClass::Gaja:
            return {280.0, 26.0, 2.2, 2.2, 0.35, false, 2.0};
        case UnitClass::Baan:
            return {75.0,  22.0, 16.0, 2.8, 0.25, true,  6.0};
        case UnitClass::Senapati:
            return {240.0, 28.0, 2.0, 4.0, 0.15, false, 1.0};
    }
    return {};
}

// Visual-only scaling descriptor. Gameplay stats NEVER depend on this struct.
struct SquadVisualDensity {
    std::uint32_t sub_soldiers     = 1;
    float         density_scale    = 1.0f;
    float         formation_spread = 1.0f;
    std::uint8_t  lod_bias         = 0;

    [[nodiscard]] static constexpr float tier_multiplier(QualityTier tier) noexcept {
        switch (tier) {
            case QualityTier::PhoneLow:  return 0.25f;
            case QualityTier::PhoneMid:  return 0.40f;
            case QualityTier::PhoneHigh: return 0.60f;
            case QualityTier::PcLow:     return 0.55f;
            case QualityTier::PcMid:     return 0.80f;
            case QualityTier::PcHigh:    return 1.00f;
        }
        return 1.0f;
    }

    [[nodiscard]] static constexpr std::uint8_t tier_lod_bias(QualityTier tier) noexcept {
        switch (tier) {
            case QualityTier::PhoneLow:  return 2;
            case QualityTier::PhoneMid:  return 1;
            case QualityTier::PhoneHigh: return 0;
            case QualityTier::PcLow:     return 1;
            case QualityTier::PcMid:     return 0;
            case QualityTier::PcHigh:    return 0;
        }
        return 0;
    }

    [[nodiscard]] static constexpr SquadVisualDensity compute(UnitClass cls, QualityTier tier) noexcept {
        const float mult = tier_multiplier(tier);
        const double ref_count = default_unit_stats(cls).base_visual_soldiers;
        if (cls == UnitClass::Senapati) {
            return SquadVisualDensity{1U, mult, 1.0f, tier_lod_bias(tier)};
        }
        const auto scaled = static_cast<std::uint32_t>(ref_count * static_cast<double>(mult) + 0.5);
        const std::uint32_t clamped = scaled < 1U ? 1U : scaled;
        const float spread = 0.85f + 0.30f * mult;
        return SquadVisualDensity{clamped, mult, spread, tier_lod_bias(tier)};
    }
};

struct WeatherState {
    Season season            = Season::Varsha;
    double season_timer_sec  = 0.0;
    double season_length_sec = 120.0;
    double monsoon_intensity = 0.6;  // [0.0 .. 1.0], meaningful during Varsha
    double drought_heat      = 0.0;  // [0.0 .. 1.0], meaningful during Grishma
    double ford_block_thresh = 0.75; // Peak Varsha blocks river fords when >= this
};

enum class SettlementStatus : std::uint8_t {
    Loyal    = 0,
    Unrest   = 1,
    Revolt   = 2,
    Flipped  = 3
};

struct DharmaDandaState {
    // Score in [-100.0, +100.0]:
    //   Positive => Dharma (righteous governance, loyalty bonus)
    //   Negative => Danda (harsh coercion, unrest/revolt/flip risk)
    double score              = 20.0;
    double unrest_threshold   = -25.0;
    double revolt_threshold   = -55.0;
    double flip_threshold     = -85.0;
    SettlementStatus status   = SettlementStatus::Loyal;
};

struct SquadState {
    std::uint32_t id         = 0;
    std::uint8_t  faction_id = 0;
    UnitClass     unit_class = UnitClass::Padati;
    double        hp         = 120.0;
    double        max_hp     = 120.0;
    double        morale     = 100.0; // [0.0 .. 100.0]
    double        pos_x      = 0.0;
    double        pos_y      = 0.0;
    bool          routing    = false;
    bool          alive      = true;
};

struct SettlementState {
    std::uint32_t    id               = 0;
    std::uint8_t     owner_faction_id = 0;
    double           pos_x            = 0.0;
    double           pos_y            = 0.0;
    DharmaDandaState dharma_danda{};
    bool             revolting        = false;
};

} // namespace dharani::sim
