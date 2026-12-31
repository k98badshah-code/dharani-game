class_name DualCameraRig
extends Node3D
## Dual Camera3D controller with smooth 0.6s interpolation between:
##   - DRISHTI: elevated isometric RTS tactical view (pan/drag/zoom/pinch)
##   - DANDA:   over-the-shoulder third-person Senapati combat orbit view

enum Mode {
	DRISHTI = 0,
	DANDA = 1,
}

signal mode_changed(new_mode: Mode)

@export var transition_duration_sec: float = 0.6
@export var drishti_pan_speed: float = 28.0
@export var drishti_edge_margin_px: float = 24.0
@export var drishti_edge_pan_enabled: bool = false
@export var drishti_drag_sensitivity: float = 0.06
@export var drishti_zoom_min: float = 16.0
@export var drishti_zoom_max: float = 64.0
@export var drishti_zoom_step: float = 4.0
@export var danda_orbit_sensitivity: float = 0.005
@export var danda_follow_distance: float = 7.5
@export var danda_follow_height: float = 3.2
@export var target_node_path: NodePath

@onready var drishti_cam: Camera3D = get_node_or_null("DrishtiCamera") as Camera3D
@onready var danda_cam: Camera3D = get_node_or_null("DandaCamera") as Camera3D
@onready var blend_cam: Camera3D = get_node_or_null("BlendCamera") as Camera3D

var current_mode: Mode = Mode.DRISHTI
var drishti_focus: Vector3 = Vector3.ZERO
var drishti_distance: float = 36.0
var danda_yaw: float = 0.0
var danda_pitch: float = -0.22

var _is_dragging: bool = false
var _transition_tween: Tween = null
var _target_node: Node3D = null
var _touch_points: Dictionary = {}
var _prev_pinch_dist: float = 0.0


func _ready() -> void:
	if not target_node_path.is_empty():
		_target_node = get_node_or_null(target_node_path) as Node3D

	_ensure_cameras()
	_update_rig_transforms()
	_activate_camera(drishti_cam if current_mode == Mode.DRISHTI else danda_cam)


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("switch_mode"):
		toggle_mode()
		return

	if current_mode == Mode.DRISHTI:
		_handle_drishti_input(event)
	else:
		_handle_danda_input(event)


func _process(delta: float) -> void:
	if current_mode == Mode.DRISHTI:
		var move_vec: Vector2 = Input.get_vector("move_left", "move_right", "move_forward", "move_backward")
		if drishti_edge_pan_enabled:
			move_vec += _compute_edge_pan()
		if move_vec.length_squared() > 0.0001:
			var clamped: Vector2 = move_vec.limit_length(1.0)
			drishti_focus.x += clamped.x * drishti_pan_speed * delta
			drishti_focus.z += clamped.y * drishti_pan_speed * delta

	_update_rig_transforms()


func toggle_mode() -> void:
	set_mode(Mode.DANDA if current_mode == Mode.DRISHTI else Mode.DRISHTI)


func set_mode(new_mode: Mode) -> void:
	if new_mode == current_mode:
		return

	_ensure_cameras()
	_update_rig_transforms()

	var from_cam: Camera3D = danda_cam if current_mode == Mode.DANDA else drishti_cam
	var to_cam: Camera3D = drishti_cam if new_mode == Mode.DRISHTI else danda_cam

	current_mode = new_mode
	mode_changed.emit(current_mode)

	if _transition_tween != null and _transition_tween.is_valid():
		_transition_tween.kill()

	blend_cam.global_transform = from_cam.global_transform
	blend_cam.fov = from_cam.fov
	_activate_camera(blend_cam)

	_transition_tween = create_tween()
	_transition_tween.set_trans(Tween.TRANS_CUBIC)
	_transition_tween.set_ease(Tween.EASE_IN_OUT)
	_transition_tween.set_parallel(true)
	_transition_tween.tween_property(blend_cam, "global_transform", to_cam.global_transform, transition_duration_sec)
	_transition_tween.tween_property(blend_cam, "fov", to_cam.fov, transition_duration_sec)
	_transition_tween.chain().tween_callback(func() -> void:
		_activate_camera(to_cam)
	)


func set_target_node(node: Node3D) -> void:
	_target_node = node


func _handle_drishti_input(event: InputEvent) -> void:
	if event.is_action_pressed("camera_zoom_in"):
		drishti_distance = clampf(drishti_distance - drishti_zoom_step, drishti_zoom_min, drishti_zoom_max)
	elif event.is_action_pressed("camera_zoom_out"):
		drishti_distance = clampf(drishti_distance + drishti_zoom_step, drishti_zoom_min, drishti_zoom_max)
	elif event.is_action_pressed("camera_pan_drag"):
		_is_dragging = true
	elif event.is_action_released("camera_pan_drag"):
		_is_dragging = false
	elif event is InputEventMouseMotion and _is_dragging:
		var motion: InputEventMouseMotion = event as InputEventMouseMotion
		drishti_focus.x -= motion.relative.x * drishti_drag_sensitivity
		drishti_focus.z -= motion.relative.y * drishti_drag_sensitivity
	elif event is InputEventScreenTouch:
		_handle_pinch_touch(event as InputEventScreenTouch)
	elif event is InputEventScreenDrag:
		_handle_pinch_drag(event as InputEventScreenDrag)


func _handle_danda_input(event: InputEvent) -> void:
	if event is InputEventMouseMotion:
		var motion: InputEventMouseMotion = event as InputEventMouseMotion
		danda_yaw -= motion.relative.x * danda_orbit_sensitivity
		danda_pitch = clampf(danda_pitch - motion.relative.y * danda_orbit_sensitivity, -0.75, 0.35)


func _handle_pinch_touch(event: InputEventScreenTouch) -> void:
	if event.pressed:
		_touch_points[event.index] = event.position
	else:
		_touch_points.erase(event.index)
	if _touch_points.size() < 2:
		_prev_pinch_dist = 0.0


func _handle_pinch_drag(event: InputEventScreenDrag) -> void:
	_touch_points[event.index] = event.position
	if _touch_points.size() == 2:
		var keys: Array = _touch_points.keys()
		var p0: Vector2 = _touch_points[keys[0]] as Vector2
		var p1: Vector2 = _touch_points[keys[1]] as Vector2
		var dist: float = p0.distance_to(p1)
		if _prev_pinch_dist > 0.0:
			var delta_dist: float = _prev_pinch_dist - dist
			drishti_distance = clampf(drishti_distance + delta_dist * 0.08, drishti_zoom_min, drishti_zoom_max)
		_prev_pinch_dist = dist


func _compute_edge_pan() -> Vector2:
	var vp: Viewport = get_viewport()
	if vp == null:
		return Vector2.ZERO
	var rect: Rect2 = vp.get_visible_rect()
	var pos: Vector2 = vp.get_mouse_position()
	var dir: Vector2 = Vector2.ZERO
	if pos.x <= drishti_edge_margin_px:
		dir.x -= 1.0
	elif pos.x >= rect.size.x - drishti_edge_margin_px:
		dir.x += 1.0
	if pos.y <= drishti_edge_margin_px:
		dir.y -= 1.0
	elif pos.y >= rect.size.y - drishti_edge_margin_px:
		dir.y += 1.0
	return dir


func _update_rig_transforms() -> void:
	if drishti_cam != null:
		var iso_offset: Vector3 = Vector3(0.0, drishti_distance * 0.78, drishti_distance * 0.62)
		drishti_cam.global_position = drishti_focus + iso_offset
		drishti_cam.look_at(drishti_focus, Vector3.UP)

	if danda_cam != null:
		var anchor: Vector3 = _target_node.global_position if _target_node != null else drishti_focus
		var pivot: Vector3 = anchor + Vector3(0.0, danda_follow_height, 0.0)
		var rot: Basis = Basis.from_euler(Vector3(danda_pitch, danda_yaw, 0.0))
		var back_offset: Vector3 = rot * Vector3(0.0, 0.0, danda_follow_distance)
		danda_cam.global_position = pivot + back_offset
		danda_cam.look_at(pivot, Vector3.UP)


func _ensure_cameras() -> void:
	if drishti_cam == null:
		drishti_cam = Camera3D.new()
		drishti_cam.name = "DrishtiCamera"
		drishti_cam.fov = 48.0
		add_child(drishti_cam)
	if danda_cam == null:
		danda_cam = Camera3D.new()
		danda_cam.name = "DandaCamera"
		danda_cam.fov = 62.0
		add_child(danda_cam)
	if blend_cam == null:
		blend_cam = Camera3D.new()
		blend_cam.name = "BlendCamera"
		blend_cam.fov = 52.0
		add_child(blend_cam)


func _activate_camera(cam: Camera3D) -> void:
	if drishti_cam != null:
		drishti_cam.current = (cam == drishti_cam)
	if danda_cam != null:
		danda_cam.current = (cam == danda_cam)
	if blend_cam != null:
		blend_cam.current = (cam == blend_cam)
