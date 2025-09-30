from utils import *
from device_utils import *
from playback_utils import *
from library_utils import *

"""
	Pre-Condition: 
		1.Set the parental rating from EPG as 18+.
		2.Make sure parentally rated service and asset available in HE.
		3.Record and download parentally rated asset in HDD.
	Scenarios:
		Validtae parental pin ui dialogue after tuning to PR channel.
		Validate parental pin ui dialogue after coming out of standby.
		Validtae parental pin ui dialogue for recorded event playback.
		Validate parental pin ui dialogue for PDL playback.
"""

def setup_module(module):
	global device_id, playout_url, playerposition_url,tune_url
	global device_url, pr_ui_url, dailogue_schema,valid_key_pin
	global channel_id, valid_key_standby
	device_id = get_STB_deviceId()
	playout_url = make_playout_url(device_id)
	playerposition_url = make_playerposition_url(device_id)
	device_url = make_base_url() + str("/devices/") + get_STB_deviceId()
	pr_ui_url = device_url + str("/ui/dialogue")
	dailogue_schema = get_schema_path('dialogue_parental.json')
	channel_id = ["dvb://002C.000C.0067", "dvb://002C.0017.0036","dvb://002C.000C.0066"]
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
	time.sleep(0.5)
	payload = '{"id": "' + channel_id[2] + '"}'
	response = call_ref_url_without_json_dump("put", playout_url, payload)
	assert response.status_code == 200
	time.sleep(2)
	response = call_ref_url("get",playout_url)
	assert response.status_code == 200
	assert response.json()['playerState']['itemType'] == "LINEARTV"
	assert response.json()['playerState']['playbackState'] == "PLAYING"

class TestParental_pin_ui_dialogue:

	def test_parental_pin_ui_dialogue_live_view_data_validation(self):
		"""
		Tune to any high parentally rated service.
		Send request for parental ui diaplogue.
		perform the data validation displayed as part of JSON response.
		Enter PIN for viewing A/V.
		"""
		payload = '{"id": "' + channel_id[0] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(1)
		# validating pr ui dialogue while live viewing high pr service.
		response = call_ref_url("get",pr_ui_url)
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
		time.sleep(2)
		response = call_ref_url("get",playout_url)
		assert response.status_code == 200
		assert response.json()['playerState']['itemType'] == "LINEARTV"
		assert response.json()['playerState']['playbackState'] == "PLAYING"

	def test_parental_pin_ui_dialogue_after_exiting_standby(self):
		"""
		Enter and exit standby.
		tune to any blocked service.
		send request for parental ui dialogue.
		"""
		valid_key_standby = ["E000","E000"]
		for key in valid_key_standby:
			response = ref_rcu_press_key(key)
			assert response.status_code == 200
			time.sleep(0.5)
			response = ref_rcu_release_key(key)
			assert response.status_code == 200
			time.sleep(0.5)
		payload = '{"id": "' + channel_id[0] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(1)
		# validating pr ui dialogue while live viewing high pr service.
		response = call_ref_url("get",pr_ui_url)
		assert response.status_code == 200

	def test_parental_pin_ui_dialogue_live_view_schema_validation(self):
		"""
		Tune to valid high pr available service.
		send request for pr ui dialogue.
		Validate the schema with the data displayed as part of JSON response.
		"""
		time.sleep(1)
		payload = '{"id": "' + channel_id[0] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		# validating pr ui dialogue while live viewing high pr service.
		response = call_ref_url("get",pr_ui_url)
		assert response.status_code == 200
		json_data = response.json()
		assert validate_json_draft4(dailogue_schema, json_data)
		time.sleep(1)

	def test_parental_pin_ui_dialogue_for_low_pr_rating_service(self):
		"""
		Tune to any low parentally rated service.
		send request for parental ui dialogue.
		"""
		payload = '{"id": "' + channel_id[2] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(2)
		# validating pr ui dialogue while live viewing low pr service.
		response = call_ref_url("get",pr_ui_url)
		assert response.status_code == 204

	def test_parental_pin_ui_dialogue_for_pdl_playback(self):
		time.sleep(1)
		payloads_PDL = ref_get_PDLs_for_duration("0:5:0")
		payload = '{"id": "'+ payloads_PDL[0]["id"] +'"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		response = call_ref_url("get",pr_ui_url)
		assert response.status_code == 204
		

	def test_parental_pin_ui_dialogue_for_rec_playback(self):
		"""
		Select any high parental rated recorded event and playback.
		Check for the parental ui dialogue.
		Enter PIN, A/V shall display.
		"""
		time.sleep(1)
		get_recordings = make_booking_filter_url("bookingType=event")
		response = call_ref_url("get",get_recordings)
		json_data = response.json()
		payload = '{"id": "'+ json_data["content"][0]["id"] +'"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(1)
		response = call_ref_url("get",pr_ui_url)
		assert response.status_code == 200
		for key in valid_key_pin:
			response = ref_rcu_press_key(key)
			assert response.status_code == 200
			time.sleep(0.5)
			response = ref_rcu_release_key(key)
			assert response.status_code == 200
			time.sleep(0.5)