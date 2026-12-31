class_name HardwareProbe
extends Node
## Detects 6 quality tiers (phone_low..pc_high), applies renderer/render_scale/caps,
## and runs a live 3D frame-time thermal auto-scaler (keeping 2D UI crisp at 100%).

signal tier_applied(tier_name: String, profile: Dictionary)
signal render_scale_adjusted(new_scale: float)

const TIER_ORDER: Array[String] = [
	"phone_low",
	"phone_mid",
	"phone_high",
	"pc_low",
	"pc_mid",
	"pc_high",
]

const TIER_PROFILES: Dictionary = {
	"phone_low": {
		"renderer": "gl_compatibility",
		"render_scale_3d": 0.65,
		"min_scale_3d": 0.50,
		"max_units": 120,
		"shadow_size": 1024,
		"particle_cap": 64,
		"visual_density": 0.25,
	},
	"phone_mid": {
		"renderer": "mobile",
		"render_scale_3d": 0.78,
		"min_scale_3d": 0.60,
		"max_units": 240,
		"shadow_size": 2048,
		"particle_cap": 160,
		"visual_density": 0.40,
	},
	"phone_high": {
		"renderer": "mobile",
		"render_scale_3d": 0.90,
		"min_scale_3d": 0.70,
		"max_units": 400,
		"shadow_size": 2048,
		"particle_cap": 300,
		"visual_density": 0.60,
	},
	"pc_low": {
		"renderer": "gl_compatibility",
		"render_scale_3d": 0.85,
		"min_scale_3d": 0.65,
		"max_units": 360,
		"shadow_size": 2048,
		"particle_cap": 256,
		"visual_density": 0.55,
	},
	"pc_mid": {
		"renderer": "forward_plus",
		"render_scale_3d": 1.00,
		"min_scale_3d": 0.75,
		"max_units": 800,
		"shadow_size": 4096,
		"particle_cap": 640,
		"visual_density": 0.80,
	},
	"pc_high": {
		"renderer": "forward_plus",
		"render_scale_3d": 1.00,
		"min_scale_3d": 0.85,
		"max_units": 1600,
		"shadow_size": 4096,
		"particle_cap": 1200,
		"visual_density": 1.00,
	},
}

@export var auto_scale_enabled: bool = true
@export var target_frame_ms: float = 16.67
@export var sample_interval_sec: float = 1.5
@export var scale_step: float = 0.05

var current_tier: String = "pc_mid"
var current_render_scale: float = 1.0
var max_units: int = 800
var shadow_size: int = 4096
var particle_cap: int = 640
var visual_density: float = 0.80

var _frame_time_accum: float = 0.0
var _frame_count: int = 0
var _sample_timer: float = 0.0


func _ready() -> void:
	var override_tier: String = _read_tier_override()
	current_tier = override_tier if TIER_PROFILES.has(override_tier) else detect_tier()
	apply_tier(current_tier)


func _process(delta: float) -> void:
	if not auto_scale_enabled:
		return

	_frame_time_accum += delta * 1000.0
	_frame_count += 1
	_sample_timer += delta

	if _sample_timer >= sample_interval_sec and _frame_count > 0:
		var avg_ms: float = _frame_time_accum / float(_frame_count)
		_frame_time_accum = 0.0
		_frame_count = 0
		_sample_timer = 0.0
		_adjust_render_scale(avg_ms)


func detect_tier() -> String:
	var is_mobile: bool = OS.has_feature("mobile") or OS.has_feature("android") or OS.has_feature("ios")
	var cpu_threads: int = OS.get_processor_count()
	var gpu_name: String = RenderingServer.get_video_adapter_name().to_lower()
	var mem_info: Dictionary = OS.get_memory_info()
	var ram_bytes: int = int(mem_info.get("physical", 0))
	var ram_gb: float = float(ram_bytes) / (1024.0 * 1024.0 * 1024.0)

	if is_mobile:
		if ram_gb > 0.0 and ram_gb <= 4.0:
			return "phone_low"
		if ram_gb >= 8.0 and cpu_threads >= 8:
			return "phone_high"
		return "phone_mid"

	if gpu_name.contains("swiftshader") or gpu_name.contains("llvmpipe") or gpu_name.contains("intel hd"):
		return "pc_low"
	if ram_gb >= 16.0 and cpu_threads >= 8 and not gpu_name.contains("intel"):
		return "pc_high"
	if ram_gb > 0.0 and ram_gb < 8.0:
		return "pc_low"
	return "pc_mid"


func apply_tier(tier_name: String) -> void:
	if not TIER_PROFILES.has(tier_name):
		push_warning("HardwareProbe: unknown tier '%s', falling back to pc_mid" % tier_name)
		tier_name = "pc_mid"

	var profile: Dictionary = TIER_PROFILES[tier_name]
	current_tier = tier_name
	current_render_scale = float(profile["render_scale_3d"])
	max_units = int(profile["max_units"])
	shadow_size = int(profile["shadow_size"])
	particle_cap = int(profile["particle_cap"])
	visual_density = float(profile["visual_density"])

	_apply_viewport_3d_scale(current_render_scale)
	tier_applied.emit(current_tier, profile.duplicate())


func get_active_profile() -> Dictionary:
	return TIER_PROFILES.get(current_tier, TIER_PROFILES["pc_mid"]).duplicate()


func _adjust_render_scale(avg_frame_ms: float) -> void:
	var profile: Dictionary = TIER_PROFILES[current_tier]
	var min_scale: float = float(profile["min_scale_3d"])
	var max_scale: float = float(profile["render_scale_3d"])
	var next_scale: float = current_render_scale

	# Thermal/perf downscale if frame time exceeds budget by > 18%
	if avg_frame_ms > target_frame_ms * 1.18:
		next_scale = maxf(min_scale, current_render_scale - scale_step)
	# Gentle recovery when frame time sits comfortably below budget
	elif avg_frame_ms < target_frame_ms * 0.85:
		next_scale = minf(max_scale, current_render_scale + (scale_step * 0.5))

	if not is_equal_approx(next_scale, current_render_scale):
		current_render_scale = next_scale
		_apply_viewport_3d_scale(current_render_scale)
		render_scale_adjusted.emit(current_render_scale)


func _apply_viewport_3d_scale(scale_3d: float) -> void:
	var vp: Viewport = get_viewport()
	if vp == null:
		return
	# scaling_3d_scale scales ONLY 3D rendering while keeping 2D HUD/UI at crisp 100% resolution.
	vp.scaling_3d_scale = clampf(scale_3d, 0.5, 1.0)


func _read_tier_override() -> String:
	for arg: String in OS.get_cmdline_user_args():
		if arg.begins_with("--tier="):
			return arg.trim_prefix("--tier=").strip_edges().to_lower()
	var env_tier: String = OS.get_environment("DHARANI_QUALITY_TIER").strip_edges().to_lower()
	return env_tier
