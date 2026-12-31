class_name GreyboxBattlefield
extends Node3D
## Playable Godot 4.8 Greybox Vertical-Slice scene controller.
## Connects HardwareProbe, GameSession, DualCameraRig, global monsoon shader params,
## tier-scaled MultiMeshInstance3D crowd rendering, RTS click-to-march, and TPP hero movement.

@export var base_crowd_count: int = 128
@export var hero_move_speed: float = 8.0
@export var squad_march_speed: float = 4.5
@export var monsoon_wetness: float = 0.45
@export var water_level: float = 0.0
@export var auto_cycle_monsoon: bool = true

@onready var hardware_probe: HardwareProbe = $HardwareProbe as HardwareProbe
@onready var game_session: GameSession = $GameSession as GameSession
@onready var camera_rig: DualCameraRig = $DualCameraRig as DualCameraRig
@onready var crowd_multimesh: MultiMeshInstance3D = $CrowdMultiMesh as MultiMeshInstance3D
@onready var hero_body: CharacterBody3D = $SenapatiHero as CharacterBody3D

var _crowd_target: Vector3 = Vector3(0.0, 0.0, 0.0)
var _crowd_anchor: Vector3 = Vector3(-12.0, 0.0, 0.0)
var _crowd_offsets: Array[Vector3] = []
var _active_mode: DualCameraRig.Mode = DualCameraRig.Mode.DRISHTI
var _monsoon_time: float = 0.0


func _ready() -> void:
	if hardware_probe != null:
		hardware_probe.tier_applied.connect(_on_tier_applied)
		_rebuild_crowd(hardware_probe.visual_density)
	else:
		_rebuild_crowd(0.8)

	if camera_rig != null:
		camera_rig.mode_changed.connect(_on_mode_changed)
		if hero_body != null:
			camera_rig.set_target_node(hero_body)

	if game_session != null:
		game_session.select_squad(1)

	_apply_global_shader_params()


func _process(delta: float) -> void:
	if auto_cycle_monsoon:
		_monsoon_time += delta * 0.12
		monsoon_wetness = 0.5 + 0.45 * sin(_monsoon_time)
		water_level = -0.15 + 0.35 * monsoon_wetness
		_apply_global_shader_params()

	_update_crowd_march(delta)


func _physics_process(delta: float) -> void:
	if hero_body == null or _active_mode != DualCameraRig.Mode.DANDA:
		return

	var input_dir: Vector2 = Input.get_vector("move_left", "move_right", "move_forward", "move_backward")
	if game_session != null and game_session.virtual_joystick_vector.length_squared() > 0.01:
		input_dir = game_session.virtual_joystick_vector

	var move_dir: Vector3 = Vector3.ZERO
	if input_dir.length_squared() > 0.001:
		var yaw: float = camera_rig.danda_yaw if camera_rig != null else 0.0
		var basis: Basis = Basis(Vector3.UP, yaw)
		move_dir = (basis * Vector3(input_dir.x, 0.0, input_dir.y)).normalized()

	hero_body.velocity.x = move_dir.x * hero_move_speed
	hero_body.velocity.z = move_dir.z * hero_move_speed
	if not hero_body.is_on_floor():
		hero_body.velocity.y -= 9.81 * delta
	else:
		hero_body.velocity.y = 0.0

	hero_body.move_and_slide()


func _unhandled_input(event: InputEvent) -> void:
	if _active_mode != DualCameraRig.Mode.DRISHTI:
		return

	if event.is_action_pressed("order_context"):
		var hit: Variant = _raycast_ground_plane(event)
		if hit is Vector3:
			var target: Vector3 = hit as Vector3
			_crowd_target = Vector3(target.x, 0.0, target.z)


func set_monsoon_state(wetness: float, level: float) -> void:
	monsoon_wetness = clampf(wetness, 0.0, 1.0)
	water_level = level
	_apply_global_shader_params()


func _apply_global_shader_params() -> void:
	RenderingServer.global_shader_parameter_set(&"u_monsoon_wetness", monsoon_wetness)
	RenderingServer.global_shader_parameter_set(&"u_water_level", water_level)


func _rebuild_crowd(visual_density: float) -> void:
	if crowd_multimesh == null:
		return

	var count: int = maxi(4, int(round(float(base_crowd_count) * clampf(visual_density, 0.2, 1.0))))
	var mm: MultiMesh = crowd_multimesh.multimesh
	if mm == null:
		mm = MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		var capsule: CapsuleMesh = CapsuleMesh.new()
		capsule.radius = 0.28
		capsule.height = 1.45
		mm.mesh = capsule
		crowd_multimesh.multimesh = mm

	mm.instance_count = count
	_crowd_offsets.clear()

	var cols: int = maxi(1, int(ceil(sqrt(float(count)))))
	var spacing: float = 1.25
	for i: int in range(count):
		var row: int = i / cols
		var col: int = i % cols
		var ox: float = (float(col) - float(cols) * 0.5) * spacing
		var oz: float = (float(row) - float(cols) * 0.5) * spacing
		var offset: Vector3 = Vector3(ox, 0.8, oz)
		_crowd_offsets.append(offset)
		mm.set_instance_transform(i, Transform3D(Basis.IDENTITY, _crowd_anchor + offset))


func _update_crowd_march(delta: float) -> void:
	if crowd_multimesh == null or crowd_multimesh.multimesh == null:
		return

	var to_target: Vector3 = _crowd_target - _crowd_anchor
	to_target.y = 0.0
	if to_target.length() > 0.25:
		var mud_slowdown: float = lerpf(1.0, 0.65, monsoon_wetness)
		var step_dist: float = minf(to_target.length(), squad_march_speed * mud_slowdown * delta)
		_crowd_anchor += to_target.normalized() * step_dist

	var mm: MultiMesh = crowd_multimesh.multimesh
	var count: int = mini(mm.instance_count, _crowd_offsets.size())
	for i: int in range(count):
		mm.set_instance_transform(i, Transform3D(Basis.IDENTITY, _crowd_anchor + _crowd_offsets[i]))


func _raycast_ground_plane(event: InputEvent) -> Variant:
	var vp: Viewport = get_viewport()
	if vp == null:
		return null
	var cam: Camera3D = vp.get_camera_3d()
	if cam == null:
		return null

	var screen_pos: Vector2 = vp.get_mouse_position()
	if event is InputEventMouseButton:
		screen_pos = (event as InputEventMouseButton).position

	var origin: Vector3 = cam.project_ray_origin(screen_pos)
	var dir: Vector3 = cam.project_ray_normal(screen_pos)
	if absf(dir.y) < 0.0001:
		return null
	var t: float = -origin.y / dir.y
	if t < 0.0:
		return null
	return origin + dir * t


func _on_tier_applied(_tier_name: String, profile: Dictionary) -> void:
	var density: float = float(profile.get("visual_density", 0.8))
	_rebuild_crowd(density)


func _on_mode_changed(new_mode: DualCameraRig.Mode) -> void:
	_active_mode = new_mode
