shader_type spatial;
render_mode cull_back, depth_draw_opaque, diffuse_burley, specular_schlick_ggx;

// DHARANI: Monsoon & Steel — Dynamic Monsoon Wetness Shader
// Renderer compatibility: Compatibility (GLES3), Mobile (Vulkan), Forward+ (Vulkan/D3D12).
// - Driven by global uniform u_monsoon_wetness (0.0 dry season .. 1.0 peak monsoon).
// - Pure world-space procedural rain streaks (zero extra texture taps for mobile tile GPUs).
// - Handles sandstone porosity darkening, roughness drop, puddle sheen, and subtle wall streaks.

global uniform float u_monsoon_wetness;

group_uniforms Base_Material;
uniform sampler2D albedo_tex : source_color, filter_linear_mipmap, repeat_enable;
uniform sampler2D normal_tex : hint_normal, filter_linear_mipmap, repeat_enable;
uniform float normal_strength : hint_range(0.0, 2.0) = 1.0;
uniform float uv_scale = 1.0;
uniform float base_roughness : hint_range(0.0, 1.0) = 0.78;
uniform float base_metallic : hint_range(0.0, 1.0) = 0.04;

group_uniforms Monsoon_Response;
uniform float wetness_multiplier : hint_range(0.0, 2.0) = 1.0;
uniform float porosity : hint_range(0.0, 1.0) = 0.85; // 0.85 sandstone, 0.15 bronze/painted lacquer
uniform float wet_darkening : hint_range(0.35, 1.0) = 0.54;
uniform float wet_roughness : hint_range(0.04, 0.6) = 0.14;
uniform vec3 wet_tint : source_color = vec3(0.86, 0.84, 0.90);
uniform float puddle_threshold : hint_range(0.0, 1.0) = 0.58;
uniform float streak_strength : hint_range(0.0, 1.0) = 0.35;
uniform float streak_speed : hint_range(0.1, 4.0) = 1.35;
uniform float streak_scale : hint_range(0.2, 8.0) = 2.4;

varying vec3 v_world_pos;
varying vec3 v_world_normal;
varying float v_vert_porosity;

float hash12(vec2 p) {
	vec3 p3 = fract(vec3(p.xyx) * 0.1031);
	p3 += dot(p3, p3.yzx + 33.33);
	return fract((p3.x + p3.y) * p3.z);
}

float rain_streak(vec2 wall_uv, float t) {
	float col_id = floor(wall_uv.x);
	float col_x = fract(wall_uv.x);
	float rnd = hash12(vec2(col_id, 13.7));
	float width_mask = smoothstep(0.0, 0.18, col_x) * (1.0 - smoothstep(0.55, 0.95, col_x));
	float scroll = fract(wall_uv.y * 0.35 + t * (0.45 + rnd * 0.65) + rnd * 5.1);
	float trail = smoothstep(0.0, 0.25, scroll) * (1.0 - smoothstep(0.55, 1.0, scroll));
	return width_mask * trail * step(0.42, rnd);
}

void vertex() {
	vec4 world_pos = MODEL_MATRIX * vec4(VERTEX, 1.0);
	v_world_pos = world_pos.xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	// Optional vertex blue channel overrides porosity (1.0 = raw sandstone, 0.2 = sealed metal).
	v_vert_porosity = (COLOR.b > 0.01) ? COLOR.b : 1.0;
}

void fragment() {
	vec2 tiled_uv = UV * uv_scale;
	vec3 base_albedo = texture(albedo_tex, tiled_uv).rgb;
	vec3 nrm = texture(normal_tex, tiled_uv).rgb;

	float wet = clamp(u_monsoon_wetness * wetness_multiplier, 0.0, 1.0);
	float eff_porosity = clamp(porosity * v_vert_porosity, 0.0, 1.0);

	// Horizontal surfaces collect more water; vertical walls receive subtle downward streaks.
	float up_mask = smoothstep(0.25, 0.85, v_world_normal.y);
	float wall_mask = 1.0 - smoothstep(0.20, 0.68, abs(v_world_normal.y));

	vec2 wall_coord = (abs(v_world_normal.x) > abs(v_world_normal.z))
		? vec2(v_world_pos.z, v_world_pos.y)
		: vec2(v_world_pos.x, v_world_pos.y);

	float streak = rain_streak(wall_coord * streak_scale, TIME * streak_speed) * wall_mask * wet * streak_strength;

	float local_wet = clamp(wet * (0.55 + 0.45 * up_mask) + streak * 0.85, 0.0, 1.0);
	float puddle = smoothstep(puddle_threshold, min(puddle_threshold + 0.25, 1.0), v_world_normal.y * wet);

	// Porosity darkening & slight cool monsoon tint.
	vec3 wet_color = base_albedo * mix(1.0, wet_darkening, local_wet * eff_porosity);
	wet_color = mix(wet_color, wet_color * wet_tint, local_wet * 0.45);
	wet_color = mix(wet_color, wet_color * 0.72, puddle * 0.5);

	float rough = mix(base_roughness, wet_roughness, local_wet);
	rough = mix(rough, 0.06, puddle * 0.85);
	rough = clamp(rough - streak * 0.35, 0.05, 1.0);

	ALBEDO = wet_color;
	NORMAL_MAP = nrm;
	NORMAL_MAP_DEPTH = normal_strength * mix(1.0, 0.35, puddle);
	ROUGHNESS = rough;
	METALLIC = base_metallic;
	SPECULAR = mix(0.45, 0.85, max(local_wet, puddle));
}
