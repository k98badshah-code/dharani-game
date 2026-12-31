class_name Act2Act3Campaigns
extends Node
## Campaign progression controller for:
##   - Act II:  Sails of the Monsoon (maritime trade lanes, coastal forts, Baan defense)
##   - Act III: Stone & Storm (monsoon citadel breach, final Senapati duel, ending selection)

enum CampaignAct {
	ACT_II_SAILS_OF_MONSOON = 2,
	ACT_III_STONE_AND_STORM = 3,
}

enum EndingType {
	NONE = 0,
	CHAKRAVARTI_DHARMA = 1,
	SAMRAJYA_IRON = 2,
	MONSOON_REPUBLIC = 3,
}

signal act_objective_completed(act: CampaignAct, objective_id: String)
signal act_completed(act: CampaignAct)
signal campaign_ending_unlocked(ending: EndingType, ending_label: String)

# Act II: Sails of the Monsoon
var act2_port_secured: bool = false
var act2_convoy_escorted: bool = false
var act2_coastal_fort_held: bool = false

# Act III: Stone & Storm
var act3_outer_baoli_captured: bool = false
var act3_citadel_breached: bool = false
var act3_final_senapati_defeated: bool = false

var current_ending: EndingType = EndingType.NONE
var final_dharma_score: float = 0.0


func complete_act2_objective(objective_id: String) -> void:
	match objective_id:
		"secure_monsoon_port":
			if not act2_port_secured:
				act2_port_secured = true
				act_objective_completed.emit(CampaignAct.ACT_II_SAILS_OF_MONSOON, objective_id)
		"escort_spice_convoy":
			if not act2_convoy_escorted:
				act2_convoy_escorted = true
				act_objective_completed.emit(CampaignAct.ACT_II_SAILS_OF_MONSOON, objective_id)
		"hold_coastal_fort":
			if not act2_coastal_fort_held:
				act2_coastal_fort_held = true
				act_objective_completed.emit(CampaignAct.ACT_II_SAILS_OF_MONSOON, objective_id)
		_:
			return

	if is_act2_complete():
		act_completed.emit(CampaignAct.ACT_II_SAILS_OF_MONSOON)


func complete_act3_objective(objective_id: String) -> void:
	match objective_id:
		"capture_outer_baoli":
			if not act3_outer_baoli_captured:
				act3_outer_baoli_captured = true
				act_objective_completed.emit(CampaignAct.ACT_III_STONE_AND_STORM, objective_id)
		"breach_citadel_wall":
			if not act3_citadel_breached:
				act3_citadel_breached = true
				act_objective_completed.emit(CampaignAct.ACT_III_STONE_AND_STORM, objective_id)
		"defeat_final_senapati":
			if not act3_final_senapati_defeated:
				act3_final_senapati_defeated = true
				act_objective_completed.emit(CampaignAct.ACT_III_STONE_AND_STORM, objective_id)
		_:
			return

	if is_act3_complete():
		act_completed.emit(CampaignAct.ACT_III_STONE_AND_STORM)


func is_act2_complete() -> bool:
	return act2_port_secured and act2_convoy_escorted and act2_coastal_fort_held


func is_act3_complete() -> bool:
	return act3_outer_baoli_captured and act3_citadel_breached and act3_final_senapati_defeated


func resolve_final_ending(dharma_danda_score: float) -> EndingType:
	if not is_act3_complete():
		return EndingType.NONE

	final_dharma_score = clampf(dharma_danda_score, -100.0, 100.0)
	var label: String = ""
	if final_dharma_score >= 35.0:
		current_ending = EndingType.CHAKRAVARTI_DHARMA
		label = "CHAKRAVARTI_DHARMA"
	elif final_dharma_score <= -35.0:
		current_ending = EndingType.SAMRAJYA_IRON
		label = "SAMRAJYA_IRON"
	else:
		current_ending = EndingType.MONSOON_REPUBLIC
		label = "MONSOON_REPUBLIC"

	campaign_ending_unlocked.emit(current_ending, label)
	return current_ending
