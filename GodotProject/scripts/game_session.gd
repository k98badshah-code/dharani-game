class_name GameSession
extends Node
## Typed session orchestrator connecting VirtualJoystick/HUD hooks,
## 0.25x Engine.time_scale tactical slow-mo, Rally Horn, and squad selection.

signal slow_mo_changed(enabled: bool, time_scale: float)
signal rally_horn_triggered(faction_id: int)
signal selection_changed(selected_squad_ids: Array[int])
signal virtual_joystick_updated(vector: Vector2)
signal camera_mode_switched(mode_name: String)

const SLOW_MO_SCALE: float = 0.25
const NORMAL_TIME_SCALE: float = 1.0

@export var player_faction_id: int = 0
@export var rally_cooldown_sec: float = 12.0
@export var camera_rig_path: NodePath
@export var hardware_probe_path: NodePath

var is_slow_mo: bool = false
var selected_squad_ids: Array[int] = []
var virtual_joystick_vector: Vector2 = Vector2.ZERO
var _rally_cooldown_remaining: float = 0.0

var _camera_rig: DualCameraRig = null
var _hardware_probe: HardwareProbe = null


func _ready() -> void:
	Engine.time_scale = NORMAL_TIME_SCALE

	if not camera_rig_path.is_empty():
		_camera_rig = get_node_or_null(camera_rig_path) as DualCameraRig
	if not hardware_probe_path.is_empty():
		_hardware_probe = get_node_or_null(hardware_probe_path) as HardwareProbe

	if _camera_rig != null:
		_camera_rig.mode_changed.connect(_on_camera_mode_changed)


func _exit_tree() -> void:
	Engine.time_scale = NORMAL_TIME_SCALE


func _process(delta: float) -> void:
	if _rally_cooldown_remaining > 0.0:
		# Advance cooldown in real time so slow-mo does not stall UI responsiveness.
		var real_delta: float = delta / maxf(Engine.time_scale, 0.01)
		_rally_cooldown_remaining = maxf(0.0, _rally_cooldown_remaining - real_delta)


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("slow_mo"):
		toggle_slow_mo()
	elif event.is_action_pressed("rally_horn"):
		trigger_rally_horn()


func toggle_slow_mo() -> void:
	set_slow_mo(not is_slow_mo)


func set_slow_mo(enabled: bool) -> void:
	is_slow_mo = enabled
	Engine.time_scale = SLOW_MO_SCALE if enabled else NORMAL_TIME_SCALE
	slow_mo_changed.emit(is_slow_mo, Engine.time_scale)


func trigger_rally_horn() -> bool:
	if _rally_cooldown_remaining > 0.0:
		return false
	_rally_cooldown_remaining = rally_cooldown_sec
	rally_horn_triggered.emit(player_faction_id)
	return true


func get_rally_cooldown_remaining() -> float:
	return _rally_cooldown_remaining


func set_virtual_joystick(input_vec: Vector2) -> void:
	virtual_joystick_vector = input_vec.limit_length(1.0)
	virtual_joystick_updated.emit(virtual_joystick_vector)


func select_squad(squad_id: int, additive: bool = false) -> void:
	if not additive:
		selected_squad_ids.clear()
	if not selected_squad_ids.has(squad_id):
		selected_squad_ids.append(squad_id)
	selection_changed.emit(selected_squad_ids.duplicate())


func select_squads(squad_ids: Array[int]) -> void:
	selected_squad_ids = squad_ids.duplicate()
	selection_changed.emit(selected_squad_ids.duplicate())


func clear_selection() -> void:
	if selected_squad_ids.is_empty():
		return
	selected_squad_ids.clear()
	selection_changed.emit(selected_squad_ids.duplicate())


func switch_camera_mode() -> void:
	if _camera_rig != null:
		_camera_rig.toggle_mode()


func get_active_quality_tier() -> String:
	return _hardware_probe.current_tier if _hardware_probe != null else "pc_mid"


func _on_camera_mode_changed(new_mode: DualCameraRig.Mode) -> void:
	var mode_name: String = "DANDA" if new_mode == DualCameraRig.Mode.DANDA else "DRISHTI"
	camera_mode_switched.emit(mode_name)
