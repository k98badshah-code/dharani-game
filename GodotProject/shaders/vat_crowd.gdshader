shader_type spatial;
render_mode cull_back, depth_draw_opaque, diffuse_burley, specular_schlick_ggx;

// DHARANI: Monsoon & Steel — Vertex Animation Texture (VAT) Crowd Shader
// Renderer compatibility: Compatibility (GLES3), Mobile (Vulkan), Forward+ (Vulkan/D3D12).
// - Uses textureLod(..., 0.0) instead of texelFetch for guaranteed GLES3 vertex-shader safety.
// - Stays within 4 texture samplers (well under GLES3 16-sampler minimum).
// - Reads INSTANCE_CUSTOM from MultiMeshInstance3D:
//     .r = clip row index (normalized [0..1] or integer row index / clip_count)
//     .g = normalized animation phase [0..1]
//     .b = hit-flash intensity [0..1]
//     .a = team mask hue / faction slot [0..1]

global uniform float u_monsoon_wetness;

group_uniforms VAT_Data;
uniform sampler2D vat_pos_tex : filter_nearest, repeat_disable;
uniform sampler2D vat_nrm_tex : filter_nearest, repeat_disable;
uniform bool use_vat_normals = true;
uniform float vat_clip_count = 4.0;
uniform float vat_frames_per_clip = 32.0;
uniform float vat_fps = 24.0;
uniform vec3 vat_bounds_min = vec3(-1.5, 0.0, -1.5);
uniform vec3 vat_bounds_max = vec3(1.5, 3.0, 1.5);
uniform bool vat_is_normalized_rgba8 = true;
uniform float vertex_count_u = 256.0;

group_uniforms Surface;
uniform sampler2D albedo_tex : source_color, filter_linear_mipmap, repeat_enable;
uniform sampler2D team_mask_tex : filter_linear_mipmap, repeat_enable;
uniform float base_roughness : hint_range(0.0, 1.0) = 0.68;
uniform float base_metallic : hint_range(0.0, 1.0) = 0.12;
uniform float wet_roughness : hint_range(0.0, 1.0) = 0.18;
uniform float wet_darkening : hint_range(0.4, 1.0) = 0.68;
uniform vec3 hit_flash_color : source_color = vec3(1.0, 0.949, 0.839);
uniform float rim_strength : hint_range(0.0, 1.0) = 0.22;

group_uniforms Faction_Palette;
// Colorblind-safe Okabe-Ito-inspired palette matching Docs/ArtBible_SandstoneAndBronze.md
uniform vec3 faction_0_magadha : source_color = vec3(0.902, 0.624, 0.000);       // #E69F00 Magadha League
uniform vec3 faction_1_sahyadri : source_color = vec3(0.835, 0.369, 0.000);      // #D55E00 Sahyadri Hill Confederacy
uniform vec3 faction_2_kaveri : source_color = vec3(0.000, 0.447, 0.698);        // #0072B2 Kaveri Maritime Union
uniform vec3 faction_3_mewar : source_color = vec3(0.800, 0.475, 0.655);         // #CC79A7 Mewar Sun Clans
uniform vec3 faction_4_vijayanagara : source_color = vec3(0.337, 0.706, 0.914);  // #56B4E9 Vijayanagara Guilds
uniform vec3 faction_5_kamarupa : source_color = vec3(0.000, 0.620, 0.451);      // #009E73 Kamarupa River Wardens

varying float v_hit_flash;
varying float v_team_hue;
varying vec3 v_world_normal;

vec3 sample_faction_color(float slot_norm) {
	float s = clamp(slot_norm, 0.0, 1.0) * 5.0;
	if (s < 0.5) {
		return faction_0_magadha;
	} else if (s < 1.5) {
		return faction_1_sahyadri;
	} else if (s < 2.5) {
		return faction_2_kaveri;
	} else if (s < 3.5) {
		return faction_3_mewar;
	} else if (s < 4.5) {
		return faction_4_vijayanagara;
	}
	return faction_5_kamarupa;
}

vec2 compute_vat_uv(float vertex_index_norm, float clip_norm, float phase_norm) {
	float total_rows = max(vat_clip_count * vat_frames_per_clip, 1.0);
	float clip_idx = floor(clamp(clip_norm, 0.0, 0.9999) * max(vat_clip_count, 1.0));
	float animated_phase = fract(phase_norm + (TIME * vat_fps / max(vat_frames_per_clip, 1.0)));
	float frame_idx = floor(animated_phase * max(vat_frames_per_clip, 1.0));
	float row_v = (clip_idx * vat_frames_per_clip + frame_idx + 0.5) / total_rows;
	float col_u = vertex_index_norm;
	return vec2(clamp(col_u, 0.0, 1.0), clamp(row_v, 0.0, 1.0));
}

void vertex() {
	float clip_norm = INSTANCE_CUSTOM.r;
	float phase_norm = INSTANCE_CUSTOM.g;
	v_hit_flash = clamp(INSTANCE_CUSTOM.b, 0.0, 1.0);
	v_team_hue = clamp(INSTANCE_CUSTOM.a, 0.0, 1.0);

	// UV2.x stores the normalized VAT vertex column coordinate [0..1].
	// Fallback uses gl_VertexID-equivalent safe ratio via UV2.x so GLES3 stays clean.
	float v_col = (UV2.x > 0.0) ? UV2.x : (float(VERTEX_ID) + 0.5) / max(vertex_count_u, 1.0);
	vec2 vat_uv = compute_vat_uv(v_col, clip_norm, phase_norm);

	vec3 pos_sample = textureLod(vat_pos_tex, vat_uv, 0.0).rgb;
	if (vat_is_normalized_rgba8) {
		pos_sample = mix(vat_bounds_min, vat_bounds_max, pos_sample);
	}
	VERTEX = pos_sample;

	if (use_vat_normals) {
		vec3 nrm_sample = textureLod(vat_nrm_tex, vat_uv, 0.0).rgb * 2.0 - 1.0;
		float nrm_len = length(nrm_sample);
		if (nrm_len > 0.001) {
			NORMAL = nrm_sample / nrm_len;
		}
	}

	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
}

void fragment() {
	vec3 base_albedo = texture(albedo_tex, UV).rgb;
	float mask = texture(team_mask_tex, UV).r;
	vec3 faction_rgb = sample_faction_color(v_team_hue);

	// Tint masked cloth/shield/heraldry zones with faction pigment while preserving baked shading.
	float shade = dot(base_albedo, vec3(0.299, 0.587, 0.114));
	vec3 tinted_team = faction_rgb * clamp(shade * 1.45, 0.25, 1.25);
	vec3 col = mix(base_albedo, tinted_team, mask);

	// Global monsoon wetness cohesion so crowds glisten alongside wet architecture.
	float wet = clamp(u_monsoon_wetness, 0.0, 1.0);
	float up_factor = clamp(v_world_normal.y * 0.5 + 0.5, 0.0, 1.0);
	col *= mix(1.0, wet_darkening, wet * (0.45 + 0.55 * up_factor));

	// Subtle Fresnel rim for silhouette clarity at 40m RTS zoom.
	float ndv = clamp(dot(normalize(NORMAL), normalize(VIEW)), 0.0, 1.0);
	float rim = pow(1.0 - ndv, 3.0) * rim_strength * (1.0 + 0.4 * wet);

	ALBEDO = col;
	ROUGHNESS = mix(base_roughness, wet_roughness, wet * up_factor);
	METALLIC = base_metallic;
	SPECULAR = mix(0.45, 0.78, wet);
	EMISSION = hit_flash_color * (v_hit_flash * 1.35) + mix(col, vec3(0.85, 0.90, 0.96), 0.35) * rim;
}
