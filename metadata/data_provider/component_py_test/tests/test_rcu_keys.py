import time
import json
import pytest
from utils import make_base_url, validate_json_draft4, get_schema_path
from device_utils import *
from channel_utils import *
from playback_utils import make_playout_url
from conftest import elk_endpoint
import os

"""
1. Test invalid method
2. Test valid Keys
3. Test invalid keys
4. Test to validate bad url
5. Test to validate missing parameter in url
6. Test to validate missing device ID in url
7. Test to validate bad url by giving key in capital
8. Test to validate PVR RCU keys
Help: Most used keys
STANDBY               (0xE000U)
SELECT                (0xE001U)
BACK                  (0xE002U)
CHANNEL_UP            (0xE006U)
CHANNEL_DOWN          (0xE007U)
GUIDE                 (0xE00BU)
UP                    (0xE100U)
DOWN                  (0xE101U)
LEFT                  (0xE102U)
RIGHT                 (0xE103U)
RED                   (0xE200U)
"""

def setup_module():
    global valid_key, invalid_key, base_url, schema_url
    valid_key = [
        "E001",
        "E002",
        "E003",
        "E004",
        "E005",
        "E006",
        "E007",
        "E00E",
        "E002",
        "E005",
        "E00B",
        "E00D",
        "E00B",
        "E101",
        "E100",
        "E103",
        "E102",
        "E200",
        "E002",
        "E002",
        "E300",
        "E301",
        "E302",
        "E303",
        "E304",
        "E305",
        "E306",
        "E307",
        "E308",
        "E309",
        "E000",
        "E000"]
    
    invalid_key = ["57345", "Invalid_RCU", " "]
    base_url = make_devices_rcu_key_url(device_id=get_STB_deviceId())
    schema_url = get_schema_path("error.json")
    
    epstruct = {}
    epstruct['endpoint'] = 'devices_device_id_key'
    epstruct['method'] = ['put']
    epstruct['queryParameters'] = []
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)
    
#     #Put STB to STBY
#     response = ref_rcu_press_key("E000")
#     assert response.status_code == 200
#     time.sleep(0.5)
#     response = ref_rcu_release_key("E000")
#     assert response.status_code == 200
#     time.sleep(1)
#     
#     #Wake up STB
#     response = ref_rcu_press_key("E000")
#     assert response.status_code == 200
#     time.sleep(0.5)
#     response = ref_rcu_press_key("E000")
#     assert response.status_code == 200
#     time.sleep(1)
    
def teardown_module():
    #Put STB to STBY
    response = ref_rcu_press_key("E000")
    assert response.status_code == 200
    time.sleep(0.5)
    response = ref_rcu_release_key("E000")
    assert response.status_code == 200
    time.sleep(1)
     
    #Wake up STB
    response = ref_rcu_press_key("E000")
    assert response.status_code == 200
    time.sleep(0.5)
    response = ref_rcu_release_key("E000")
    assert response.status_code == 200
    time.sleep(1)

def test_invalid_method():
    """
    Test to validate method. Send GET request instead of put request.
    """
    response = call_ref_url("get", base_url)
    assert response.status_code == 405
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)


@pytest.mark.sanity
def test_keys_validate_input_keys():
	"""
	Test to validate valid input key.
	"""
	for key in valid_key:
		response = ref_rcu_press_key(key)
		assert response.status_code == 200
		time.sleep(0.5)
		response = ref_rcu_release_key(key)
		assert response.status_code == 200
		time.sleep(0.5)


def test_keys_validate_invalid_keys():
    """
    Test to validate invalid input key.
    1. Test with wrong key with integer
    2. Test with string not number
    3. Test with key as empty
    """
    for key in invalid_key:
        response = ref_rcu_press_key(key)
        assert response.status_code == 200
        time.sleep(0.5)
        response = ref_rcu_release_key(key)
        assert response.status_code == 200
        time.sleep(0.5)


def test_keys_validate_wrongurl_keyword():
    """
    Test to validate bad url. Key word with extra characters Ex:key123.
    """
    wrong_url = make_devices_rcu_key_url(device_id=get_STB_deviceId()) + "123"
    response = call_ref_url("get", wrong_url)
    assert response.status_code == 404
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)


def test_keys_validate_wrongurl_missingparam():
    """
    Test to validate missing parameter in url. no key word in url.
    """
    wrong_url = make_base_url() + str("/devices/") + get_STB_deviceId() + "/"
    response = call_ref_url("get", wrong_url)
    assert response.status_code == 404
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)


def test_keys_validate_missing_deviceId():
    """
    Test to validate missing deviceId in url. No device id in url.
    """
    wrong_url = make_base_url() + "/devices/" + " " + "/key"
    response = call_ref_url("get", wrong_url)
    assert response.status_code == 404
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)


def test_keys_validate_casesensitive():
    """
    Test to wrong url. key is given as capitalized in url.
    """
    wrong_url = make_base_url() + "/devices/" + get_STB_deviceId() + "/KEY"
    response = call_ref_url("get", wrong_url)
    assert response.status_code == 404
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)


def test_keys_validate_invalid_payload():
    """
    Test to validate invalid message type.
    """
    invalid_payload_press = '''{
	"messagetype":5,
	"down-flag":1,
	"padding": "",
	"key":"'''
    invalid_payload_release = '''{
	"messagetype":5,
	"down-flag":0,
	"padding": "",
	"key":"'''
    input_key = ["E005", "E005"]
    for key in input_key:
        key_press = invalid_payload_press + key + '"}'
        key_release = invalid_payload_release + key + '"}'
        response = call_ref_url("put", base_url, key_press)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
        time.sleep(0.5)
        response = call_ref_url("put", base_url, key_release)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
        time.sleep(0.5)


def test_keys_validate_missing_param_payload():
    """
    Test to validate missing parameter in payload.
    """
    invalid_payload_press = '''{
	"down-flag":1,
	"padding": "",
	"key":"'''
    invalid_payload_release = '''{
	"down-flag":0,
	"padding": "",
	"key":"'''
    input_key = ["E005", "E005"]
    for key in input_key:
        key_press = invalid_payload_press + key + '"}'
        key_release = invalid_payload_release + key + '"}'
        response = call_ref_url("put", base_url, key_press)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
        time.sleep(0.5)
        response = call_ref_url("put", base_url, key_release)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
        time.sleep(0.5)


def test_keys_validate_volume_up_down():
    """
    Test to validate fast key press using volume up and down key.
    """
    input_key = ["E003", "E004"]
    for key in input_key:
        response = ref_rcu_press_key(key)
        assert response.status_code == 200
        time.sleep(0.5)
        response = ref_rcu_release_key(key)
        assert response.status_code == 200
        time.sleep(0.5)


def test_keys_validate_record_stop_key():
    """
    Test to validate record and stop rcu key.
    """
    device_id = get_STB_deviceId();
    base_url = make_playout_url(device_id)
    chan_ids = ref_get_channels()
    response = call_ref_url("put", base_url, chan_ids[0])
    time.sleep(10)
    input_key = ["E403", "E402", "E001"]
    for key in input_key:
        response = ref_rcu_press_key(key)
        assert response.status_code == 200
        time.sleep(0.5)
        response = ref_rcu_release_key(key)
        assert response.status_code == 200
        time.sleep(0.5)


def test_keys_validate_playback_keys():
    """
    Test to validate playback functionality using rcu key.
    """
    input_key = [
        "E400",
        "E001",
        "E001",
        "E404",
        "E405",
        "E406",
        "E407",
        "E401",
        "E402",
        "E001"]
    for key in input_key:
        response = ref_rcu_press_key(key)
        assert response.status_code == 200
        time.sleep(0.5)
        response = ref_rcu_release_key(key)
        assert response.status_code == 200
        time.sleep(0.5)
