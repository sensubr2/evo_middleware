from utils import *
from playback_utils import *
from channel_utils import *
from device_utils import *
#from nntplib import mode
from conftest import elk_endpoint
import os

"""
	Test Scenarios
	Test to validate pin update schema.
	Test to validate the correct PIN.
	Test to validate rt code 200.
	Test to validate the incorrect PIN.
	Test to validate rt code 405 for invalid method.
	Test to validate rt code 405 with missing parameter in url.
	Test to validate rt code 404 with extra character in url.
	Test to validate rt code 404 with case sensitive url.
	Test to validate rt code 400 for invalid payload.
	Test to validate maximum incorrect pin entries.
	Test to demo the PIN entry scenarios.
	Test to validate PIN after coming out of standby.
"""


def setup_module(module):
    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'household_householdId_pins_parental'
    epstruct['method'] = ['post']
#	 epstruct['queryParameters'] = ['reminderBooking',
#							'reminderState', 'downloadState', 'recordingState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


device_id = get_STB_deviceId()
base_url = make_household_pins_url(device_id)
parental_url = base_url.strip() + "/parental"
invalid_pin = [
    "8888",
    "",
    "1234567889"]
alplhanumeric_pin = [
    "acd",
    "A12B4",
    "@!#$",
    "aaaa",
    "123a",
    "123?",
    "*123"]
payload_valid_pin = '{"pin":"0000"}'
payload_with_new_pin = '{"pin":"0000","newpin":"1111"}'
invalid_pin_part1 = '{"pin":"'
schema_url = get_schema_path("error.json")


@pytest.mark.sanity
def test_parental_pin_validate_correct_pin():
    """
    Test to validate the correct PIN.
    """
    response = call_ref_url_without_json_dump(
        "post", parental_url, payload_valid_pin)
    assert response.status_code == 200


def test_parental_pin_validate_incorrect_pin():
    """
    Test to validate wrong PIN.
    """
    for pin in invalid_pin:
        invalid_payload = invalid_pin_part1 + str(pin) + '"}'
        response = call_ref_url_without_json_dump(
            "post", parental_url, invalid_payload)
        assert response.status_code == 403
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
        time.sleep(0.5)


def test_parental_pin_validate_alphanumeric_pin():
    """
    Test to validate alphanumeric PIN.
    """
    for pin in alplhanumeric_pin:
        invalid_payload = invalid_pin_part1 + str(pin) + '"}'
        response = call_ref_url_without_json_dump(
            "post", parental_url, invalid_payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
        time.sleep(0.5)


def test_parental_pin_validate_invalid_method():
    """
    Test to validate rt code 405 for invalid method.
    """
    response = call_ref_url("get", parental_url)
    assert response.status_code == 405
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)


def test_parental_pin_validate_invalid_householdId():
    """
    Test to validate rt code 404 for invalid household_Id.
    """
    invalid_household_Id = "1234567890"
    wrong_base_url = make_household_pins_url(invalid_household_Id)
    wrong_parental_url = wrong_base_url + "/parental"
    response = call_ref_url("get", wrong_parental_url)
    assert response.status_code == 404
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)


def test_parental_pin_validate_missing_param():
    """
    Test to validate rt code 405 when param missing.
    """
    wrong_url = base_url.strip() + ""
    response = call_ref_url_without_json_dump(
        "post", wrong_url, payload_valid_pin)
    assert response.status_code == 404
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)


def test_parental_pin_validate_extra_characters():
    """
    Test to validate rt code 404 for url with extra characters.
    """
    wrong_url = base_url.strip() + "/parental123"
    response = call_ref_url_without_json_dump(
        "post", wrong_url, payload_valid_pin)
    assert response.status_code == 404
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)


def test_parental_pin_validate_case_sensitive():
    """
    Test to validate rt code 404 for wrong url.
    """
    wrong_url = base_url.strip() + "/PARENTAL"
    response = call_ref_url_without_json_dump(
        "post", wrong_url, payload_valid_pin)
    assert response.status_code == 404
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)


def test_parental_pin_invalid_payload():
    """
    Test to validate rt code 400 for invliad payload.
    """
    invalid_payload = '{"0000"}'
    response = call_ref_url_without_json_dump(
        "post", parental_url, invalid_payload)
    assert response.status_code == 400
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)


def test_parental_pin_validate_with_new_pin():
    """
    Test to validate the correct PIN.
    """
    response = call_ref_url_without_json_dump(
        "post", parental_url, payload_with_new_pin)
    assert response.status_code == 200


def test_parental_pin_tune_high_parental_channel():
    """
    Test to validate the correct PIN after tuning to high parental channel
    """
    payload_invalid_pin = '''{
		"pin": "8888"}'''
    base_url = make_playout_url(device_id)
    chan_ids = ref_get_channels()
    response = call_ref_url_without_json_dump("put", base_url, chan_ids[0])
    time.sleep(1)
    response = call_ref_url_without_json_dump(
        "post", parental_url, payload_invalid_pin)
    assert response.status_code == 403
    json_data = response.json()
    assert validate_json_draft4(schema_url, json_data)
    response = requests.post(parental_url, payload_valid_pin)
    assert response.status_code == 200


def test_parental_pin_after_exiting_standby():
    """
    Test to validate correct PIN after coming out of standby.
    """
    valid_key = ["E000", "E000"]
    base_url = make_devices_rcu_key_url(device_id)
    for key in valid_key:
        response = ref_rcu_press_key(key)
        assert response.status_code == 200
        time.sleep(0.5)
        response = ref_rcu_release_key(key)
        assert response.status_code == 200
        time.sleep(0.5)
        response = call_ref_url_without_json_dump(
            "post", parental_url, payload_valid_pin)
        assert response.status_code == 200


def test_parental_pin_maximum_retires():
    """
    Test to validate incorrect PIN for maximum tries.
    """
    payload_invalid_pin = '''{
		"pin": "8888"}'''
    for i in range(0, 10):
        response = call_ref_url_without_json_dump(
            "post", parental_url, payload_invalid_pin)
        assert response.status_code == 403
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
