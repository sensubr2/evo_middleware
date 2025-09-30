from utils import *
from channel_utils import *

from conftest import elk_endpoint
import os


"""
	Test scenarios
	Test to add a single channel to fav list.
	Test to validate get fav channel schema.
	Test to add empty channel list.
	Test to add 10 channels to fav list including the existing one.
	Test to validate the parameter of json output.
	Test to validate the success return code 200.
	Test to validate invalid method.
	Test to validate missing param in url(Both get and put).
	Test to validate wrong url with extra characters(Both get and put).
	Test to validate wring url with case sensitive characters(Both get and put).
	Test to add a invalid channel to fav list.
	Test to add a list of valid and invalid channel to list.
	Test to add wrong dvb triplet to the list.
"""


def setup_module(module):
    global fav_url, chan_ids, base_url, schema_url
    user_profileid = "0"
    base_url = make_favorite_channels_url(user_profileid)
    chan_ids = ref_get_channels()
    fav_url = base_url.strip() + "favoriteChannels"
    schema_url = get_schema_path("error.json")
    # ELK endpoint data push
    epstruct = {}
    epstruct['endpoint'] = 'userProfiles_userProfileId_settings_favoriteChannels'
    epstruct['method'] = ['put', 'get']
#	 epstruct['queryParameters'] = ['reminderBooking',
#							'reminderState', 'downloadState', 'recordingState']
    elk_endpoint.update_report(os.path.basename(__file__), epstruct)


def teardown_module(module):
    """
    Test to perform cleanup by adding empty list.
    """
    payload = json.dumps([])
    response = call_ref_url_without_json_dump("put", fav_url, payload)
    assert response.status_code == 200
    response = call_ref_url("get", fav_url)
    assert response.status_code == 204


class TestFavorites:

    @pytest.mark.sanity
    def test_favorites_add_single_fav_chan(self):
        """
        Test to add  single channel to favorites channel list.
        """
        payload = json.dumps([chan_ids[2]])
        response = call_ref_url_without_json_dump("put", fav_url, payload)
        assert response.status_code == 200
        response = call_ref_url("get", fav_url)
        assert response.status_code == 200
        for obj in response.json():
            assert obj['id'] == chan_ids[2]

    @pytest.mark.sanity
    def test_favorites_get_schema_validation(self):
        """
        Test to validate get response of favorites with schema.
        """
        get_schema_url = get_schema_path("favChannelList.json")
        response = call_ref_url("get", fav_url)
        assert response.status_code == 200
        json_data = response.json()
        assert validate_json_draft4(get_schema_url, json_data)

    def test_favorites_add_empty_channel_list(self):
        """
        Test to perform cleanup by adding empty list.
        """
        payload = json.dumps([])
        response = call_ref_url_without_json_dump("put", fav_url, payload)
        assert response.status_code == 200
        response = call_ref_url("get", fav_url)
        assert response.status_code == 204

    @pytest.mark.sanity
    def test_favorites_add_chanels_to_fav_list(self):
        """
        Test to add  10 channels to favorites channel list.
        """
        payload = json.dumps(chan_ids[0:10])
        response = call_ref_url_without_json_dump("put", fav_url, payload)
        assert response.status_code == 200
        response = call_ref_url("get", fav_url)
        assert response.status_code == 200
        for obj in response.json():
            assert obj['id'] in chan_ids[0:10]

    def test_favorites_parameter_validation(self):
        """
        Test to validate the properties returned with proper info
        """
        response = call_ref_url("get", fav_url)
        assert response.status_code == 200
        json_data = response.json()
        for obj in response.json():
            assert obj['logicalChannelNumber'] is not None
            assert obj['id'] is not None

    def test_favorites_request_success(self):
        """
        Test to validate rtcode 200
        """
        response = call_ref_url("get", fav_url)
        assert response.status_code == 200

    def test_favorites_validate_invalid_method(self):
        """
        Test to validate for invalid method
        """
        payload = json.dumps([chan_ids[1]])
        response = call_ref_url_without_json_dump("patch", fav_url, payload)
        assert response.status_code == 405
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)

    def test_favorites_validate_with_missing_param(self):
        """
        Test to add  single channel to favorites channel list.
        """
        invalid_fav_url = base_url.strip() + ""
        payload = json.dumps([chan_ids[2]])
        response = call_ref_url_without_json_dump(
            "put", invalid_fav_url, payload)
        assert response.status_code == 405
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)

    def test_favorites_validate_with_invalid_userprofileId(self):
        """
        Test to check invalid user profileId
        """
        user_profileid = "defaultUserProfile"
        base_url = make_favorite_channels_url(user_profileid)
        invalid_fav_url = base_url.strip() + "favoriteChannels"
        payload = json.dumps([chan_ids[2]])
        response = call_ref_url("get", invalid_fav_url)
        assert response.status_code == 404
        response = call_ref_url_without_json_dump(
            "put", invalid_fav_url, payload)
        assert response.status_code == 404

    def test_favorites_validate_wrong_url_extra_character(self):
        """
        Test to validate rtcode 404
        """
        invalid_fav_url = base_url.strip() + "favoriteChannels123"
        payload = json.dumps([chan_ids[2]])
        # Validation of error code put method
        response = call_ref_url_without_json_dump(
            "put", invalid_fav_url, payload)
        assert response.status_code == 404
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
        # Validation of error code get method
        response = call_ref_url("get", invalid_fav_url)
        assert response.status_code == 404
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)

    def test_favorites_validate_wrong_url_casesensitive(self):
        """
        Test to validate rtcode 404
        """
        invalid_fav_url = base_url.strip() + "FAVORITES"
        payload = json.dumps([chan_ids[2]])
        # Validation of error code put method
        response = call_ref_url_without_json_dump(
            "put", invalid_fav_url, payload)
        assert response.status_code == 404
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
        # Validation of error code get method
        response = call_ref_url("get", invalid_fav_url)
        assert response.status_code == 404
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)

    def test_favorites_add_invalid_channel(self):
        """
        Test to add an invalid channel to favorites channel list.
        """
        fav_chan_before = []
        fav_chan_after = []
        response = call_ref_url("get", fav_url)
        assert response.status_code == 200
        fav_chan_before = response.json()
        payload = json.dumps(["Invalid_chn"])
        response = call_ref_url_without_json_dump("put", fav_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
        response = call_ref_url("get", fav_url)
        assert response.status_code == 200
        fav_chan_after = response.json()
        assert fav_chan_before == fav_chan_after

    def test_favorites_add_valid_and_invalid_channel(self):
        """
        Test to check for valid and invalid channel list
        """
        fav_chan_before = []
        fav_chan_after = []
        response = call_ref_url("get", fav_url)
        assert response.status_code == 200
        fav_chan_before = response.json()
        payload = json.dumps([chan_ids[1], [chan_ids[2]], ["invalid"]])
        response = call_ref_url_without_json_dump("put", fav_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
        response = call_ref_url("get", fav_url)
        assert response.status_code == 200
        fav_chan_after = response.json()
        assert fav_chan_before == fav_chan_after

    def test_favorites_add_invalid_dvb_url(self):
        """
        Test to check for invalid dvb triplate.
        """
        payload = json.dumps(["dvb://ac.67c.22"])
        response = call_ref_url_without_json_dump("put", fav_url, payload)
        assert response.status_code == 400
        json_data = response.json()
        assert validate_json_draft4(schema_url, json_data)
