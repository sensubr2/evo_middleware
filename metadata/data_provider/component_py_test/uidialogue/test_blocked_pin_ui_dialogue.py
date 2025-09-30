from utils import *
from device_utils import *
from playback_utils import *
from library_utils import *

"""
	Pre-Condition: 
		1.Mark few services as blocked.(used service 107 and 113)
		2.Record an event of same blocked service.
	Scenarios:
		Validtae blocked pin ui dialogue after tuning to blocked channel.
		Validate blocked pin ui dialogue after coming out of standby.
		Validtae blocked pin ui dialogue for recorded event playback.
		Validate blocked pin ui dialogue for unblocked service.
		Validate schema and json response for blocked pin ui dialogue.
"""

def setup_module(module):
	global device_id, playout_url, valid_key_pin
	global device_url, block_ui_url, dailogue_schema,channel_id
	device_id = get_STB_deviceId()
	playout_url = make_playout_url(device_id)
	device_url = make_base_url() + str("/devices/") + get_STB_deviceId()
	block_ui_url = device_url + str("/ui/dialogue")
	dailogue_schema = get_schema_path('dialogue_parental.json')
	channel_id = ["dvb://002C.000C.006B", "dvb://002C.000C.0071","dvb://002C.000C.0066"]
	valid_key_pin = ["E300","E300","E300","E300"]
	
def teardown_module(module):
	response = ref_rcu_press_key("E000")
	assert response.status_code == 200
	time.sleep(0.5)
	response = ref_rcu_release_key("E000")
	assert response.status_code == 200
	time.sleep(0.5)
	response = ref_rcu_press_key("E000")
	assert response.status_code == 200
	time.sleep(0.5)
	response = ref_rcu_release_key("E000")
	assert response.status_code == 200
	time.sleep(2)
	response = call_ref_url("get",playout_url)
	assert response.status_code == 200
	assert response.json()['playerState']['itemType'] == "LINEARTV"
	assert response.json()['playerState']['playbackState'] == "PLAYING"

class Testblocked_channel_ui_dialogue:

	def test_blocked_channel_ui_dialogue_live_view_data_validation(self):
		"""
		Tune to any blocked service.
		Send request for blocked ui dialogue.
		perform the data validation displayed as part of JSON response.
		Enter PIN for viewing A/V.
		"""
		payload = '{"id": "' + channel_id[0] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(1)
		response = call_ref_url("get",block_ui_url)
		assert response.status_code == 200
		json_data = response.json()["inputRequired"]
		assert json_data["message"] == "This channel is blocked by parental control. Please enter your PIN "
		assert json_data["type"] == "NUMBERENTRY"
		for key in valid_key_pin:
			response = ref_rcu_press_key(key)
			assert response.status_code == 200
			time.sleep(0.5)
			response = ref_rcu_release_key(key)
			assert response.status_code == 200
			time.sleep(0.5)
		response = ref_rcu_press_key("E001")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E001")
		assert response.status_code == 200
		time.sleep(0.5)
		response = call_ref_url("get",playout_url)
		assert response.status_code == 200
		assert response.json()['playerState']['itemType'] == "LINEARTV"
		assert response.json()['playerState']['playbackState'] == "PLAYING"

	def test_blocked_channel_ui_dialogue_after_exiting_standby(self):
		"""
		Enter and exit standby.
		Tune to any blocked service.
		send request for blocked ui dialogue.
		"""
		valid_key_standby = ["E000","E000"]
		for key in valid_key_standby:
			response = ref_rcu_press_key(key)
			assert response.status_code == 200
			time.sleep(0.5)
			response = ref_rcu_release_key(key)
			assert response.status_code == 200
			time.sleep(0.5)
		payload = '{"id": "' + channel_id[1] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(1)
		response = call_ref_url("get",block_ui_url)
		assert response.status_code == 200

	def test_blocked_channel_ui_dialogue_live_view_schema_validation(self):
		"""
		Tune to blocked service.
		send request for blocked ui dialogue.
		Validate the schema with the data displayed as part of JSON response.
		"""
		time.sleep(1)
		payload = '{"id": "' + channel_id[0] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		response = call_ref_url("get",block_ui_url)
		assert response.status_code == 200
		json_data = response.json()
		assert validate_json_draft4(dailogue_schema, json_data)

	def test_blocked_channel_ui_dialogue_for_unblocked_service(self):
		"""
		Tune to any unblocked service.
		send request for blocked ui dialogue.
		"""
		payload = '{"id": "' + channel_id[2] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(2)
		response = call_ref_url("get",block_ui_url)
		assert response.status_code == 204

	def test_blocked_channel_ui_dialogue_for_rec_playback(self):
		"""
		Playback any recorded event that belongs to blocked service.
		Send request for blocked ui dialogue.
		"""
		time.sleep(1)
		get_recordings = make_booking_filter_url("bookingType=event")
		response = call_ref_url("get",get_recordings)
		json_data = response.json()
		payload = '{"id": "'+ json_data["content"][0]["id"] +'"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(1)
		response = call_ref_url("get",block_ui_url)
		assert response.status_code == 200
		for key in valid_key_pin:
			response = ref_rcu_press_key(key)
			assert response.status_code == 200
			time.sleep(0.5)
			response = ref_rcu_release_key(key)
			assert response.status_code == 200
			time.sleep(0.5)
		response = ref_rcu_press_key("E001")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E001")
		assert response.status_code == 200
		time.sleep(1)
		response = call_ref_url("get",playout_url)
		assert response.status_code == 200
		assert response.json()['playerState']['itemType'] == "RECORDING"
		assert response.json()['playerState']['playbackState'] == "PLAYING"
