#include "dharani_bridge.hpp"

#ifdef DHARANI_BUILD_GDEXT
#include <godot_cpp/core/class_db.hpp>

#include <algorithm>
#include <string>

namespace godot {

DharaniSimBridge::DharaniSimBridge()
    : flow_field_(std::make_unique<dharani::pathing::FlowField>(32, 32)) {}

void DharaniSimBridge::_bind_methods() {
    ClassDB::bind_method(D_METHOD("step", "delta_sec"), &DharaniSimBridge::step);
    ClassDB::bind_method(D_METHOD("get_tick_count"), &DharaniSimBridge::get_tick_count);
    ClassDB::bind_method(D_METHOD("get_sim_time_sec"), &DharaniSimBridge::get_sim_time_sec);

    ClassDB::bind_method(D_METHOD("get_resources"), &DharaniSimBridge::get_resources);
    ClassDB::bind_method(D_METHOD("get_current_epoch_name"), &DharaniSimBridge::get_current_epoch_name);
    ClassDB::bind_method(D_METHOD("try_advance_epoch"), &DharaniSimBridge::try_advance_epoch);

    ClassDB::bind_method(D_METHOD("set_season_varsha", "is_varsha"), &DharaniSimBridge::set_season_varsha);
    ClassDB::bind_method(D_METHOD("set_monsoon_intensity", "intensity"), &DharaniSimBridge::set_monsoon_intensity);
    ClassDB::bind_method(D_METHOD("get_monsoon_intensity"), &DharaniSimBridge::get_monsoon_intensity);
    ClassDB::bind_method(D_METHOD("set_drought_heat", "heat"), &DharaniSimBridge::set_drought_heat);
    ClassDB::bind_method(D_METHOD("is_river_ford_blocked"), &DharaniSimBridge::is_river_ford_blocked);
    ClassDB::bind_method(D_METHOD("get_baan_dampen_multiplier"), &DharaniSimBridge::get_baan_dampen_multiplier);

    ClassDB::bind_method(D_METHOD("spawn_squad", "faction_id", "unit_class", "pos_x", "pos_y"), &DharaniSimBridge::spawn_squad);
    ClassDB::bind_method(D_METHOD("apply_rally_horn", "faction_id"), &DharaniSimBridge::apply_rally_horn);
    ClassDB::bind_method(D_METHOD("get_visual_density", "unit_class", "quality_tier"), &DharaniSimBridge::get_visual_density);

    ClassDB::bind_method(D_METHOD("init_flow_field", "width", "height"), &DharaniSimBridge::init_flow_field);
    ClassDB::bind_method(D_METHOD("set_terrain_cell", "x", "y", "terrain_type"), &DharaniSimBridge::set_terrain_cell);
    ClassDB::bind_method(D_METHOD("compute_flow_field", "goal"), &DharaniSimBridge::compute_flow_field);
    ClassDB::bind_method(D_METHOD("get_flow_direction", "x", "y"), &DharaniSimBridge::get_flow_direction);
    ClassDB::bind_method(D_METHOD("trace_flow_path", "start", "max_steps"), &DharaniSimBridge::trace_flow_path, DEFVAL(256));
}

int DharaniSimBridge::step(double delta_sec) {
    return sim_.step(delta_sec);
}

int DharaniSimBridge::get_tick_count() const {
    return static_cast<int>(sim_.tick_count());
}

double DharaniSimBridge::get_sim_time_sec() const {
    return sim_.sim_time_sec();
}

Dictionary DharaniSimBridge::get_resources() const {
    const auto& r = sim_.resources();
    Dictionary d;
    d["anna"] = r.anna;
    d["kashta"] = r.kashta;
    d["loha"] = r.loha;
    d["mudra"] = r.mudra;
    d["jala"] = r.jala;
    return d;
}

String DharaniSimBridge::get_current_epoch_name() const {
    const std::string_view name = dharani::sim::epoch_name(sim_.current_epoch());
    return String::utf8(std::string(name).c_str());
}

bool DharaniSimBridge::try_advance_epoch() {
    return sim_.try_advance_epoch();
}

void DharaniSimBridge::set_season_varsha(bool is_varsha) {
    sim_.weather().season = is_varsha ? dharani::sim::Season::Varsha : dharani::sim::Season::Grishma;
}

void DharaniSimBridge::set_monsoon_intensity(double intensity) {
    sim_.weather().monsoon_intensity = std::clamp(intensity, 0.0, 1.0);
}

double DharaniSimBridge::get_monsoon_intensity() const {
    return sim_.weather().monsoon_intensity;
}

void DharaniSimBridge::set_drought_heat(double heat) {
    sim_.weather().drought_heat = std::clamp(heat, 0.0, 1.0);
}

bool DharaniSimBridge::is_river_ford_blocked() const {
    return sim_.is_river_ford_blocked();
}

double DharaniSimBridge::get_baan_dampen_multiplier() const {
    return sim_.baan_dampen_multiplier();
}

int DharaniSimBridge::spawn_squad(int faction_id, int unit_class, double pos_x, double pos_y) {
    const auto cls = static_cast<dharani::sim::UnitClass>(std::clamp(unit_class, 0, 5));
    return static_cast<int>(sim_.spawn_squad(static_cast<std::uint8_t>(std::max(0, faction_id)), cls, pos_x, pos_y));
}

void DharaniSimBridge::apply_rally_horn(int faction_id) {
    sim_.apply_rally_horn(static_cast<std::uint8_t>(std::max(0, faction_id)));
}

Dictionary DharaniSimBridge::get_visual_density(int unit_class, int quality_tier) const {
    const auto cls = static_cast<dharani::sim::UnitClass>(std::clamp(unit_class, 0, 5));
    const auto tier = static_cast<dharani::sim::QualityTier>(std::clamp(quality_tier, 0, 5));
    const auto density = dharani::sim::WorldSim::visual_density_for(cls, tier);
    Dictionary d;
    d["sub_soldiers"] = static_cast<int>(density.sub_soldiers);
    d["density_scale"] = density.density_scale;
    d["formation_spread"] = density.formation_spread;
    d["lod_bias"] = static_cast<int>(density.lod_bias);
    return d;
}

void DharaniSimBridge::init_flow_field(int width, int height) {
    flow_field_ = std::make_unique<dharani::pathing::FlowField>(std::max(1, width), std::max(1, height));
}

void DharaniSimBridge::set_terrain_cell(int x, int y, int terrain_type) {
    if (!flow_field_) return;
    const auto t = static_cast<dharani::pathing::TerrainType>(std::clamp(terrain_type, 0, 4));
    flow_field_->set_terrain(x, y, t);
}

void DharaniSimBridge::compute_flow_field(Vector2i goal) {
    if (!flow_field_) return;
    const auto& w = sim_.weather();
    flow_field_->compute(
        dharani::pathing::GridCoord{goal.x, goal.y},
        w.season == dharani::sim::Season::Varsha ? w.monsoon_intensity : 0.0,
        w.ford_block_thresh
    );
}

Vector2 DharaniSimBridge::get_flow_direction(int x, int y) const {
    if (!flow_field_) return Vector2(0.0f, 0.0f);
    const auto dir = flow_field_->direction(x, y);
    return Vector2(dir.dx, dir.dy);
}

PackedVector2Array DharaniSimBridge::trace_flow_path(Vector2i start, int max_steps) const {
    PackedVector2Array out;
    if (!flow_field_) return out;
    const auto path = flow_field_->trace_path(dharani::pathing::GridCoord{start.x, start.y}, std::max(1, max_steps));
    for (const auto& cell : path) {
        out.push_back(Vector2(static_cast<float>(cell.x), static_cast<float>(cell.y)));
    }
    return out;
}

} // namespace godot
#endif
