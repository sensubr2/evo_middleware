from utils import *
from device_utils import *
from playback_utils import *
from library_utils import *

"""
	Validtae tune ui dialogue during playback of linear TV content.
	Validtae tune ui dialogue during RB playback.
	Validate tune ui dialogue on channel change during RB playback.
	Validate schema and json response for tune ui dialogue.
"""

def setup_module(module):
	global device_id, playout_url, channel_id, play_speed_playload, play_payload
	global device_url, tune_ui_url, dailogue_schema,playerspeed_url, eof_payload
	device_id = get_STB_deviceId()
	playout_url = make_playout_url(device_id)
	playerspeed_url = make_playerspeed_url(device_id)
	device_url = make_base_url() + str("/devices/") + get_STB_deviceId()
	tune_ui_url = device_url + str("/ui/dialogue")
	dailogue_schema = get_schema_path('dialogue.json')
	channel_id = ["dvb://002C.000C.0066", "dvb://002C.0017.0033"]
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

class Testtune_rb_playback_Ui_Dialogue:

    def test_tune_rb_ui_dialogue_tune_service(self):
        """
        Tune to valid available service
        send request for tune ui dialogue.
        """
        payload = '{"id": "' + channel_id[0] + '"}'
        response = call_ref_url_without_json_dump("put", playout_url, payload)
        assert response.status_code == 200
        time.sleep(2)
        response = call_ref_url("get",tune_ui_url)
        assert response.status_code == 204
        time.sleep(1)

    def test_tune_rb_ui_dialogue_rb_playback(self):
        """
        Tune to valid available service.
        perform RB playback.
        send request for tune ui dialogue.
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
        response = call_ref_url("get",playout_url)
        assert response.status_code == 200
        assert response.json()['playerState']['itemType'] == "REVIEWBUFFER"
        assert response.json()['playerState']['playbackState'] == "PLAYING"
        response = call_ref_url("get",tune_ui_url)
        assert response.status_code == 204

    def test_tune_rb_ui_dialogue_data_validation(self):
		"""
		Tune to valid available service.
		perform RB playback.
		tune to any service for live viewing.
		send request for tune ui dialogue.
		Validate the data displayed as part of JSON response.
		"""
		payload = '{"id": "' + channel_id[0] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_press_key("E001")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E001")
		assert response.status_code == 200
		time.sleep(2)
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_payload)
		assert response.status_code == 200
		time.sleep(5)
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_speed_playload)
		assert response.status_code == 200
		response = call_ref_url("get",playout_url)
		assert response.status_code == 200
		assert response.json()['playerState']['itemType'] == "REVIEWBUFFER"
		assert response.json()['playerState']['playbackState'] == "PLAYING"
		time.sleep(0.5)
		response = ref_rcu_press_key("E006")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E006")
		assert response.status_code == 200
		response = call_ref_url("get",tune_ui_url)
		assert response.status_code == 200
		json_data = response.json()["inputRequired"]
		assert json_data["message"] == "Do you want to tune to another channel ?"
		assert json_data["type"] == "ACTION"
		options = json_data["options"]
		assert options[0]["typeOfAction"] == "ACTION.CANCEL"
		assert options[0]["message"] == "No"
		assert options[1]["typeOfAction"] == "ACTION.JUMPTOLIVE"
		assert options[1]["message"] == "Tune"
		time.sleep(0.5)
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
		time.sleep(0.5)
		response = call_ref_url("get",playout_url)
		assert response.status_code == 200
		assert response.json()['playerState']['itemType'] == "REVIEWBUFFER"
		assert response.json()['playerState']['playbackState'] == "PLAYING"
		time.sleep(0.5)
		response = ref_rcu_press_key("E006")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E006")
		assert response.status_code == 200
		response = call_ref_url("get",tune_ui_url)
		assert response.status_code == 200
		response = ref_rcu_press_key("E001")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E001")
		assert response.status_code == 200
		time.sleep(0.5)
		
    def test_tune_ui_dialogue_rb_playback_schema_validation(self):
		"""
		Tune to valid available service.
		perform RB playback.
		tune to any service for live viewing.
		send request for tune ui dialogue.
		Validate the schema with the data displayed as part of JSON response.
		"""
		payload = '{"id": "' + channel_id[0] + '"}'
		response = call_ref_url_without_json_dump("put", playout_url, payload)
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_press_key("E001")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E001")
		assert response.status_code == 200
		time.sleep(2)
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_payload)
		assert response.status_code == 200
		time.sleep(5)
		response = call_ref_url_without_json_dump("put", playerspeed_url, play_speed_playload)
		assert response.status_code == 200
		response = call_ref_url("get",playout_url)
		assert response.status_code == 200
		assert response.json()['playerState']['itemType'] == "REVIEWBUFFER"
		assert response.json()['playerState']['playbackState'] == "PLAYING"
		time.sleep(0.5)
		response = ref_rcu_press_key("E006")
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key("E006")
		assert response.status_code == 200
		response = call_ref_url("get",tune_ui_url)
		assert response.status_code == 200
		json_data = response.json()
		assert validate_json_draft4(dailogue_schema, json_data)
