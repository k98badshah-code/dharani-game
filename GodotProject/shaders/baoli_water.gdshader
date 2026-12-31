shader_type spatial;
render_mode cull_back, blend_mix, depth_draw_alpha_prepass, diffuse_burley, specular_schlick_ggx;

// DHARANI: Monsoon & Steel — Baoli Stepwell & Eri Tank Water Shader
// Renderer compatibility: Compatibility (GLES3), Mobile (Vulkan), Forward+ (Vulkan/D3D12).
// - Uses analytical vertex/UV depth (COLOR.r or UV.y) instead of hard-requiring
//   hint_depth_texture, ensuring zero black-water artifacts on Compatibility GLES3.
// - Dynamic dry-season water-level offset (u_water_level) lowers the water plane and
//   exposes shoreline foam / silt rings cleanly.
// - Dual-octave ripple waves + monsoon rain-drop rings driven by u_monsoon_wetness.
//
// Optional Forward+/Mobile Vulkan depth-texture upgrade:
//   uniform sampler2D depth_tex : hint_depth_texture, filter_linear_mipmap;
//   (Enable only behind a Forward+/Mobile shader variant; keep analytical fallback for GLES3.)

global uniform float u_monsoon_wetness;
global uniform float u_water_level; // Negative lowers surface in dry season (default in project.godot [shader_globals])

group_uniforms Water_Level;
uniform float dry_season_silt_shift : hint_range(0.0, 1.0) = 0.35;

group_uniforms Depth_Colors;
uniform vec3 shallow_color : source_color = vec3(0.24, 0.46, 0.42);
uniform vec3 deep_color : source_color = vec3(0.04, 0.13, 0.18);
uniform vec3 dry_silt_tint : source_color = vec3(0.32, 0.29, 0.20);
uniform vec3 foam_color : source_color = vec3(0.86, 0.90, 0.88);
uniform float shallow_alpha : hint_range(0.1, 1.0) = 0.72;
uniform float deep_alpha : hint_range(0.5, 1.0) = 0.96;
uniform float foam_width : hint_range(0.02, 0.4) = 0.11;

group_uniforms Waves_And_Ripples;
uniform float wave_height : hint_range(0.0, 0.25) = 0.045;
uniform float wave_speed : hint_range(0.1, 3.0) = 0.95;
uniform float ripple_scale : hint_range(0.5, 12.0) = 3.2;
uniform float ripple_strength : hint_range(0.0, 1.0) = 0.38;
uniform float rain_ripple_strength : hint_range(0.0, 1.0) = 0.45;
uniform float fresnel_power : hint_range(1.0, 8.0) = 4.0;
uniform vec3 sky_reflect_color : source_color = vec3(0.68, 0.78, 0.88);

varying vec3 v_world_pos;
varying float v_basin_depth;

float wave_octave(vec2 p, float t) {
	float w1 = sin(p.x * 1.15 + t * 1.2) * cos(p.y * 0.92 - t * 0.85);
	float w2 = sin((p.x * 0.78 - p.y * 1.12) * 1.65 + t * 1.7);
	return (w1 + w2 * 0.5) * 0.66;
}

float rain_drop_rings(vec2 uv, float t) {
	vec2 cell = floor(uv);
	vec2 local = fract(uv) - 0.5;
	float h = fract(sin(dot(cell, vec2(127.1, 311.7))) * 43758.5453);
	float phase = fract(t * (0.75 + h * 0.5) + h);
	float d = length(local);
	float ring = sin((d - phase * 0.48) * 38.0) * exp(-abs(d - phase * 0.48) * 18.0);
	return ring * (1.0 - phase) * step(d, 0.48);
}

void vertex() {
	vec4 world_pos = MODEL_MATRIX * vec4(VERTEX, 1.0);
	float wet = clamp(u_monsoon_wetness, 0.0, 1.0);

	// Analytical basin depth: vertex COLOR.r (0 = rim, 1 = deep floor), fallback to UV radial center.
	float radial = clamp(1.0 - length(UV - vec2(0.5)) * 2.0, 0.0, 1.0);
	float raw_depth = (COLOR.r > 0.001) ? COLOR.r : radial;
	float level_norm = clamp(1.0 + u_water_level * 0.22, 0.15, 1.0);
	v_basin_depth = clamp(raw_depth * level_norm, 0.0, 1.0);

	float wave = wave_octave(world_pos.xz * 0.55, TIME * wave_speed) * wave_height * (0.65 + 0.7 * wet);
	VERTEX.y += u_water_level + wave * v_basin_depth;

	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	float wet = clamp(u_monsoon_wetness, 0.0, 1.0);
	float t = TIME * wave_speed;
	vec2 p = v_world_pos.xz * ripple_scale * 0.25;

	// Analytical normal perturbation from dual-octave waves (safe on all 3 renderers).
	float eps = 0.08;
	float h0 = wave_octave(p, t);
	float hx = wave_octave(p + vec2(eps, 0.0), t);
	float hz = wave_octave(p + vec2(0.0, eps), t);

	// Concentric monsoon rain-drop ripples scaled by global u_monsoon_wetness.
	float drops = rain_drop_rings(v_world_pos.xz * 1.15, TIME * 1.6) * rain_ripple_strength * wet;
	float drops_x = rain_drop_rings((v_world_pos.xz + vec2(0.04, 0.0)) * 1.15, TIME * 1.6) * rain_ripple_strength * wet;
	float drops_z = rain_drop_rings((v_world_pos.xz + vec2(0.0, 0.04)) * 1.15, TIME * 1.6) * rain_ripple_strength * wet;

	vec3 n_offset = vec3(
		((h0 - hx) + (drops - drops_x) * 0.45) * ripple_strength,
		1.0,
		((h0 - hz) + (drops - drops_z) * 0.45) * ripple_strength
	);
	vec3 world_n = normalize(n_offset);
	NORMAL = normalize((VIEW_MATRIX * vec4(world_n, 0.0)).xyz);

	// Depth-based color gradient with subtle dry-season silt shift when u_water_level drops.
	float dry_factor = clamp(-u_water_level * 0.25, 0.0, 1.0) * dry_season_silt_shift;
	vec3 shallow_eff = mix(shallow_color, dry_silt_tint, dry_factor);
	vec3 water_col = mix(shallow_eff, deep_color, smoothstep(0.0, 0.82, v_basin_depth));

	// Stepwell edge foam ring near shallow perimeter.
	float foam_wave = sin(v_world_pos.x * 2.2 + t * 1.8) * 0.02 + cos(v_world_pos.z * 2.1 - t * 1.4) * 0.02;
	float foam = 1.0 - smoothstep(0.0, foam_width + foam_wave, v_basin_depth);
	water_col = mix(water_col, foam_color, foam * (0.65 + 0.35 * wet));

	// Fresnel sky reflection.
	float ndv = clamp(dot(NORMAL, normalize(VIEW)), 0.0, 1.0);
	float fresnel = pow(1.0 - ndv, fresnel_power);
	water_col = mix(water_col, sky_reflect_color * (0.85 + 0.15 * wet), fresnel * 0.55);

	ALBEDO = water_col;
	ROUGHNESS = mix(0.10, 0.04, 0.5 + 0.5 * wet);
	METALLIC = 0.05;
	SPECULAR = 0.82;
	ALPHA = clamp(mix(shallow_alpha, deep_alpha, v_basin_depth) + foam * 0.25, 0.0, 1.0);
}
