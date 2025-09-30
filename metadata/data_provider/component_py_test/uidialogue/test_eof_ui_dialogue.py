from utils import *
from device_utils import *
from playback_utils import *
from library_utils import *

"""
	Pre-condition:
	event and asset with 5mins duration shall present in HDD.
	Scenario:
	Validate eof ui dialogue for recorded event playback.
	Validate eof ui dialogue for PDL downloaded asset playback.
	Validate error code 404.
	Validate error code 405.
	Validate error code 204.
"""

def setup_module(module):
	global error_schema, device_url, ui_dialogue_url, dailogue_schema, eof_payload 
	global device_id, playerspeed_url, play_speed_playload, play_payload, playout_url
	error_schema = get_schema_path("error.json")
	device_url = make_base_url() + str("/devices/") + get_STB_deviceId()
	playout_url = make_playout_url(device_id)
	ui_dialogue_url = device_url + str("/ui/dialogue")
	dailogue_schema = get_schema_path('dialogue.json')
	device_id = get_STB_deviceId()
	playerspeed_url = make_playerspeed_url(device_id)
	play_speed_playload = json.dumps({"playbackSpeed": '1'})
	play_payload = json.dumps({"playbackSpeed": '0'})
	eof_payload = json.dumps({"playbackSpeed": '30'})
	
def teardown_module(module):
	response = ref_rcu_press_key("E001")
	assert response.status_code == 200
	time.sleep(0.5)
	response = ref_rcu_release_key("E001")
	assert response.status_code == 200
	time.sleep(0.5)

class TestEof_rec_Ui_Dialogue:
	def test_eof_ui_dialogue_when_no_dialogue_on_screen(self):
		"""
			This test is to validate ui dialogue when no EOF pop-up on screen.
		"""
		response = call_ref_url("get",ui_dialogue_url)
		assert response.status_code == 204
	
	def test_eof_ui_dialogue_playback_recording(self):
		"""
		This test is to bring the eof pop-up for recorded event playback.
		"""
		time.sleep(1)
		get_recordings = make_booking_filter_url("bookingType=event")
		response = call_ref_url("get",get_recordings)
		json_data = response.json()
		payload = '{"id": "'+ json_data["content"][0]["id"] +'"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(2)
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_speed_playload)
		assert response.status_code == 200
		time.sleep(2)
		response = call_ref_url_without_json_dump("put", playerspeed_url, eof_payload)
		assert response.status_code == 200
		wait_duration = json_data["content"][0]["content"]["duration"]
		time.sleep(wait_duration/30 + 2)
		time.sleep(2)

	def test_eof_ui_dialogue_schema_validation(self):
		"""
		This test is to validate the data displayed on eof pop-up.
		"""
		response = call_ref_url("get",ui_dialogue_url)
		assert response.status_code == 200
		json_data = response.json()
		assert validate_json_draft4(dailogue_schema, json_data)
		json_data = response.json()["inputRequired"]
		assert json_data["message"] != ""
		assert json_data["type"] != ""
		options = json_data["options"]
		assert options[0]["typeOfAction"] != ""
		assert options[0]["message"] != ""
		assert options[1]["typeOfAction"] != ""
		assert options[1]["message"] != ""

	def test_eof_ui_dialogue_data_validation(self):
		"""
		This test is to validate the dialogue schema for eof pop-up"
		"""
		response = call_ref_url("get",ui_dialogue_url)
		assert response.status_code == 200
		json_data = response.json()["inputRequired"]
		assert json_data[
				"message"] == "Do you want to stop current playback event or rewind?"
		assert json_data["type"] == "ACTION"
		options = json_data["options"]
		assert options[0]["typeOfAction"] == "ACTION.STOP"
		assert options[0]["message"] == "Stop"
		assert options[1]["typeOfAction"] == "ACTION.REWIND"
		assert options[1]["message"] == "Rewind"

class TestEofUi_DialogueErrorcode:
	def test_eof_ui_dialogue_invalid_method(self):
		response = call_ref_url("put",ui_dialogue_url)
		assert response.status_code == 405
		json_data = response.json()
		assert validate_json_draft4(error_schema, json_data)

	def test_eof_ui_dialogue_wrong_url_missing_dialogue_param(self):
		invalid_url = device_url + str("/ui")
		response = call_ref_url("get",invalid_url)
		assert response.status_code == 404
		json_data = response.json()
		assert validate_json_draft4(error_schema, json_data)

	def test_eof_ui_dialogue_wrong_url_missing_ui_param(self):
		invalid_url = device_url + str("/dialogue")
		response = call_ref_url("get",invalid_url)
		assert response.status_code == 404
		json_data = response.json()
		assert validate_json_draft4(error_schema, json_data)

	def test_eof_ui_dialogue_wrong_url_missing_device_id_param(self):
		invalid_url = make_base_url() + str("/devices/") + str("ui/dialogue")
		response = call_ref_url("get",invalid_url)
		assert response.status_code == 404
		json_data = response.json()
		assert validate_json_draft4(error_schema, json_data)

	def test_eof_ui_dialogue_wrong_url_wrong_device_id(self):
		invalid_url = make_base_url() + str("/devices/2436660160") + str("ui/dialogue")
		response = call_ref_url("get",invalid_url)
		assert response.status_code == 404
		json_data = response.json()
		assert validate_json_draft4(error_schema, json_data)

	def test_eof_ui_dialogue_wrong_url_character_missing(self):
		invalid_url = device_url + str("/ui/dialgue")
		response = call_ref_url("get",invalid_url)
		assert response.status_code == 404
		json_data = response.json()
		assert validate_json_draft4(error_schema, json_data)

	def test_eof_ui_dialogue_wrong_url_dialogue_casesensitive(self):
		invalid_url = device_url + str("/ui/DIALOGUE")
		response = call_ref_url("get",invalid_url)
		assert response.status_code == 404
		json_data = response.json()
		assert validate_json_draft4(error_schema, json_data)

	def test_eof_ui_dialogue_wrong_url_ui_casesensitive(self):
		invalid_url = device_url + str("/UI/dialogue")
		response = call_ref_url("get",invalid_url)
		assert response.status_code == 404
		json_data = response.json()
		assert validate_json_draft4(error_schema, json_data)

	def test_eof_ui_dialogue_wrong_url_extra_characters(self):
		invalid_url = device_url + str("/ui/dialogue123")
		response = call_ref_url("get",invalid_url)
		assert response.status_code == 404
		json_data = response.json()
		assert validate_json_draft4(error_schema, json_data)

class TestEof_pdl_Ui_Dialogue:
	def test_eof_ui_dialogue_playback_pdl(self):
		time.sleep(0.5)
		payloads_PDL = ref_get_PDLs_for_duration("0:5:0")
		payload = '{"id": "'+ payloads_PDL[0]["id"] +'"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		playback_pdl_duration_in_sec = payloads_PDL[0]["content"]["duration"]
		time.sleep(0.5)
		response = call_ref_url_without_json_dump("put", playerspeed_url, eof_payload)
		assert response.status_code == 200
		time.sleep(playback_pdl_duration_in_sec / 30 + 2)
		response = call_ref_url("get",playerspeed_url)
		assert response.status_code == 200

	def test_eof_ui_dialogue_schema_validation(self):
		response = call_ref_url("get",ui_dialogue_url)
		assert response.status_code == 200
		json_data = response.json()
		assert validate_json_draft4(dailogue_schema, json_data)
		json_data = response.json()["inputRequired"]
		assert json_data["message"] != ""
		assert json_data["type"] != ""
		options = json_data["options"]
		assert options[0]["typeOfAction"] != ""
		assert options[0]["message"] != ""
		assert options[1]["typeOfAction"] != ""
		assert options[1]["message"] != ""

	def test_eof_ui_dialogue_data_validation(self):
		response = call_ref_url("get",ui_dialogue_url)
		assert response.status_code == 200
		json_data = response.json()["inputRequired"]
		assert json_data[
				"message"] == "Do you want to stop current playback event or rewind?"
		assert json_data["type"] == "ACTION"
		options = json_data["options"]
		assert options[0]["typeOfAction"] == "ACTION.STOP"
		assert options[0]["message"] == "Stop"
		assert options[1]["typeOfAction"] == "ACTION.REWIND"
		assert options[1]["message"] == "Rewind"