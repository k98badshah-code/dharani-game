class_name TelemetryProfiler
extends Node
## 6-tier FPS / RAM / draw-call / thermal soak CSV logger.
## Writes periodic telemetry snapshots to user://dharani_soak_telemetry.csv.

signal sample_recorded(row: Dictionary)

@export var enabled: bool = true
@export var sample_interval_sec: float = 2.0
@export var log_path: String = "user://dharani_soak_telemetry.csv"
@export var hardware_probe_path: NodePath

var _timer: float = 0.0
var _elapsed_sec: float = 0.0
var _header_written: bool = false
var _hardware_probe: HardwareProbe = null


func _ready() -> void:
	if not hardware_probe_path.is_empty():
		_hardware_probe = get_node_or_null(hardware_probe_path) as HardwareProbe
	if enabled:
		_ensure_csv_header()


func _process(delta: float) -> void:
	if not enabled:
		return

	_elapsed_sec += delta
	_timer += delta
	if _timer >= sample_interval_sec:
		_timer = 0.0
		var row: Dictionary = capture_sample()
		_append_csv_row(row)
		sample_recorded.emit(row)


func capture_sample() -> Dictionary:
	var fps: float = Engine.get_frames_per_second()
	var frame_ms: float = 1000.0 / maxf(fps, 1.0)
	var static_mem_mb: float = float(Performance.get_monitor(Performance.MEMORY_STATIC)) / (1024.0 * 1024.0)
	var draw_calls: int = int(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME))
	var tier_name: String = _hardware_probe.current_tier if _hardware_probe != null else "pc_mid"
	var render_scale: float = _hardware_probe.current_render_scale if _hardware_probe != null else 1.0
	var thermal_flag: int = 1 if (frame_ms > 24.0 or render_scale < 0.70) else 0

	return {
		"elapsed_sec": snappedf(_elapsed_sec, 0.01),
		"tier": tier_name,
		"fps": snappedf(fps, 0.1),
		"frame_ms": snappedf(frame_ms, 0.01),
		"ram_mb": snappedf(static_mem_mb, 0.1),
		"draw_calls": draw_calls,
		"render_scale_3d": snappedf(render_scale, 0.01),
		"thermal_throttle": thermal_flag,
	}


func _ensure_csv_header() -> void:
	if FileAccess.file_exists(log_path):
		_header_written = true
		return
	var file: FileAccess = FileAccess.open(log_path, FileAccess.WRITE)
	if file == null:
		return
	file.store_line("elapsed_sec,tier,fps,frame_ms,ram_mb,draw_calls,render_scale_3d,thermal_throttle")
	file.close()
	_header_written = true


func _append_csv_row(row: Dictionary) -> void:
	if not _header_written:
		_ensure_csv_header()
	var file: FileAccess = FileAccess.open(log_path, FileAccess.READ_WRITE)
	if file == null:
		return
	file.seek_end()
	var line: String = "%s,%s,%s,%s,%s,%d,%s,%d" % [
		str(row["elapsed_sec"]),
		str(row["tier"]),
		str(row["fps"]),
		str(row["frame_ms"]),
		str(row["ram_mb"]),
		int(row["draw_calls"]),
		str(row["render_scale_3d"]),
		int(row["thermal_throttle"]),
	]
	file.store_line(line)
	file.close()
