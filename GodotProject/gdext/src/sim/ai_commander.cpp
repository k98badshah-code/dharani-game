#include "sim/ai_commander.hpp"

#include <algorithm>
#include <array>

namespace dharani::sim {

AiEvaluation AiCommander::evaluate(
    const WorldSim& sim,
    int team_id,
    const std::vector<UnitClass>& enemy_composition
) const {
    const double max_jala = std::max(1.0, sim.config().max_jala);
    const double jala_ratio = std::clamp(sim.resources().jala / max_jala, 0.0, 1.0);
    const bool ford_blocked = sim.is_river_ford_blocked();
    const double baan_mult = sim.baan_dampen_multiplier();
    const bool is_varsha = (sim.weather().season == Season::Varsha);

    // Inspect allied morale for this team
    int allied_alive = 0;
    int allied_routing = 0;
    double morale_sum = 0.0;
    for (const SquadState& s : sim.squads()) {
        if (s.alive && static_cast<int>(s.faction_id) == team_id) {
            ++allied_alive;
            morale_sum += s.morale;
            if (s.routing || s.morale <= sim.config().rout_morale_threshold + 10.0) {
                ++allied_routing;
            }
        }
    }
    const double avg_morale = (allied_alive > 0) ? (morale_sum / static_cast<double>(allied_alive)) : 80.0;

    // Count enemy archetypes
    int enemy_heavy_cavalry = 0; // Ashva + Gaja
    int enemy_ranged        = 0; // Dhanur + Baan
    int enemy_elephants     = 0; // Gaja
    for (UnitClass cls : enemy_composition) {
        if (cls == UnitClass::Ashva) {
            ++enemy_heavy_cavalry;
        } else if (cls == UnitClass::Gaja) {
            ++enemy_heavy_cavalry;
            ++enemy_elephants;
        } else if (cls == UnitClass::Dhanur || cls == UnitClass::Baan) {
            ++enemy_ranged;
        }
    }

    // Score each candidate decision deterministically
    std::array<AiEvaluation, 7> candidates{{
        {AiDecision::ExpandJala,        0.15, "Jala reservoir is adequate."},
        {AiDecision::TrainKuntaCounter, 0.20, "Baseline spear/infantry balance."},
        {AiDecision::TrainCavalryFlank, 0.20, "Baseline cavalry screen."},
        {AiDecision::LaunchBaanVolley,  0.15, "Standard rocket readiness."},
        {AiDecision::HoldFordDefense,   0.15, "Standard river line guard."},
        {AiDecision::PushSiege,         0.35, "Healthy posture favors siege advance."},
        {AiDecision::RallyMorale,       0.05, "Allied morale is steady."}
    }};

    // 1. Drought / low Jala (< 35%)
    if (jala_ratio < 0.35) {
        const double urgency = (0.35 - jala_ratio) / 0.35; // 0..1
        candidates[0].score = 0.85 + 0.14 * urgency;
        candidates[0].rationale = "Jala reservoir below 35%; prioritize reservoir/stepwell expansion.";
    }

    // 2. Counter-triangle: enemy cavalry/elephants => Kunta/Padati spears
    if (enemy_heavy_cavalry > 0) {
        const double threat = std::min(1.0, static_cast<double>(enemy_heavy_cavalry) * 0.25);
        candidates[1].score = 0.45 + 0.38 * threat;
        candidates[1].rationale = "Enemy Ashva/Gaja composition detected; train Kunta spear counters.";
    }

    // 3. Counter-triangle: enemy archers/rocketeers => Cavalry flank
    if (enemy_ranged > 0) {
        const double threat = std::min(1.0, static_cast<double>(enemy_ranged) * 0.25);
        candidates[2].score = 0.40 + 0.36 * threat;
        candidates[2].rationale = "Enemy Dhanur/Baan line detected; flank with Ashva cavalry.";
    }

    // 4. Baan rocket volley: strong when dry against elephants/infantry, dampened in peak Varsha
    if (is_varsha && baan_mult < 0.70) {
        candidates[3].score = 0.08;
        candidates[3].rationale = "Varsha rain severely dampens Baan rockets; hold fire.";
    } else if (enemy_elephants > 0 && baan_mult >= 0.85) {
        candidates[3].score = 0.72 + std::min(0.15, static_cast<double>(enemy_elephants) * 0.05);
        candidates[3].rationale = "Dry weather and enemy Gaja targets favor Baan rocket volley.";
    }

    // 5. Peak Varsha monsoon: flooded river fords favor HoldFordDefense
    if (ford_blocked) {
        candidates[4].score = 0.82;
        candidates[4].rationale = "Peak Varsha monsoon flooded river fords; hold choke point defense.";
    }

    // 6. Push siege: penalized when Jala is low, fords are flooded, or morale is weak
    if (jala_ratio < 0.35 || ford_blocked || avg_morale < 45.0) {
        candidates[5].score = 0.15;
        candidates[5].rationale = "Conditions unfavorable for full siege push.";
    }

    // 7. Critical morale / routing squads => Rally Horn takes top priority
    if (allied_alive > 0 && (allied_routing > 0 || avg_morale < 40.0)) {
        const double shock = std::clamp((50.0 - avg_morale) / 50.0, 0.0, 1.0);
        candidates[6].score = 0.90 + 0.09 * shock;
        candidates[6].rationale = "Allied squads routing or below morale threshold; sound Rally Horn.";
    }

    AiEvaluation best = candidates[0];
    for (std::size_t i = 1; i < candidates.size(); ++i) {
        if (candidates[i].score > best.score) {
            best = candidates[i];
        }
    }
    return best;
}

} // namespace dharani::sim
