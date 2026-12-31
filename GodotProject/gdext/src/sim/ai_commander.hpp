#pragma once

#include "sim/dharani_types.hpp"
#include "sim/world_sim.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace dharani::sim {

enum class AiDecision : std::uint8_t {
    ExpandJala         = 0,
    TrainKuntaCounter  = 1, // Spear/Padati counter against Ashva/Gaja threats
    TrainCavalryFlank  = 2, // Ashva flank against Dhanur/Baan threats
    LaunchBaanVolley   = 3, // Rocket volley when dry & high-value targets exist
    HoldFordDefense    = 4, // Hold flooded river ford during peak Varsha monsoon
    PushSiege          = 5, // Advance siege pressure when economy/morale are healthy
    RallyMorale        = 6  // Trigger Rally Horn when allied morale is critical
};

[[nodiscard]] constexpr std::string_view ai_decision_name(AiDecision d) noexcept {
    switch (d) {
        case AiDecision::ExpandJala:        return "ExpandJala";
        case AiDecision::TrainKuntaCounter: return "TrainKuntaCounter";
        case AiDecision::TrainCavalryFlank: return "TrainCavalryFlank";
        case AiDecision::LaunchBaanVolley:  return "LaunchBaanVolley";
        case AiDecision::HoldFordDefense:   return "HoldFordDefense";
        case AiDecision::PushSiege:         return "PushSiege";
        case AiDecision::RallyMorale:       return "RallyMorale";
    }
    return "PushSiege";
}

struct AiEvaluation {
    AiDecision  decision = AiDecision::PushSiege;
    double      score    = 0.0;
    std::string rationale;
};

class AiCommander {
public:
    AiCommander() = default;

    [[nodiscard]] AiEvaluation evaluate(
        const WorldSim& sim,
        int team_id,
        const std::vector<UnitClass>& enemy_composition
    ) const;
};

} // namespace dharani::sim
