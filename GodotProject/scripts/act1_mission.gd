class_name Act1Mission
extends Node
## Act I Vertical-Slice mission trigger controller.
## Tracks objectives (Baoli Stepwell, River Ford, Enemy Senapati / Citadel),
## handles the Kalinga Pivot branching choice (DHARMA Edict Mercy vs DANDA Total Siege),
## and supports JSON save/load persistence at user://dharani_act1_save.json.

enum KalingaChoice {
	NONE = 0,
	DHARMA_EDICT_MERCY = 1,
	DANDA_TOTAL_SIEGE = 2,
}

signal objective_updated(objective_id: String, completed: bool)
signal kalinga_pivot_ready()
signal kalinga_choice_committed(choice: KalingaChoice, dharma_delta: float)
signal mission_completed(ending_name: String)

const SAVE_PATH: String = "user://dharani_act1_save.json"

var baoli_secured: bool = false
var river_ford_held: bool = false
var senapati_defeated: bool = false
var kalinga_choice: KalingaChoice = KalingaChoice.NONE
var dharma_danda_score: float = 20.0
var mission_finished: bool = false


func complete_baoli_stepwell() -> void:
	if baoli_secured:
		return
	baoli_secured = true
	objective_updated.emit("secure_baoli_stepwell", true)
	_check_kalinga_pivot()


func complete_river_ford() -> void:
	if river_ford_held:
		return
	river_ford_held = true
	objective_updated.emit("hold_river_ford", true)
	_check_kalinga_pivot()


func complete_senapati_defeat() -> void:
	if senapati_defeated:
		return
	senapati_defeated = true
	objective_updated.emit("defeat_enemy_senapati", true)
	_check_kalinga_pivot()


func is_kalinga_pivot_available() -> bool:
	return baoli_secured and river_ford_held and senapati_defeated and kalinga_choice == KalingaChoice.NONE


func commit_kalinga_choice(choice: KalingaChoice) -> bool:
	if not is_kalinga_pivot_available():
		return false
	if choice == KalingaChoice.NONE:
		return false

	kalinga_choice = choice
	var delta: float = 35.0 if choice == KalingaChoice.DHARMA_EDICT_MERCY else -45.0
	dharma_danda_score = clampf(dharma_danda_score + delta, -100.0, 100.0)
	mission_finished = true

	kalinga_choice_committed.emit(choice, delta)
	var ending_name: String = "DHARMA_EDICT_MERCY" if choice == KalingaChoice.DHARMA_EDICT_MERCY else "DANDA_TOTAL_SIEGE"
	mission_completed.emit(ending_name)
	return true


func get_objectives_status() -> Dictionary:
	return {
		"secure_baoli_stepwell": baoli_secured,
		"hold_river_ford": river_ford_held,
		"defeat_enemy_senapati": senapati_defeated,
		"kalinga_choice": int(kalinga_choice),
		"dharma_danda_score": dharma_danda_score,
		"mission_finished": mission_finished,
	}


func save_state(path: String = SAVE_PATH) -> Error:
	var file: FileAccess = FileAccess.open(path, FileAccess.WRITE)
	if file == null:
		return FileAccess.get_open_error()
	var json_text: String = JSON.stringify(get_objectives_status(), "\t")
	file.store_string(json_text)
	file.close()
	return OK


func load_state(path: String = SAVE_PATH) -> Error:
	if not FileAccess.file_exists(path):
		return ERR_FILE_NOT_FOUND
	var file: FileAccess = FileAccess.open(path, FileAccess.READ)
	if file == null:
		return FileAccess.get_open_error()
	var raw_text: String = file.get_as_text()
	file.close()

	var parsed: Variant = JSON.parse_string(raw_text)
	if not (parsed is Dictionary):
		return ERR_PARSE_ERROR

	var data: Dictionary = parsed as Dictionary
	baoli_secured = bool(data.get("secure_baoli_stepwell", false))
	river_ford_held = bool(data.get("hold_river_ford", false))
	senapati_defeated = bool(data.get("defeat_enemy_senapati", false))
	kalinga_choice = int(data.get("kalinga_choice", 0)) as KalingaChoice
	dharma_danda_score = float(data.get("dharma_danda_score", 20.0))
	mission_finished = bool(data.get("mission_finished", false))
	return OK


func _check_kalinga_pivot() -> void:
	if is_kalinga_pivot_available():
		kalinga_pivot_ready.emit()
