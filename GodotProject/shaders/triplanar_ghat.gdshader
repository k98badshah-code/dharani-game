shader_type spatial;
render_mode cull_back, depth_draw_opaque, diffuse_burley, specular_schlick_ggx;

// DHARANI: Monsoon & Steel — Triplanar Sahyadri Ghat Cliff & Sandstone Shader
// Renderer compatibility: Compatibility (GLES3), Mobile (Vulkan), Forward+ (Vulkan/D3D12).
// - Projects dark Deccan basalt on steep cliff faces without UV stretching.
// - Blends warm Rajasthani/Sahyadri sandstone ledges on flatter upward-facing slopes.
// - Stays at 4 texture samplers total (strictly safe for Compatibility GLES3).
// - Integrates global uniform u_monsoon_wetness for wet cliff darkening and sheen.

global uniform float u_monsoon_wetness;

group_uniforms Textures;
uniform sampler2D basalt_albedo_tex : source_color, filter_linear_mipmap, repeat_enable;
uniform sampler2D basalt_normal_tex : hint_normal, filter_linear_mipmap, repeat_enable;
uniform sampler2D sandstone_albedo_tex : source_color, filter_linear_mipmap, repeat_enable;
uniform sampler2D sandstone_normal_tex : hint_normal, filter_linear_mipmap, repeat_enable;

group_uniforms Triplanar_Controls;
uniform float triplanar_scale : hint_range(0.02, 2.0) = 0.14;
uniform float blend_sharpness : hint_range(1.0, 12.0) = 4.5;
uniform float slope_threshold : hint_range(0.1, 0.9) = 0.56;
uniform float slope_blend : hint_range(0.05, 0.5) = 0.18;
uniform float strata_intensity : hint_range(0.0, 0.6) = 0.22;
uniform float strata_frequency : hint_range(0.1, 4.0) = 0.85;

group_uniforms Material_Response;
uniform vec3 basalt_tint : source_color = vec3(0.42, 0.41, 0.43);
uniform vec3 sandstone_tint : source_color = vec3(0.86, 0.66, 0.48);
uniform float basalt_roughness : hint_range(0.1, 1.0) = 0.86;
uniform float sandstone_roughness : hint_range(0.1, 1.0) = 0.80;
uniform float wet_roughness : hint_range(0.05, 0.6) = 0.18;
uniform float wet_darkening : hint_range(0.35, 1.0) = 0.58;
uniform float normal_depth : hint_range(0.0, 2.0) = 1.0;

varying vec3 v_world_pos;
varying vec3 v_world_normal;

vec3 triplanar_sample(sampler2D tex, vec3 wpos, vec3 weights, float scale) {
	vec3 cx = texture(tex, wpos.zy * scale).rgb;
	vec3 cy = texture(tex, wpos.xz * scale).rgb;
	vec3 cz = texture(tex, wpos.xy * scale).rgb;
	return cx * weights.x + cy * weights.y + cz * weights.z;
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
}

void fragment() {
	vec3 wn = normalize(v_world_normal);
	vec3 w = pow(abs(wn), vec3(blend_sharpness));
	w /= max(w.x + w.y + w.z, 0.0001);

	vec3 basalt_col = triplanar_sample(basalt_albedo_tex, v_world_pos, w, triplanar_scale) * basalt_tint;
	vec3 sand_col = triplanar_sample(sandstone_albedo_tex, v_world_pos, w, triplanar_scale * 1.15) * sandstone_tint;

	vec3 basalt_nrm = triplanar_sample(basalt_normal_tex, v_world_pos, w, triplanar_scale);
	vec3 sand_nrm = triplanar_sample(sandstone_normal_tex, v_world_pos, w, triplanar_scale * 1.15);

	// Sedimentary horizontal strata banding on steep basalt/sandstone walls.
	float strata_wave = sin(v_world_pos.y * strata_frequency + sin(v_world_pos.x * 0.15) * 1.4) * 0.5 + 0.5;
	float strata_mod = mix(1.0 - strata_intensity, 1.0 + strata_intensity * 0.5, strata_wave);
	basalt_col *= strata_mod;

	// Blend sandstone ledges on flatter upward slopes with dark basalt on steep ghat cliffs.
	float sandstone_mask = smoothstep(slope_threshold - slope_blend, slope_threshold + slope_blend, wn.y);
	// Macro variation breaks tiling at 40m RTS zoom without extra texture reads.
	float macro = sin(v_world_pos.x * 0.07) * cos(v_world_pos.z * 0.06) * 0.06 + 1.0;

	vec3 albedo = mix(basalt_col, sand_col, sandstone_mask) * macro;
	vec3 nrm = mix(basalt_nrm, sand_nrm, sandstone_mask);
	float rough = mix(basalt_roughness, sandstone_roughness, sandstone_mask);

	// Monsoon wetness darkens cliffs and drops roughness cleanly.
	float wet = clamp(u_monsoon_wetness, 0.0, 1.0);
	float up_wet = 0.55 + 0.45 * clamp(wn.y, 0.0, 1.0);
	albedo *= mix(1.0, wet_darkening, wet * up_wet);
	rough = mix(rough, wet_roughness, wet * up_wet);

	ALBEDO = albedo;
	NORMAL_MAP = nrm;
	NORMAL_MAP_DEPTH = normal_depth;
	ROUGHNESS = rough;
	METALLIC = 0.02;
	SPECULAR = mix(0.42, 0.76, wet);
}
