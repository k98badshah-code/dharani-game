#pragma once

#ifdef DHARANI_BUILD_GDEXT
#include "pathing/flow_field.hpp"
#include "sim/world_sim.hpp"

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector2i.hpp>

#include <memory>

namespace godot {

class DharaniSimBridge : public Node {
    GDCLASS(DharaniSimBridge, Node)

protected:
    static void _bind_methods();

public:
    DharaniSimBridge();
    ~DharaniSimBridge() override = default;

    int step(double delta_sec);
    int get_tick_count() const;
    double get_sim_time_sec() const;

    Dictionary get_resources() const;
    String get_current_epoch_name() const;
    bool try_advance_epoch();

    void set_season_varsha(bool is_varsha);
    void set_monsoon_intensity(double intensity);
    double get_monsoon_intensity() const;
    void set_drought_heat(double heat);
    bool is_river_ford_blocked() const;
    double get_baan_dampen_multiplier() const;

    int spawn_squad(int faction_id, int unit_class, double pos_x, double pos_y);
    void apply_rally_horn(int faction_id);
    Dictionary get_visual_density(int unit_class, int quality_tier) const;

    void init_flow_field(int width, int height);
    void set_terrain_cell(int x, int y, int terrain_type);
    void compute_flow_field(Vector2i goal);
    Vector2 get_flow_direction(int x, int y) const;
    PackedVector2Array trace_flow_path(Vector2i start, int max_steps = 256) const;

private:
    dharani::sim::WorldSim sim_;
    std::unique_ptr<dharani::pathing::FlowField> flow_field_;
};

} // namespace godot
#endif
