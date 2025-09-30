from utils import *
from device_utils import *
from playback_utils import *
from library_utils import *

"""
	Validtae catch upto live ui dialogue during playback of linear TV content.
	Validtae catch upto live ui dialogue during RB playback.
	Validate catch upto live ui dialogue when EOF reached after RB playback.
	Validate error code 404 for invalid url.
	Validate error code 405 for wrong method.
	Validate error code 204 when ui dialogue not available.
"""

def setup_module(module):
	global device_id, playout_url, playerposition_url, play_payload
	global device_url, catch_upto_live_url, dailogue_schema, eof_payload
	global error_schema_url, channel_id, playerspeed_url, play_speed_playload
	device_id = get_STB_deviceId()
	playout_url = make_playout_url(device_id)
	playerposition_url = make_playerposition_url(device_id)
	playerspeed_url = make_playerspeed_url(device_id)
	device_url = make_base_url() + str("/devices/") + get_STB_deviceId()
	catch_upto_live_url = device_url + str("/ui/dialogue")
	dailogue_schema = get_schema_path('dialogue.json')
	error_schema_url = get_schema_path("error.json")
	channel_id = ["dvb://002C.000C.0066", "dvb://002C.0017.0033"]
	play_speed_playload = json.dumps({"playbackSpeed": '1'})
	play_payload = json.dumps({"playbackSpeed": '0'})
	eof_payload = json.dumps({"playbackSpeed": '30'})

def teardown_module(module):
	payload = '{"id": "' + channel_id[0] + '"}'
	response = call_ref_url_without_json_dump("put", playout_url, payload)
	assert response.status_code == 200
	time.sleep(2)
	validate_player_state("LINEARTV")
		
def validate_player_state(player_state):
	response = call_ref_url("get",playout_url)
	assert response.status_code == 200
	response_position = call_ref_url("get",playerposition_url)
	assert response_position.status_code == 200
	if player_state == "LINEARTV":
		assert response_position.status_code == 200
		assert response.json()['playerState']['itemType'] == "LINEARTV"
		assert response.json()['playerState']['position'] == 0
		assert response.json()['playerState']['playbackSpeed'] == '1'
		assert response.json()['playerState']['playbackState'] == "PLAYING"
	elif player_state == "REVIEWBUFFER":
		assert response.json()['playerState']['itemType'] == "REVIEWBUFFER"
		assert response.json()['playerState']['position'] >= response_position.json()['position']
		assert response.json()['playerState']['playbackSpeed'] <= '1'
		assert response.json()['playerState']['playbackState'] == "PLAYING"

class TestEof_rb_playback_Ui_Dialogue:

	def test_eof_rb_playback_ui_dialogue_data_validation(self):
		"""
		Tune to valid available service.
		perform RB playback.
		perform trickmode to reach at the eof.
		send request for catch upto live ui dialogue.
		Validate the data displayed as part of JSON response.
		"""
		payload = '{"id": "' + channel_id[0] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(2)
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_payload)
		assert response.status_code == 200
		time.sleep(5)
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_speed_playload)
		assert response.status_code == 200
		time.sleep(2)
		validate_player_state("REVIEWBUFFER")
		time.sleep(2)
		response = call_ref_url_without_json_dump("put", playerspeed_url, eof_payload)
		assert response.status_code == 200
		time.sleep(2)
		# Validate the catch up to live ui dialogue.
		response = call_ref_url("get",catch_upto_live_url)
		assert response.status_code == 200
		json_data = response.json()["inputRequired"]
		assert json_data["message"] == "Do you want to catch up with live or rewind?"
		assert json_data["type"] == "ACTION"
		options = json_data["options"]
		assert options[0]["typeOfAction"] == "ACTION.JUMPTOLIVE"
		assert options[0]["message"] == "Catch up"
		assert options[1]["typeOfAction"] == "ACTION.REWIND"
		assert options[1]["message"] == "Rewind"
		response = ref_rcu_press_key("E101")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E101")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_press_key("E001")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E001")
		assert response.status_code == 200
		time.sleep(2)
		validate_player_state("REVIEWBUFFER")
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_speed_playload)
		assert response.status_code == 200
		time.sleep(2)
		validate_player_state("REVIEWBUFFER")
		time.sleep(2)
		response = call_ref_url_without_json_dump("put", playerspeed_url, eof_payload)
		assert response.status_code == 200
		time.sleep(2)
		# Validate the catch up to live ui dialogue.
		response = call_ref_url("get",catch_upto_live_url)
		assert response.status_code == 200
		response = ref_rcu_press_key("E001")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E001")
		assert response.status_code == 200
		time.sleep(2)
		validate_player_state("LINEARTV")
		

	def test_eof_rb_playback_ui_dialogue_schema_validation(self):
		"""
		Tune to valid available service.
		perform RB playback.
		perform trickmode to reach at the eof.
		send request for catch upto live ui dialogue.
		Validate the schema with the data displayed as part of JSON response.
		"""
		payload = '{"id": "' + channel_id[1] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(2)
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_payload)
		assert response.status_code == 200
		time.sleep(5)
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_speed_playload)
		assert response.status_code == 200
		time.sleep(2)
		validate_player_state("REVIEWBUFFER")
		time.sleep(2)
		response = call_ref_url_without_json_dump("put", playerspeed_url, eof_payload)
		assert response.status_code == 200
		time.sleep(2)
		response = call_ref_url("get",catch_upto_live_url)
		assert response.status_code == 200
		json_data = response.json()
		assert validate_json_draft4(dailogue_schema, json_data)
		response = ref_rcu_press_key("E001")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E001")
		assert response.status_code == 200
		time.sleep(0.5)

	def test_eof_rb_playback_ui_dialogue_while_live_viewing(self):
		"""
		Tune to valid available service
		send request for catch upto live ui dialogue.
		"""
		payload = '{"id": "' + channel_id[0] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(2)
		validate_player_state("LINEARTV")
		# validating catch upto live ui dialogue while live viewing.
		response = call_ref_url("get",catch_upto_live_url)
		assert response.status_code == 204
		time.sleep(2)

	def test_eof_rb_playback_ui_dialogue_during_rb_playback(self):
		"""
		Tune to valid available service.
		perform RB playback.
		send request for catch upto live ui dialogue.
		"""
		payload = '{"id": "' + channel_id[1] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(2)
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_payload)
		assert response.status_code == 200
		time.sleep(5)
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_speed_playload)
		assert response.status_code == 200
		time.sleep(2)
		validate_player_state("REVIEWBUFFER")
		# validating catch upto live ui dialogue while RB playback.
		response = call_ref_url("get",catch_upto_live_url)
		assert response.status_code == 204
