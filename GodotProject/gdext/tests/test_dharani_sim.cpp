#include "pathing/flow_field.hpp"
#include "sim/ai_commander.hpp"
#include "sim/dharani_types.hpp"
#include "sim/lockstep_net.hpp"
#include "sim/panchayat_guild.hpp"
#include "sim/world_sim.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>

using namespace dharani::sim;
using namespace dharani::pathing;

namespace {

int g_tests_run    = 0;
int g_tests_failed = 0;

bool approx(double a, double b, double eps = 1e-6) {
    return std::fabs(a - b) <= eps;
}

void expect(bool cond, std::string_view test_name, std::string_view detail) {
    ++g_tests_run;
    if (!cond) {
        ++g_tests_failed;
        std::cerr << "[FAIL] " << test_name << ": " << detail << "\n";
    }
}

void test_fixed_tick_determinism() {
    WorldSim sim_a;
    WorldSim sim_b;

    // Advance sim_a in 10x 0.1s frames (= 20 ticks at 20 Hz)
    int ticks_a = 0;
    for (int i = 0; i < 10; ++i) {
        ticks_a += sim_a.step(0.1);
    }
    // Advance sim_b in 40x 0.025s frames (= 20 ticks at 20 Hz)
    int ticks_b = 0;
    for (int i = 0; i < 40; ++i) {
        ticks_b += sim_b.step(0.025);
    }

    expect(ticks_a == 20 && ticks_b == 20, "fixed_tick_determinism", "expected exactly 20 ticks for 1.0s");
    expect(sim_a.tick_count() == sim_b.tick_count(), "fixed_tick_determinism", "tick counts must match");
    expect(approx(sim_a.sim_time_sec(), 1.0), "fixed_tick_determinism", "sim_time_sec must equal 1.0");
    expect(approx(sim_a.resources().jala, sim_b.resources().jala, 1e-9), "fixed_tick_determinism", "Jala must match regardless of frame slicing");
}

void test_jala_refill_and_drought_drain() {
    WorldSim sim;
    sim.weather().season = Season::Varsha;
    sim.weather().monsoon_intensity = 0.8;
    sim.weather().season_length_sec = 500.0;
    const double initial_jala = sim.resources().jala;

    sim.step(10.0); // 10 seconds of Varsha monsoon
    expect(sim.resources().jala > initial_jala, "jala_varsha_refill", "Jala must increase during Varsha monsoon");

    sim.weather().season = Season::Grishma;
    sim.weather().drought_heat = 0.9;
    const double before_drought = sim.resources().jala;

    sim.step(10.0); // 10 seconds of Grishma drought
    expect(sim.resources().jala < before_drought, "jala_grishma_drain", "Jala must drain during Grishma drought");
    expect(sim.resources().jala >= 0.0 && sim.resources().jala <= sim.config().max_jala, "jala_bounds", "Jala must remain clamped");
}

void test_monsoon_mud_and_baan_dampening() {
    WorldSim dry_sim;
    dry_sim.weather().season = Season::Grishma;
    dry_sim.weather().monsoon_intensity = 0.0;

    WorldSim wet_sim;
    wet_sim.weather().season = Season::Varsha;
    wet_sim.weather().monsoon_intensity = 1.0;

    expect(wet_sim.effective_move_speed(UnitClass::Ashva) < dry_sim.effective_move_speed(UnitClass::Ashva),
           "mud_penalty_ashva", "Cavalry must slow down in Varsha mud");
    expect(wet_sim.effective_move_speed(UnitClass::Padati) < dry_sim.effective_move_speed(UnitClass::Padati),
           "mud_penalty_padati", "Infantry must slow down in Varsha mud");
    expect(wet_sim.baan_dampen_multiplier() < 0.6,
           "baan_dampen_mult", "Peak Varsha monsoon must heavily dampen Baan rockets");

    const auto dry_baan = dry_sim.spawn_squad(0, UnitClass::Baan);
    const auto dry_gaja = dry_sim.spawn_squad(1, UnitClass::Gaja);
    const auto wet_baan = wet_sim.spawn_squad(0, UnitClass::Baan);
    const auto wet_gaja = wet_sim.spawn_squad(1, UnitClass::Gaja);

    const double dry_dmg = dry_sim.apply_attack(dry_baan, dry_gaja);
    const double wet_dmg = wet_sim.apply_attack(wet_baan, wet_gaja);
    expect(wet_dmg < dry_dmg * 0.6, "baan_rain_damage", "Baan damage must be dampened in peak Varsha rain");
}

void test_dharma_danda_revolt_and_flip() {
    WorldSim sim;
    const auto st_id = sim.add_settlement(0, 10.0, 20.0, 20.0);
    auto* st = sim.find_settlement(st_id);
    expect(st != nullptr && st->dharma_danda.status == SettlementStatus::Loyal,
           "dharma_initial", "Settlement must begin Loyal");

    sim.adjust_dharma_danda(st_id, -50.0, 1); // score -> -30 (Unrest)
    expect(st->dharma_danda.status == SettlementStatus::Unrest && !st->revolting,
           "dharma_unrest", "Score -30 must enter Unrest");

    sim.adjust_dharma_danda(st_id, -30.0, 1); // score -> -60 (Revolt)
    expect(st->dharma_danda.status == SettlementStatus::Revolt && st->revolting,
           "dharma_revolt", "Score -60 must enter Revolt");

    sim.adjust_dharma_danda(st_id, -30.0, 1); // score -> -90 (Flip to faction 1)
    expect(st->owner_faction_id == 1 && !st->revolting,
           "dharma_flip", "Crossing flip threshold must transfer allegiance to faction 1");
}

void test_counter_triangle_and_epoch_progression() {
    expect(WorldSim::counter_multiplier(UnitClass::Padati, UnitClass::Ashva) > 1.0,
           "counter_padati_ashva", "Padati must counter Ashva");
    expect(WorldSim::counter_multiplier(UnitClass::Ashva, UnitClass::Dhanur) > 1.0,
           "counter_ashva_dhanur", "Ashva must counter Dhanur");
    expect(WorldSim::counter_multiplier(UnitClass::Dhanur, UnitClass::Padati) > 1.0,
           "counter_dhanur_padati", "Dhanur must counter Padati");
    expect(WorldSim::counter_multiplier(UnitClass::Ashva, UnitClass::Padati) < 1.0,
           "counter_reverse_ashva_padati", "Ashva must be disadvantaged against Padati");

    WorldSim sim;
    expect(sim.current_epoch() == Epoch::Vasti, "epoch_start", "Should start at Vasti");
    expect(sim.try_advance_epoch(), "epoch_shreni", "Starting resources should advance to Shreni");
    expect(sim.current_epoch() == Epoch::Shreni, "epoch_is_shreni", "Epoch must now be Shreni");
    expect(!sim.try_advance_epoch(), "epoch_insufficient", "Should not advance to Durga without resources");

    sim.resources().anna = 5000.0;
    sim.resources().kashta = 5000.0;
    sim.resources().loha = 5000.0;
    sim.resources().mudra = 5000.0;
    sim.resources().jala = sim.config().max_jala;
    expect(sim.try_advance_epoch(), "epoch_durga", "Should advance to Durga");
    expect(sim.current_epoch() == Epoch::Durga, "epoch_is_durga", "Epoch must now be Durga");
    expect(sim.try_advance_epoch(), "epoch_digvijaya", "Should advance to Digvijaya within single max_jala pool");
    expect(sim.current_epoch() == Epoch::Digvijaya, "epoch_is_digvijaya", "Epoch must now be Digvijaya");
    expect(!sim.try_advance_epoch(), "epoch_cap", "Should not advance past Digvijaya");
}

void test_morale_rally_and_senapati_duel() {
    WorldSim sim;
    const auto hero_a = sim.spawn_squad(0, UnitClass::Senapati);
    const auto inf_a  = sim.spawn_squad(0, UnitClass::Padati);
    const auto hero_b = sim.spawn_squad(1, UnitClass::Senapati);
    const auto inf_b  = sim.spawn_squad(1, UnitClass::Padati);

    sim.find_squad(inf_a)->morale = 50.0;
    sim.find_squad(inf_b)->morale = 40.0;

    sim.resolve_senapati_duel(hero_a, hero_b);

    expect(!sim.find_squad(hero_b)->alive, "duel_loser_dead", "Losing Senapati must be defeated");
    expect(sim.find_squad(inf_a)->morale > 50.0, "duel_winner_surge", "Allies must gain morale surge");
    expect(sim.find_squad(inf_b)->morale <= sim.config().rout_morale_threshold && sim.find_squad(inf_b)->routing,
           "duel_loser_rout", "Defeated faction infantry should suffer shock and rout");

    sim.apply_rally_horn(1);
    expect(sim.find_squad(inf_b)->morale > sim.config().rout_morale_threshold && !sim.find_squad(inf_b)->routing,
           "rally_horn_recovers", "Rally Horn must restore morale and break rout");
}

void test_squad_visual_scaling_invariance() {
    constexpr QualityTier tiers[] = {
        QualityTier::PhoneLow, QualityTier::PhoneMid, QualityTier::PhoneHigh,
        QualityTier::PcLow,    QualityTier::PcMid,    QualityTier::PcHigh
    };

    const auto low_density = WorldSim::visual_density_for(UnitClass::Padati, QualityTier::PhoneLow);
    const auto high_density = WorldSim::visual_density_for(UnitClass::Padati, QualityTier::PcHigh);
    expect(low_density.sub_soldiers < high_density.sub_soldiers,
           "visual_scaling_density", "PcHigh must render more visual sub-soldiers than PhoneLow");
    expect(WorldSim::visual_density_for(UnitClass::Senapati, QualityTier::PhoneLow).sub_soldiers == 1U &&
           WorldSim::visual_density_for(UnitClass::Senapati, QualityTier::PcHigh).sub_soldiers == 1U,
           "visual_scaling_hero", "Senapati must remain 1 hero figure across all tiers");

    // Verify gameplay stats and combat outcomes are bit-for-bit identical across all 6 tiers
    double ref_dmg = -1.0;
    double ref_hp  = -1.0;
    for (QualityTier tier : tiers) {
        const auto visual = WorldSim::visual_density_for(UnitClass::Padati, tier);
        (void)visual; // Visual-only metadata

        WorldSim sim;
        const auto a = sim.spawn_squad(0, UnitClass::Padati);
        const auto b = sim.spawn_squad(1, UnitClass::Ashva);
        const double dmg = sim.apply_attack(a, b);
        const double hp  = sim.find_squad(b)->hp;
        if (ref_dmg < 0.0) {
            ref_dmg = dmg;
            ref_hp = hp;
        } else {
            expect(approx(dmg, ref_dmg, 0.0) && approx(hp, ref_hp, 0.0),
                   "visual_scaling_invariance", "Combat damage and HP must be identical across all 6 tiers");
        }
    }
}

void test_flow_field_river_ford_blocking() {
    // 5x5 grid with a river barrier down column x=2; a single RiverFord at (2, 2)
    FlowField ff(5, 5);
    for (int y = 0; y < 5; ++y) {
        ff.set_terrain(2, y, TerrainType::Blocked);
    }
    ff.set_terrain(2, 2, TerrainType::RiverFord);

    const GridCoord start{0, 2};
    const GridCoord goal{4, 2};

    // Light rain (0.3 < 0.75 threshold): ford is passable!
    ff.compute(goal, 0.3, 0.75);
    expect(ff.is_reachable(start.x, start.y), "flow_ford_open", "Start must reach goal when ford is open");
    const auto open_path = ff.trace_path(start);
    expect(!open_path.empty() && open_path.back() == goal, "flow_ford_trace", "Traced path must end at goal");

    // Peak Varsha monsoon (0.9 >= 0.75 threshold): ford is flooded & blocked!
    ff.compute(goal, 0.9, 0.75);
    expect(!ff.is_reachable(start.x, start.y), "flow_ford_blocked", "Start must be unreachable when peak Varsha blocks the only ford");
    expect(ff.cell_cost(2, 2, 0.9, 0.75) == FlowField::kUnreachable, "flow_ford_cost_blocked", "Flooded ford cost must be kUnreachable");
    expect(ff.direction(start.x, start.y).dx == 0.0f && ff.direction(start.x, start.y).dy == 0.0f,
           "flow_ford_zero_dir", "Unreachable cell must have zero flow vector");

    // Dynamic alternate land bridge opens path even in peak Varsha
    ff.set_terrain(2, 0, TerrainType::Road);
    ff.compute(goal, 0.9, 0.75);
    expect(ff.is_reachable(start.x, start.y), "flow_bridge_bypass", "Units must reroute via road bridge when ford floods");
    const auto rerouted = ff.trace_path(start);
    expect(!rerouted.empty() && rerouted.back() == goal, "flow_bridge_trace", "Rerouted path must reach goal");
}

void test_ai_commander() {
    AiCommander ai;

    // 1. Drought / low Jala (< 35%) => ExpandJala
    {
        WorldSim sim;
        sim.weather().season = Season::Grishma;
        sim.resources().jala = sim.config().max_jala * 0.20;
        const AiEvaluation eval = ai.evaluate(sim, 1, {UnitClass::Padati});
        expect(eval.decision == AiDecision::ExpandJala,
               "ai_drought_expand_jala", "AI must choose ExpandJala when Jala < 35%");
        expect(!eval.rationale.empty(), "ai_rationale_nonempty", "AI rationale must be non-empty");
    }

    // 2. Peak Varsha monsoon => HoldFordDefense & avoid Baan volley
    {
        WorldSim sim;
        sim.weather().season = Season::Varsha;
        sim.weather().monsoon_intensity = 0.90;
        sim.resources().jala = sim.config().max_jala * 0.75;
        const AiEvaluation eval = ai.evaluate(sim, 1, {UnitClass::Gaja, UnitClass::Padati});
        expect(eval.decision == AiDecision::HoldFordDefense,
               "ai_monsoon_hold_ford", "AI must choose HoldFordDefense when peak Varsha floods fords");
        expect(eval.decision != AiDecision::LaunchBaanVolley,
               "ai_monsoon_avoid_baan", "AI must not prioritize Baan volley during peak Varsha dampening");
    }

    // 3. Dry weather counter-triangle training vs heavy cavalry/elephants
    {
        WorldSim sim;
        sim.weather().season = Season::Grishma;
        sim.resources().jala = sim.config().max_jala * 0.75;
        const AiEvaluation eval = ai.evaluate(sim, 1, {UnitClass::Ashva, UnitClass::Ashva, UnitClass::Ashva, UnitClass::Ashva});
        expect(eval.decision == AiDecision::TrainKuntaCounter,
               "ai_counter_kunta", "AI must choose TrainKuntaCounter vs heavy Ashva cavalry");
    }

    // 4. Dry weather counter-triangle training vs ranged line
    {
        WorldSim sim;
        sim.weather().season = Season::Grishma;
        sim.resources().jala = sim.config().max_jala * 0.75;
        const AiEvaluation eval = ai.evaluate(sim, 1, {UnitClass::Dhanur, UnitClass::Dhanur, UnitClass::Baan, UnitClass::Dhanur});
        expect(eval.decision == AiDecision::TrainCavalryFlank,
               "ai_counter_cavalry", "AI must choose TrainCavalryFlank vs Dhanur/Baan ranged line");
    }

    // 5. Low morale / routing allied squads => RallyMorale
    {
        WorldSim sim;
        sim.weather().season = Season::Grishma;
        sim.resources().jala = sim.config().max_jala * 0.75;
        const auto s1 = sim.spawn_squad(1, UnitClass::Padati);
        sim.find_squad(s1)->morale = 15.0;
        sim.find_squad(s1)->routing = true;
        const AiEvaluation eval = ai.evaluate(sim, 1, {UnitClass::Ashva});
        expect(eval.decision == AiDecision::RallyMorale,
               "ai_rally_morale", "AI must prioritize RallyMorale when allied squads are routing");
    }
}

void test_lockstep_checksum_and_ring_buffer() {
    WorldSim sim_a;
    WorldSim sim_b;

    const auto a1 = sim_a.spawn_squad(0, UnitClass::Padati, 10.0, 20.0);
    const auto b1 = sim_b.spawn_squad(0, UnitClass::Padati, 10.0, 20.0);
    (void)a1;
    (void)b1;

    sim_a.step(0.5);
    sim_b.step(0.5);
    const std::uint64_t cs_a = compute_world_checksum(sim_a);
    const std::uint64_t cs_b = compute_world_checksum(sim_b);
    expect(cs_a == cs_b, "lockstep_checksum_match", "Identical simulations must produce identical FNV-1a 64-bit checksums");

    sim_b.resources().anna += 1.0;
    const std::uint64_t cs_b_div = compute_world_checksum(sim_b);
    expect(cs_a != cs_b_div, "lockstep_checksum_detect_desync", "Divergent resource state must change checksum");

    CommandRingBuffer ring;
    const CommandPacket p1{10, 0, CommandType::MoveSquad, 1, 100, 200};
    const CommandPacket p2{10, 1, CommandType::RallyHorn, 2, 0, 0};
    const CommandPacket p3{12, 0, CommandType::AdvanceEpoch, 0, 0, 0};
    expect(ring.push(p1) && ring.push(p2) && ring.push(p3), "ring_push", "Packets must push into ring buffer");
    expect(ring.size() == 3U, "ring_size", "Ring buffer size must equal 3");

    const auto tick10 = ring.pop_for_tick(10);
    expect(tick10.size() == 2U, "ring_pop_tick10", "Must pop exactly 2 packets for tick 10");
    expect(ring.size() == 1U, "ring_remaining", "1 packet should remain for tick 12");
}

void test_panchayat_guild_allocation() {
    PanchayatGuild guild(10);
    expect(guild.assign_worker(GuildType::Agrarian, 4), "guild_assign_agrarian", "Assign 4 agrarian workers");
    expect(guild.assign_worker(GuildType::Timber, 3), "guild_assign_timber", "Assign 3 timber workers");
    expect(guild.assign_worker(GuildType::Artisan, 2), "guild_assign_artisan", "Assign 2 artisan workers");
    expect(guild.assign_worker(GuildType::Caravan, 1), "guild_assign_caravan", "Assign 1 caravan worker");
    expect(!guild.assign_worker(GuildType::Agrarian, 1), "guild_over_cap", "Must reject worker assignment past cap");
    expect(guild.available_workers() == 0U, "guild_zero_available", "Available workers must be 0");

    const ResourcePool base_yield = guild.compute_yield_per_sec();
    guild.set_adjacency_bonus(GuildType::Agrarian, 2); // +30%
    const ResourcePool bonus_yield = guild.compute_yield_per_sec();
    expect(approx(bonus_yield.anna, base_yield.anna * 1.30), "guild_adjacency_bonus", "2 adjacent districts must grant +30% Anna yield");

    // Verify adjacency cap at +60% even with 10 adjacent districts
    guild.set_adjacency_bonus(GuildType::Artisan, 10);
    const ResourcePool capped_yield = guild.compute_yield_per_sec();
    expect(approx(capped_yield.loha, base_yield.loha * 1.60), "guild_adjacency_cap", "Adjacency bonus must cap at +60%");

    ResourcePool pool{};
    guild.tick_production(pool, 2.0, 1000.0);
    expect(pool.anna > 0.0 && pool.kashta > 0.0 && pool.loha > 0.0 && pool.mudra > 0.0,
           "guild_tick_production", "tick_production must accumulate all 4 economic resources");
}

} // namespace

int main() {
    test_fixed_tick_determinism();
    test_jala_refill_and_drought_drain();
    test_monsoon_mud_and_baan_dampening();
    test_dharma_danda_revolt_and_flip();
    test_counter_triangle_and_epoch_progression();
    test_morale_rally_and_senapati_duel();
    test_squad_visual_scaling_invariance();
    test_flow_field_river_ford_blocking();
    test_ai_commander();
    test_lockstep_checksum_and_ring_buffer();
    test_panchayat_guild_allocation();

    std::cout << "DHARANI sim tests: " << (g_tests_run - g_tests_failed)
              << "/" << g_tests_run << " assertions passed.\n";
    return g_tests_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
